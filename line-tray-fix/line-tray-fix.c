/* Keeps Wine tray icons clickable on Plasma Wayland.
 *
 * When a Wine tray icon is clicked, KDE's xembedsniproxy moves an invisible
 * container window under the pointer and leaves it there. X11 marks it as
 * click-through, but KWin still lets it swallow every later click. Move it
 * off-screen each time. Only containers holding a Wine icon are touched. */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <string.h>

#define PARK (-200)

static int ignore_error(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }

static int holds_wine_icon(Display *d, Window w)
{
    Window root, parent, *kids = NULL;
    unsigned int n = 0, i;
    int found = 0;
    Atom xembed = XInternAtom(d, "_XEMBED_INFO", False);

    if (!XQueryTree(d, w, &root, &parent, &kids, &n)) return 0;
    for (i = 0; i < n && !found; i++) {
        XClassHint c = {0};
        Atom type = None; int fmt; unsigned long len, left; unsigned char *data = NULL;
        if (XGetClassHint(d, kids[i], &c)) {
            if (c.res_class && !strcmp(c.res_class, "explorer.exe") &&
                XGetWindowProperty(d, kids[i], xembed, 0, 2, False, AnyPropertyType,
                                   &type, &fmt, &len, &left, &data) == Success)
                found = type != None;
            if (data) XFree(data);
            if (c.res_name) XFree(c.res_name);
            if (c.res_class) XFree(c.res_class);
        }
    }
    if (kids) XFree(kids);
    return found;
}

static void park(Display *d, Window w, int x, int y, int width, int height, int override)
{
    if (!override || width > 64 || height > 64 || (x == PARK && y == PARK)) return;
    if (holds_wine_icon(d, w)) { XMoveWindow(d, w, PARK, PARK); XFlush(d); }
}

int main(void)
{
    Display *d = XOpenDisplay(NULL);
    Window root, r, p, *kids = NULL;
    unsigned int n = 0, i;
    XEvent e;

    if (!d) { fputs("cannot open X display\n", stderr); return 1; }
    XSetErrorHandler(ignore_error);
    root = DefaultRootWindow(d);
    XSelectInput(d, root, SubstructureNotifyMask);
    if (XQueryTree(d, root, &r, &p, &kids, &n)) {
        for (i = 0; i < n; i++) {
            XWindowAttributes a;
            if (XGetWindowAttributes(d, kids[i], &a))
                park(d, kids[i], a.x, a.y, a.width, a.height, a.override_redirect);
        }
        if (kids) XFree(kids);
    }
    for (;;) {
        XNextEvent(d, &e);
        if (e.type == ConfigureNotify)
            park(d, e.xconfigure.window, e.xconfigure.x, e.xconfigure.y,
                 e.xconfigure.width, e.xconfigure.height, e.xconfigure.override_redirect);
    }
}
