#ifndef BB_SLITCONF_GUI_H
#define BB_SLITCONF_GUI_H

#include <limits.h>
#include <stdlib.h>

#include "main.h"
#include "properties.h"
#include "properties_rw.h"
#include "../launcher/apps-common.h"
#include "../launcher/icon-theme-common.h"
#include "../util/common.h"
#include "strnatcmp.h"

#define ROW_SPACING 10
#define COL_SPACING 8
#define DEFAULT_HOR_SPACING 5

gint compare_strings(gconstpointer a, gconstpointer b);
void change_paragraph(GtkWidget *widget);
int get_model_length(GtkTreeModel *model);
void gdkColor2CairoColor(GdkRGBA color, double *red, double *green, double *blue);
void cairoColor2GdkRGBA(double red, double green, double blue, GdkRGBA *color);

/* Helper: get alpha from color chooser as 0-100 int */
static inline int color_chooser_get_alpha_percent(GtkWidget *widget)
{
    GdkRGBA rgba;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(widget), &rgba);
    return (int)(rgba.alpha * 100 + 0.5);
}

/* Helper: set alpha on color chooser from 0-100 int */
static inline void color_chooser_set_alpha_percent(GtkWidget *widget, int percent)
{
    GdkRGBA rgba;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(widget), &rgba);
    rgba.alpha = percent / 100.0;
    gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(widget), &rgba);
}

/* Helper: copy alpha between color choosers */
static inline void color_chooser_copy_alpha(GtkWidget *src, GtkWidget *dst)
{
    GdkRGBA rgba_src, rgba_dst;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(src), &rgba_src);
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(dst), &rgba_dst);
    rgba_dst.alpha = rgba_src.alpha;
    gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(dst), &rgba_dst);
}

#endif /* BB_SLITCONF_GUI_H */
