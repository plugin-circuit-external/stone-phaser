#include "FontEngine.h"
#include "Cairo.hpp"

using DGL::NanoVG;

bool FontEngine::addFont(const char *name, const uint8_t *data, unsigned size)
{
    return cairoNanoVG().createFontFromMemory(name, data, size, false) >= 0;
}

void FontEngine::drawInBox(cairo_t *cr, const char *text, const Font &font, const Rect &box, int align)
{
    return drawInBox(cr, text, font, box.to<double>(), align);
}

void FontEngine::drawInBox(cairo_t *cr, const char *text, const Font &font, const RectF &box, int align)
{
    NanoVG &vg = cr->vg;
    const NanoVG::FontId id = vg.findFont(font.name.empty() ? "default" : font.name.c_str());

    if (id < 0)
        return;

    double x = box.x;
    double y = box.y;
    double w = box.w;
    double h = box.h;

    // The top and bottom of the font's lines. NanoVG's own alignment adds the line gap to them.
    const double ascender = 0.75 * font.size;
    const double descender = -0.25 * font.size;

    int textalign;

    switch (align & (AlignLeft|AlignRight)) {
    default:
        textalign = NanoVG::ALIGN_CENTER;
        x += 0.5 * w;
        break;
    case AlignLeft:
        textalign = (align & AlignInside) ? NanoVG::ALIGN_LEFT : NanoVG::ALIGN_RIGHT;
        break;
    case AlignRight:
        textalign = (align & AlignInside) ? NanoVG::ALIGN_RIGHT : NanoVG::ALIGN_LEFT;
        x += w;
        break;
    }

    switch (align & (AlignTop|AlignBottom)) {
    default:
        y += 0.5 * h + 0.5 * (ascender + descender);
        break;
    case AlignTop:
        y += (align & AlignInside) ? ascender : descender;
        break;
    case AlignBottom:
        y += h + ((align & AlignInside) ? descender : ascender);
        break;
    }

    const ColorRGBA8 c = font.color;
    vg.fontFaceId(id);
    vg.fontSize(font.size);
    vg.fillColor(c.r, c.g, c.b, c.a);
    vg.textLetterSpacing(font.spacing);
    vg.fontBlur(font.blur);
    vg.textAlign(textalign | NanoVG::ALIGN_BASELINE);
    vg.text(x, y, text, nullptr);
}
