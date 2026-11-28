//----------------------------------------------------------------------------
// Agg2D - Version 1.0
// Based on Anti-Grain Geometry
// Copyright (C) 2005 Maxim Shemanarev (http://www.antigrain.com)
//
// Permission to copy, use, modify, sell and distribute this software
// is granted provided this copyright notice appears in all copies.
// This software is provided "as is" without express or implied
// warranty, and with no claim as to its suitability for any purpose.
//
//----------------------------------------------------------------------------
// Contact: mcseem@antigrain.com
//          mcseemagg@yahoo.com
//          http://www.antigrain.com
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
//
// 2007-01-25 Jerry Evans (jerry@novadsp.com)
//   Ported to AGG 2.4 
//
// 2008-09-25 Jim Barry (jim@mvps.org)
//   Fixed errors in kerning 
//
// 2026-01-21 Oldes
//   https://github.com/siskin-framework/agg
//
//----------------------------------------------------------------------------

// AGG's headers mix size_t and 64-bit integers with int (harmless here). MSVC
// reports such a warning where a template is instantiated - mostly at the end
// of this file - so it is disabled for the whole file, not around the includes.
#ifdef _MSC_VER
#pragma warning(disable: 4244)  // conversion, possible loss of data
#pragma warning(disable: 4267)  // conversion from 'size_t' to a smaller type
#endif

#include "agg2d.h"

static const double g_approxScale = 2.0;

Agg2D::~Agg2D()
{
#ifndef AGG2D_USE_FREETYPE
    ::ReleaseDC(0, m_fontDC);
#endif
}

Agg2D::Agg2D() :
    // NOTE: in the order of declaration (agg2d.h) - members are initialized
    // in that order whatever the order here, and several of them take
    // references to the ones declared before them.
    m_rbuf(),
    m_rbuf_fill(),
    m_img_fill(),
    m_img_fill_extend(ExtendTile),
    m_pixFormat(m_rbuf),
    m_pixFormatComp(m_rbuf),
    m_pixFormatPre(m_rbuf),
    m_pixFormatCompPre(m_rbuf),
    m_renBase(m_pixFormat),
    m_renBaseComp(m_pixFormatComp),
    m_renBasePre(m_pixFormatPre),
    m_renBaseCompPre(m_pixFormatCompPre),
    m_renSolid(m_renBase),
    m_renSolidComp(m_renBaseComp),

    m_allocator(),
    m_clipBox(0,0,0,0),

    m_blendMode(BlendAlpha),
    m_imageBlendMode(BlendDst),
    m_imageBlendColor(0,0,0),

    m_scanline(),
    m_rasterizer(),

    m_masterAlpha(1.0),
    m_antiAliasGamma(1.0),

    m_hasStroke(true),
    m_hasFill(false),
    m_strokeType(RTColor),
    m_fillType(RTColor),

    m_fillColor(128, 128, 128, 255),
    m_lineColor(0, 0, 0),

    m_lineCap(CapRound),
    m_lineJoin(JoinRound),

    m_fillGradient(),
    m_lineGradient(),
    m_fillGradientAdaptor(AdaptorPad),
    m_lineGradientAdaptor(AdaptorPad),
    m_fillGradientMatrix(),
    m_lineGradientMatrix(),
    m_fillGradientD1(0.0),
    m_lineGradientD1(0.0),
    m_fillGradientD2(100.0),
    m_lineGradientD2(100.0),
    m_fillGradientFocus(0.0, 0.0),
    m_lineGradientFocus(0.0, 0.0),
    m_fillGradientRepeat(1.0),
    m_lineGradientRepeat(1.0),

    m_textAngle(0.0),
    m_textAlignX(AlignLeft),
    m_textAlignY(AlignBottom),
    m_textHints(true),
    m_fontHeight(0.0),
    m_fontAscent(0.0),
    m_fontDescent(0.0),
    m_fontCacheType(RasterFontCache),
    m_hasFont(false),

    m_imageFilter(Bilinear),
    m_imageResample(NoResample),
    m_imageFilterLut(agg::image_filter_bilinear(), true),

    m_fillGradientInterpolator(m_fillGradientMatrix),
    m_lineGradientInterpolator(m_lineGradientMatrix),

    m_linearGradientFunction(),
    m_radialGradientFunction(),
    m_conicGradientFunction(),

    m_lineWidth(1),
    m_evenOddFlag(false),

    m_pointRadius(2,2),

    m_path(),
    m_transform(),

    m_convCurve(m_path),
    m_convStroke(m_convCurve),

    m_pathTransform(m_convCurve, m_transform),
    m_strokeTransform(m_convStroke, m_transform),

#ifdef AGG2D_USE_FREETYPE
    m_fontEngine(),
#else
    m_fontDC(::GetDC(0)),
    m_fontEngine(m_fontDC),
#endif
    m_fontCacheManager(m_fontEngine)
{
    lineCap(m_lineCap);
    lineJoin(m_lineJoin);
}


//------------------------------------------------------------------------
void Agg2D::attach(unsigned char* buf, unsigned width, unsigned height, int stride)
{
    m_rbuf.attach(buf, width, height, stride);

    m_renBase.reset_clipping(true);
    m_renBaseComp.reset_clipping(true);
    m_renBasePre.reset_clipping(true);
    m_renBaseCompPre.reset_clipping(true);

    resetTransformations();
    lineWidth(1.0),
    lineColor(0,0,0);
    fillColor(0,0,0);       // used by `fill on` and by text
    noFill();               // nothing is filled until a fill is set
    textAlignment(AlignLeft, AlignBottom);
    clipBox(0, 0, width, height);
    lineCap(CapRound);
    lineJoin(JoinRound);
    flipText(false);
    imageFilter(Bilinear);
    imageResample(NoResample);
    m_masterAlpha = 1.0;
    m_antiAliasGamma = 1.0;
    m_rasterizer.gamma(agg::gamma_none());
    m_blendMode = BlendAlpha;
    m_fillGradientAdaptor = AdaptorPad;
    m_lineGradientAdaptor = AdaptorPad;
}


//------------------------------------------------------------------------
void Agg2D::attach(Image& img)
{
    attach(img.renBuf.buf(), img.renBuf.width(), img.renBuf.height(), img.renBuf.stride());
}

//------------------------------------------------------------------------
void Agg2D::resetClipBox()
{
    clipBox(0, 0, m_rbuf.width(), m_rbuf.height());
}

void Agg2D::clipBox(double x1, double y1, double x2, double y2)
{
    m_clipBox = RectD(x1, y1, x2, y2);
    int rx1 = int(x1);
    int ry1 = int(y1);
    int rx2 = int(x2);
    int ry2 = int(y2);

    m_renBase.clip_box(rx1, ry1, rx2, ry2);
    m_renBaseComp.clip_box(rx1, ry1, rx2, ry2);
    m_renBasePre.clip_box(rx1, ry1, rx2, ry2);
    m_renBaseCompPre.clip_box(rx1, ry1, rx2, ry2);

    m_rasterizer.clip_box(x1, y1, x2, y2);
}

//------------------------------------------------------------------------
void Agg2D::blendMode(BlendMode m)
{
    m_blendMode = m;
    m_pixFormatComp.comp_op(m);
    m_pixFormatCompPre.comp_op(m);
}

//------------------------------------------------------------------------
Agg2D::BlendMode Agg2D::blendMode() const
{
    return m_blendMode;
}

//------------------------------------------------------------------------
void Agg2D::imageBlendMode(BlendMode m)
{
    m_imageBlendMode = m;
}

//------------------------------------------------------------------------
Agg2D::BlendMode Agg2D::imageBlendMode() const
{
    return m_imageBlendMode;
}

//------------------------------------------------------------------------
void Agg2D::imageBlendColor(Color c)
{
    m_imageBlendColor = c;
}

//------------------------------------------------------------------------
void Agg2D::imageBlendColor(unsigned r, unsigned g, unsigned b, unsigned a)
{
    imageBlendColor(Color(r, g, b, a));
}

//------------------------------------------------------------------------
Agg2D::Color Agg2D::imageBlendColor() const
{
    return m_imageBlendColor;
}

//------------------------------------------------------------------------
void Agg2D::masterAlpha(double a)
{
    m_masterAlpha = a;
    updateRasterizerGamma();
}

//------------------------------------------------------------------------
double Agg2D::masterAlpha() const
{
    return m_masterAlpha;
}

//------------------------------------------------------------------------
void Agg2D::antiAliasGamma(double g)
{
    m_antiAliasGamma = g;
    updateRasterizerGamma();
}

//------------------------------------------------------------------------
double Agg2D::antiAliasGamma() const
{
    return m_antiAliasGamma;
}

//------------------------------------------------------------------------
Agg2D::RectD Agg2D::clipBox() const
{
    return m_clipBox;
}

//------------------------------------------------------------------------
void Agg2D::clearAll(Color c)
{
    m_renBase.clear(c);
}

//------------------------------------------------------------------------
void Agg2D::clearAll(unsigned r, unsigned g, unsigned b, unsigned a)
{
    clearAll(Color(r, g, b, a));
}

//------------------------------------------------------------------------
// Fill all with current fill style
void Agg2D::fillAll()
{
    // One filled rectangle over the whole area, in device coordinates. Only
    // the fill is drawn (no stroke), and only once - so a translucent fill is
    // blended the same everywhere.
    Agg2D::Transformations saved;
    saved = transformations();  // Store current matrix.
    resetTransformations();
    double w = m_renBase.width();
    double h = m_renBase.height();
    m_path.remove_all();
    m_path.move_to(0, 0);
    m_path.line_to(w, 0);
    m_path.line_to(w, h);
    m_path.line_to(0, h);
    m_path.close_polygon();
    drawPath(FillFlag);
    transformations(saved);
}

//------------------------------------------------------------------------
void Agg2D::clearRect(double x1, double y1, double x2, double y2)
{
    agg::path_storage rect;
    rect.move_to(x1, y1);
    rect.line_to(x2, y1);
    rect.line_to(x2, y2);
    rect.line_to(x1, y2);
    rect.close_polygon();
    agg::conv_transform<agg::path_storage> tr(rect, m_transform);

    // AGG's clear mode with full alpha (the anti-aliasing setting is kept);
    // the edges are antialiased, where the pixels are only partly cleared
    double alpha = m_masterAlpha;
    m_masterAlpha = 1.0;
    updateRasterizerGamma();
    m_pixFormatComp.comp_op(agg::comp_op_clear);

    m_rasterizer.reset();
    m_rasterizer.add_path(tr);
    agg::render_scanlines_aa_solid(m_rasterizer, m_scanline, m_renBaseComp, Color(0, 0, 0, 255));

    m_pixFormatComp.comp_op(m_blendMode);
    m_masterAlpha = alpha;
    updateRasterizerGamma();
}

//------------------------------------------------------------------------
void Agg2D::clearClipBox(Color c)
{
    m_renBase.copy_bar(0, 0, m_renBase.width(), m_renBase.height(), c);
}

//------------------------------------------------------------------------
void Agg2D::clearClipBox(unsigned r, unsigned g, unsigned b, unsigned a)
{
    clearClipBox(Color(r, g, b, a));
}

//------------------------------------------------------------------------
void Agg2D::worldToScreen(double& x, double& y) const
{
    m_transform.transform(&x, &y);
}

//------------------------------------------------------------------------
void Agg2D::screenToWorld(double& x, double& y) const
{
    m_transform.inverse_transform(&x, &y);
}


//------------------------------------------------------------------------
double Agg2D::worldToScreen(double scalar) const
{
    double x1 = 0;
    double y1 = 0;
    double x2 = scalar;
    double y2 = scalar;
    worldToScreen(x1, y1);
    worldToScreen(x2, y2);
    return sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)) * 0.7071068;
}


//------------------------------------------------------------------------
double Agg2D::screenToWorld(double scalar) const
{
    double x1 = 0;
    double y1 = 0;
    double x2 = scalar;
    double y2 = scalar;
    screenToWorld(x1, y1);
    screenToWorld(x2, y2);
    return sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)) * 0.7071068;
}


//------------------------------------------------------------------------
void Agg2D::alignPoint(double& x, double& y) const
{
    worldToScreen(x, y);
    x = floor(x) + 0.5;
    y = floor(y) + 0.5;
    screenToWorld(x, y);
}


//------------------------------------------------------------------------
bool Agg2D::inBox(double worldX, double worldY) const
{
    worldToScreen(worldX, worldY);
    return m_renBase.inbox(int(worldX), int(worldY));
}


//------------------------------------------------------------------------
Agg2D::Transformations Agg2D::transformations() const
{
    Transformations tr;
    m_transform.store_to(tr.affineMatrix);
    return tr;
}


//------------------------------------------------------------------------
void Agg2D::transformations(const Transformations& tr)
{
    m_transform.load_from(tr.affineMatrix);
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}


//------------------------------------------------------------------------
void Agg2D::resetTransformations()
{
    m_transform.reset();
}

//------------------------------------------------------------------------
void Agg2D::invertTransformations()
{
    m_transform.invert();
}

//------------------------------------------------------------------------
// Post-multiply:
void Agg2D::translate(double x, double y) { m_transform *= agg::trans_affine_translation(x, y); }
void Agg2D::rotate(double angle)          { m_transform *= agg::trans_affine_rotation(angle);   }
void Agg2D::skew(double sx, double sy)    { m_transform *= agg::trans_affine_skewing(sx, sy);   }
void Agg2D::scale(double sx, double sy)
{
    m_transform *= agg::trans_affine_scaling(sx, sy);
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}
// Pre-multiply:
void Agg2D::pre_translate(double x, double y) { m_transform.premultiply(agg::trans_affine_translation(x, y)); }
void Agg2D::pre_rotate(double angle)          { m_transform.premultiply(agg::trans_affine_rotation(angle));   }
void Agg2D::pre_skew(double sx, double sy)    { m_transform.premultiply(agg::trans_affine_skewing(sx, sy));   }
void Agg2D::pre_scale(double sx, double sy)
{
    m_transform.premultiply(agg::trans_affine_scaling(sx, sy));
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}

void Agg2D::transform(double ctrX, double ctrY, double rot, double sclX ,double sclY, double trX, double trY)
{
    // Moves the center to the origin, scales, rotates, and moves it back plus
    // the offset - in the current coordinates, like the single operations.
    // The steps are combined on their own and PRE-multiplied as a whole.
    // NOTE: they used to be post-multiplied one by one, so they were applied
    // after the current matrix, in screen coordinates.
    agg::trans_affine mtx;
    mtx *= agg::trans_affine_translation(-ctrX, -ctrY);
    mtx *= agg::trans_affine_scaling(sclX, sclY);
    mtx *= agg::trans_affine_rotation(rot);
    mtx *= agg::trans_affine_translation(trX+ctrX, trY+ctrY);
    m_transform.premultiply(mtx);
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}


//------------------------------------------------------------------------
void Agg2D::affine(const Affine& tr)
{
    m_transform *= tr;
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}

//------------------------------------------------------------------------
void Agg2D::affine(const Transformations& tr)
{
    affine(agg::trans_affine(tr.affineMatrix[0], tr.affineMatrix[1], tr.affineMatrix[2],
                             tr.affineMatrix[3], tr.affineMatrix[4], tr.affineMatrix[5]));
}

//------------------------------------------------------------------------
void Agg2D::parallelogram(double x1, double y1, double x2, double y2, const double* para)
{
    m_transform *= agg::trans_affine(x1, y1, x2, y2, para);
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}


//------------------------------------------------------------------------
void Agg2D::viewport(double worldX1,  double worldY1,  double worldX2,  double worldY2,
                     double screenX1, double screenY1, double screenX2, double screenY2,
                     ViewportOption opt)
{
    agg::trans_viewport vp;
    switch(opt)
    {
        case Anisotropic: vp.preserve_aspect_ratio(0.0, 0.0, agg::aspect_ratio_stretch); break;
        case XMinYMin:    vp.preserve_aspect_ratio(0.0, 0.0, agg::aspect_ratio_meet);    break;
        case XMidYMin:    vp.preserve_aspect_ratio(0.5, 0.0, agg::aspect_ratio_meet);    break;
        case XMaxYMin:    vp.preserve_aspect_ratio(1.0, 0.0, agg::aspect_ratio_meet);    break;
        case XMinYMid:    vp.preserve_aspect_ratio(0.0, 0.5, agg::aspect_ratio_meet);    break;
        case XMidYMid:    vp.preserve_aspect_ratio(0.5, 0.5, agg::aspect_ratio_meet);    break;
        case XMaxYMid:    vp.preserve_aspect_ratio(1.0, 0.5, agg::aspect_ratio_meet);    break;
        case XMinYMax:    vp.preserve_aspect_ratio(0.0, 1.0, agg::aspect_ratio_meet);    break;
        case XMidYMax:    vp.preserve_aspect_ratio(0.5, 1.0, agg::aspect_ratio_meet);    break;
        case XMaxYMax:    vp.preserve_aspect_ratio(1.0, 1.0, agg::aspect_ratio_meet);    break;
    }
    vp.world_viewport(worldX1,   worldY1,  worldX2,  worldY2);
    vp.device_viewport(screenX1, screenY1, screenX2, screenY2);
    m_transform *= vp.to_affine();
    m_convCurve.approximation_scale(worldToScreen(1.0) * g_approxScale);
    m_convStroke.approximation_scale(worldToScreen(1.0) * g_approxScale);
}


//------------------------------------------------------------------------
void Agg2D::fillColor(bool hasFill)
{
    m_hasFill = hasFill;
}

//------------------------------------------------------------------------
void Agg2D::fillColor(Color c)
{
    m_fillColor = c;
    m_hasFill = c.a > 0;
    m_fillType = Agg2D::RTColor;
}

//------------------------------------------------------------------------
void Agg2D::fillColor(unsigned r, unsigned g, unsigned b, unsigned a)
{
    fillColor(Color(r, g, b, a));
}

//------------------------------------------------------------------------
void Agg2D::noFill()
{
    m_hasFill = false;
}

//------------------------------------------------------------------------
void Agg2D::lineColor(bool hasStroke)
{
    m_hasStroke = hasStroke;
    m_strokeType = Agg2D::RTColor;
}

//------------------------------------------------------------------------
void Agg2D::lineColor(Color c)
{
    m_lineColor = c;
    m_hasStroke = c.a > 0;
    m_strokeType = Agg2D::RTColor;
}

//------------------------------------------------------------------------
void Agg2D::lineColor(unsigned r, unsigned g, unsigned b, unsigned a)
{
    lineColor(Color(r, g, b, a));
    m_hasStroke = a > 0;
    m_strokeType = Agg2D::RTColor;
}

//------------------------------------------------------------------------
void Agg2D::noLine()
{
    lineColor(Color(0, 0, 0, 0));
    m_hasStroke = false;
}

//------------------------------------------------------------------------
Agg2D::Color Agg2D::fillColor() const
{
    return m_fillColor;
}

//------------------------------------------------------------------------
Agg2D::Color Agg2D::lineColor() const
{
    return m_lineColor;
}


//------------------------------------------------------------------------
void Agg2D::fillGradient(const GradientRamp& ga)
{
    m_fillGradient = ga;
}

//------------------------------------------------------------------------
void Agg2D::lineGradient(const GradientRamp& ga)
{
    m_lineGradient = ga;
}

//------------------------------------------------------------------------
void Agg2D::fillGradientAdaptor(AdaptorType type)
{
    m_fillGradientAdaptor = type;
}

//------------------------------------------------------------------------
void Agg2D::lineGradientAdaptor(AdaptorType type)
{
    m_lineGradientAdaptor = type;
}

//------------------------------------------------------------------------
// Builds the matrix which maps device coordinates into the gradient's own
// space, and the range of distances in that space which the color ramp
// covers. The gradient is given in the same coordinates as the shapes, so it
// goes through the current transformation exactly like they do.
void Agg2D::gradientSetup(RenderType type, double x, double y, double a, double b,
                          double fdx, double fdy, agg::trans_affine& mtx,
                          double& d1, double& d2, agg::point_d& focus, double& repeat) const
{
    mtx.reset();
    d1 = 0;
    focus.x = focus.y = 0;
    repeat = 1.0;
    switch (type) {
    case RTGradientLinear:
        {
            // The x axis of the gradient space runs from (x, y) to (a, b).
            double angle = atan2(b-y, a-x);
            mtx *= agg::trans_affine_rotation(angle);
            mtx *= agg::trans_affine_translation(x, y);
            mtx *= m_transform;
            d2 = sqrt((a-x) * (a-x) + (b-y) * (b-y));
            break;
        }
    case RTGradientRadial:
        {
            // Centered at (x, y), radius `a`. The space is scaled by the
            // matrix's average scale, so that a radius given in small units
            // under a big scale keeps the device resolution (the distances
            // are measured in 1/16 units of this space).
            double k = m_transform.scale();
            if (k < agg::affine_epsilon) k = 1.0;
            mtx *= agg::trans_affine_scaling(1.0 / k);
            mtx *= agg::trans_affine_translation(x, y);
            mtx *= m_transform;
            d2 = a * k;
            // The focal point, relative to the center and in the same space.
            // On or outside the circle there is no gradient to draw, so it is
            // moved just inside (like SVG does).
            focus.x = fdx * k;
            focus.y = fdy * k;
            {
                double f = sqrt(focus.x * focus.x + focus.y * focus.y);
                double max = fabs(d2) * 0.99;
                if (f > max) {
                    focus.x *= max / f;
                    focus.y *= max / f;
                }
            }
            break;
        }
    case RTGradientConic:
        {
            // Centered at (x, y), starting at the angle `a` (radians), and
            // repeated `b` times (once when not positive). Only the angle
            // matters, so the range is just large enough for the resolution.
            mtx *= agg::trans_affine_rotation(a);
            mtx *= agg::trans_affine_translation(x, y);
            mtx *= m_transform;
            d2 = 4096;
            repeat = (b > 0) ? b : 1.0;
            break;
        }
    default:
        d2 = 1;
    }
    mtx.invert();
}

//------------------------------------------------------------------------
void Agg2D::fillGradient(RenderType type, double x, double y, double a, double b, double fdx, double fdy)
{
    gradientSetup(type, x, y, a, b, fdx, fdy, m_fillGradientMatrix, m_fillGradientD1, m_fillGradientD2, m_fillGradientFocus, m_fillGradientRepeat);
    m_fillType = type;
    m_hasFill = true;
}

//------------------------------------------------------------------------
void Agg2D::lineGradient(RenderType type, double x, double y, double a, double b, double fdx, double fdy)
{
    gradientSetup(type, x, y, a, b, fdx, fdy, m_lineGradientMatrix, m_lineGradientD1, m_lineGradientD2, m_lineGradientFocus, m_lineGradientRepeat);
    m_strokeType = type;
    m_hasStroke = true;
}


//------------------------------------------------------------------------
void Agg2D::fillImage(unsigned char* buf, int width, int height, int stride, ImageExtend extend)
{
    m_img_fill_extend = extend;
    m_img_fill.attach(buf, width, height, stride);
    m_fillType = Agg2D::RTImage;
    m_hasFill = true;
}


//------------------------------------------------------------------------
void Agg2D::lineWidth(double w)
{
    m_lineWidth = w;
    m_convStroke.width(w);
}


//------------------------------------------------------------------------
double Agg2D::lineWidth(double w) const
{
    return m_lineWidth;
}


//------------------------------------------------------------------------
void Agg2D::fillEvenOdd(bool evenOddFlag)
{
    m_evenOddFlag = evenOddFlag;
    m_rasterizer.filling_rule(evenOddFlag ? agg::fill_even_odd : agg::fill_non_zero);
}


//------------------------------------------------------------------------
bool Agg2D::fillEvenOdd() const
{
    return m_evenOddFlag;
}


//------------------------------------------------------------------------
void Agg2D::lineCap(LineCap cap)
{
    m_lineCap = cap;
    m_convStroke.line_cap((agg::line_cap_e)cap);
}


//------------------------------------------------------------------------
Agg2D::LineCap Agg2D::lineCap() const
{
    return m_lineCap;
}


//------------------------------------------------------------------------
void Agg2D::lineJoin(LineJoin join)
{
    m_lineJoin = join;
    m_convStroke.line_join((agg::line_join_e)join);
}


//------------------------------------------------------------------------
Agg2D::LineJoin Agg2D::lineJoin() const
{
    return m_lineJoin;
}


//------------------------------------------------------------------------
void Agg2D::addLine(double x1, double y1, double x2, double y2)
{
    m_path.move_to(x1, y1);
    m_path.line_to(x2, y2);
}


//------------------------------------------------------------------------
void Agg2D::line(double x1, double y1, double x2, double y2)
{
    m_path.remove_all();
    addLine(x1, y1, x2, y2);
    drawPath(StrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::pointSize(double w, double h)
{
    m_pointRadius = agg::point_d(w / 2, h / 2);
}


//------------------------------------------------------------------------
void Agg2D::point(double x, double y)
{
    ellipse(x, y, m_pointRadius.x, m_pointRadius.y);
}
//TODO: Optimize drawing of multiple points at once.


//------------------------------------------------------------------------
void Agg2D::triangle(double x1, double y1, double x2, double y2, double x3, double y3)
{
    m_path.remove_all();
    m_path.move_to(x1, y1);
    m_path.line_to(x2, y2);
    m_path.line_to(x3, y3);
    m_path.close_polygon();
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::rectangle(double x1, double y1, double x2, double y2)
{
    m_path.remove_all();
    m_path.move_to(x1, y1);
    m_path.line_to(x2, y1);
    m_path.line_to(x2, y2);
    m_path.line_to(x1, y2);
    m_path.close_polygon();
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::roundedRect(double x1, double y1, double x2, double y2, double r)
{
    m_path.remove_all();
    agg::rounded_rect rc(x1, y1, x2, y2, r);
    rc.normalize_radius();
    rc.approximation_scale(worldToScreen(1.0) * g_approxScale);
    // JME audit
    //m_path.add_path(rc, 0, false);
    m_path.concat_path(rc,0);
    drawPath(FillAndStrokeFlag);
}



//------------------------------------------------------------------------
void Agg2D::roundedRect(double x1, double y1, double x2, double y2, double rx, double ry)
{
    m_path.remove_all();
    agg::rounded_rect rc;
    rc.rect(x1, y1, x2, y2);
    rc.radius(rx, ry);
    rc.normalize_radius();
    //m_path.add_path(rc, 0, false);
    m_path.concat_path(rc,0); // JME
    drawPath(FillAndStrokeFlag);
}



//------------------------------------------------------------------------
void Agg2D::roundedRect(double x1, double y1, double x2, double y2,
                        double rx_bottom, double ry_bottom,
                        double rx_top,    double ry_top)
{
    m_path.remove_all();
    agg::rounded_rect rc;
    rc.rect(x1, y1, x2, y2);
    rc.radius(rx_bottom, ry_bottom, rx_top, ry_top);
    rc.normalize_radius();
    rc.approximation_scale(worldToScreen(1.0) * g_approxScale);
    //m_path.add_path(rc, 0, false);
    m_path.concat_path(rc,0); // JME
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::ellipse(double cx, double cy, double rx, double ry)
{
    m_path.remove_all();
    agg::bezier_arc arc(cx, cy, rx, ry, 0, 2*pi());
    //m_path.add_path(arc, 0, false);
    m_path.concat_path(arc,0); // JME
    m_path.close_polygon();
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::arc(double cx, double cy, double rx, double ry, double start, double sweep, ArcType type)
{
    m_path.remove_all();
    agg::bezier_arc arc(cx, cy, rx, ry, start, sweep);
    //m_path.add_path(arc, 0, false);
    m_path.concat_path(arc,0); // JME

    switch (type) {
    case ArcOpen:
        // No closing line.
        break;
    case ArcPie:
        // line from end to center.
        m_path.line_to(cx, cy);
        AGG_FALLTHROUGH
    default:
        // Line to start.
        m_path.line_to(cx + rx * cos(start), cy + ry * sin(start));
    }
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::star(double cx, double cy, double r1, double r2, double startAngle, int numRays)
{
    m_path.remove_all();
    double da = agg::pi / double(numRays);
    double a = startAngle;
    int i;
    for (i = 0; i < numRays; i++)
    {
        double x = cos(a) * r2 + cx;
        double y = sin(a) * r2 + cy;
        if (i) m_path.line_to(x, y);
        else   m_path.move_to(x, y);
        a += da;
        m_path.line_to(cos(a) * r1 + cx, sin(a) * r1 + cy);
        a += da;
    }
    closePolygon();
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::curve(double x1, double y1, double x2, double y2, double x3, double y3)
{
    m_path.remove_all();
    m_path.move_to(x1, y1);
    m_path.curve3(x2, y2, x3, y3);
    drawPath(StrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::curve(double x1, double y1, double x2, double y2, double x3, double y3, double x4, double y4)
{
    m_path.remove_all();
    m_path.move_to(x1, y1);
    m_path.curve4(x2, y2, x3, y3, x4, y4);
    drawPath(StrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::polygon(double* xy, int numPoints)
{
    m_path.remove_all();
    //m_path.add_poly(xy, numPoints);
    m_path.concat_poly(xy,0,true); // JME
    closePolygon();
    drawPath(FillAndStrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::polyline(double* xy, int numPoints)
{
    m_path.remove_all();
    //m_path.add_poly(xy, numPoints);
	m_path.concat_poly(xy,0,true); // JME
    drawPath(StrokeFlag);
}


//------------------------------------------------------------------------
void Agg2D::path(agg::path_storage *path)
{
    if (path) {
        m_path.remove_all();
        m_path.concat_path(*path);
        drawPath(FillAndStrokeFlag);
    }
}


//------------------------------------------------------------------------
void Agg2D::flipText(bool flip)
{
    m_fontEngine.flip_y(flip);
}

//------------------------------------------------------------------------
bool Agg2D::font(const char* fontName,
                 double height,
                 bool bold,
                 bool italic,
                 FontCacheType ch,
                 double angle)
{
    m_textAngle = angle;
    m_fontHeight = height;
    m_fontCacheType = ch;

#ifdef AGG2D_USE_FREETYPE
    // NOTE: a font which failed to load used to be ignored
    m_hasFont = m_fontEngine.load_font(fontName,
                           0,
                           (ch == VectorFontCache) ?
                                agg::glyph_ren_outline :
                                agg::glyph_ren_agg_gray8);
    m_fontEngine.hinting(m_textHints);
    m_fontEngine.height((ch == VectorFontCache) ? height : worldToScreen(height));
#else
    m_fontEngine.hinting(m_textHints);

    m_hasFont = m_fontEngine.create_font(fontName,
                             (ch == VectorFontCache) ?
                                agg::glyph_ren_outline :
                                agg::glyph_ren_agg_gray8,
                              (ch == VectorFontCache) ? height : worldToScreen(height),
                              0.0,
                              bold ? 700 : 400,
                              italic);
#endif
    return m_hasFont;
}


bool Agg2D::fontMemory(const char* key, const unsigned char* data, long size,
                       double height, FontCacheType ch)
{
    m_textAngle = 0.0;
    m_fontHeight = height;
    m_fontCacheType = ch;
#ifdef AGG2D_USE_FREETYPE
    m_hasFont = m_fontEngine.load_font(key,
                           0,
                           (ch == VectorFontCache) ?
                                agg::glyph_ren_outline :
                                agg::glyph_ren_agg_gray8,
                           (const char*)data,
                           size);
    m_fontEngine.hinting(m_textHints);
    m_fontEngine.height((ch == VectorFontCache) ? height : worldToScreen(height));
#else
    m_hasFont = false; // win32_tt reads installed fonts only
#endif
    return m_hasFont;
}


void Agg2D::fontHeight(double height)
{
#ifdef AGG2D_USE_FREETYPE
    m_fontEngine.height((m_fontCacheType == VectorFontCache) ? height : worldToScreen(height));
#else
    m_fontEngine.fontResize(height);
#endif
}

//------------------------------------------------------------------------
double Agg2D::fontHeight() const
{
   return m_fontHeight;
}

//------------------------------------------------------------------------
void Agg2D::textAlignment(TextAlignment alignX, TextAlignment alignY)
{
   m_textAlignX = alignX;
   m_textAlignY = alignY;
}

//------------------------------------------------------------------------
// Reads one UTF-8 encoded character and moves past it. An invalid sequence
// is one U+FFFD (the replacement character) per byte.
static unsigned utf8_next(const char*& str)
{
    const unsigned char* s = (const unsigned char*)str;
    unsigned c = s[0];
    int n;
    if      (c < 0x80)           { str += 1; return c; }
    else if ((c & 0xE0) == 0xC0) { n = 1; c &= 0x1F; }
    else if ((c & 0xF0) == 0xE0) { n = 2; c &= 0x0F; }
    else if ((c & 0xF8) == 0xF0) { n = 3; c &= 0x07; }
    else                         { str += 1; return 0xFFFD; }
    for (int i = 1; i <= n; i++) {
        if ((s[i] & 0xC0) != 0x80) { str += 1; return 0xFFFD; } // also stops at the terminator
        c = (c << 6) | (s[i] & 0x3F);
    }
    str += n + 1;
    return c;
}

double Agg2D::textWidth(const char* str)
{
    double x = 0;
    double y = 0;
    bool first = true;
    while(*str)
    {
        // NOTE: the text used to be read byte by byte (as `char`, signed),
        // not as UTF-8 characters.
        const agg::glyph_cache* glyph = m_fontCacheManager.glyph(utf8_next(str));
        if(glyph)
        {
            if(!first) m_fontCacheManager.add_kerning(&x, &y);
            x += glyph->advance_x;
            y += glyph->advance_y;
            first = false;
        }
    }
    return (m_fontCacheType == VectorFontCache) ? x : screenToWorld(x);
}

//------------------------------------------------------------------------
bool Agg2D::textHints() const
{
   return m_textHints;
}

//------------------------------------------------------------------------
void Agg2D::textHints(bool hints)
{
   m_textHints = hints;
}



//------------------------------------------------------------------------
void Agg2D::text(double x, double y, const char* str, bool roundOff, double ddx, double ddy, bool vectorial)
{
   double dx = 0.0;
   double dy = 0.0;

   switch(m_textAlignX)
   {
       case AlignCenter:  dx = -textWidth(str) * 0.5; break;
       case AlignRight:   dx = -textWidth(str);       break;
       default: break;
   }


   double asc = fontHeight();
   const agg::glyph_cache* glyph = m_fontCacheManager.glyph('H');
   if(glyph)
   {
       asc = glyph->bounds.y2 - glyph->bounds.y1;
   }

   if(m_fontCacheType == RasterFontCache)
   {
       asc = screenToWorld(asc);
   }

   switch(m_textAlignY)
   {
       case AlignCenter:  dy = -asc * 0.5; break;
       case AlignTop:     dy = -asc;       break;
       default: break;
   }

   if(m_fontEngine.flip_y()) dy = -dy;

   agg::trans_affine  mtx;

    double start_x = x + dx;
    double start_y = y + dy;

    if (roundOff)
    {
        start_x = int(start_x);
        start_y = int(start_y);
    }
    start_x += ddx;
    start_y += ddy;

    mtx *= agg::trans_affine_translation(-x, -y);
    mtx *= agg::trans_affine_rotation(m_textAngle);
    mtx *= agg::trans_affine_translation(x, y);

    agg::conv_transform<FontCacheManager::path_adaptor_type> tr(m_fontCacheManager.path_adaptor(), mtx);

    if(m_fontCacheType == RasterFontCache)
    {
        worldToScreen(start_x, start_y);
    }

    bool first = true;
    while (*str)
    {
        glyph = m_fontCacheManager.glyph(utf8_next(str)); // one UTF-8 character
        if(glyph)
        {
            if(!first) m_fontCacheManager.add_kerning(&start_x, &start_y);
            first = false;
            m_fontCacheManager.init_embedded_adaptors(glyph, start_x, start_y);

            if(glyph->data_type == agg::glyph_data_outline)
            {
                m_path.remove_all();
                //m_path.add_path(tr, 0, false);
				m_path.concat_path(tr,0); // JME
                if (vectorial) {
                    drawPath(FillAndStrokeFlag); // like any shape
                }
                else {
                    // Like in Blend2D: filled with the current fill even when
                    // the filling is off, and not stroked.
                    bool hasFill = m_hasFill;
                    m_hasFill = true;
                    drawPath(FillFlag);
                    m_hasFill = hasFill;
                }
            }

            if(glyph->data_type == agg::glyph_data_gray8)
            {
                render(m_fontCacheManager.gray8_adaptor(),
                       m_fontCacheManager.gray8_scanline());
            }
            start_x += glyph->advance_x;
            start_y += glyph->advance_y;
        }
    }
}

//------------------------------------------------------------------------
void Agg2D::resetPath() { m_path.remove_all(); }

//------------------------------------------------------------------------
void Agg2D::moveTo(double x, double y)
{
    m_path.move_to(x, y);
}

//------------------------------------------------------------------------
void Agg2D::moveRel(double dx, double dy)
{
    m_path.move_rel(dx, dy);
}


//------------------------------------------------------------------------
void Agg2D::lineTo(double x, double y)
{
    m_path.line_to(x, y);
}


//------------------------------------------------------------------------
void Agg2D::lineRel(double dx, double dy)
{
    m_path.line_rel(dx, dy);
}


//------------------------------------------------------------------------
void Agg2D::horLineTo(double x)
{
    m_path.hline_to(x);
}


//------------------------------------------------------------------------
void Agg2D::horLineRel(double dx)
{
    m_path.hline_rel(dx);
}


//------------------------------------------------------------------------
void Agg2D::verLineTo(double y)
{
    m_path.vline_to(y);
}


//------------------------------------------------------------------------
void Agg2D::verLineRel(double dy)
{
    m_path.vline_rel(dy);
}


//------------------------------------------------------------------------
void Agg2D::arcTo(double rx, double ry,
                  double angle,
                  bool largeArcFlag,
                  bool sweepFlag,
                  double x, double y)
{
    m_path.arc_to(rx, ry, angle, largeArcFlag, sweepFlag, x, y);
}


//------------------------------------------------------------------------
void Agg2D::arcRel(double rx, double ry,
                   double angle,
                   bool largeArcFlag,
                   bool sweepFlag,
                   double dx, double dy)
{
    m_path.arc_rel(rx, ry, angle, largeArcFlag, sweepFlag, dx, dy);
}


//------------------------------------------------------------------------
void Agg2D::quadricCurveTo(double xCtrl, double yCtrl,
                           double xTo,   double yTo)
{
    m_path.curve3(xCtrl, yCtrl, xTo, yTo);
}


//------------------------------------------------------------------------
void Agg2D::quadricCurveRel(double dxCtrl, double dyCtrl,
                            double dxTo,   double dyTo)
{
    m_path.curve3_rel(dxCtrl, dyCtrl, dxTo, dyTo);
}


//------------------------------------------------------------------------
void Agg2D::quadricCurveTo(double xTo, double yTo)
{
    m_path.curve3(xTo, yTo);
}


//------------------------------------------------------------------------
void Agg2D::quadricCurveRel(double dxTo, double dyTo)
{
    m_path.curve3_rel(dxTo, dyTo);
}


//------------------------------------------------------------------------
void Agg2D::cubicCurveTo(double xCtrl1, double yCtrl1,
                         double xCtrl2, double yCtrl2,
                         double xTo,    double yTo)
{
    m_path.curve4(xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo);
}


//------------------------------------------------------------------------
void Agg2D::cubicCurveRel(double dxCtrl1, double dyCtrl1,
                          double dxCtrl2, double dyCtrl2,
                          double dxTo,    double dyTo)
{
    m_path.curve4_rel(dxCtrl1, dyCtrl1, dxCtrl2, dyCtrl2, dxTo, dyTo);
}


//------------------------------------------------------------------------
void Agg2D::cubicCurveTo(double xCtrl2, double yCtrl2,
                         double xTo,    double yTo)
{
    m_path.curve4(xCtrl2, yCtrl2, xTo, yTo);
}


//------------------------------------------------------------------------
void Agg2D::cubicCurveRel(double xCtrl2, double yCtrl2,
                          double xTo,    double yTo)
{
    m_path.curve4_rel(xCtrl2, yCtrl2, xTo, yTo);
}

//------------------------------------------------------------------------
void Agg2D::addEllipse(double cx, double cy, double rx, double ry, Direction dir)
{
    agg::bezier_arc arc(cx, cy, rx, ry, 0, (dir == CCW) ? 2*pi() : -2*pi());
    //m_path.add_path(arc, 0, false);
	m_path.concat_path(arc,0); // JME
    m_path.close_polygon();
}

//------------------------------------------------------------------------
void Agg2D::closePolygon()
{
   m_path.close_polygon();
}


//------------------------------------------------------------------------
void Agg2D::imageFilter(ImageFilter f)
{
    m_imageFilter = f;
    switch(f)
    {
        case NoFilter:    break;
        case Bilinear:    m_imageFilterLut.calculate(agg::image_filter_bilinear(),    true); break;
        case Hanning:     m_imageFilterLut.calculate(agg::image_filter_hanning(),     true); break;
        case Hermite:     m_imageFilterLut.calculate(agg::image_filter_hermite(),     true); break;
        case Quadric:     m_imageFilterLut.calculate(agg::image_filter_quadric(),     true); break;
        case Bicubic:     m_imageFilterLut.calculate(agg::image_filter_bicubic(),     true); break;
        case Catrom:      m_imageFilterLut.calculate(agg::image_filter_catrom(),      true); break;
        case Spline16:    m_imageFilterLut.calculate(agg::image_filter_spline16(),    true); break;
        case Spline36:    m_imageFilterLut.calculate(agg::image_filter_spline36(),    true); break;
        case Blackman144: m_imageFilterLut.calculate(agg::image_filter_blackman144(), true); break;
    }
}


//------------------------------------------------------------------------
Agg2D::ImageFilter Agg2D::imageFilter() const
{
    return m_imageFilter;
}


//------------------------------------------------------------------------
void Agg2D::imageResample(ImageResample f)
{
    m_imageResample = f;
}


//------------------------------------------------------------------------
Agg2D::ImageResample Agg2D::imageResample() const
{
    return m_imageResample;
}


//------------------------------------------------------------------------
void Agg2D::transformImage(const Image& img,    int imgX1,    int imgY1,    int imgX2,    int imgY2,
                                             double dstX1, double dstY1, double dstX2, double dstY2)
{
    resetPath();
    moveTo(dstX1, dstY1);
    lineTo(dstX2, dstY1);
    lineTo(dstX2, dstY2);
    lineTo(dstX1, dstY2);
    closePolygon();
    double parallelogram[6] = { dstX1, dstY1, dstX2, dstY1, dstX2, dstY2 };
    renderImage(img, imgX1, imgY1, imgX2, imgY2, parallelogram);
}

//------------------------------------------------------------------------
void Agg2D::transformImage(const Image& img, double dstX1, double dstY1, double dstX2, double dstY2)
{
    resetPath();
    moveTo(dstX1, dstY1);
    lineTo(dstX2, dstY1);
    lineTo(dstX2, dstY2);
    lineTo(dstX1, dstY2);
    closePolygon();
    double parallelogram[6] = { dstX1, dstY1, dstX2, dstY1, dstX2, dstY2 };
    renderImage(img, 0, 0, img.renBuf.width(), img.renBuf.height(), parallelogram);
}

//------------------------------------------------------------------------
void Agg2D::transformImage(const Image& img, int imgX1, int imgY1, int imgX2, int imgY2,
                           const double* parallelogram)
{
    resetPath();
    moveTo(parallelogram[0], parallelogram[1]);
    lineTo(parallelogram[2], parallelogram[3]);
    lineTo(parallelogram[4], parallelogram[5]);
    lineTo(parallelogram[0] + parallelogram[4] - parallelogram[2],
           parallelogram[1] + parallelogram[5] - parallelogram[3]);
    closePolygon();
    renderImage(img, imgX1, imgY1, imgX2, imgY2, parallelogram);
}


//------------------------------------------------------------------------
// A span generator for Agg2D::imageAlongPath: each pixel is mapped to the
// nearest point of the polyline (in user units) - its distance along the
// polyline gives the image's column, its distance from it the row.
class span_image_along_path
{
public:
    typedef agg::rgba8 color_type;

    span_image_along_path(const Agg2D::Image& img, const std::vector<agg::point_d>& pts,
                          const std::vector<double>& cum, const agg::trans_affine& inv) :
        m_img(img), m_pts(pts), m_cum(cum), m_inv(inv), m_hint(0)
    {
        m_kx = img.width() / cum.back(); // stretched to the length
    }
    void prepare() {}

    void generate(color_type* span, int x, int y, unsigned len)
    {
        double h2 = m_img.height() / 2.0;
        for (; len; --len, ++x, ++span) {
            double px = x + 0.5, py = y + 0.5;
            m_inv.transform(&px, &py);
            // the nearest point; the last segment first, as it is mostly it
            size_t best = m_hint;
            double bt = 0, bd = nearest(best, px, py, bt);
            for (size_t i = 0; i + 1 < m_pts.size(); i++) {
                if (i == m_hint) continue;
                double t, d = nearest(i, px, py, t);
                if (d < bd) { bd = d; bt = t; best = i; }
            }
            m_hint = best;
            const agg::point_d& a = m_pts[best];
            const agg::point_d& b = m_pts[best + 1];
            double dx = b.x - a.x, dy = b.y - a.y;
            double l = sqrt(dx * dx + dy * dy);
            // the side: above a path going right is the image's top
            double off = (l > 0) ? ((px - a.x) * dy - (py - a.y) * dx) / l : 0;
            double u = (m_cum[best] + bt * l) * m_kx;
            double v = h2 - off;
            sample(u - 0.5, v - 0.5, *span);
        }
    }

private:
    // the squared distance to the segment i, and where on it (0..1)
    double nearest(size_t i, double px, double py, double& t) const
    {
        const agg::point_d& a = m_pts[i];
        const agg::point_d& b = m_pts[i + 1];
        double dx = b.x - a.x, dy = b.y - a.y;
        double l2 = dx * dx + dy * dy;
        t = (l2 > 0) ? ((px - a.x) * dx + (py - a.y) * dy) / l2 : 0;
        if (t < 0) t = 0; else if (t > 1) t = 1;
        double ex = a.x + dx * t - px, ey = a.y + dy * t - py;
        return ex * ex + ey * ey;
    }
    // bilinear, with the edge pixels beyond the edges; premultiplied BGRA
    void sample(double u, double v, color_type& c) const
    {
        int w = m_img.width(), h = m_img.height();
        int x0 = (int)floor(u), y0 = (int)floor(v);
        double fx = u - x0, fy = v - y0;
        double acc[4] = {0, 0, 0, 0};
        for (int j = 0; j < 2; j++) {
            int yy = y0 + j; if (yy < 0) yy = 0; else if (yy >= h) yy = h - 1;
            const agg::int8u* row = m_img.renBuf.row_ptr(yy);
            double wy = j ? fy : 1 - fy;
            for (int i = 0; i < 2; i++) {
                int xx = x0 + i; if (xx < 0) xx = 0; else if (xx >= w) xx = w - 1;
                double k = wy * (i ? fx : 1 - fx);
                const agg::int8u* p = row + xx * 4;
                for (int n = 0; n < 4; n++) acc[n] += p[n] * k;
            }
        }
        c.b = (agg::int8u)(acc[0] + 0.5);
        c.g = (agg::int8u)(acc[1] + 0.5);
        c.r = (agg::int8u)(acc[2] + 0.5);
        c.a = (agg::int8u)(acc[3] + 0.5);
    }

    const Agg2D::Image& m_img;
    const std::vector<agg::point_d>& m_pts;
    const std::vector<double>& m_cum;
    agg::trans_affine m_inv;
    double m_kx;
    size_t m_hint;
};

//------------------------------------------------------------------------
void Agg2D::imageAlongPath(const Image& img, agg::path_storage& path)
{
    if (img.width() <= 0 || img.height() <= 0) return;
    double scale = m_transform.scale();
    if (scale < agg::affine_epsilon) return;
    agg::trans_affine inv(m_transform);
    inv.invert();

    agg::conv_curve<agg::path_storage> curve(path);
    curve.approximation_scale(scale);

    std::vector<agg::point_d> pts;  // a subpath, flattened
    std::vector<double> cum;        // the length along it, at each point
    double sx = 0, sy = 0;

    // draws the image along the collected subpath
    auto flush = [&]() {
        if (pts.size() > 1 && cum.back() > 0) {
            agg::path_storage poly;
            poly.move_to(pts[0].x, pts[0].y);
            for (size_t i = 1; i < pts.size(); i++) poly.line_to(pts[i].x, pts[i].y);
            agg::conv_stroke<agg::path_storage> stroke(poly);
            stroke.width(img.height());
            stroke.line_cap(agg::butt_cap);
            stroke.line_join(agg::round_join);
            stroke.approximation_scale(scale);
            agg::conv_transform<agg::conv_stroke<agg::path_storage> > tr(stroke, m_transform);

            m_rasterizer.reset();
            m_rasterizer.add_path(tr);
            agg::span_allocator<agg::rgba8> sa;
            // (the alpha is applied by the rasterizer's gamma)
            span_image_along_path sg(img, pts, cum, inv);
            if (m_blendMode == BlendAlpha)
                agg::render_scanlines_aa(m_rasterizer, m_scanline, m_renBasePre, sa, sg);
            else
                agg::render_scanlines_aa(m_rasterizer, m_scanline, m_renBaseCompPre, sa, sg);
        }
        pts.clear();
        cum.clear();
    };
    auto add = [&](double x, double y) {
        if (pts.empty()) { cum.push_back(0); }
        else {
            double dx = x - pts.back().x, dy = y - pts.back().y;
            double l = sqrt(dx * dx + dy * dy);
            if (l <= 0) return; // no zero length segments
            cum.push_back(cum.back() + l);
        }
        pts.push_back(agg::point_d(x, y));
    };

    unsigned cmd;
    double x, y;
    curve.rewind(0);
    while (!agg::is_stop(cmd = curve.vertex(&x, &y))) {
        if (agg::is_move_to(cmd)) { flush(); sx = x; sy = y; add(x, y); }
        else if (agg::is_vertex(cmd)) add(x, y);
        else if (agg::is_close(cmd)) add(sx, sy);
    }
    flush();
}

//------------------------------------------------------------------------
void Agg2D::transformImage(const Image& img, const double* parallelogram)
{
    resetPath();
    moveTo(parallelogram[0], parallelogram[1]);
    lineTo(parallelogram[2], parallelogram[3]);
    lineTo(parallelogram[4], parallelogram[5]);
    lineTo(parallelogram[0] + parallelogram[4] - parallelogram[2],
           parallelogram[1] + parallelogram[5] - parallelogram[3]);
    closePolygon();
    renderImage(img, 0, 0, img.renBuf.width(), img.renBuf.height(), parallelogram);
}

//------------------------------------------------------------------------
void Agg2D::transformImagePath(const Image& img,    int imgX1,    int imgY1,    int imgX2,    int imgY2,
                                                 double dstX1, double dstY1, double dstX2, double dstY2)
{
    double parallelogram[6] = { dstX1, dstY1, dstX2, dstY1, dstX2, dstY2 };
    renderImage(img, imgX1, imgY1, imgX2, imgY2, parallelogram);
}

//------------------------------------------------------------------------
void Agg2D::transformImagePath(const Image& img, double dstX1, double dstY1, double dstX2, double dstY2)
{
    double parallelogram[6] = { dstX1, dstY1, dstX2, dstY1, dstX2, dstY2 };
    renderImage(img, 0, 0, img.renBuf.width(), img.renBuf.height(), parallelogram);
}

//------------------------------------------------------------------------
void Agg2D::transformImagePath(const Image& img, int imgX1, int imgY1, int imgX2, int imgY2,
                               const double* parallelogram)
{
    renderImage(img, imgX1, imgY1, imgX2, imgY2, parallelogram);
}

//------------------------------------------------------------------------
void Agg2D::transformImagePath(const Image& img, const double* parallelogram)
{
    renderImage(img, 0, 0, img.renBuf.width(), img.renBuf.height(), parallelogram);
}


//------------------------------------------------------------------------
void Agg2D::drawPath(int flags)
{
    m_rasterizer.reset();

//    if (m_fillType == Agg2D::RTImage && (flag == FillOnly || flag == FillAndStroke)) {
//        m_rasterizer.add_path(m_pathTransform);
//        double parl[6];
//        m_transform.store_to(parl);  // Screen transform for image coords
//        //printf("p: %f %f %f %f %f %f\n", parl[0], parl[1], parl[2], parl[3], parl[4], parl[5]);
//        //transformImagePath(m_img_fill, parl);
//        transformImagePath(m_img_fill, 0,0,m_img_fill.width(), m_img_fill.height(),0,0,m_img_fill.width(), m_img_fill.height());
//    }

    if (m_hasFill && FillFlag == (flags & FillFlag)) {
        m_rasterizer.add_path(m_pathTransform);
        if (m_fillType == Agg2D::RTImage)
        {
            // The image is at the origin of the current coordinates, and
            // repeated beyond its edges unless another extend mode is set.
            // NOTE: it used to extend only its edge pixels beyond the image.
            double w = m_img_fill.width(), h = m_img_fill.height();
            double parl[6] = { 0, 0, w, 0, w, h };
            renderImage(m_img_fill, 0, 0, int(w), int(h), parl, m_img_fill_extend);
        }
        else if (m_fillType == Agg2D::RTGradientLinear) {
            agg::gradient_x gradientFunction;
            switch(m_fillGradientAdaptor) {
                case Agg2D::AdaptorPad:
                    drawGradient(gradientFunction);
                    break;
                case Agg2D::AdaptorRepeat:
                {
                    agg::gradient_repeat_adaptor<agg::gradient_x> gfrepeat(gradientFunction);
                    drawGradient(gfrepeat);
                    break;
                }
                case Agg2D::AdaptorReflect:
                {
                    agg::gradient_reflect_adaptor<agg::gradient_x> gfreflect(gradientFunction);
                    drawGradient(gfreflect);
                    break;
                }
            }
        }
        else if (m_fillType == Agg2D::RTGradientRadial) {
            agg::gradient_radial_focus gradientFunction(m_fillGradientD2, m_fillGradientFocus.x, m_fillGradientFocus.y);
            switch(m_fillGradientAdaptor) {
                case Agg2D::AdaptorPad:
                    drawGradient(gradientFunction);
                    break;
                case Agg2D::AdaptorRepeat:
                {
                    agg::gradient_repeat_adaptor<agg::gradient_radial_focus> gfrepeat(gradientFunction);
                    drawGradient(gfrepeat);
                    break;
                }
                case Agg2D::AdaptorReflect:
                {
                    agg::gradient_reflect_adaptor<agg::gradient_radial_focus> gfreflect(gradientFunction);
                    drawGradient(gfreflect);
                    break;
                }
            }
        }
        else if (m_fillType == Agg2D::RTGradientConic) {
            gradient_conic_turn gradientFunction(m_fillGradientRepeat);
            switch(m_fillGradientAdaptor) {
                case Agg2D::AdaptorPad:
                    drawGradient(gradientFunction);
                    break;
                case Agg2D::AdaptorRepeat:
                {
                    agg::gradient_repeat_adaptor<gradient_conic_turn> gfrepeat(gradientFunction);
                    drawGradient(gfrepeat);
                    break;
                }
                case Agg2D::AdaptorReflect:
                {
                    agg::gradient_reflect_adaptor<gradient_conic_turn> gfreflect(gradientFunction);
                    drawGradient(gfreflect);
                    break;
                }
            }
        }
        else
        {
            render(true);
        }
    }
    if (m_hasStroke && StrokeFlag == (flags & StrokeFlag) && m_lineWidth > 0.0) {
        m_rasterizer.add_path(m_strokeTransform);
        
        if (m_strokeType == Agg2D::RTColor) {
            render(false);
        }
        else if (m_strokeType == Agg2D::RTGradientLinear) {
            agg::gradient_x gradientFunction;
            switch(m_lineGradientAdaptor) {
                case Agg2D::AdaptorPad:
                    drawGradient(gradientFunction, false);
                    break;
                case Agg2D::AdaptorRepeat:
                {
                    agg::gradient_repeat_adaptor<agg::gradient_x> gfrepeat(gradientFunction);
                    drawGradient(gfrepeat, false);
                    break;
                }
                case Agg2D::AdaptorReflect:
                {
                    agg::gradient_reflect_adaptor<agg::gradient_x> gfreflect(gradientFunction);
                    drawGradient(gfreflect, false);
                    break;
                }
            }
        }
        else if (m_strokeType == Agg2D::RTGradientRadial) {
            agg::gradient_radial_focus gradientFunction(m_lineGradientD2, m_lineGradientFocus.x, m_lineGradientFocus.y);
            switch(m_lineGradientAdaptor) {
                case Agg2D::AdaptorPad:
                    drawGradient(gradientFunction, false);
                    break;
                case Agg2D::AdaptorRepeat:
                {
                    agg::gradient_repeat_adaptor<agg::gradient_radial_focus> gfrepeat(gradientFunction);
                    drawGradient(gfrepeat, false);
                    break;
                }
                case Agg2D::AdaptorReflect:
                {
                    agg::gradient_reflect_adaptor<agg::gradient_radial_focus> gfreflect(gradientFunction);
                    drawGradient(gfreflect, false);
                    break;
                }
            }
        }
        else if (m_strokeType == Agg2D::RTGradientConic) {
            gradient_conic_turn gradientFunction(m_lineGradientRepeat);
            switch(m_lineGradientAdaptor) {
                case Agg2D::AdaptorPad:
                    drawGradient(gradientFunction, false);
                    break;
                case Agg2D::AdaptorRepeat:
                {
                    agg::gradient_repeat_adaptor<gradient_conic_turn> gfrepeat(gradientFunction);
                    drawGradient(gfrepeat, false);
                    break;
                }
                case Agg2D::AdaptorReflect:
                {
                    agg::gradient_reflect_adaptor<gradient_conic_turn> gfreflect(gradientFunction);
                    drawGradient(gfreflect, false);
                    break;
                }
            }
        }
    }
}


template<class GradientFunctionType>
void Agg2D::drawGradient(GradientFunctionType& gradientFunction, bool asFill)
{
    typedef agg::span_interpolator_linear<agg::trans_affine> InterpolatorType;
    typedef agg::span_allocator<Agg2D::ColorType> SpanAllocatorType;
    typedef agg::span_gradient<Agg2D::ColorType, InterpolatorType, GradientFunctionType, GradientArray> GradientSpan;
    SpanAllocatorType sa;
    GradientSpan sg = asFill
        ? GradientSpan(m_fillGradientInterpolator, gradientFunction, m_fillGradient, m_fillGradientD1, m_fillGradientD2)
        : GradientSpan(m_lineGradientInterpolator, gradientFunction, m_lineGradient, m_lineGradientD1, m_lineGradientD2);
    // In the blend mode, like the solid colors.
    // NOTE: the blend mode used to be ignored by the gradients.
    if (m_blendMode == BlendAlpha)
        agg::render_scanlines_aa(m_rasterizer, m_scanline, m_renBase, sa, sg);
    else
        agg::render_scanlines_aa(m_rasterizer, m_scanline, m_renBaseComp, sa, sg);
}


//------------------------------------------------------------------------
void Agg2D::pushState() {
    Agg2DState s;
    s.clipBox = m_clipBox;
    s.blendMode = m_blendMode;
    s.imageBlendMode = m_imageBlendMode;
    s.imageBlendColor = m_imageBlendColor;
    s.masterAlpha = m_masterAlpha;
    s.antiAliasGamma = m_antiAliasGamma;
    s.fillColor = m_fillColor;
    s.lineColor = m_lineColor;
    s.fillGradient = m_fillGradient;
    s.lineGradient = m_lineGradient;
    s.lineCap = m_lineCap;
    s.lineJoin = m_lineJoin;
    s.fillGradientMatrix = m_fillGradientMatrix;
    s.lineGradientMatrix = m_lineGradientMatrix;
    s.fillGradientD1 = m_fillGradientD1;
    s.fillGradientD2 = m_fillGradientD2;
    s.lineGradientD1 = m_lineGradientD1;
    s.lineGradientD2 = m_lineGradientD2;
    s.fillGradientFocus = m_fillGradientFocus;
    s.lineGradientFocus = m_lineGradientFocus;
    s.fillGradientRepeat = m_fillGradientRepeat;
    s.lineGradientRepeat = m_lineGradientRepeat;
    s.textAngle = m_textAngle;
    s.textAlignX = m_textAlignX;
    s.textAlignY = m_textAlignY;
    s.textHints = m_textHints;
    s.fontHeight = m_fontHeight;
    s.imageFilter = m_imageFilter;
    s.imageResample = m_imageResample;
    s.lineWidth = m_lineWidth;
    s.evenOddFlag = m_evenOddFlag;
    s.transform = m_transform;
    s.path = m_path;  // Copies vertices
    s.pointRadius = m_pointRadius;
    s.hasFill = m_hasFill;
    s.hasStroke = m_hasStroke;
    s.strokeType = m_strokeType;
    s.fillType = m_fillType;
    s.fillGradientAdaptor = m_fillGradientAdaptor;
    s.lineGradientAdaptor = m_lineGradientAdaptor;
    s.imgFill = m_img_fill;
    s.imgFillExtend = m_img_fill_extend;
    // Pushed only once complete - the copy is taken here.
    m_stateStack.push_back(s);
}

void Agg2D::popState() {
    if (m_stateStack.empty()) return;
    Agg2DState s = m_stateStack.back();
    m_stateStack.pop_back();

    // Values which have derived state (the renderers' clip boxes, the
    // comp-op pixel formats, the stroker, the rasterizer) are restored through
    // their setters, so the derived state follows them.
    clipBox(s.clipBox.x1, s.clipBox.y1, s.clipBox.x2, s.clipBox.y2);
    blendMode(s.blendMode);
    lineCap(s.lineCap);
    lineJoin(s.lineJoin);
    lineWidth(s.lineWidth);
    fillEvenOdd(s.evenOddFlag);
    m_masterAlpha = s.masterAlpha;
    m_antiAliasGamma = s.antiAliasGamma;
    updateRasterizerGamma();
    Transformations tr;
    s.transform.store_to(tr.affineMatrix);
    transformations(tr); // also updates the approximation scales
    imageFilter(s.imageFilter); // recalculates the filter LUT

    m_imageBlendMode = s.imageBlendMode;
    m_imageBlendColor = s.imageBlendColor;
    m_fillColor = s.fillColor;
    m_lineColor = s.lineColor;
    m_fillGradient = s.fillGradient;
    m_lineGradient = s.lineGradient;
    m_fillGradientMatrix = s.fillGradientMatrix;
    m_lineGradientMatrix = s.lineGradientMatrix;
    m_fillGradientD1 = s.fillGradientD1;
    m_fillGradientD2 = s.fillGradientD2;
    m_lineGradientD1 = s.lineGradientD1;
    m_lineGradientD2 = s.lineGradientD2;
    m_fillGradientFocus = s.fillGradientFocus;
    m_lineGradientFocus = s.lineGradientFocus;
    m_fillGradientRepeat = s.fillGradientRepeat;
    m_lineGradientRepeat = s.lineGradientRepeat;
    m_fillGradientAdaptor = s.fillGradientAdaptor;
    m_lineGradientAdaptor = s.lineGradientAdaptor;
    m_textAngle = s.textAngle;
    m_textAlignX = s.textAlignX;
    m_textAlignY = s.textAlignY;
    m_textHints = s.textHints;
    m_fontHeight = s.fontHeight;
    m_imageResample = s.imageResample;
    m_path = std::move(s.path);
    m_pointRadius = s.pointRadius;
    m_hasFill = s.hasFill;
    m_hasStroke = s.hasStroke;
    m_strokeType = s.strokeType;
    m_fillType = s.fillType;
    m_img_fill = s.imgFill;
    m_img_fill_extend = s.imgFillExtend;
}


//------------------------------------------------------------------------
class Agg2DRenderer
{
public:
    //--------------------------------------------------------------------
    template<class BaseRenderer, class SolidRenderer>
    void static render(Agg2D& gr, BaseRenderer& renBase, SolidRenderer& renSolid, bool doFill)
    {
		// JME
		typedef agg::span_allocator<Agg2D::ColorType> span_allocator_type;

        if (doFill) {
            renSolid.color(gr.m_fillColor);
            agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, renSolid);
        }
        else {
            renSolid.color(gr.m_lineColor);
            agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, renSolid); 
        }

//if(doFill && gr.m_fillType == Agg2D::RTImage) {
//    gr.m_rasterizer.add_path(gr.m_pathTransform);  // Add path outline to rasterizer FIRST
//    
//    double parl[6];
//    gr.m_transform.store_to(parl);  // Screen transform for image coords
//    
//    gr.renderImage(gr.m_img_fill, 0, 0, gr.m_img_fill.width(), gr.m_img_fill.height(), parl);
//    return;
//}
    }


    //--------------------------------------------------------------------
    class SpanConvImageBlend
    {
    public:
        SpanConvImageBlend(Agg2D::BlendMode m, Agg2D::Color c) :
            m_mode(m), m_color(c)
        {}

        void convert(Agg2D::Color* span, int x, int y, unsigned len) const
        {
            unsigned l2;
            Agg2D::Color* s2;
            if(m_mode != Agg2D::BlendDst)
            {
                l2 = len;
                s2 = span;
                typedef agg::comp_op_adaptor_clip_to_dst_rgba_pre<Agg2D::Color, agg::order_rgba> OpType;
                do
                {
                    OpType::blend_pix(m_mode,
                                      (Agg2D::Color::value_type*)s2,
                                      m_color.r,
                                      m_color.g,
                                      m_color.b,
                                      Agg2D::Color::full_value(),
                                      agg::cover_full);
                    ++s2;
                }
                while(--l2);
            }
            if(!m_color.is_opaque())
            {
                l2 = len;
                s2 = span;
                do
                {
                    s2->r = Agg2D::Color::multiply(s2->r, m_color.a);
                    s2->g = Agg2D::Color::multiply(s2->g, m_color.a);
                    s2->b = Agg2D::Color::multiply(s2->b, m_color.a);
                    s2->a = Agg2D::Color::multiply(s2->a, m_color.a);
                    ++s2;
                }
                while(--l2);
            }
        }

    private:
        Agg2D::BlendMode m_mode;
        Agg2D::Color     m_color;
    };



    //--------------------------------------------------------------------
    template<class BaseRenderer, class SolidRenderer, class Rasterizer, class Scanline>
    void static render(Agg2D& gr, BaseRenderer& renBase, SolidRenderer& renSolid, Rasterizer& ras, Scanline& sl)
    {
        renSolid.color(gr.m_fillColor);
        agg::render_scanlines(ras, sl, renSolid);
    }


    //--------------------------------------------------------------------
    //! JME - this is where the bulk of the changes have taken place.
    template<class BaseRenderer, class Interpolator>
    static void renderImage(Agg2D& gr, const Agg2D::Image& img,
                            BaseRenderer& renBase, Interpolator& interpolator, Agg2D::ImageExtend extend)
    {
		//! JME - have not quite figured which part of this is not const-correct
		// hence the cast.
		Agg2D::Image& imgc = const_cast<Agg2D::Image&>(img);
		Agg2D::PixFormat img_pixf(imgc.renBuf);
		switch (extend) {
		case Agg2D::ExtendPad: // pixels beyond the edges are the edge pixels
			{
				agg::image_accessor_clone<Agg2D::PixFormat> source(img_pixf);
				renderImageFrom(gr, source, renBase, interpolator);
			}
			break;
		case Agg2D::ExtendTile:       renderImageWrap<agg::wrap_mode_repeat,  agg::wrap_mode_repeat>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendFlip:       renderImageWrap<agg::wrap_mode_reflect, agg::wrap_mode_reflect>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendPadXTileY:  renderImageWrap<wrap_mode_pad,     agg::wrap_mode_repeat>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendPadXFlipY:  renderImageWrap<wrap_mode_pad,     agg::wrap_mode_reflect>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendTileXPadY:  renderImageWrap<agg::wrap_mode_repeat,  wrap_mode_pad>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendTileXFlipY: renderImageWrap<agg::wrap_mode_repeat,  agg::wrap_mode_reflect>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendFlipXPadY:  renderImageWrap<agg::wrap_mode_reflect, wrap_mode_pad>(gr, img_pixf, renBase, interpolator); break;
		case Agg2D::ExtendFlipXTileY: renderImageWrap<agg::wrap_mode_reflect, agg::wrap_mode_repeat>(gr, img_pixf, renBase, interpolator); break;
		}
    }

    template<class WrapX, class WrapY, class BaseRenderer, class Interpolator>
    static void renderImageWrap(Agg2D& gr, Agg2D::PixFormat& img_pixf,
                                BaseRenderer& renBase, Interpolator& interpolator)
    {
        agg::image_accessor_wrap<Agg2D::PixFormat, WrapX, WrapY> source(img_pixf);
        renderImageFrom(gr, source, renBase, interpolator);
    }

    template<class BaseRenderer, class Interpolator, class img_source_type>
    static void renderImageFrom(Agg2D& gr, img_source_type& source,
                                BaseRenderer& renBase, Interpolator& interpolator)
    {
        SpanConvImageBlend blend(gr.m_imageBlendMode, gr.m_imageBlendColor);
        if (gr.m_imageFilter == Agg2D::NoFilter)
        {

			typedef agg::span_image_filter_rgba_nn<img_source_type,Interpolator> SpanGenType;
			typedef agg::span_converter<SpanGenType,SpanConvImageBlend> SpanConvType;
			typedef agg::renderer_scanline_aa<BaseRenderer,Agg2D::SpanAllocator,SpanGenType> RendererType;

			SpanGenType sg(source,interpolator);
			SpanConvType sc(sg, blend);
			RendererType ri(renBase,gr.m_allocator,sg);
			agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, ri);
        }
        else
        {
            bool resample = (gr.m_imageResample == Agg2D::ResampleAlways);
            if(gr.m_imageResample == Agg2D::ResampleOnZoomOut)
            {
                double sx, sy;
                interpolator.transformer().scaling_abs(&sx,&sy);
                if (sx > 1.125 || sy > 1.125)
                {
					resample = true;
                }
            }

            if (resample)
            {
                typedef agg::span_image_resample_rgba_affine<img_source_type> SpanGenType;
                typedef agg::span_converter<SpanGenType,SpanConvImageBlend> SpanConvType;
                typedef agg::renderer_scanline_aa<BaseRenderer,Agg2D::SpanAllocator,SpanGenType> RendererType;

                SpanGenType sg(source,interpolator,gr.m_imageFilterLut);
                SpanConvType sc(sg, blend);
                RendererType ri(renBase,gr.m_allocator,sg);
                agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, ri);
            }
            else
            {
				// this is the AGG2D default
                if (gr.m_imageFilter == Agg2D::Bilinear)
                {
                    typedef agg::span_image_filter_rgba_bilinear<img_source_type,Interpolator> SpanGenType;
                    typedef agg::span_converter<SpanGenType,SpanConvImageBlend> SpanConvType;
					typedef agg::renderer_scanline_aa<BaseRenderer,Agg2D::SpanAllocator,SpanGenType> RendererType;

					SpanGenType sg(source,interpolator);
					SpanConvType sc(sg, blend);
					RendererType ri(renBase,gr.m_allocator,sg);
					agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, ri);
                }
                else
                {
                    if(gr.m_imageFilterLut.diameter() == 2)
                    {
                        typedef agg::span_image_filter_rgba_2x2<img_source_type,Interpolator> SpanGenType;
                        typedef agg::span_converter<SpanGenType,SpanConvImageBlend> SpanConvType;
                        typedef agg::renderer_scanline_aa<BaseRenderer,Agg2D::SpanAllocator,SpanGenType> RendererType;

                        SpanGenType sg(source,interpolator,gr.m_imageFilterLut);
                        SpanConvType sc(sg,blend);
                        RendererType ri(renBase,gr.m_allocator,sg);
                        agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, ri);
                    }
                    else
                    {
                        typedef agg::span_image_filter_rgba<img_source_type,Interpolator> SpanGenType;
                        typedef agg::span_converter<SpanGenType,SpanConvImageBlend> SpanConvType;
						typedef agg::renderer_scanline_aa<BaseRenderer,Agg2D::SpanAllocator,SpanGenType> RendererType;
                        SpanGenType sg(source,interpolator,gr.m_imageFilterLut);
                        SpanConvType sc(sg, blend);
						RendererType ri(renBase,gr.m_allocator,sg);
                        agg::render_scanlines(gr.m_rasterizer, gr.m_scanline, ri);
                    }
                }
            }
        }
    }
};


//------------------------------------------------------------------------
void Agg2D::render(bool fillColor)
{
    if(m_blendMode == BlendAlpha)
    {
        Agg2DRenderer::render(*this, m_renBase, m_renSolid, fillColor);
    }
    else
    {
        Agg2DRenderer::render(*this, m_renBaseComp, m_renSolidComp, fillColor);
    }
}

//------------------------------------------------------------------------
// Used for glyph_data_gray8 type of font rendering.
void Agg2D::render(FontRasterizer& ras, FontScanline& sl)
{
    if(m_blendMode == BlendAlpha)
    {
        Agg2DRenderer::render(*this, m_renBase, m_renSolid, ras, sl);
    }
    else
    {
        Agg2DRenderer::render(*this, m_renBaseComp, m_renSolidComp, ras, sl);
    }
}

//------------------------------------------------------------------------
void Agg2D::renderImage(const Image& img, int x1, int y1, int x2, int y2,
                        const double* parl, ImageExtend extend)
{
    agg::trans_affine mtx((double)x1,
                          (double)y1,
                          (double)x2,
                          (double)y2,
                          parl);
    mtx *= m_transform;
    mtx.invert();

    m_rasterizer.reset();
    m_rasterizer.add_path(m_pathTransform);

    typedef agg::span_interpolator_linear<agg::trans_affine> Interpolator;
    Interpolator interpolator(mtx);

    if(m_blendMode == BlendAlpha)
    {
		// JME audit -
        Agg2DRenderer::renderImage(*this,img, m_renBasePre, interpolator, extend);
    }
    else
    {
        Agg2DRenderer::renderImage(*this,img, m_renBaseCompPre, interpolator, extend);
    }
}

//------------------------------------------------------------------------
struct Agg2DRasterizerGamma
{

    Agg2DRasterizerGamma(double alpha, double gamma) :
        m_alpha(alpha), m_gamma(gamma) {}

    double operator() (double x) const
    {
        return m_alpha(m_gamma(x));
    }
    agg::gamma_multiply m_alpha;
    agg::gamma_power    m_gamma;
};

//------------------------------------------------------------------------
void Agg2D::updateRasterizerGamma()
{
    m_rasterizer.gamma(Agg2DRasterizerGamma(m_masterAlpha, m_antiAliasGamma));
}

//------------------------------------------------------------------------
void Agg2D::blendImage(Image& img,
                       int imgX1, int imgY1, int imgX2, int imgY2,
                       double dstX, double dstY, unsigned alpha)
{
    worldToScreen(dstX, dstY);
    PixFormat pixF(img.renBuf);
    // JME
    //agg::rect r(imgX1, imgY1, imgX2, imgY2);
    Rect r(imgX1, imgY1, imgX2, imgY2);
    if(m_blendMode == BlendAlpha)
    {
        m_renBasePre.blend_from(pixF, &r, int(dstX)-imgX1, int(dstY)-imgY1, alpha);
    }
    else
    {
        m_renBaseCompPre.blend_from(pixF, &r, int(dstX)-imgX1, int(dstY)-imgY1, alpha);
    }
}


//------------------------------------------------------------------------
void Agg2D::blendImage(Image& img, double dstX, double dstY, unsigned alpha)
{
    worldToScreen(dstX, dstY);
    PixFormat pixF(img.renBuf);
    // NOTE: blended once - in the plain or in the comp-op renderer. It was
    // also blended unconditionally before this, so it came out twice.
    if(m_blendMode == BlendAlpha)
    {
        m_renBasePre.blend_from(pixF, 0, int(dstX), int(dstY), alpha);
    }
    else
    {
        m_renBaseCompPre.blend_from(pixF, 0, int(dstX), int(dstY), alpha);
    }
}


//------------------------------------------------------------------------
void Agg2D::copyImage(Image& img,
                      int imgX1, int imgY1, int imgX2, int imgY2,
                      double dstX, double dstY)
{
    worldToScreen(dstX, dstY);
    // JME
    //agg::rect r(imgX1, imgY1, imgX2, imgY2);
    Rect r(imgX1, imgY1, imgX2, imgY2);
    m_renBase.copy_from(img.renBuf, &r, int(dstX)-imgX1, int(dstY)-imgY1);
}

//------------------------------------------------------------------------
void Agg2D::copyImage(Image& img, double dstX, double dstY)
{
    worldToScreen(dstX, dstY);
    m_renBase.copy_from(img.renBuf, 0, int(dstX), int(dstY));
}

//------------------------------------------------------------------------
void Agg2D::Image::premultiply()
{
    PixFormat pixf(renBuf);
    pixf.premultiply();
}

//------------------------------------------------------------------------
void Agg2D::Image::demultiply()
{
    PixFormat pixf(renBuf);
    pixf.demultiply();
}

