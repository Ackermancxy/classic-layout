#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xcomposite.h>
#include <X11/extensions/shape.h>

enum { GRID = 9, MAX_ICON_SIDE = 64 };

struct Icon {
    Window socket, overlay;
    int x, y, width, height;
    bool seen;
    unsigned rows[GRID];
    struct Icon *next;
};

static Display *display;
static Window tray;
static struct Icon *icons;
static unsigned long white, black;

static int ignore_x_error(Display *dpy, XErrorEvent *event)
{
    /* An application or the tray can destroy an icon during a refresh. */
    if (event->error_code != BadWindow && event->error_code != BadDrawable &&
        event->error_code != BadPixmap && event->error_code != BadMatch) {
        char message[128];
        XGetErrorText(dpy, event->error_code, message, sizeof(message));
        fprintf(stderr, "mlvwm-tray-pixels: %s\n", message);
    }
    return 0;
}

static unsigned channel(unsigned long pixel, unsigned long mask)
{
    if (!mask)
        return 0;
    while (!(mask & 1)) {
        mask >>= 1;
        pixel >>= 1;
    }
    return (unsigned)((pixel & mask) * 255 / mask);
}

static void make_mosaic(XImage *image, Visual *visual, unsigned rows[GRID])
{
    static const int bayer[4][4] = {
        {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5},
    };

    for (int y = 0; y < GRID; ++y) {
        for (int x = 0; x < GRID; ++x) {
            int ink = 0, samples = 0;
            for (int py = y * image->height / GRID; py < (y + 1) * image->height / GRID; ++py) {
                for (int px = x * image->width / GRID; px < (x + 1) * image->width / GRID; ++px) {
                    unsigned long pixel = XGetPixel(image, px, py);
                    int red = channel(pixel, visual->red_mask);
                    int green = channel(pixel, visual->green_mask);
                    int blue = channel(pixel, visual->blue_mask);
                    int luma = (54 * red + 183 * green + 19 * blue) / 256;
                    int darkest = red < green ? red : green;
                    if (blue < darkest)
                        darkest = blue;
                    /* Saturated colors need enough ink to keep their outlines. */
                    int coverage = (255 - (luma + 3 * darkest) / 4) * 6 / 5;
                    ink += coverage < 255 ? coverage : 255;
                    ++samples;
                }
            }
            if (ink > samples * (18 + 15 * bayer[y % 4][x % 4]))
                rows[y] |= 1U << x;
        }
    }
}

static void paint(struct Icon *icon, int width, int height, int depth, const unsigned rows[GRID])
{
    XRectangle dots[GRID * GRID];
    int count = 0;
    for (int y = 0; y < GRID; ++y) {
        for (int x = 0; x < GRID; ++x) {
            if (!(rows[y] & (1U << x)))
                continue;
            int x0 = x * width / GRID, y0 = y * height / GRID;
            dots[count++] = (XRectangle){
                x0, y0, (x + 1) * width / GRID - x0, (y + 1) * height / GRID - y0,
            };
        }
    }

    Pixmap pixmap = XCreatePixmap(display, icon->overlay, width, height, depth);
    GC gc = XCreateGC(display, pixmap, 0, NULL);
    XSetForeground(display, gc, white);
    XFillRectangle(display, pixmap, gc, 0, 0, width, height);
    XSetForeground(display, gc, black);
    XFillRectangles(display, pixmap, gc, dots, count);
    XSetWindowBackgroundPixmap(display, icon->overlay, pixmap);
    XClearWindow(display, icon->overlay);
    XFreeGC(display, gc);
    XFreePixmap(display, pixmap);
}

static void refresh_icon(Window socket, const XWindowAttributes *attr, int tray_depth)
{
    struct Icon *icon = icons;
    while (icon && icon->socket != socket)
        icon = icon->next;
    if (!icon) {
        icon = calloc(1, sizeof(*icon));
        if (!icon)
            return;
        icon->socket = socket;
        icon->next = icons;
        icons = icon;
        XCompositeRedirectWindow(display, socket, CompositeRedirectAutomatic);
    }
    icon->seen = true;

    Pixmap source = XCompositeNameWindowPixmap(display, socket);
    XImage *image = XGetImage(display, source, 0, 0, attr->width, attr->height, AllPlanes, ZPixmap);
    XFreePixmap(display, source);
    if (!image)
        return;

    unsigned rows[GRID] = {0};
    make_mosaic(image, attr->visual, rows);
    XDestroyImage(image);

    bool first = icon->overlay == None;
    if (first) {
        icon->overlay = XCreateSimpleWindow(display, tray, attr->x, attr->y,
                                            attr->width, attr->height, 0, black, white);
        /* The original XEmbed window continues to receive mouse events. */
        XShapeCombineRectangles(display, icon->overlay, ShapeInput, 0, 0, NULL, 0, ShapeSet, Unsorted);
    } else if (icon->x != attr->x || icon->y != attr->y ||
               icon->width != attr->width || icon->height != attr->height) {
        XMoveResizeWindow(display, icon->overlay, attr->x, attr->y, attr->width, attr->height);
    }

    if (first || icon->width != attr->width || icon->height != attr->height ||
        memcmp(icon->rows, rows, sizeof(rows))) {
        paint(icon, attr->width, attr->height, tray_depth, rows);
        memcpy(icon->rows, rows, sizeof(rows));
    }
    icon->x = attr->x;
    icon->y = attr->y;
    icon->width = attr->width;
    icon->height = attr->height;
    if (first)
        XMapRaised(display, icon->overlay);
}

static void remove_unseen(void)
{
    for (struct Icon **link = &icons; *link;) {
        struct Icon *icon = *link;
        if (icon->seen) {
            icon->seen = false;
            link = &icon->next;
            continue;
        }
        if (icon->overlay)
            XDestroyWindow(display, icon->overlay);
        XCompositeUnredirectWindow(display, icon->socket, CompositeRedirectAutomatic);
        *link = icon->next;
        free(icon);
    }
}

static void refresh_tray(Atom selection)
{
    Window owner = XGetSelectionOwner(display, selection);
    if (owner != tray) {
        remove_unseen();
        tray = owner;
        if (tray)
            XSelectInput(display, tray, StructureNotifyMask);
    }

    XWindowAttributes parent;
    Window root, ignored_parent, *children;
    unsigned count;
    if (!tray || !XGetWindowAttributes(display, tray, &parent) ||
        !XQueryTree(display, tray, &root, &ignored_parent, &children, &count)) {
        remove_unseen();
        return;
    }

    for (unsigned i = 0; i < count; ++i) {
        Window socket = children[i], *embedded;
        XWindowAttributes attr;
        unsigned embedded_count;
        if (!XGetWindowAttributes(display, socket, &attr) || attr.map_state != IsViewable ||
            attr.width < GRID || attr.height < GRID ||
            attr.width > MAX_ICON_SIDE || attr.height > MAX_ICON_SIDE ||
            !XQueryTree(display, socket, &root, &ignored_parent, &embedded, &embedded_count))
            continue;
        XFree(embedded);
        if (embedded_count)
            refresh_icon(socket, &attr, parent.depth);
    }
    XFree(children);
    remove_unseen();
}

int main(void)
{
    display = XOpenDisplay(NULL);
    if (!display)
        return 1;
    int major, minor;
    if (!XCompositeQueryVersion(display, &major, &minor) || (major == 0 && minor < 2) ||
        !XShapeQueryVersion(display, &major, &minor) || (major == 1 && minor < 1)) {
        fputs("mlvwm-tray-pixels: X Composite 0.2 and Shape 1.1 are required.\n", stderr);
        XCloseDisplay(display);
        return 1;
    }
    XSetErrorHandler(ignore_x_error);
    int screen = DefaultScreen(display);
    white = WhitePixel(display, screen);
    black = BlackPixel(display, screen);
    char name[32];
    snprintf(name, sizeof(name), "_NET_SYSTEM_TRAY_S%d", screen);
    Atom selection = XInternAtom(display, name, False);
    const struct timespec interval = { .tv_nsec = 200000000L };

    for (;;) {
        while (XPending(display)) {
            XEvent event;
            XNextEvent(display, &event);
            if (event.type == DestroyNotify && event.xdestroywindow.window == tray) {
                remove_unseen();
                tray = None;
            }
        }
        refresh_tray(selection);
        XFlush(display);
        nanosleep(&interval, NULL);
    }
}
