#!/usr/bin/env python3
import re
from pathlib import Path

# Map: filename -> [(function_pattern, param_name), ...]
fixes = {
    "src/util/server.c": [
        (r"int server_catch_error\(Display \*d, XErrorEvent \*ev\)", ["d", "ev"]),
        (r"void handle_crash\(const char \*reason\)", ["reason"]),
        (r"int x11_io_error\(Display \*display\)", ["display"]),
        (r"void error_trap_push\(SnDisplay \*display, Display \*xdisplay\)", ["display", "xdisplay"]),
        (r"void error_trap_pop\(SnDisplay \*display, Display \*xdisplay\)", ["display"]),
    ],
    "src/init.c": [
        (r"void detect_compositor\(void \*arg\)", ["arg"]),
    ],
    "src/util/signals.c": [
        (r"static void sigchld_handler\(int sig\)", ["sig"]),
    ],
    "src/clock/clock.c": [
        (r"void update_clocks_sec\(void \*arg\)", ["arg"]),
        (r"char \*clock_get_tooltip\(void \*obj\)", ["obj"]),
    ],
    "src/systray/systraybar.c": [
        (r"int systray_compute_desired_size\(void \*obj\)", ["obj"]),
        (r"gboolean resize_systray\(void \*obj\)", ["obj"]),
        (r"void draw_systray\(void \*obj, cairo_t \*c\)", ["obj", "c"]),
        (r"void on_change_systray\(void \*obj\)", ["obj"]),
        (r"int window_error_handler\(Display \*d, XErrorEvent \*e\)", ["d"]),
    ],
    "src/launcher/launcher.c": [
        (r"void draw_launcher_icon\(void \*obj, cairo_t \*c\)", ["c"]),
        (r"void launcher_reload_icon_image\(Launcher \*launcher, LauncherIcon \*launcherIcon\)", ["launcher"]),
    ],
    "src/launcher/xsettings-client.c": [
        (r"void xsettings_notify_cb\(.*void \*data\)", ["data"]),
        (r"static int ignore_errors\(Display \*display, XErrorEvent \*event\)", ["display", "event"]),
    ],
    "src/taskbar/task.c": [
        (r"void blink_urgent\(void \*arg\)", ["arg"]),
    ],
    "src/tooltip/tooltip.c": [
        (r"void tooltip_show\(void \*arg\)", ["arg"]),
        (r"void tooltip_hide\(void \*arg\)", ["arg"]),
        (r"void tooltip_update_contents_timeout\(void \*arg\)", ["arg"]),
    ],
    "src/battery/battery.c": [
        (r"void blink_battery\(void \*arg\)", ["arg"]),
        (r"void update_battery_tick\(void \*arg\)", ["arg"]),
        (r"char \*battery_get_tooltip\(void \*obj\)", ["obj"]),
    ],
    "src/button/button.c": [
        (r"gpointer create_button_frontend\(gconstpointer arg, gpointer data\)", ["data"]),
    ],
    "src/separator/separator.c": [
        (r"gpointer copy_separator\(gconstpointer arg, gpointer data\)", ["data"]),
    ],
    "src/util/bt.c": [
        (r"void get_backtrace\(struct backtrace \*bt, int skip\)", ["skip"]),
    ],
    "src/util/common.c": [
        (r"gboolean is_color_attribute\(PangoAttribute \*attr, gpointer user_data\)", ["user_data"]),
        (r"Imlib_Image load_image\(const char \*path, int cached\)", ["cached"]),
    ],
}

def fix_file(filepath, patterns):
    text = filepath.read_text()
    original = text
    for func_pattern, params in patterns:
        # Find the function declaration
        match = re.search(func_pattern + r"\s*\{", text)
        if not match:
            continue
        insert_pos = match.end()
        # Build the cast lines
        casts = "".join(f"\n    (void){p};" for p in params)
        if casts and text[insert_pos:insert_pos+len(casts)+10].find("(void)") == -1:
            text = text[:insert_pos] + casts + text[insert_pos:]
    if text != original:
        filepath.write_text(text)
        print(f"Patched {filepath}")

root = Path("/home/chris/bb-hwm-slit-2026/bb-slit")
for relpath, patterns in fixes.items():
    fix_file(root / relpath, patterns)

print("Done.")
