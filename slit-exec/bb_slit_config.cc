/*
 * bb-slit-exec — Blackbox-hwm
 * Copyright (c) 2026 Chris-McGimpsey-Jones
 *
 * Derived from Blackbox.
 * Licensed under the MIT License. See LICENSE file in the project root.
 */

#include "bb_slit_config.h"
#include <fstream>
#include <sstream>
#include <algorithm>

std::string SlitConfigTranslator::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

bool SlitConfigTranslator::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    raw_config_ = content;
    return parseNativeConfig(content);
}

bool SlitConfigTranslator::parseNativeConfig(const std::string& content) {
    std::istringstream stream(content);
    std::string line;

    options_ = SlitOptions();
    options_.monitor = -1;

    std::string panel_size_value;

    auto parse_bool = [](const std::string& value) {
        return value == "1" ||
               value == "true" ||
               value == "yes" ||
               value == "on";
    };

    auto parse_length_token = [](const std::string& token,
                                 bool& is_percent,
                                 unsigned int& value) {
        if (token.empty()) {
            is_percent = true;
            value = 100;
            return;
        }

        try {
            if (token.back() == '%') {
                is_percent = true;
                value = static_cast<unsigned int>(
                    std::stoul(token.substr(0, token.size() - 1))
                );
            } else {
                is_percent = false;
                value = static_cast<unsigned int>(std::stoul(token));
            }
        } catch (...) {
            is_percent = true;
            value = 100;
        }
    };

    while (std::getline(stream, line)) {
        std::string t = trim(line);

        if (t.empty() || t[0] == '#') {
            continue;
        }

        size_t eq = t.find('=');

        if (eq == std::string::npos) {
            continue;
        }

        std::string key = trim(t.substr(0, eq));
        std::string val = trim(t.substr(eq + 1));

        std::string lower_val = val;
        std::transform(
            lower_val.begin(),
            lower_val.end(),
            lower_val.begin(),
            ::tolower
        );

        if (key == "panel_position") {
            bool has_top =
                lower_val.find("top") != std::string::npos;

            bool has_bottom =
                lower_val.find("bottom") != std::string::npos;

            bool has_center =
                lower_val.find("center") != std::string::npos ||
                lower_val.find("middle") != std::string::npos;

            bool has_left =
                lower_val.find("left") != std::string::npos;

            bool has_right =
                lower_val.find("right") != std::string::npos;

            if (has_top && has_left) {
                options_.placement = SlitOptions::TopLeft;
            } else if (has_top && has_right) {
                options_.placement = SlitOptions::TopRight;
            } else if (has_top) {
                options_.placement = SlitOptions::TopCenter;
            } else if (has_bottom && has_left) {
                options_.placement = SlitOptions::BottomLeft;
            } else if (has_bottom && has_right) {
                options_.placement = SlitOptions::BottomRight;
            } else if (has_bottom) {
                options_.placement = SlitOptions::BottomCenter;
            } else if (has_center && has_left) {
                options_.placement = SlitOptions::CenterLeft;
            } else if (has_center && has_right) {
                options_.placement = SlitOptions::CenterRight;
            }

            options_.direction =
                lower_val.find("vertical") != std::string::npos
                    ? SlitOptions::Vertical
                    : SlitOptions::Horizontal;
        } else if (key == "panel_size") {
            panel_size_value = val;
        } else if (key == "panel_monitor") {
            try {
                int m = std::stoi(val);

                if (m > 0) {
                    options_.monitor = m - 1;
                }
            } catch (...) {
            }
        } else if (key == "autohide") {
            options_.auto_hide = parse_bool(lower_val);
        } else if (key == "autohide_hide_timeout") {
            try {
                options_.auto_hide_delay =
                    static_cast<unsigned int>(std::stod(val) * 1000);
            } catch (...) {
            }
        }
    }

    /*
     * Parse panel_size after panel_position so we know whether the slit
     * is horizontal or vertical.
     *
     * bb-slit/tint2 style:
     *
     *   horizontal: panel_size = WIDTH HEIGHT
     *   vertical:   panel_size = WIDTH HEIGHT
     *
     * For our Blackbox frame:
     *
     *   horizontal:
     *     WIDTH  -> frame length
     *     HEIGHT -> frame thickness
     *
     *   vertical:
     *     WIDTH  -> frame thickness
     *     HEIGHT -> frame length
     */
    if (!panel_size_value.empty()) {
        std::istringstream ss(panel_size_value);
        std::string first;
        std::string second;

        ss >> first >> second;

        if (options_.direction == SlitOptions::Horizontal) {
            parse_length_token(
                first,
                options_.length_is_percent,
                options_.length_value
            );

            try {
                options_.thickness =
                    second.empty()
                        ? 18
                        : static_cast<unsigned int>(std::stoul(second));
            } catch (...) {
                options_.thickness = 18;
            }
        } else {
            try {
                options_.thickness =
                    first.empty()
                        ? 18
                        : static_cast<unsigned int>(std::stoul(first));
            } catch (...) {
                options_.thickness = 18;
            }

            parse_length_token(
                second.empty() ? std::string("100%") : second,
                options_.length_is_percent,
                options_.length_value
            );
        }
    }

    return true;
}
