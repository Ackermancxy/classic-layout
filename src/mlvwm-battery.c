/*
 * mlvwm-battery -- 菜单栏电量指示（配合 mlvwm 的 Swallow 使用）
 *
 * 读取 /sys/class/power_supply/ 下的电池，画出电池图标 + 百分比：
 *   - 放电时按电量填充，<=20% 变红
 *   - 充电（或插着电且已满）时画闪电
 *   - 窗口尺寸按字体实际度量算好，固定宽度，不会被菜单栏截断
 *   - 纯 Xlib + 核心位图字体，跟 System7 主题一致
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <time.h>
#include <sys/select.h>

#define PROGNAME "mlvwm-battery"

/* mlvwm 菜单栏高 MENUB_H=26，吞入窗口按 MENUB_H-2=24 摆放，
   否则会盖住菜单栏底部那条黑线 */
#define WIDGET_H 24

static const char *font_candidates[] = {
    "-*-helvetica-bold-r-normal--14-*-*-*-*-*-iso8859-1",
    "-*-helvetica-bold-r-normal--12-*-*-*-*-*-iso8859-1",
    "-*-fixed-bold-r-normal--13-*-*-*-*-*-iso8859-1",
    "-*-fixed-medium-r-normal--12-*-*-*-*-*-iso8859-1",
    "fixed",
    NULL
};

/* ---- /sys/class/power_supply 读取 ---------------------------------- */

static int read_int(const char *path, int *out)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    if (fscanf(f, "%d", out) != 1) {
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

static int read_str(const char *path, char *buf, size_t n)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    if (!fgets(buf, (int)n, f)) {
        fclose(f);
        return -1;
    }
    fclose(f);
    buf[strcspn(buf, "\n")] = '\0';
    return 0;
}

/* 在 /sys/class/power_supply 里找第一个 type==Battery 的设备（跳过 BAT0 假设备） */
static int find_battery(char *dir, size_t n)
{
    DIR *d = opendir("/sys/class/power_supply");
    struct dirent *e;
    int found = 0;

    if (!d)
        return -1;
    while ((e = readdir(d))) {
        char path[512], type[64];
        if (e->d_name[0] == '.')
            continue;
        snprintf(path, sizeof path, "/sys/class/power_supply/%s/type",
                 e->d_name);
        if (read_str(path, type, sizeof type) != 0 || strcmp(type, "Battery"))
            continue;
        snprintf(path, sizeof path, "/sys/class/power_supply/%s/capacity",
                 e->d_name);
        if (access(path, R_OK) != 0)
            continue;
        snprintf(dir, n, "/sys/class/power_supply/%s", e->d_name);
        found = 1;
        break;
    }
    closedir(d);
    return found ? 0 : -1;
}

static int ac_online(void)
{
    DIR *d = opendir("/sys/class/power_supply");
    struct dirent *e;
    int online = -1;

    if (!d)
        return -1;
    while ((e = readdir(d))) {
        char path[512], type[64];
        int v;
        if (e->d_name[0] == '.')
            continue;
        snprintf(path, sizeof path, "/sys/class/power_supply/%s/type",
                 e->d_name);
        if (read_str(path, type, sizeof type) != 0 || strcmp(type, "Mains"))
            continue;
        snprintf(path, sizeof path, "/sys/class/power_supply/%s/online",
                 e->d_name);
        if (read_int(path, &v) == 0)
            online = v;
    }
    closedir(d);
    return online;
}

/* 返回 0 成功；ac 为 1 表示接着外接电源 */
static int battery_state(const char *dir, int *capacity, int *charging)
{
    char path[512], status[64];
    int cap = -1, ac = ac_online();

    snprintf(path, sizeof path, "%s/capacity", dir);
    read_int(path, &cap);

    snprintf(path, sizeof path, "%s/status", dir);
    if (read_str(path, status, sizeof status) != 0)
        status[0] = '\0';

    if (cap < 0 || cap > 100)
        return -1;

    *capacity = cap;
    *charging = (!strcmp(status, "Charging") ||
                 (!strcmp(status, "Full") && ac == 1));
    return 0;
}

/* ---- 绘制 ---------------------------------------------------------- */

static int text_width(XFontStruct *font, const char *s)
{
    if (font)
        return XTextWidth(font, s, (int)strlen(s));
    return 7 * (int)strlen(s);
}

/* 一个 8x12 的闪电，顶点 (0,0)-(8,12) */
static void draw_bolt(Display *dpy, Window win, GC gc, int x, int y)
{
    XPoint p[6];
    p[0].x = x + 4; p[0].y = y + 0;
    p[1].x = x + 0; p[1].y = y + 7;
    p[2].x = x + 3; p[2].y = y + 7;
    p[3].x = x + 2; p[3].y = y + 12;
    p[4].x = x + 8; p[4].y = y + 5;
    p[5].x = x + 5; p[5].y = y + 5;
    XFillPolygon(dpy, win, gc, p, 6, Complex, CoordModeOrigin);
}

int main(int argc, char **argv)
{
    char batdir[512] = "";
    int pad = 6, gap = 4;
    int i;
    const int BW = 24, BH = 12;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-padding") && i + 1 < argc)
            pad = atoi(argv[++i]);
    }

    if (argc == 2 && !strcmp(argv[1], "--probe"))
        return find_battery(batdir, sizeof batdir) != 0;
    find_battery(batdir, sizeof batdir);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) {
        fprintf(stderr, PROGNAME ": cannot open display\n");
        return 1;
    }

    int scr = DefaultScreen(dpy);
    Window root = RootWindow(dpy, scr);
    unsigned long white = WhitePixel(dpy, scr);
    unsigned long black = BlackPixel(dpy, scr);

    /* 状态配色：绿 / 橙 / 红。取不到就退回黑色（灰度主题下也能看） */
    Colormap cmap = DefaultColormap(dpy, scr);
    XColor col_ok, col_warn, col_low, exact;
    if (!XAllocNamedColor(dpy, cmap, "#1E9E2E", &col_ok, &exact))
        col_ok.pixel = black;
    if (!XAllocNamedColor(dpy, cmap, "#E08600", &col_warn, &exact))
        col_warn.pixel = black;
    if (!XAllocNamedColor(dpy, cmap, "#D01818", &col_low, &exact))
        col_low.pixel = black;

    XFontStruct *font = NULL;
    for (i = 0; font_candidates[i]; i++) {
        font = XLoadQueryFont(dpy, font_candidates[i]);
        if (font)
            break;
    }
    if (!font)
        fprintf(stderr, PROGNAME ": warning: falling back to builtin metrics\n");

    /* 固定宽度：按最宽文本 "100%" 预留，避免刷新时跳动 */
    int width = pad + (BW + 4) + gap + text_width(font, "100%") + pad;
    int height = WIDGET_H;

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
    ch.res_class = (char *)"Mlvwm-battery";
    XSetClassHint(dpy, win, &ch);

    XSizeHints sh;
    memset(&sh, 0, sizeof sh);
    sh.flags = PSize | PMinSize | PMaxSize;
    sh.width = sh.min_width = sh.max_width = width;
    sh.height = sh.min_height = sh.max_height = height;
    XSetWMNormalHints(dpy, win, &sh);

    GC gc = XCreateGC(dpy, win, 0, NULL);
    if (font)
        XSetFont(dpy, gc, font->fid);

    XMapWindow(dpy, win);
    XFlush(dpy);

    int ascent = font ? font->ascent : 10;
    int descent = font ? font->descent : 3;
    int baseline = (height - (ascent + descent)) / 2 + ascent;
    int iy = (height - BH) / 2;
    int ix = pad;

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
        int cap = 0, charging = 0, ok = -1;

        if (now == last && !force)
            continue;           /* 每秒最多查一次 sysfs */
        last = now;

        if (batdir[0])
            ok = battery_state(batdir, &cap, &charging);

        /* 每秒都重画：被 Swallow 吞入时窗口会被重新 parent，
           客户端不一定收得到 Expose，若只在“电量变化时”才画会一直空白。
           开销可以忽略（跟菜单栏时钟一个量级）。 */
        force = 0;

        {
            char buf[32];
            if (ok == 0)
                snprintf(buf, sizeof buf, "%d%%", cap);
            else
                snprintf(buf, sizeof buf, "--%%");

            XClearWindow(dpy, win);

            /* 电池外形 */
            XSetForeground(dpy, gc, black);
            XDrawRectangle(dpy, win, gc, ix, iy, BW, BH);
            XFillRectangle(dpy, win, gc, ix + BW + 1, iy + BH / 2 - 3, 3, 6);

            int innerW = BW - 4;

            if (ok != 0) {
                /* 读不到电量：只留空壳 */
            }
            else if (charging) {
                /* 充电中 / 已充满（接着电）：满格绿色 + 闪电 */
                XSetForeground(dpy, gc, col_ok.pixel);
                XFillRectangle(dpy, win, gc, ix + 2, iy + 2,
                               (unsigned)innerW, BH - 4);
                XSetForeground(dpy, gc, black);
                draw_bolt(dpy, win, gc, ix + (BW - 8) / 2, iy);
            }
            else {
                /* 放电：按电量填充，颜色分三档 */
                unsigned long c;
                if (cap < 20)
                    c = col_low.pixel;      /* 红：<20% */
                else if (cap < 50)
                    c = col_warn.pixel;     /* 橙：20-49% */
                else
                    c = col_ok.pixel;       /* 绿：>=50% */

                int fw = innerW * cap / 100;
                if (cap > 0 && fw < 3)
                    fw = 3;     /* 电量个位数时也保证看得见 */
                if (fw > 0) {
                    XSetForeground(dpy, gc, c);
                    XFillRectangle(dpy, win, gc, ix + 2, iy + 2,
                                   (unsigned)fw, BH - 4);
                }
            }

            XSetForeground(dpy, gc, black);
            XDrawString(dpy, win, gc, ix + BW + 4 + gap, baseline,
                        buf, (int)strlen(buf));
            XFlush(dpy);
        }
    }

    return 0;
}
