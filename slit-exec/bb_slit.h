/*
 * bb-slit-exec — Blackbox-hwm
 * Copyright (c) 2026 Chris-McGimpsey-Jones
 *
 * Derived from Blackbox.
 * Licensed under the MIT License. See LICENSE file in the project root.
 */

#ifndef BB_SLIT_H
#define BB_SLIT_H

#include "bb_slit_config.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>
#include <string>
#include <chrono>
#include <vector>
#include <sys/types.h>

struct Rect {
    int x_ = 0, y_ = 0;
    unsigned int width_ = 1, height_ = 1;
    int x() const { return x_; }
    int y() const { return y_; }
    unsigned int width() const { return width_; }
    unsigned int height() const { return height_; }
    void setPos(int x, int y) { x_ = x; y_ = y; }
    void setSize(unsigned int w, unsigned int h) { width_ = w; height_ = h; }
};

struct Monitor {
    Rect rect;
    bool primary = false;
};

class BBSlit {
public:
    BBSlit(Display* dpy, int screen_num);
    ~BBSlit();

    bool startup(const std::string& config_path);
    void shutdown();

    void enterNotify();
    void leaveNotify();
    void checkTimer();

    Window frameWindow() const { return frame.window; }
    pid_t getPID() const { return bbslit_pid_; }

private:
    struct Frame {
        Window window = None;
        Rect rect;
        int x_hidden = 0, y_hidden = 0;
    };

    struct Strut {
        unsigned long top = 0, bottom = 0, left = 0, right = 0;
    };

    Display* display;
    int screen_num;
    Window root;
    int screen_width, screen_height;
    Frame frame;
    bool hidden = false;

    SlitConfigTranslator config_;
    std::string generated_config_path_;

    pid_t bbslit_pid_ = -1;
    Window bbslit_window_ = None;

    bool timer_active_ = false;
    std::chrono::steady_clock::time_point timer_deadline_;

    Strut strut;
    std::vector<Monitor> monitors_;
    int target_monitor_ = 0;

    void detectMonitors();
    int pickTargetMonitor();
    void createFrameWindow();
    void launchBBSlit();
    bool findBBSlitWindow(Window win, int depth);
    void removeBBSlitStruts();
    void reparentBBSlit();
    void forceChildGeometry();
    void reposition();
    void updateStrut();
    void applyStrut();
    void timeout();
    void startTimer();
    void stopTimer();
};

#endif
