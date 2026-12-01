/*
 * bb-slit-exec — Blackbox-hwm
 * Copyright (c) 2026 Chris-McGimpsey-Jones
 *
 * Derived from Blackbox.
 * Licensed under the MIT License. See LICENSE file in the project root.
 */

#include "bb_slit.h"
#include <X11/Xlib.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <cstdlib>
#include <sys/wait.h>

// Prevents the wrapper from crashing if the child window handle becomes stale
int x_error_handler(Display* dpy, XErrorEvent* ev) {
    if (ev->error_code != BadWindow && ev->error_code != BadDrawable) {
        char buf[256];
        XGetErrorText(dpy, ev->error_code, buf, 256);
        std::cerr << "bb-slit-wrapper: X11 Error: " << buf << "\n";
    }
    return 0;
}

std::string expandTilde(const std::string& path) {
    if (path.empty() || path[0] != '~') return path;
    const char* home = std::getenv("HOME");
    if (!home) return path;
    return std::string(home) + path.substr(1);
}

int main(int argc, char** argv) {
    std::string configPath = (argc > 1) ? argv[1] : "~/.config/bb-hwm/slitrc";
    configPath = expandTilde(configPath);

    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) return 1;

    // CRITICAL: Catch X11 errors so we don't exit automatically
    XSetErrorHandler(x_error_handler);

    BBSlit slit(dpy, DefaultScreen(dpy));
    if (!slit.startup(configPath)) {
        XCloseDisplay(dpy);
        return 1;
    }

XSelectInput(
    dpy,
    slit.frameWindow(),
    EnterWindowMask |
    LeaveWindowMask |
    ButtonPressMask |
    ExposureMask |
    SubstructureRedirectMask |
    SubstructureNotifyMask |
    StructureNotifyMask
);

    while (true) {
        int status;
        // Only exit if the child process actually died
        pid_t result = waitpid(slit.getPID(), &status, WNOHANG);
        if (result > 0) break; 

        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            if (ev.type == EnterNotify && ev.xcrossing.window == slit.frameWindow())
                slit.enterNotify();
            else if (ev.type == LeaveNotify && ev.xcrossing.window == slit.frameWindow())
                slit.leaveNotify();
        }
        slit.checkTimer();
        usleep(20000); 
    }

    XCloseDisplay(dpy);
    return 0;
}
