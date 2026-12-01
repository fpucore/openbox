/*
 * bb-slit-exec — Blackbox-hwm
 * Copyright (c) 2026 Chris-McGimpsey-Jones
 *
 * Derived from Blackbox.
 * Licensed under the MIT License. See LICENSE file in the project root.
 */

#ifndef BB_SLIT_CONFIG_H
#define BB_SLIT_CONFIG_H

#include <string>
#include <vector>

struct SlitOptions {
    enum Direction {
        Vertical = 1,
        Horizontal = 2
    };

    enum Placement {
        TopLeft = 1,
        CenterLeft,
        BottomLeft,
        TopCenter,
        BottomCenter,
        TopRight,
        CenterRight,
        BottomRight
    };

    Direction direction = Horizontal;
    Placement placement = BottomCenter;

    bool auto_hide = false;
    unsigned int auto_hide_delay = 500;

    /*
     * Blackbox frontend frame sizing.
     *
     * For horizontal slit:
     *   length = frame width
     *   thickness = frame height
     *
     * For vertical slit:
     *   thickness = frame width
     *   length = frame height
     */
    unsigned int thickness = 18;

    bool length_is_percent = true;
    unsigned int length_value = 100;

    int monitor = -1;
};

class SlitConfigTranslator {
public:
    bool load(const std::string& path);
    const SlitOptions& options() const { return options_; }
    const std::string& getRawConfig() const { return raw_config_; }

private:
    SlitOptions options_;
    std::string raw_config_;

    bool parseNativeConfig(const std::string& content);
    static std::string trim(const std::string& s);
};

#endif
