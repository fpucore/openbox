/*
 * bb-slit
 *
 * Copyright (c) 2026 Chris-McGimpsey-Jones <chrisjones.unixmen@gmail.com>
 *
 * Licensed under the MIT License. See LICENSE file in the project root.
 */


#include "bb_slit.h"
#include <X11/Xutil.h>
#include <iostream>
#include <cstring>
#include <strings.h> 
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <csignal>
#include <algorithm>
#include <sstream>

/**
 * Writes the configuration string to a temporary file.
 * This file is passed to the child bb-slit process.
 */
static bool writeTempFile(const std::string& content, std::string& out_path) {
    const char* tmpdir = getenv("TMPDIR");
    if (!tmpdir) tmpdir = "/tmp";
    std::string tmpl = std::string(tmpdir) + "/bb-slit-XXXXXX";
    std::vector<char> buf(tmpl.begin(), tmpl.end());
    buf.push_back('\0');

    int fd = mkstemp(buf.data());
    if (fd < 0) return false;
    out_path = buf.data();
    ssize_t written = write(fd, content.c_str(), content.size());
    close(fd);
    return written == static_cast<ssize_t>(content.size());
}

BBSlit::BBSlit(Display* dpy, int scr)
    : display(dpy), screen_num(scr), root(RootWindow(dpy, scr)),
      screen_width(DisplayWidth(dpy, scr)), screen_height(DisplayHeight(dpy, scr)) {}

BBSlit::~BBSlit() {
    shutdown();
}

/**
 * Initializes the wrapper: loads config, detects monitors, cleans child config, and launches.
 */
bool BBSlit::startup(const std::string& config_path) {
    if (!config_.load(config_path)) {
        std::cerr << "bb-slit: failed to load config: " << config_path << std::endl;
        return false;
    }

    detectMonitors();
    target_monitor_ = pickTargetMonitor();

    const SlitOptions& opt = config_.options();
    const Monitor& mon = monitors_[target_monitor_];

// Initialize Blackbox frontend frame size.
// The wrapper owns actual screen geometry.
// The child bb-slit only renders inside this frame.

unsigned int monitor_length =
    opt.direction == SlitOptions::Horizontal
        ? mon.rect.width()
        : mon.rect.height();

unsigned int resolved_length = monitor_length;

if (opt.length_is_percent) {
    resolved_length =
        static_cast<unsigned int>(
            (static_cast<unsigned long long>(monitor_length) *
             opt.length_value) /
            100
        );
} else {
    resolved_length = opt.length_value;
}

if (resolved_length < 1) {
    resolved_length = 1;
}

if (resolved_length > monitor_length) {
    resolved_length = monitor_length;
}

if (opt.direction == SlitOptions::Horizontal) {
    frame.rect.setSize(resolved_length, opt.thickness);
} else {
    frame.rect.setSize(opt.thickness, resolved_length);
}


// Initialize Blackbox frontend frame size.
// The wrapper owns actual screen geometry.
// The child bb-slit only renders inside this frame.


    /**
     * PURE PASSTHROUGH CLEANING:
     * We strip 'panel_monitor' and 'autohide' from the original file content.
     * This prevents the child from offsetting itself to Monitor 2 (which causes it to vanish).
     * We then force it to 'panel_monitor = 1' so it renders at (0,0) relative to our frame.
     */

std::istringstream old_cfg(config_.getRawConfig());
std::string line;
std::string clean_cfg;

auto trim_copy = [](std::string s) {
    const char* ws = " \t\r\n";

    size_t start = s.find_first_not_of(ws);
    if (start == std::string::npos) {
        return std::string();
    }

    size_t end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
};

auto should_strip_key = [](const std::string& key) {
    if (key == "panel_monitor" ||
        key == "panel_position" ||
        key == "panel_size" ||
        key == "panel_margin" ||
        key == "panel_layer" ||
        key == "autohide" ||
        key == "autohide_show_timeout" ||
        key == "autohide_hide_timeout" ||
        key == "strut_policy" ||
        key == "mouse_effects") {
        return true;
    }

    if (key.find("tooltip") != std::string::npos ||
        key.find("tool_tip") != std::string::npos ||
        key.find("notify") != std::string::npos ||
        key.find("notification") != std::string::npos) {
        return true;
    }

    return false;
};

while (std::getline(old_cfg, line)) {
    std::string stripped = trim_copy(line);

    if (stripped.empty() || stripped[0] == '#') {
        clean_cfg += line + "\n";
        continue;
    }

    size_t eq = stripped.find('=');

    if (eq == std::string::npos) {
        clean_cfg += line + "\n";
        continue;
    }

    std::string key = trim_copy(stripped.substr(0, eq));

    if (should_strip_key(key)) {
        continue;
    }

    clean_cfg += line + "\n";
}

clean_cfg += "\n";
clean_cfg += "# Forced by Blackbox slit frontend\n";
clean_cfg += "panel_monitor = 1\n";
clean_cfg += "autohide = 0\n";
clean_cfg += "tooltip = 0\n";
clean_cfg += "task_tooltip = 0\n";
clean_cfg += "execp_tooltip = 0\n";
clean_cfg += "launcher_tooltip = 0\n";
clean_cfg += "mouse_effects = 0\n";
clean_cfg += "panel_margin = 0 0\n";
clean_cfg += "panel_layer = normal\n";

if (opt.direction == SlitOptions::Horizontal) {
    clean_cfg += "panel_position = top left horizontal\n";
} else {
    clean_cfg += "panel_position = top left vertical\n";
}

/*
 * Important:
 * Do not use percentages here.
 *
 * The Blackbox frontend owns real monitor geometry.
 * The child bb-slit must render at the exact size of the wrapper frame.
 */
clean_cfg += "panel_size = " +
             std::to_string(frame.rect.width()) +
             " " +
             std::to_string(frame.rect.height()) +
             "\n";

    if (!writeTempFile(clean_cfg, generated_config_path_)) {
        return false;
    }

    createFrameWindow();
    launchBBSlit();

    // Search for child window handle
    bool found = false;
    for (int i = 0; i < 100 && !found; ++i) { 
        found = findBBSlitWindow(root, 0);
        if (!found) usleep(100000); // 100ms
    }

    if (found) {
        reparentBBSlit();
        removeBBSlitStruts();
        reposition();
        XMapRaised(display, frame.window);
        XRaiseWindow(display, frame.window);
        XFlush(display);
        return true;
    }

    std::cerr << "bb-slit: child window handle not found within 10s." << std::endl;
    shutdown();
    return false;
}

/**
 * Sends SIGTERM to child and cleans up X11 resources.
 */
void BBSlit::shutdown() {
    if (bbslit_pid_ > 0) {
        kill(bbslit_pid_, SIGTERM);
        waitpid(bbslit_pid_, nullptr, 0);
        bbslit_pid_ = -1;
    }
    if (frame.window != None) {
        XDestroyWindow(display, frame.window);
        frame.window = None;
    }
    if (!generated_config_path_.empty()) {
        unlink(generated_config_path_.c_str());
        generated_config_path_.clear();
    }
}

/**
 * Queries XRandR for monitor geometries and primary status.
 */
void BBSlit::detectMonitors() {
    int event_base, error_base;

    if (!XRRQueryExtension(display, &event_base, &error_base)) {
    Monitor fallback;
    fallback.rect.setPos(0, 0);
    fallback.rect.setSize(screen_width, screen_height);
    fallback.primary = true;
    monitors_.push_back(fallback);
    return;
}

    XRRScreenResources* res = XRRGetScreenResources(display, root);
    if (!res) {
    Monitor fallback;
    fallback.rect.setPos(0, 0);
    fallback.rect.setSize(screen_width, screen_height);
    fallback.primary = true;
    monitors_.push_back(fallback);
    return;
}

    RROutput primary_output = XRRGetOutputPrimary(display, root);
    for (int i = 0; i < res->noutput; ++i) {
        XRROutputInfo* out = XRRGetOutputInfo(display, res, res->outputs[i]);
        if (!out || out->connection != RR_Connected || out->ncrtc < 1) {
            if (out) XRRFreeOutputInfo(out);
            continue;
        }
        XRRCrtcInfo* crtc = XRRGetCrtcInfo(display, res, out->crtc);
        if (!crtc) { XRRFreeOutputInfo(out); continue; }

        Monitor m;
        m.rect.setPos(crtc->x, crtc->y);
        m.rect.setSize(crtc->width, crtc->height);
        m.primary = (res->outputs[i] == primary_output);
        monitors_.push_back(m);

        XRRFreeCrtcInfo(crtc);
        XRRFreeOutputInfo(out);
    }
    XRRFreeScreenResources(res);

    if (monitors_.empty()) {
        Monitor fallback;
        fallback.rect.setPos(0, 0);
        fallback.rect.setSize(screen_width, screen_height);
        fallback.primary = true;
        monitors_.push_back(fallback);
    }
}

int BBSlit::pickTargetMonitor() {
    const SlitOptions& opt = config_.options();
    if (opt.monitor >= 0 && static_cast<size_t>(opt.monitor) < monitors_.size())
        return opt.monitor;
    for (size_t i = 0; i < monitors_.size(); ++i)
        if (monitors_[i].primary) return (int)i;
    return 0;
}

/**
 * Creates the parent frame window with 32-bit (ARGB) depth to support transparency.
 */
void BBSlit::createFrameWindow() {
    XSetWindowAttributes attrib;
    XVisualInfo vinfo;

    if (!XMatchVisualInfo(display, screen_num, 32, TrueColor, &vinfo)) {
        XMatchVisualInfo(display, screen_num, DefaultDepth(display, screen_num), TrueColor, &vinfo);
    }

    attrib.colormap = XCreateColormap(display, root, vinfo.visual, AllocNone);
    attrib.background_pixel = 0;
    attrib.border_pixel = 0;
    attrib.event_mask = SubstructureRedirectMask | EnterWindowMask | LeaveWindowMask | ExposureMask;
    attrib.override_redirect = True;

    frame.window = XCreateWindow(display, root, 0, 0, frame.rect.width(), frame.rect.height(), 0,
                                 vinfo.depth, InputOutput, vinfo.visual,
                                 CWColormap | CWEventMask | CWOverrideRedirect | CWBackPixel | CWBorderPixel,
                                 &attrib);
}

void BBSlit::launchBBSlit() {
    pid_t pid = fork();

    if (pid == 0) {
        setenv("BB_SLIT_INTERNAL", "1", 1);

        execlp("bb-slit", "bb-slit", "-c",
               generated_config_path_.c_str(), nullptr);

        perror("bb-slit wrapper: execlp failed");
        _exit(1);
    }
    else if (pid > 0) {
        bbslit_pid_ = pid;
    }
}

/**
 * Robust recursive search for the child window by class name.
 */
bool BBSlit::findBBSlitWindow(Window win, int depth) {
    if (depth > 10) return false;

    XClassHint hint;
    if (XGetClassHint(display, win, &hint)) {
        bool match = false;
        if (hint.res_name && strcasecmp(hint.res_name, "bb-slit") == 0) match = true;
        if (!match && hint.res_class && strcasecmp(hint.res_class, "bb-slit") == 0) match = true;

        if (hint.res_name) XFree(hint.res_name);
        if (hint.res_class) XFree(hint.res_class);

        if (match) { bbslit_window_ = win; return true; }
    }

    Window r, p, *children; unsigned int n;
    if (XQueryTree(display, win, &r, &p, &children, &n)) {
        for (unsigned int i = 0; i < n; ++i) {
            if (findBBSlitWindow(children[i], depth + 1)) {
                XFree(children); return true;
            }
        }
        if (children) XFree(children);
    }
    return false;
}

void BBSlit::removeBBSlitStruts() {
    if (bbslit_window_ == None) return;
    XDeleteProperty(display, bbslit_window_, XInternAtom(display, "_NET_WM_STRUT", False));
    XDeleteProperty(display, bbslit_window_, XInternAtom(display, "_NET_WM_STRUT_PARTIAL", False));
}

void BBSlit::reparentBBSlit() {
    if (bbslit_window_ == None || frame.window == None) {
        return;
    }

    XUnmapWindow(display, bbslit_window_);

    XReparentWindow(
        display,
        bbslit_window_,
        frame.window,
        0,
        0
    );

    forceChildGeometry();
}

void BBSlit::forceChildGeometry() {
    if (bbslit_window_ == None || frame.window == None) {
        return;
    }

    XMoveResizeWindow(
        display,
        bbslit_window_,
        0,
        0,
        frame.rect.width(),
        frame.rect.height()
    );

    XMapWindow(display, bbslit_window_);
    XFlush(display);
}

/**
 * Calculates absolute monitor coordinates and forces the parent frame to that location.
 */
void BBSlit::reposition() {
    const SlitOptions& opt = config_.options();
    const Monitor& mon = monitors_[target_monitor_];
    
    int x = mon.rect.x(), y = mon.rect.y();
    int mon_w = mon.rect.width(), mon_h = mon.rect.height();
    int fw = (int)frame.rect.width(), fh = (int)frame.rect.height();

    // Alignment Math
    if (opt.placement == SlitOptions::TopCenter || opt.placement == SlitOptions::BottomCenter)
        x += (mon_w - fw) / 2;
    else if (opt.placement == SlitOptions::TopRight || opt.placement == SlitOptions::BottomRight || opt.placement == SlitOptions::CenterRight)
        x += (mon_w - fw);

    if (opt.placement == SlitOptions::BottomLeft || opt.placement == SlitOptions::BottomCenter || opt.placement == SlitOptions::BottomRight)
        y += (mon_h - fh);
    else if (opt.placement == SlitOptions::CenterLeft || opt.placement == SlitOptions::CenterRight)
        y += (mon_h - fh) / 2;

    frame.x_hidden = x; 
    frame.y_hidden = y;

    // Edge Slide Detection
    int edge_margin = 4;
    bool is_top = (opt.placement == SlitOptions::TopLeft || opt.placement == SlitOptions::TopCenter || opt.placement == SlitOptions::TopRight);
    bool is_bottom = (opt.placement == SlitOptions::BottomLeft || opt.placement == SlitOptions::BottomCenter || opt.placement == SlitOptions::BottomRight);
    
    if (is_top) frame.y_hidden = mon.rect.y() - fh + edge_margin;
    else if (is_bottom) frame.y_hidden = mon.rect.y() + mon_h - edge_margin;
    else if (opt.placement == SlitOptions::CenterLeft) frame.x_hidden = mon.rect.x() - fw + edge_margin;
    else if (opt.placement == SlitOptions::CenterRight) frame.x_hidden = mon.rect.x() + mon_w - edge_margin;

    updateStrut();
    XMoveWindow(display, frame.window, hidden ? frame.x_hidden : x, hidden ? frame.y_hidden : y);
    
    // Force the reparented child to 0,0 within the parent frame to prevent double-offsetting
    forceChildGeometry();
}

/**
 * Calculates reserved space (struts) for the window manager.
 */
void BBSlit::updateStrut() {
    strut.bottom = strut.top = strut.left = strut.right = 0;
    const SlitOptions& opt = config_.options();
    unsigned int val = hidden ? 4 : ( (opt.direction == SlitOptions::Horizontal) ? frame.rect.height() : frame.rect.width() );

    bool is_top = (opt.placement == SlitOptions::TopLeft || opt.placement == SlitOptions::TopCenter || opt.placement == SlitOptions::TopRight);
    bool is_bottom = (opt.placement == SlitOptions::BottomLeft || opt.placement == SlitOptions::BottomCenter || opt.placement == SlitOptions::BottomRight);

    if (is_top) strut.top = val;
    else if (is_bottom) strut.bottom = val;
    else if (opt.placement == SlitOptions::CenterLeft) strut.left = val;
    else if (opt.placement == SlitOptions::CenterRight) strut.right = val;

    applyStrut();
}

/**
 * Applies partial struts to reserve space ONLY on the target monitor.
 */
void BBSlit::applyStrut() {
    unsigned long partial[12] = {0};
    partial[0] = strut.left; partial[1] = strut.right;
    partial[2] = strut.top;  partial[3] = strut.bottom;

    const Monitor& mon = monitors_[target_monitor_];
    if (strut.left || strut.right) {
        partial[4] = mon.rect.y(); partial[5] = mon.rect.y() + mon.rect.height() - 1;
    } else if (strut.top || strut.bottom) {
        partial[8] = mon.rect.x(); partial[9] = mon.rect.x() + mon.rect.width() - 1;
    }

    XChangeProperty(display, frame.window, XInternAtom(display, "_NET_WM_STRUT_PARTIAL", False),
                    XA_CARDINAL, 32, PropModeReplace, (unsigned char*)partial, 12);
}

void BBSlit::enterNotify() { if (hidden) startTimer(); else stopTimer(); }
void BBSlit::leaveNotify() { if (!hidden) startTimer(); else stopTimer(); }
void BBSlit::timeout() { hidden = !hidden; reposition(); }

void BBSlit::startTimer() {
    timer_active_ = true;
    timer_deadline_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(config_.options().auto_hide_delay);
}

void BBSlit::stopTimer() { 
    timer_active_ = false; 
}

void BBSlit::checkTimer() {
    if (timer_active_ && std::chrono::steady_clock::now() >= timer_deadline_) {
        stopTimer(); 
        timeout();
    }
}
