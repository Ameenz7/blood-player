#include "shim.h"
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

// While a button is held, the pointer belongs to the connection whose window was pressed, and only that one can hand
// it to the window manager. `ui` does not, so invisible windows of our own lie over the bar and the edges.

enum { BAR = 8, PARTS = 9 }; // as in _NET_WM_MOVERESIZE: edges clockwise from the top left, then the whole window
enum { DRAG_START = 4, DOUBLE_CLICK_MS = 400 };

static Display *display;
static Window window, parts[PARTS];
static int bar_height, bar_right, edge;
static Atom pid, state, wide, tall, moveresize, motif; // looked up once, so that requests never wait for a reply

// The window may go away at any time; Xlib would end the program.
static int ignore_error(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }

// Whether a property of 32-bit values holds `value`.
static int holds(Window w, Atom property, unsigned long value) {
    Atom type; int format, found = 0; unsigned long count = 0, rest, *data = NULL;
    XGetWindowProperty(display, w, property, 0, 64, False, AnyPropertyType, &type, &format, &count, &rest,
        (unsigned char **)&data);
    if (format == 32) for (unsigned long i = 0; i < count; i++) found |= data[i] == value;
    if (data) XFree(data);
    return found;
}

static Window find(void) {
    Window root, parent, *all = NULL, found = None; unsigned count = 0;
    XQueryTree(display, DefaultRootWindow(display), &root, &parent, &all, &count);
    for (unsigned i = 0; i < count; i++) if (holds(all[i], pid, (unsigned long)getpid())) found = all[i];
    if (all) XFree(all);
    return found;
}

static void ask(Atom type, long a, long b, long c, long d) {
    XEvent e = { .xclient = { .type = ClientMessage, .window = window, .message_type = type, .format = 32,
        .data.l = { a, b, c, d, 1 } } };
    XSendEvent(display, DefaultRootWindow(display), False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
    XFlush(display);
}

static void place(int part, int x, int y, int w, int h) {
    XMoveResizeWindow(display, parts[part], x, y, (unsigned)w, (unsigned)h);
}

static void place_all(int w, int h) {
    int e = edge, c = e * 2;
    place(0, 0, 0, c, c);         place(1, c, 0, w - 2 * c, e); place(2, w - c, 0, c, c);
    place(7, 0, c, e, h - 2 * c);                               place(3, w - e, c, e, h - 2 * c);
    place(6, 0, h - c, c, c);     place(5, c, h - e, w - 2 * c, e); place(4, w - c, h - c, c, c);
    place(BAR, 0, 0, w - bar_right, bar_height);
}

static void hand_over(int part, int x, int y) {
    XUngrabPointer(display, CurrentTime);
    ask(moveresize, x, y, part, Button1);
}

static void *run(void *unused) {
    int held = 0, x = 0, y = 0;
    Time pressed = 0;
    for (XEvent e;;) {
        XNextEvent(display, &e);
        if (e.type == ConfigureNotify) {
            place_all(e.xconfigure.width, e.xconfigure.height);
        } else if (e.type == PropertyNotify && e.xproperty.atom == state) {
            int maximized = holds(window, state, wide);
            for (int i = 0; i < BAR; i++) (maximized ? XUnmapWindow : XMapWindow)(display, parts[i]);
        } else if (e.type == ButtonPress && e.xbutton.button == Button1) {
            int part = 0;
            while (part < BAR && parts[part] != e.xbutton.window) part++;
            x = e.xbutton.x_root;
            y = e.xbutton.y_root;
            held = part == BAR && e.xbutton.time - pressed > DOUBLE_CLICK_MS;
            pressed = held ? e.xbutton.time : 0;
            if (part < BAR) hand_over(part, x, y);
            else if (!held) blood_frame_maximize();
        } else if (e.type == ButtonRelease) {
            held = 0;
        } else if (e.type == MotionNotify && held && abs(e.xmotion.x_root - x) + abs(e.xmotion.y_root - y) >= DRAG_START) {
            held = 0;
            pressed = 0;
            hand_over(BAR, x, y);
        }
    }
    return unused;
}

int32_t blood_frame_open(uint32_t height, uint32_t right, uint32_t depth) {
    static const unsigned cursors[PARTS] = { XC_top_left_corner, XC_top_side, XC_top_right_corner, XC_right_side,
        XC_bottom_right_corner, XC_bottom_side, XC_bottom_left_corner, XC_left_side, XC_left_ptr };
    XInitThreads();
    if (!(display = XOpenDisplay(NULL))) return 0;
    XSetErrorHandler(ignore_error);
    pid = XInternAtom(display, "_NET_WM_PID", False);
    state = XInternAtom(display, "_NET_WM_STATE", False);
    wide = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    tall = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    moveresize = XInternAtom(display, "_NET_WM_MOVERESIZE", False);
    motif = XInternAtom(display, "_MOTIF_WM_HINTS", False);
    XWindowAttributes at;
    if (!(window = find()) || !XGetWindowAttributes(display, window, &at)) return 0;
    bar_height = (int)height;
    bar_right = (int)right;
    edge = (int)depth;
    // The bar first, so that the edges lie over it.
    for (int i = BAR; i >= 0; i--) {
        XSetWindowAttributes a = { .event_mask = ButtonPressMask | ButtonReleaseMask | Button1MotionMask,
            .cursor = XCreateFontCursor(display, cursors[i]) };
        parts[i] = XCreateWindow(display, window, 0, 0, 1, 1, 0, 0, InputOnly, CopyFromParent, CWEventMask | CWCursor, &a);
        XMapWindow(display, parts[i]);
    }
    place_all(at.width, at.height);
    XSelectInput(display, window, StructureNotifyMask | PropertyChangeMask);
    long no_decorations[5] = { 2, 0, 0, 0, 0 };
    XChangeProperty(display, window, motif, motif, 32, PropModeReplace, (unsigned char *)no_decorations, 5);
    XSync(display, False);
    pthread_t thread; // runs until the program ends
    return pthread_create(&thread, NULL, run, NULL) == 0;
}

void blood_frame_minimize(void) {
    XIconifyWindow(display, window, DefaultScreen(display));
    XFlush(display);
}

void blood_frame_maximize(void) { ask(state, 2, (long)wide, (long)tall, 1); }
