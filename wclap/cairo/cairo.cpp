// See cairo.h. The functions of ui/Cairo++.h that read and scale the images are here, too.
#include "Cairo.hpp"
#include "ui/Cairo++.h"
#include "DistrhoPluginInfo.h"
#include "TopLevelWidget.hpp"
#include "Window.hpp"
// the names that DPF gives them in its nanovg.c
#define stbi_load_from_memory dpf_stbi_load_from_memory
#define stbi_image_free dpf_stbi_image_free
#include "../../dpf/dgl/src/nanovg/stb_image.h"
#include <emscripten/html5.h>
#include <algorithm>
#include <cmath>
#include <vector>

using DGL::NanoVG;

struct cairo_surface_t {
    std::vector<unsigned char> owned;
    unsigned char *data = nullptr;
    int width = 0, height = 0, stride = 0, references = 1;
    double scale = 1.0;
    DGL::NanoImage image;
};

NanoVG &cairoNanoVG()
{
    static NanoVG *const vg = new NanoVG; // stays until the page closes, as its GL context does
    return *vg;
}

WidgetDrawing::WidgetDrawing(DGL::Widget &widget)
    : fContext{cairoNanoVG(), double(widget.getWidth()), double(widget.getHeight())}
{
    NanoVG &vg = fContext.vg;
    const DGL::Size<uint> window = widget.getWindow().getSize();
    const double scale = window.getWidth() / double(DISTRHO_UI_DEFAULT_WIDTH);
    if (&widget == widget.getTopLevelWidget()) {
        fContext.width = DISTRHO_UI_DEFAULT_WIDTH;
        fContext.height = DISTRHO_UI_DEFAULT_HEIGHT;
        vg.beginFrame(window.getWidth(), window.getHeight());
    }
    vg.save();
    vg.reset();
    if (const DGL::SubWidget *const sub = dynamic_cast<const DGL::SubWidget *>(&widget))
        vg.translate(std::round(sub->getAbsoluteX() * scale), std::round(sub->getAbsoluteY() * scale)); // whole pixels
    vg.scale(scale, scale);
}

WidgetDrawing::~WidgetDrawing()
{
    fContext.vg.restore();
}

///
cairo_surface_t *cairo_image_surface_create_from_png_data(const char *data, unsigned length)
{
    int width = 0, height = 0, channels = 0;
    unsigned char *pixels = stbi_load_from_memory((const unsigned char *)data, length, &width, &height, &channels, 4);
    if (!pixels)
        return nullptr;

    cairo_surface_t *surface = new cairo_surface_t;
    surface->owned.assign(pixels, pixels + 4 * width * height);
    stbi_image_free(pixels);
    for (size_t i = 0; i < surface->owned.size(); i += 4) {
        for (size_t c = 0; c < 3; ++c)
            surface->owned[i + c] = (surface->owned[i + c] * surface->owned[i + 3] + 127) / 255;
    }
    surface->data = surface->owned.data();
    surface->width = width;
    surface->height = height;
    surface->stride = 4 * width;
    return surface;
}

cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *data, cairo_format_t, int width, int height, int stride)
{
    cairo_surface_t *surface = new cairo_surface_t;
    surface->data = data;
    surface->width = width;
    surface->height = height;
    surface->stride = stride;
    return surface;
}

/** For a source of size pixels: the weights of those that make pixel number i of the smaller image. As Cairo does it: linear, or the
    mean of the area if it gets smaller than three quarters. */
static std::vector<std::pair<int, float>> weightsOf(int i, double ratio, int size)
{
    const double r = 1.0 / ratio, centre = (i + 0.5) * r - 0.5;
    const bool isLinear = ratio >= 0.75;
    const double reach = isLinear ? 1.0 : 0.5 * (r + 1.0);
    std::vector<std::pair<int, float>> weights;
    double sum = 0.0;
    for (int k = int(std::floor(centre - reach)); k <= int(std::ceil(centre + reach)); ++k) {
        const double w = std::clamp(reach - std::abs(k - centre), 0.0, 1.0);
        sum += w;
        if (w > 0.0 && k >= 0 && k < size)
            weights.push_back({k, float(w)});
    }
    for (auto &w : weights)
        w.second /= float(sum);
    return weights;
}

cairo_surface_t *cairo_image_surface_resize_to_height(cairo_surface_t *src, cairo_format_t, unsigned height)
{
    // On a sharp screen the image keeps more of its pixels
    const int h = std::min(src->height, int(std::lround(height * std::max(1.0, emscripten_get_device_pixel_ratio()))));
    const double ratio = double(h) / src->height;
    const int w = int(std::ceil(src->width * ratio));

    std::vector<float> rows(size_t(4) * src->width * h);
    for (int y = 0; y < h; ++y) {
        float *to = &rows[size_t(4) * src->width * y];
        for (const auto &[k, weight] : weightsOf(y, ratio, src->height)) {
            const unsigned char *from = src->data + size_t(k) * src->stride;
            for (int x = 0; x < 4 * src->width; ++x)
                to[x] += weight * from[x];
        }
    }

    cairo_surface_t *dst = new cairo_surface_t;
    dst->owned.resize(size_t(4) * w * h);
    for (int x = 0; x < w; ++x) {
        const auto weights = weightsOf(x, ratio, src->width);
        for (int y = 0; y < h; ++y) {
            const float *from = &rows[size_t(4) * src->width * y];
            for (int c = 0; c < 4; ++c) {
                float sum = 0.0f;
                for (const auto &[k, weight] : weights)
                    sum += weight * from[4 * k + c];
                dst->owned[size_t(4) * (size_t(w) * y + x) + c] = (unsigned char)(sum + 0.5f);
            }
        }
    }
    dst->data = dst->owned.data();
    dst->width = w;
    dst->height = h;
    dst->stride = 4 * w;
    dst->scale = double(h) / height;
    return dst;
}

cairo_surface_t *cairo_surface_reference(cairo_surface_t *surface)
{
    ++surface->references;
    return surface;
}

void cairo_surface_destroy(cairo_surface_t *surface)
{
    if (--surface->references == 0)
        delete surface;
}

void cairo_surface_set_device_scale(cairo_surface_t *surface, double x, double) { surface->scale = x; }
void cairo_surface_get_device_scale(cairo_surface_t *surface, double *x, double *y) { *x = *y = surface->scale; }
cairo_format_t cairo_image_surface_get_format(cairo_surface_t *) { return CAIRO_FORMAT_ARGB32; }
unsigned char *cairo_image_surface_get_data(cairo_surface_t *surface) { return surface->data; }
int cairo_image_surface_get_width(cairo_surface_t *surface) { return surface->width; }
int cairo_image_surface_get_height(cairo_surface_t *surface) { return surface->height; }
int cairo_image_surface_get_stride(cairo_surface_t *surface) { return surface->stride; }

///
static void sendPath(cairo_t *cr)
{
    NanoVG &vg = cr->vg;
    vg.beginPath();
    for (const cairo_t::Step &s : cr->path) {
        switch (s.command) {
        case cairo_t::MoveTo: vg.moveTo(s.a, s.b); break;
        case cairo_t::LineTo: vg.lineTo(s.a, s.b); break;
        case cairo_t::Arc: vg.arc(s.a, s.b, s.c, s.d, s.e, NanoVG::CW); break;
        case cairo_t::Rectangle: vg.rect(s.a, s.b, s.c, s.d); break;
        case cairo_t::Close: vg.closePath(); break;
        }
    }
}

void cairo_new_path(cairo_t *cr) { cr->path.clear(); }
void cairo_move_to(cairo_t *cr, double x, double y) { cr->path.push_back({cairo_t::MoveTo, x, y}); }
void cairo_line_to(cairo_t *cr, double x, double y) { cr->path.push_back({cairo_t::LineTo, x, y}); }
void cairo_arc(cairo_t *cr, double x, double y, double radius, double angle1, double angle2) { cr->path.push_back({cairo_t::Arc, x, y, radius, angle1, angle2}); }
void cairo_rectangle(cairo_t *cr, double x, double y, double width, double height) { cr->path.push_back({cairo_t::Rectangle, x, y, width, height}); }
void cairo_close_path(cairo_t *cr) { cr->path.push_back({cairo_t::Close}); }
void cairo_set_line_width(cairo_t *cr, double width) { cr->vg.strokeWidth(width); }

void cairo_set_source_rgb(cairo_t *cr, double red, double green, double blue) { cairo_set_source_rgba(cr, red, green, blue, 1.0); }

void cairo_set_source_rgba(cairo_t *cr, double red, double green, double blue, double alpha)
{
    const DGL::Color color{float(red), float(green), float(blue), float(alpha)};
    cr->vg.fillColor(color);
    cr->vg.strokeColor(color);
}

void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *surface, double x, double y)
{
    if (!surface->image.isValid()) {
        std::vector<unsigned char> pixels;
        for (int row = 0; row < surface->height; ++row) {
            const unsigned char *line = surface->data + row * surface->stride;
            pixels.insert(pixels.end(), line, line + 4 * surface->width);
        }
        surface->image = cr->vg.createImageFromRGBA(surface->width, surface->height, pixels.data(), NanoVG::IMAGE_PREMULTIPLIED);
    }
    cr->vg.fillPaint(cr->vg.imagePattern(x, y, surface->width / surface->scale, surface->height / surface->scale, 0, surface->image, 1));
}

void cairo_paint(cairo_t *cr)
{
    cr->vg.beginPath();
    cr->vg.rect(0, 0, cr->width, cr->height);
    cr->vg.fill();
}

void cairo_fill(cairo_t *cr)
{
    sendPath(cr);
    cr->vg.fill();
    cr->path.clear();
}

void cairo_stroke(cairo_t *cr)
{
    sendPath(cr);
    cr->vg.stroke();
    cr->path.clear();
}
