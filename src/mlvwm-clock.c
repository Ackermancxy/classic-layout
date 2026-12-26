/*
 * mlvwm-clock -- 菜单栏数字时钟（配合 mlvwm 的 Swallow 使用）
 *
 * 与原来的 xclock -digital 相比：
 *   - 窗口宽度按字体实际度量自适应，不会再被菜单栏截断
 *   - 右对齐贴在菜单栏右端，每秒刷新
 *   - 纯 Xlib + 核心位图字体，跟 mlvwm 的 System7 主题一致
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/select.h>

#define PROGNAME "mlvwm-clock"

static const char *font_candidates[] = {
    "-*-helvetica-bold-r-normal--14-*-*-*-*-*-iso8859-1",
    "-*-helvetica-bold-r-normal--12-*-*-*-*-*-iso8859-1",
    "-*-helvetica-medium-r-normal--13-*-*-*-*-*-iso8859-1",
    "-*-helvetica-medium-r-normal--12-*-*-*-*-*-iso8859-1",
    "-*-fixed-bold-r-normal--13-*-*-*-*-*-iso8859-1",
    "-*-fixed-medium-r-normal--12-*-*-*-*-*-iso8859-1",
    "-*-courier-bold-r-normal--12-*-*-*-*-*-iso8859-1",
    "fixed",
    NULL
};

static int text_width(XFontStruct *font, const char *s)
{
    if (font)
        return XTextWidth(font, s, (int)strlen(s));
    return 6 * (int)strlen(s);
}

int main(int argc, char **argv)
{
    const char *fmt = "%a %m/%d %H:%M:%S";
    int pad = 8;
    int i;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-strftime") && i + 1 < argc)
            fmt = argv[++i];
        else if (!strcmp(argv[i], "-padding") && i + 1 < argc)
            pad = atoi(argv[++i]);
    }

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, PROGNAME ": cannot open display\n");
        return 1;
    }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    unsigned long white = WhitePixel(dpy, scr);
    unsigned long black = BlackPixel(dpy, scr);

    XFontStruct *font = NULL;
    for (i = 0; font_candidates[i]; i++) {
        font = XLoadQueryFont(dpy, font_candidates[i]);
        if (font)
            break;
    }
    if (!font)
        fprintf(stderr, PROGNAME ": warning: falling back to builtin metrics\n");

    /* mlvwm 菜单栏高 MENUB_H=26，但吞入窗口按 MENUB_H-2=24 摆放，
       否则会盖住菜单栏底部那条黑线 */
    int height = 24;
    int maxw = 0;
    time_t probe = time(NULL);
    struct tm base;
    {
        struct tm *t = localtime(&probe);
        base = *t;
    }
    for (i = 0; i < 7; i++) {
        struct tm t = base;
        char buf[128];
        t.tm_wday = i;
        t.tm_mon = 11;
        t.tm_mday = 28;
        t.tm_hour = 23;
        t.tm_min = 59;
        t.tm_sec = 59;
        mktime(&t);
        strftime(buf, sizeof buf, fmt, &t);
        int w = text_width(font, buf);
        if (w > maxw)
            maxw = w;
    }
    int width = maxw + pad * 2;
    if (width < 60)
        width = 60;

    XSetWindowAttributes attr;
    memset(&attr, 0, sizeof attr);
    attr.background_pixel = white;
    attr.event_mask = ExposureMask;

    Window win = XCreateWindow(dpy, root, 0, 0,
                               (unsigned)width, (unsigned)height, 0,
                               CopyFromParent, InputOutput, CopyFromParent,
                               CWBackPixel | CWEventMask, &attr);

    XStoreName(dpy, win, PROGNAME);

    XClassHint ch;
    ch.res_name = (char *)PROGNAME;
    ch.res_class = (char *)"Mlvwm-clock";
    XSetClassHint(dpy, win, &ch);

    /* 固定尺寸，让 mlvwm 的 Swallow 直接采用 */
    XSizeHints sh;
    memset(&sh, 0, sizeof sh);
    sh.flags = PSize | PMinSize | PMaxSize;
    sh.width = sh.min_width = sh.max_width = width;
    sh.height = sh.min_height = sh.max_height = height;
    XSetWMNormalHints(dpy, win, &sh);

    GC gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, black);
    if (font)
        XSetFont(dpy, gc, font->fid);

    XMapWindow(dpy, win);
    XFlush(dpy);

    int ascent = font ? font->ascent : 8;
    int descent = font ? font->descent : 3;
    int baseline = (height - (ascent + descent)) / 2 + ascent;

    int force = 1;
    time_t last = 0;

    for (;;) {
        fd_set fds;
        struct timeval tv;
        FD_ZERO(&fds);
        FD_SET(ConnectionNumber(dpy), &fds);
        tv.tv_sec = 0;
        tv.tv_usec = 200000;

        if (select(ConnectionNumber(dpy) + 1, &fds, NULL, NULL, &tv) > 0) {
            while (XPending(dpy)) {
                XEvent ev;
                XNextEvent(dpy, &ev);
                if (ev.type == Expose && ev.xexpose.count == 0)
                    force = 1;
            }
        }

        time_t now = time(NULL);
        if (now != last || force) {
            last = now;
            force = 0;

            char buf[128];
            struct tm *tm = localtime(&now);
            strftime(buf, sizeof buf, fmt, tm);

            int tw = text_width(font, buf);
            int x = width - tw - pad;
            if (x < 2)
                x = 2;

            XClearWindow(dpy, win);
            XDrawString(dpy, win, gc, x, baseline, buf, (int)strlen(buf));
            XFlush(dpy);
        }
    }

    return 0;
}
