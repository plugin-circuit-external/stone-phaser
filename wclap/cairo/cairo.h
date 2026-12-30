// The part of Cairo's interface that this editor uses, drawn with DPF's NanoVG: there is no Cairo in a web page.
// Only what the editor needs is right here, see cairo.cpp. The original uses the real Cairo, https://www.cairographics.org.
#pragma once

struct cairo_t;
struct cairo_surface_t;

enum cairo_format_t { CAIRO_FORMAT_ARGB32 };

// Pixels are RGBA with premultiplied alpha, unlike Cairo's own

/** Doesn't copy: the data has to stay. */
cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *data, cairo_format_t format, int width, int height, int stride);
cairo_surface_t *cairo_surface_reference(cairo_surface_t *surface);
void cairo_surface_destroy(cairo_surface_t *surface);
/** Pixels of the image for one of the editor. */
void cairo_surface_set_device_scale(cairo_surface_t *surface, double x, double y);
void cairo_surface_get_device_scale(cairo_surface_t *surface, double *x, double *y);
cairo_format_t cairo_image_surface_get_format(cairo_surface_t *surface);
unsigned char *cairo_image_surface_get_data(cairo_surface_t *surface);
int cairo_image_surface_get_width(cairo_surface_t *surface);
int cairo_image_surface_get_height(cairo_surface_t *surface);
int cairo_image_surface_get_stride(cairo_surface_t *surface);

inline void cairo_destroy(cairo_t *) {} // nothing here makes one
void cairo_new_path(cairo_t *cr);
void cairo_move_to(cairo_t *cr, double x, double y);
void cairo_line_to(cairo_t *cr, double x, double y);
void cairo_arc(cairo_t *cr, double x, double y, double radius, double angle1, double angle2);
void cairo_rectangle(cairo_t *cr, double x, double y, double width, double height);
void cairo_close_path(cairo_t *cr);
void cairo_set_line_width(cairo_t *cr, double width);
void cairo_set_source_rgb(cairo_t *cr, double red, double green, double blue);
void cairo_set_source_rgba(cairo_t *cr, double red, double green, double blue, double alpha);
void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *surface, double x, double y);
void cairo_paint(cairo_t *cr);
void cairo_fill(cairo_t *cr);
void cairo_stroke(cairo_t *cr);
