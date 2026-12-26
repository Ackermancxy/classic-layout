/* Spaces for mlvwm. One child of the real System 7 menu bar.
 * X11 EWMH is authoritative; never unmap, reparent or refocus app windows here.
 * Build: cc -O2 -Wall -o mlvwm-spaces mlvwm-spaces.c $(pkg-config --cflags --libs gtk+-3.0 x11)
 */
#include <gtk/gtk.h>
#include <glib-unix.h>
#include <gdk/gdkkeysyms.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <cairo-xlib.h>
#include <string.h>
#include <stdio.h>

#define N 4
#define CELL 25
#define WIDTH ((N+1)*CELL)
static Display *d;
static Window root, strip;
static Atom current, count, desktops, clients, active, name, utf, unique, show;
static int desk=-1, used[N], hover=-1, left, barwidth;
static GtkWidget *popup, *hud;
static GdkSeat *seat;
static guint hide_id, refresh_id;
static XErrorHandler standard;
static int on_error(Display *display, XErrorEvent *err){
    if(display!=d) return standard(display,err);
    int lastError=err->error_code;
    if(lastError!=BadWindow && lastError!=BadDrawable)
        fprintf(stderr,"mlvwm-spaces: X11 error %d request %d\n",lastError,err->request_code);
    return 0;
}
static Atom atom(const char *s){return XInternAtom(d,s,False);}
static unsigned long *data(Window w,Atom a,unsigned long *n){
    Atom type; int fmt; unsigned long rest; unsigned char *buf=NULL;
    *n=0;
    if(XGetWindowProperty(d,w,a,0,65536,False,AnyPropertyType,&type,&fmt,n,&rest,&buf)!=Success || fmt!=32){
        if(buf) XFree(buf);
        *n=0; return NULL;
    }
    return (unsigned long*)buf;
}
static unsigned long prop(Window w,Atom a,unsigned long fallback){
    unsigned long n,*p=data(w,a,&n),v=n?p[0]:fallback;
    if(p) XFree(p);
    return v;
}
static void send(Window w,Atom a,long v){
    XEvent e={0};
    e.xclient.type=ClientMessage; e.xclient.window=w;
    e.xclient.message_type=a; e.xclient.format=32; e.xclient.data.l[0]=v;
    e.xclient.data.l[1]=CurrentTime; e.xclient.data.l[2]=2;
    XSendEvent(d,root,False,SubstructureRedirectMask|SubstructureNotifyMask,&e);
    XFlush(d);
}
static void close_popup(void){
    if(!popup)return;
    gdk_seat_ungrab(seat);
    gtk_widget_destroy(popup); popup=NULL;
    gdk_display_flush(gdk_display_get_default());
}
static void choose(int target,gboolean move){
    close_popup();
    int now=prop(root,current,N);
    if(target<0 || target>=N || target==now || now<0 || now>=N)return;
    if(move){
        Window w=prop(root,active,None);
        if(w && prop(w,desktops,N)==(unsigned long)now)send(w,desktops,target);
    }else send(root,current,target);
}
static void cycle(int delta){
    int now=prop(root,current,0);
    choose((now+delta+N)%N,FALSE);
}
static void box(cairo_t *cr,int x,int y,int w,int h,int color){
    cairo_set_source_rgb(cr,(color>>16)/255.,((color>>8)&255)/255.,(color&255)/255.);
    cairo_rectangle(cr,x,y,w,h);cairo_fill(cr);
}
static void paint(void){
    if(!strip || desk<0 || desk>=N)return;
    int width=WIDTH;
    cairo_surface_t *s=cairo_xlib_surface_create(d,strip,DefaultVisual(d,DefaultScreen(d)),width,24);
    cairo_t *cr=cairo_create(s);
    box(cr,0,0,width,24,0xffffff);
    cairo_select_font_face(cr,"Sans",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr,13);
    for(int i=0;i<N;i++){
        int x=i*CELL;
        gboolean sel=i==desk;
        if(sel||i==hover){
            box(cr,x+1,2,23,20,sel?0x101928:0x8290a3);
            box(cr,x+2,3,21,18,sel?0x254e99:0xdce8fc);
            box(cr,x+2,3,21,1,sel?0x7597d0:0xffffff);
        }
        char str[]={(char)('1'+i),0};
        cairo_text_extents_t ext; cairo_text_extents(cr,str,&ext);
        cairo_set_source_rgb(cr,sel?1:0,sel?1:0,sel?1:0);
        cairo_move_to(cr,x+12-(int)(ext.x_advance/2),16);
        cairo_show_text(cr,str);
        if(used[i])box(cr,x+10,18,5,2,sel?0xffffff:0x35558b);
    }
    {
        for(int i=0;i<N;i++){
            int x=CELL*N+6+i%2*8,y=5+i/2*8;
            box(cr,x,y,6,6,0x202834);box(cr,x+1,y+1,4,4,i==desk?0x4372bd:hover==N?0xafd3ff:0xffffff);
        }
    }
    cairo_destroy(cr);cairo_surface_destroy(s);XFlush(d);
}
static gboolean hide_hud(gpointer unused){
    (void)unused;hide_id=0;
    if(hud)gtk_widget_destroy(hud);
    hud=NULL;return G_SOURCE_REMOVE;
}
static GtkWidget *label(const char *txt, const char *cl){
    GtkWidget *w=gtk_label_new(txt);
    gtk_widget_set_name(w,cl);return w;
}
/* GTK draws the border radius but a 24-bit X11 window still has opaque
 * corners. Clear the alpha plane before GTK paints and clip the bounding
 * region too when there is no compositor. Never change the input region. */
static gboolean clear_popup(GtkWidget *widget,cairo_t *cr,gpointer unused){
    (void)widget;(void)unused;
    cairo_save(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_restore(cr);
    return FALSE;
}
static void shape_popup(GtkWidget *widget,GtkAllocation *a,gpointer unused){
    (void)unused;
    GdkWindow *win=gtk_widget_get_window(widget);
    if(!win || a->width<12 || a->height<12)return;
    GdkScreen *screen=gtk_widget_get_screen(widget);
    if(gdk_screen_is_composited(screen) &&
       gtk_widget_get_visual(widget)==gdk_screen_get_rgba_visual(screen)){
        gdk_window_shape_combine_region(win,NULL,0,0);
        return;
    }
    /* Six-pixel radius sampled at each row's centre. */
    static const int inset[]={4,2,1,1,0,0};
    cairo_region_t *region=cairo_region_create();
    for(int i=0;i<6;i++){
        cairo_rectangle_int_t r={inset[i],i,a->width-2*inset[i],a->height-2*i};
        cairo_region_union_rectangle(region,&r);
    }
    gdk_window_shape_combine_region(win,region,0,0);
    cairo_region_destroy(region);
}
static void reshape(GtkWidget *widget,gpointer unused){
    GtkAllocation a;
    gtk_widget_get_allocation(widget,&a);
    shape_popup(widget,&a,unused);
    gtk_widget_queue_draw(widget);
}
static GtkWidget *rounded_popup(void){
    GtkWidget *win=gtk_window_new(GTK_WINDOW_POPUP);
    GdkVisual *rgba=gdk_screen_get_rgba_visual(gtk_widget_get_screen(win));
    if(rgba)gtk_widget_set_visual(win,rgba);
    g_signal_connect(win,"draw",G_CALLBACK(clear_popup),NULL);
    g_signal_connect_after(win,"realize",G_CALLBACK(reshape),NULL);
    g_signal_connect_after(win,"size-allocate",G_CALLBACK(shape_popup),NULL);
    g_signal_connect(win,"composited-changed",G_CALLBACK(reshape),NULL);
    return win;
}
static void flash(void){
    if(hide_id)g_source_remove(hide_id);
    hide_hud(NULL);
    hud=rounded_popup();
    gtk_window_set_title(GTK_WINDOW(hud),"Spaces Status");
    gtk_window_set_accept_focus(GTK_WINDOW(hud),FALSE);
    gtk_widget_set_name(hud,"status");
    gtk_window_set_resizable(GTK_WINDOW(hud),FALSE);
    gtk_container_set_border_width(GTK_CONTAINER(hud),10);
    GtkWidget *row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,5);
    gtk_container_add(GTK_CONTAINER(hud),row);
    char *msg=g_strdup_printf("桌面 %d",desk+1);
    gtk_box_pack_start(GTK_BOX(row),label(msg,"caption"),FALSE,FALSE,6);g_free(msg);
    for(int i=0;i<N;i++){
        GtkWidget *mark=label("",i==desk?"filled":"empty");
        gtk_widget_set_size_request(mark,17,12);
        gtk_widget_set_valign(mark,GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(row),mark,FALSE,FALSE,0);
    }
    gtk_widget_show_all(row);
    gtk_widget_realize(hud);
    gdk_window_set_pass_through(gtk_widget_get_window(hud),TRUE);
    int width;
    gtk_window_get_size(GTK_WINDOW(hud),&width,NULL);
    gtk_window_move(GTK_WINDOW(hud),(barwidth-width)/2,47);
    gtk_widget_show(hud);
    hide_id=g_timeout_add(790,hide_hud,NULL);
}
static gboolean refresh(gpointer unused){
    (void)unused;refresh_id=0;
    int now=prop(root,current,N);
    if(now>=N || now<0 || prop(root,count,0)!=N)return G_SOURCE_REMOVE;
    gboolean changed=desk>=0 && now!=desk;
    desk=now;
    /* mlvwm's LastActive is empty on a desktop which has only received a
     * moved window. Ask the WM to activate a visible, focusable client. */
    Window candidate=None;
    memset(used,0,sizeof used);
    unsigned long n,*list=data(root,clients,&n);
    for(unsigned long i=0;i<n;i++){
        unsigned long k=prop(list[i],desktops,N);
        if(k<N)used[k]++;
        if(changed && k==(unsigned long)desk && !candidate){
            XWindowAttributes a;
            if(XGetWindowAttributes(d,list[i],&a) && a.map_state==IsViewable && !a.override_redirect){
                XWMHints *h=XGetWMHints(d,list[i]);
                if(!h || !(h->flags&InputHint) || h->input)candidate=list[i];
                if(h)XFree(h);
            }
        }
        XSelectInput(d,list[i],PropertyChangeMask);
    }
    if(list)XFree(list);
    paint();
    if(changed){
        close_popup();flash();
        Window focus=None;
        int revert;
        XWindowAttributes a;
        XGetInputFocus(d,&focus,&revert);
        /* On an empty desktop mlvwm leaves _NET_ACTIVE_WINDOW stale and
           puts actual focus on its off-screen InputOnly NoFocusWin. */
        gboolean idle=focus==None || focus==PointerRoot ||
            (XGetWindowAttributes(d,focus,&a) && a.class==InputOnly && a.x<0 && a.y<0);
        if(candidate && idle && prop(root,current,N)==(unsigned long)desk)
            send(candidate,active,2);
    }
    return G_SOURCE_REMOVE;
}
static void queue_refresh(void){
    if(!refresh_id)refresh_id=g_timeout_add(25,refresh,NULL);
}
static char *title(Window w){
    Atom type;int fmt;unsigned long n,rest;unsigned char *s=NULL;
    char *ret=NULL;
    if(XGetWindowProperty(d,w,name,0,512,False,utf,&type,&fmt,&n,&rest,&s)==Success && fmt==8 && n)
        ret=g_utf8_make_valid((char*)s,n);
    if(s)XFree(s);
    if(!ret){
        char *fallback=NULL;
        if(XFetchName(d,w,&fallback) && fallback){ret=g_utf8_make_valid(fallback,-1);XFree(fallback);}
    }
    if(!ret || !*ret){g_free(ret);ret=g_strdup("未命名窗口");}
    g_strdelimit(ret,"\r\n\t",' ');
    return ret;
}
static void go(GtkWidget *b,gpointer p){(void)b;choose(GPOINTER_TO_INT(p),FALSE);}
static void move_win(GtkWidget *b,gpointer p){(void)b;choose(GPOINTER_TO_INT(p),TRUE);}
static void focus_win(GtkWidget *b,gpointer p){
    (void)b;Window w=(Window)(guintptr)p;
    close_popup();
    if(prop(w,desktops,N)<N)send(w,active,2);
}
static gboolean outside(GtkWidget *win,GdkEventButton *ev,gpointer p){
    (void)p;int x,y;
    gtk_window_get_position(GTK_WINDOW(win),&x,&y);
    if(ev->x_root<x||ev->y_root<y||ev->x_root>=x+gtk_widget_get_allocated_width(win)||ev->y_root>=y+gtk_widget_get_allocated_height(win)){
        close_popup();return TRUE;
    }
    return FALSE;
}
static gboolean key(GtkWidget *win,GdkEventKey *ev,gpointer p){
    (void)win;(void)p;
    if(ev->keyval==GDK_KEY_Escape){close_popup();return TRUE;}
    if(ev->state& GDK_SHIFT_MASK){
        guint shifted[]={GDK_KEY_exclam,GDK_KEY_at,GDK_KEY_numbersign,GDK_KEY_dollar};
        for(int i=0;i<N;i++)if(ev->keyval==shifted[i]){choose(i,TRUE);return TRUE;}
    }
    if(ev->keyval>=GDK_KEY_1 && ev->keyval<=GDK_KEY_4){
        choose(ev->keyval-GDK_KEY_1,ev->state&GDK_SHIFT_MASK);return TRUE;
    }
    if(ev->keyval==GDK_KEY_Left||ev->keyval==GDK_KEY_Right){
        cycle(ev->keyval==GDK_KEY_Left?-1:1);return TRUE;
    }
    return FALSE;
}
static GtkWidget *button(const char *text,const char *cls,GCallback cb,gpointer arg){
    GtkWidget *w=gtk_button_new_with_label(text);
    gtk_widget_set_name(w,cls);
    GtkLabel *l=GTK_LABEL(gtk_bin_get_child(GTK_BIN(w)));
    gtk_label_set_xalign(l,0);
    gtk_label_set_ellipsize(l,PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(l,20);
    g_signal_connect(w,"clicked",cb,arg);
    return w;
}
static void overview(void){
    if(popup){close_popup();return;}
    if(desk<0)return;
    if(hide_id){g_source_remove(hide_id);hide_hud(NULL);}
    popup=rounded_popup();
    gtk_widget_set_name(popup,"spaces");gtk_window_set_title(GTK_WINDOW(popup),"Desktop Spaces");
    gtk_container_set_border_width(GTK_CONTAINER(popup),12);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_VERTICAL,10);
    gtk_container_add(GTK_CONTAINER(popup),body);
    GtkWidget *h=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    gtk_box_pack_start(GTK_BOX(body),h,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(h),label("桌面总览","heading"),FALSE,FALSE,2);
    gtk_box_pack_end(GTK_BOX(h),label("1 – 4  切换     ←  →  相邻桌面     Esc  关闭","hint"),FALSE,FALSE,2);
    int cols=barwidth<950?2:4;
    GtkWidget *grid=gtk_grid_new();
    gtk_grid_set_column_homogeneous(GTK_GRID(grid),TRUE);
    gtk_grid_set_column_spacing(GTK_GRID(grid),9);gtk_grid_set_row_spacing(GTK_GRID(grid),9);
    gtk_box_pack_start(GTK_BOX(body),grid,TRUE,TRUE,0);
    unsigned long n,*list=data(root,clients,&n);
    Window act=prop(root,active,None);
    gboolean movable=act && prop(act,desktops,N)==(unsigned long)desk;
    if(!movable)act=None;
    for(int i=0;i<N;i++){
        GtkWidget *card=gtk_box_new(GTK_ORIENTATION_VERTICAL,4);
        gtk_widget_set_name(card,i==desk?"selected":"card");
        gtk_widget_set_size_request(card,MIN(244,(barwidth-72)/cols),-1);
        gtk_grid_attach(GTK_GRID(grid),card,i%cols,i/cols,1,1);
        char *t=g_strdup_printf("桌面 %d     %s%d 个窗口",i+1,i==desk?"当前 · ":"",used[i]);
        GtkWidget *top=button(t,i==desk?"here":"target",G_CALLBACK(go),GINT_TO_POINTER(i));g_free(t);
        gtk_box_pack_start(GTK_BOX(card),top,FALSE,FALSE,0);
        GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
        gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scroll),cols==2?112:184);
        GtkWidget *items=gtk_box_new(GTK_ORIENTATION_VERTICAL,2);
        gtk_container_add(GTK_CONTAINER(scroll),items);
        gtk_box_pack_start(GTK_BOX(card),scroll,TRUE,TRUE,0);
        for(unsigned long j=0;j<n;j++){
            Window w=list[j];if(prop(w,desktops,N)!=(unsigned long)i)continue;
            char *s=title(w);
            XClassHint hint={0};
            if(XGetClassHint(d,w,&hint)){
                if(hint.res_class && *hint.res_class){
                    char *app=g_utf8_make_valid(hint.res_class,-1);
                    char *full=g_strdup_printf("%s  ·  %s",app,s);
                    g_free(s);g_free(app);s=full;
                }
                if(hint.res_name)XFree(hint.res_name);
                if(hint.res_class)XFree(hint.res_class);
            }
            GtkWidget *row=button(s,w==act?"focused":"row",G_CALLBACK(focus_win),(gpointer)(guintptr)w);
            gtk_widget_set_tooltip_text(row,s);g_free(s);
            gtk_box_pack_start(GTK_BOX(items),row,FALSE,FALSE,0);
        }
        if(!used[i])gtk_box_pack_start(GTK_BOX(items),label("空桌面","hint"),TRUE,TRUE,0);
        GtkWidget *mv=button(i==desk?"当前桌面":"将当前窗口移到这里","move",G_CALLBACK(move_win),GINT_TO_POINTER(i));
        gtk_widget_set_sensitive(mv,i!=desk && movable);
        gtk_box_pack_end(GTK_BOX(card),mv,FALSE,FALSE,0);
    }
    if(list)XFree(list);
    g_signal_connect(popup,"button-press-event",G_CALLBACK(outside),NULL);
    g_signal_connect(popup,"key-press-event",G_CALLBACK(key),NULL);
    gtk_widget_add_events(popup,GDK_BUTTON_PRESS_MASK|GDK_KEY_PRESS_MASK);
    gtk_widget_show_all(body);
    int width;gtk_window_get_size(GTK_WINDOW(popup),&width,NULL);
    Window child; int y;
    XTranslateCoordinates(d,strip,root,0,0,&left,&y,&child);
    gtk_window_move(GTK_WINDOW(popup),MAX(4,MIN(barwidth-width-5,left+WIDTH-width)),29);
    gtk_widget_show(popup);
    if(gdk_seat_grab(seat,gtk_widget_get_window(popup),GDK_SEAT_CAPABILITY_ALL,TRUE,NULL,NULL,NULL,NULL)!=GDK_GRAB_SUCCESS)
        close_popup();
}
/* The native Swallow layout reserves the space before the next helper
 * slot. Map immediately so the WM does not have to wait for GTK. */
static void create_panel(void){
    strip=XCreateSimpleWindow(d,root,0,0,WIDTH,24,0,0,0xffffff);
    XStoreName(d,strip,"mlvwm-spaces");
    XClassHint cls={"mlvwm-spaces","MlvwmSpaces"};XSetClassHint(d,strip,&cls);
    XSizeHints size={0};size.flags=PSize;size.width=WIDTH;size.height=24;
    XSetWMNormalHints(d,strip,&size);
    XSelectInput(d,strip,ExposureMask|ButtonPressMask|PointerMotionMask|LeaveWindowMask|StructureNotifyMask);
    Cursor hand=XCreateFontCursor(d,XC_hand2);XDefineCursor(d,strip,hand);XFreeCursor(d,hand);
    XSetSelectionOwner(d,unique,strip,CurrentTime);
    XMapWindow(d,strip);XFlush(d);
}
static void dispatch(int cmd){
    if(cmd==1)overview();
    else if(cmd==8 && desk>=0)flash();
    else if(cmd==2 || cmd==3)cycle(cmd==2?1:-1);
    else if(cmd>=4 && cmd<4+N)choose(cmd-4,FALSE);
}
static gboolean delayed_open(gpointer unused){(void)unused;overview();return G_SOURCE_REMOVE;}
static gboolean process(gint fd,GIOCondition cond,gpointer unused){
    (void)fd;(void)unused;
    if(cond&(G_IO_HUP|G_IO_ERR)){gtk_main_quit();return G_SOURCE_REMOVE;}
    while(XPending(d)){
        XEvent e;XNextEvent(d,&e);
        if(e.type==ClientMessage && e.xclient.message_type==show)dispatch(e.xclient.data.l[0]);
        if(e.type==PropertyNotify){
            Atom a=e.xproperty.atom;
            if(a==current||a==clients||a==count||a==desktops)queue_refresh();
        }
        if(e.type==DestroyNotify && e.xdestroywindow.window==strip){
            gtk_main_quit();return G_SOURCE_REMOVE;
        }
        if(e.type==ConfigureNotify && e.xconfigure.window==root)
            barwidth=e.xconfigure.width;
        if(e.type==KeyPress){
            KeySym sym=XLookupKeysym(&e.xkey,0);
            if(sym==XK_Up){XUngrabKeyboard(d,CurrentTime);XSync(d,False);g_timeout_add(35,delayed_open,NULL);}
            if(sym==XK_Left || sym==XK_Right)cycle(sym==XK_Left?-1:1);
        }
        if(!strip||e.xany.window!=strip)continue;
        if(e.type==Expose)paint();
        if(e.type==MotionNotify && hover!=e.xmotion.x/CELL){hover=e.xmotion.x/CELL;paint();}
        if(e.type==LeaveNotify){hover=-1;paint();}
        if(e.type==ButtonPress){
            int b=e.xbutton.button,t=e.xbutton.x/CELL;
            if(b==4 || b==6)cycle(-1);
            else if(b==5 || b==7)cycle(1);
            else if(b==1 && t<N)choose(t,e.xbutton.state&ShiftMask);
            else if(b==1 || b==3 || b==2){
                XUngrabPointer(d,CurrentTime);XSync(d,False);overview();
            }
        }
    }
    return G_SOURCE_CONTINUE;
}
static gboolean drain(gpointer unused){
    (void)unused;
    if(XPending(d))process(0,0,NULL);
    return G_SOURCE_CONTINUE;
}
static const char style[]=
"#spaces,#status {background:#eceff3;color:#1e293a;border:1px solid #222b3a;padding:12px;border-radius:6px;}"
"#status {padding:8px 14px;background:#fcfdff;}"
"#heading,#caption {font-size:15px;font-weight:bold;}"
"#hint {font-size:12px;color:#536073;}"
"#filled,#empty {border:1px solid #536078;border-radius:2px;background:white;}"
"#filled {background:#315fae;}"
"#card,#selected {border-radius:6px;border:1px solid #8993a2;box-shadow:0 1px white;background:white;padding:5px;}"
"#selected {border:1px solid #29569c;box-shadow:0 1px #29569c;}"
"#spaces button {box-shadow:none;text-shadow:none;background:transparent;color:#1c2431;border:1px solid transparent;border-radius:4px;padding:4px 7px;min-height:20px;font-size:13px;}"
"#spaces #target,#spaces #move {background:linear-gradient(#ffffff,#e1e5eb);border-color:#9ba3af;}"
"#spaces #move {font-size:12px;}"
"#spaces #target,#spaces #here {font-weight:bold;}"
"#spaces #focused {background:#e0ebfc;color:#143979;}"
"#spaces button:disabled {opacity:0.5;}"
"#spaces #here,#spaces button:hover:not(:disabled),#spaces #move:hover:not(:disabled),#spaces #target:hover,#spaces #focused:hover {background:#305ca8;color:white;}";
int main(int argc,char **argv){
    d=XOpenDisplay(NULL);if(!d)return 1;
    root=DefaultRootWindow(d);barwidth=DisplayWidth(d,DefaultScreen(d));
    unique=atom("_MLVWM_SPACES_OWNER");show=atom("_MLVWM_SPACES_SHOW");
    if(argc!=2 || strcmp(argv[1],"panel")){
        const char *opts[]={"overview","next","prev","1","2","3","4","status"};
        unsigned command=0;
        if(argc>2)return 2;
        if(argc==2)for(;command<G_N_ELEMENTS(opts);command++)if(!strcmp(argv[1],opts[command]))break;
        if(command==G_N_ELEMENTS(opts)){
            fprintf(stderr,"usage: mlvwm-spaces [overview|next|prev|1|2|3|4|status]\n");
            return 2;
        }
        Window running=XGetSelectionOwner(d,unique);
        if(!running){fprintf(stderr,"Desktop Spaces panel is not running\n");return 1;}
        XEvent ev={0};ev.xclient.data.l[0]=command+1;
        ev.xclient.type=ClientMessage;ev.xclient.window=running;
        ev.xclient.message_type=show;ev.xclient.format=32;
        XSendEvent(d,running,False,0,&ev);
        XCloseDisplay(d);return 0;
    }
    create_panel();
    gtk_init(&argc,&argv);standard=XSetErrorHandler(on_error);
    seat=gdk_display_get_default_seat(gdk_display_get_default());
    GtkCssProvider *css=gtk_css_provider_new();GError *error=NULL;
    gtk_css_provider_load_from_data(css,style,-1,&error);
    if(error){fprintf(stderr,"%s\n",error->message);return 1;}
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    current=atom("_NET_CURRENT_DESKTOP");count=atom("_NET_NUMBER_OF_DESKTOPS");desktops=atom("_NET_WM_DESKTOP");
    clients=atom("_NET_CLIENT_LIST");active=atom("_NET_ACTIVE_WINDOW");name=atom("_NET_WM_NAME");utf=atom("UTF8_STRING");
    XSelectInput(d,root,PropertyChangeMask|StructureNotifyMask);
    KeySym keys[]={XK_Up,XK_Left,XK_Right};
    unsigned locks[]={0,LockMask,Mod2Mask,LockMask|Mod2Mask};
    for(unsigned i=0;i<G_N_ELEMENTS(keys);i++)
        for(unsigned j=0;j<G_N_ELEMENTS(locks);j++)
            XGrabKey(d,XKeysymToKeycode(d,keys[i]),ControlMask|Mod4Mask|locks[j],root,False,GrabModeAsync,GrabModeAsync);
    g_unix_fd_add(ConnectionNumber(d),G_IO_IN|G_IO_HUP|G_IO_ERR,process,NULL);
    queue_refresh();g_timeout_add(750,drain,NULL);
    gtk_main();return 0;
}
