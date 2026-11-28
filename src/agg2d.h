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
//	25 Jan 2007 - Ported to AGG 2.4 Jerry Evans (jerry@novadsp.com)
//  25 Jan 2026 - Enhanced for use with Rebol3 (Oldes)
//
//----------------------------------------------------------------------------

#ifndef AGG2D_INCLUDED
#define AGG2D_INCLUDED

// With this define uncommented you can use FreeType font engine
//#define AGG2D_USE_FREETYPE

// With this define uncommented you can use floating-point pixel format
//#define AGG2D_USE_FLOAT_FORMAT

#include "agg_basics.h"
#include "agg_trans_affine.h"
#include "agg_trans_viewport.h"
#include "agg_path_storage.h"
#include "agg_conv_stroke.h"
#include "agg_conv_transform.h"
#include "agg_conv_curve.h"
#include "agg_rendering_buffer.h"
#include "agg_renderer_base.h"
#include "agg_renderer_scanline.h"
#include "agg_span_gradient.h"
#include "agg_span_image_filter_rgba.h"
#include "agg_span_allocator.h"
#include "agg_span_converter.h"
#include "agg_span_interpolator_linear.h"
#include "agg_rasterizer_scanline_aa.h"
#include "agg_gamma_functions.h"
#include "agg_scanline_u.h"
#include "agg_bezier_arc.h"
#include "agg_rounded_rect.h"
#include "agg_font_cache_manager.h"
#include "agg_arrowhead.h"

#ifdef AGG2D_USE_FREETYPE
#include "agg_font_freetype.h"
#else
#include "agg_font_win32_tt.h"
#endif

#include "agg_pixfmt_rgba.h"
#include "agg_image_accessors.h"

#include <vector>
#include <math.h>

// An image wrap mode for AGG's image_accessor_wrap: beyond the edges are the
// edge pixels (as image_accessor_clone does, but for one axis).
class wrap_mode_pad
{
public:
    wrap_mode_pad() {}
    wrap_mode_pad(unsigned size) : m_last(size ? size - 1 : 0), m_value(0) {}
    AGG_INLINE unsigned operator() (int v)
    {
        return m_value = (v < 0) ? 0 : (unsigned(v) > m_last) ? m_last : unsigned(v);
    }
    AGG_INLINE unsigned operator++ ()
    {
        if (m_value < m_last) ++m_value;
        return m_value;
    }
private:
    unsigned m_last;
    unsigned m_value;
};

// Compositing modes which AGG does not have (as in Blend2D), numbered after
// AGG's own comp_op_e values.
enum Agg2DCompOpExtra
{
    comp_op_minus = agg::end_of_comp_op_e + 1, // +1: end_of_comp_op_e is BlendAlpha
    comp_op_modulate,
    comp_op_linear_burn,
    comp_op_linear_light,
    comp_op_pin_light,
    end_of_comp_op_extra
};

// The extra modes, on premultiplied colors. The result with the full source
// is mixed with the destination by the coverage, so the edges of the shapes
// are antialiased the same way whatever the mode is.
template<class ColorT, class Order>
struct comp_op_rgba_extra : agg::blender_base<ColorT, Order>
{
    typedef typename ColorT::value_type value_type;
    using agg::blender_base<ColorT, Order>::get;
    using agg::blender_base<ColorT, Order>::set;

    static AGG_INLINE double linear_light(double s, double d, double sa, double da)
    {
        // Dca.Sa + 2.Sca.Da - Sa.Da, kept in 0..Sa.Da
        double v = d * sa + 2 * s * da - sa * da;
        return agg::sd_min(agg::sd_max(v, 0.0), sa * da);
    }
    static AGG_INLINE double pin_light(double s, double d, double sa, double da)
    {
        return (2 * s <= sa) ? agg::sd_min(d * sa, 2 * s * da)
                             : agg::sd_max(d * sa, 2 * s * da - sa * da);
    }

    static AGG_INLINE void blend_pix(unsigned op, value_type* p,
        value_type r, value_type g, value_type b, value_type a, agg::cover_type cover)
    {
        agg::rgba s = get(r, g, b, a);
        if (cover == agg::cover_none || (s.a <= 0 && op != comp_op_modulate)) return;
        agg::rgba d = get(p);
        agg::rgba o;
        double sada = s.a * d.a;
        switch (op) {
        case comp_op_minus:        // Dca' = Dca - Sca, Da' = Sa + Da - Sa.Da
            o.a = s.a + d.a - sada;
            o.r = d.r - s.r;
            o.g = d.g - s.g;
            o.b = d.b - s.b;
            break;
        case comp_op_modulate:     // Dca' = Sca.Dca, Da' = Sa.Da
            o.a = sada;
            o.r = s.r * d.r;
            o.g = s.g * d.g;
            o.b = s.b * d.b;
            break;
        case comp_op_linear_burn:  // Dca' = Sca + Dca - Sa.Da, Da' = Sa + Da - Sa.Da
            o.a = s.a + d.a - sada;
            o.r = s.r + d.r - sada;
            o.g = s.g + d.g - sada;
            o.b = s.b + d.b - sada;
            break;
        case comp_op_linear_light:
        case comp_op_pin_light:    // f(Sca, Dca) + Sca.(1 - Da) + Dca.(1 - Sa)
            {
                double (*f)(double, double, double, double) =
                    (op == comp_op_pin_light) ? pin_light : linear_light;
                o.a = s.a + d.a - sada;
                o.r = f(s.r, d.r, s.a, d.a) + s.r * (1 - d.a) + d.r * (1 - s.a);
                o.g = f(s.g, d.g, s.a, d.a) + s.g * (1 - d.a) + d.g * (1 - s.a);
                o.b = f(s.b, d.b, s.a, d.a) + s.b * (1 - d.a) + d.b * (1 - s.a);
            }
            break;
        default:
            return;
        }
        agg::clip(o);
        if (cover < agg::cover_full) {
            double k = double(cover) / agg::cover_full;
            o.r = d.r + (o.r - d.r) * k;
            o.g = d.g + (o.g - d.g) * k;
            o.b = d.b + (o.b - d.b) * k;
            o.a = d.a + (o.a - d.a) * k;
        }
        set(p, o);
    }
};

// AGG's compositing adaptors, extended with the modes above.
template<class ColorT, class Order>
struct comp_op_adaptor_rgba_ext : agg::comp_op_adaptor_rgba<ColorT, Order>
{
    typedef typename ColorT::value_type value_type;
    static AGG_INLINE void blend_pix(unsigned op, value_type* p,
        value_type r, value_type g, value_type b, value_type a, agg::cover_type cover)
    {
        if (op < agg::end_of_comp_op_e)
            agg::comp_op_adaptor_rgba<ColorT, Order>::blend_pix(op, p, r, g, b, a, cover);
        else
            comp_op_rgba_extra<ColorT, Order>::blend_pix(op, p,
                ColorT::multiply(r, a), ColorT::multiply(g, a), ColorT::multiply(b, a), a, cover);
    }
};
template<class ColorT, class Order>
struct comp_op_adaptor_rgba_pre_ext : agg::comp_op_adaptor_rgba_pre<ColorT, Order>
{
    typedef typename ColorT::value_type value_type;
    static AGG_INLINE void blend_pix(unsigned op, value_type* p,
        value_type r, value_type g, value_type b, value_type a, agg::cover_type cover)
    {
        if (op < agg::end_of_comp_op_e)
            agg::comp_op_adaptor_rgba_pre<ColorT, Order>::blend_pix(op, p, r, g, b, a, cover);
        else
            comp_op_rgba_extra<ColorT, Order>::blend_pix(op, p, r, g, b, a, cover);
    }
};

// A conic gradient over the full turn (AGG's gradient_conic is mirrored: it
// goes from 0 to the end over a half turn, and back), repeated `repeat` times.
// It starts on the x axis of the gradient space and goes clockwise (with y
// pointing down), like in Blend2D.
class gradient_conic_turn
{
public:
    gradient_conic_turn(double repeat = 1.0) : m_k(repeat / (2.0 * agg::pi)) {}
    AGG_INLINE int calculate(int x, int y, int d) const
    {
        double t = atan2(double(y), double(x));
        if (t < 0) t += 2.0 * agg::pi;
        t *= m_k;
        t -= floor(t);
        return agg::iround(t * d);
    }
private:
    double m_k;
};

class Agg2D
{
#ifdef AGG2D_USE_FLOAT_FORMAT
    typedef agg::rgba32 ColorType;
#else
    typedef agg::rgba8  ColorType;
#endif
    typedef agg::order_bgra ComponentOrder; // Platform dependent!
    typedef agg::blender_rgba<ColorType, ComponentOrder>             Blender;
    typedef comp_op_adaptor_rgba_ext<ColorType, ComponentOrder>      BlenderComp;
    typedef agg::blender_rgba_pre<ColorType, ComponentOrder>         BlenderPre;
    typedef comp_op_adaptor_rgba_pre_ext<ColorType, ComponentOrder>  BlenderCompPre;

    typedef agg::pixfmt_alpha_blend_rgba<Blender, agg::rendering_buffer>         PixFormat;
    typedef agg::pixfmt_custom_blend_rgba<BlenderComp, agg::rendering_buffer>    PixFormatComp;
    typedef agg::pixfmt_alpha_blend_rgba<BlenderPre, agg::rendering_buffer>      PixFormatPre;
    typedef agg::pixfmt_custom_blend_rgba<BlenderCompPre, agg::rendering_buffer> PixFormatCompPre;

    typedef agg::renderer_base<PixFormat>        RendererBase;
    typedef agg::renderer_base<PixFormatComp>    RendererBaseComp;
    typedef agg::renderer_base<PixFormatPre>     RendererBasePre;
    typedef agg::renderer_base<PixFormatCompPre> RendererBaseCompPre;

    typedef agg::renderer_scanline_aa_solid<RendererBase>     RendererSolid;
    typedef agg::renderer_scanline_aa_solid<RendererBaseComp> RendererSolidComp;

    typedef agg::span_allocator<ColorType> SpanAllocator;
    typedef agg::pod_array<ColorType> GradientArray;

#ifdef AGG2D_USE_FREETYPE
    typedef agg::font_engine_freetype_int32       FontEngine;
#else
    typedef agg::font_engine_win32_tt_int32       FontEngine;
#endif
    typedef agg::font_cache_manager<FontEngine>   FontCacheManager;
    typedef FontCacheManager::gray8_adaptor_type  FontRasterizer;
    typedef FontCacheManager::gray8_scanline_type FontScanline;

    typedef agg::conv_curve<agg::path_storage>    ConvCurve;
    typedef agg::conv_stroke<ConvCurve>           ConvStroke;
    typedef agg::conv_transform<ConvCurve>        PathTransform;
    typedef agg::conv_transform<ConvStroke>       StrokeTransform;

public:
    friend class Agg2DRenderer;

    // The "user" color type: 8-bit values which are used as they are.
    // NOTE: this used to be srgba8, so every color was converted from sRGB to
    // linear on its way to the renderer, changing 73 of the 256 levels of
    // each channel. Rebol images hold the values the user gave, and the
    // renderer blends them as they are, so there is nothing to convert.
    typedef agg::rgba8        Color;
    // The color type and the array of the gradient lookup tables. A ramp
    // built directly in these is used as it is, with no conversion.
    typedef ColorType         GradientColor;
    typedef GradientArray     GradientRamp;
    typedef agg::rect_i       Rect;
    typedef agg::rect_d       RectD;
    typedef agg::trans_affine Affine;

    enum LineJoin
    {
        JoinMiter = agg::miter_join,
        JoinRound = agg::round_join,
        JoinBevel = agg::bevel_join,
        JoinMiterRevert = agg::miter_join_revert,
        JoinMiterRound  = agg::miter_join_round
    };

    enum LineCap
    {
        CapButt   = agg::butt_cap,
        CapSquare = agg::square_cap,
        CapRound  = agg::round_cap,
        CapRoundIn = agg::round_revert_cap,
        CapTriangle =  agg::triangle_cap,
        CapTriangleIn = agg::triangle_revert_cap,
    };

    enum TextAlignment
    {
        AlignLeft,
        AlignRight,
        AlignCenter,
        AlignTop = AlignRight,
        AlignBottom = AlignLeft
    };

    enum ArcType
    {
        ArcOpen,
        ArcPie,
        ArcChord
    };


    enum DrawPathFlag
    {
        FillOnly,
        StrokeOnly,
        FillAndStroke,
        FillWithLineColor
    };

    enum DrawFlags
    {
        FillFlag = 1,
        StrokeFlag = 2,
        FillAndStrokeFlag = 3
    };

    enum ViewportOption
    {
        Anisotropic,
        XMinYMin,
        XMidYMin,
        XMaxYMin,
        XMinYMid,
        XMidYMid,
        XMaxYMid,
        XMinYMax,
        XMidYMax,
        XMaxYMax
    };

    enum RenderType
    {
        RTNone,
        RTColor,
        RTImage,
        RTGradientLinear,
        RTGradientRadial,
        RTGradientConic
    };

    enum AdaptorType
    {
        AdaptorPad,
        AdaptorRepeat,
        AdaptorReflect
    };

    struct Transformations
    {
        double affineMatrix[6];
    };


    struct Image
    {
        agg::rendering_buffer renBuf;

        Image() {}
        Image(unsigned char* buf, unsigned width, unsigned height, int stride) :
            renBuf(buf, width, height, stride) {}
        void attach(unsigned char* buf, unsigned width, unsigned height, int stride)
        {
            renBuf.attach(buf, width, height, stride);
        }
        int width()  const { return renBuf.width(); }
        int height() const { return renBuf.height(); }
        void premultiply();
        void demultiply();
    };

    struct GradientLookup {
        GradientArray& colors;
        GradientLookup(GradientArray& c) : colors(c) {}
        ColorType operator[](unsigned v) const {
            return colors[v];
        }
        unsigned size() { return colors.size(); }
    };


    enum ImageFilter
    {
        NoFilter,
        Bilinear,
        Hanning,
        Hermite,
        Quadric,
        Bicubic,
        Catrom,
        Spline16,
        Spline36,
        Blackman144
    };

    enum ImageResample
    {
        NoResample,
        ResampleAlways,
        ResampleOnZoomOut
    };

    enum FontCacheType
    {
        RasterFontCache,
        VectorFontCache
    };

    enum BlendMode
    {
        BlendAlpha      = agg::end_of_comp_op_e,
        BlendClear      = agg::comp_op_clear,
        BlendSrc        = agg::comp_op_src,
        BlendDst        = agg::comp_op_dst,
        BlendSrcOver    = agg::comp_op_src_over,
        BlendDstOver    = agg::comp_op_dst_over,
        BlendSrcIn      = agg::comp_op_src_in,
        BlendDstIn      = agg::comp_op_dst_in,
        BlendSrcOut     = agg::comp_op_src_out,
        BlendDstOut     = agg::comp_op_dst_out,
        BlendSrcAtop    = agg::comp_op_src_atop,
        BlendDstAtop    = agg::comp_op_dst_atop,
        BlendXor        = agg::comp_op_xor,
        BlendAdd        = agg::comp_op_plus,
        BlendMultiply   = agg::comp_op_multiply,
        BlendScreen     = agg::comp_op_screen,
        BlendOverlay    = agg::comp_op_overlay,
        BlendDarken     = agg::comp_op_darken,
        BlendLighten    = agg::comp_op_lighten,
        BlendColorDodge = agg::comp_op_color_dodge,
        BlendColorBurn  = agg::comp_op_color_burn,
        BlendHardLight  = agg::comp_op_hard_light,
        BlendSoftLight  = agg::comp_op_soft_light,
        BlendDifference = agg::comp_op_difference,
        BlendExclusion  = agg::comp_op_exclusion,
        BlendMinus      = comp_op_minus,
        BlendModulate   = comp_op_modulate,
        BlendLinearBurn = comp_op_linear_burn,
        BlendLinearLight= comp_op_linear_light,
        BlendPinLight   = comp_op_pin_light,
    };

    // What is beyond the edges of an image fill, in the order of Blend2D's
    // BLExtendMode: the edge pixels (pad), the image repeated (tile) or
    // mirrored (flip), or a different mode for each axis.
    enum ImageExtend
    {
        ExtendPad,
        ExtendTile,
        ExtendFlip,
        ExtendPadXTileY,
        ExtendPadXFlipY,
        ExtendTileXPadY,
        ExtendTileXFlipY,
        ExtendFlipXPadY,
        ExtendFlipXTileY
    };

    enum Direction
    {
        CW, CCW
    };

    struct Agg2DState
    {
        RectD clipBox;
        BlendMode blendMode, imageBlendMode;
        Color imageBlendColor;
        double masterAlpha, antiAliasGamma;
        Color fillColor, lineColor;
        GradientArray fillGradient, lineGradient;
        LineCap lineCap;
        LineJoin lineJoin;
        agg::trans_affine fillGradientMatrix, lineGradientMatrix;
        double fillGradientD1, fillGradientD2, lineGradientD1, lineGradientD2;
        agg::point_d fillGradientFocus, lineGradientFocus;
        double fillGradientRepeat, lineGradientRepeat;
        double textAngle, fontHeight;
        TextAlignment textAlignX, textAlignY;
        bool textHints, evenOddFlag;
        ImageFilter imageFilter;
        ImageResample imageResample;
        double lineWidth;
        agg::trans_affine transform;
        agg::path_storage path;
        agg::point_d pointRadius;
        bool hasFill, hasStroke;
        RenderType strokeType, fillType;
        AdaptorType fillGradientAdaptor, lineGradientAdaptor;
        Image imgFill;
        ImageExtend imgFillExtend;
    };


    ~Agg2D();
    Agg2D();

    // Setup
    //-----------------------
    void  attach(unsigned char* buf, unsigned width, unsigned height, int stride);
    void  attach(Image& img);

    void  clipBox(double x1, double y1, double x2, double y2);
    RectD clipBox() const;
    void  resetClipBox(); // the whole attached image

    void  clearAll(Color c);
    void  clearAll(unsigned r, unsigned g, unsigned b, unsigned a = 255);

    void fillAll();

    void  clearClipBox(Color c);
    void  clearClipBox(unsigned r, unsigned g, unsigned b, unsigned a = 255);

    // Conversions
    //-----------------------
    void   worldToScreen(double& x, double& y) const;
    void   screenToWorld(double& x, double& y) const;
    double worldToScreen(double scalar) const;
    double screenToWorld(double scalar) const;
    void   alignPoint(double& x, double& y) const;
    bool   inBox(double worldX, double worldY) const;

    // General Attributes
    //-----------------------
    void blendMode(BlendMode m);
    BlendMode blendMode() const;

    void imageBlendMode(BlendMode m);
    BlendMode imageBlendMode() const;

    void imageBlendColor(Color c);
    void imageBlendColor(unsigned r, unsigned g, unsigned b, unsigned a = 255);
    Color imageBlendColor() const;

    void masterAlpha(double a);
    double masterAlpha() const;

    void antiAliasGamma(double g);
    double antiAliasGamma() const;

    void fillColor(bool hasFill);
    void fillColor(Color c);
    void fillColor(unsigned r, unsigned g, unsigned b, unsigned a = 255);
    void noFill();

    void lineColor(bool hasStroke);
    void lineColor(Color c);
    void lineColor(unsigned r, unsigned g, unsigned b, unsigned a = 255);
    void noLine();

    Color fillColor() const;
    Color lineColor() const;

    void fillGradient(const GradientRamp& ga);
    void lineGradient(const GradientRamp& ga);

    void fillGradientAdaptor(AdaptorType type);
    void lineGradientAdaptor(AdaptorType type);

    // Radial: center (x, y), radius `a`, and the focal point's offset from
    // the center (fdx, fdy). Linear: from (x, y) to (a, b). Conic: center
    // (x, y), the start angle `a` (in radians) and the repeat count `b`.
    void fillGradient(RenderType type, double x, double y, double a=0, double b=0, double fdx=0, double fdy=0);
    void lineGradient(RenderType type, double x, double y, double a=0, double b=0, double fdx=0, double fdy=0);

    void fillImage(unsigned char* buf, int width, int height, int stride, ImageExtend extend = ExtendTile);

    void lineWidth(double w);
    double lineWidth(double w) const;

    void lineCap(LineCap cap);
    LineCap lineCap() const;

    void lineJoin(LineJoin join);
    LineJoin lineJoin() const;

    void fillEvenOdd(bool evenOddFlag);
    bool fillEvenOdd() const;

    void pointSize(double w, double h);

    void arrow(Color c, int head, int tail);


    // Transformations
    //-----------------------
    Transformations transformations() const;
    void transformations(const Transformations& tr);
    void resetTransformations();
    void invertTransformations();
    void affine(const Affine& tr);
    void affine(const Transformations& tr);
    void transform(double ctrX, double ctrY, double rot, double sclX ,double sclY, double trX, double trY);
    void rotate(double angle);
    void scale(double sx, double sy);
    void skew(double sx, double sy);
    void translate(double x, double y);
    void pre_rotate(double angle);
    void pre_scale(double sx, double sy);
    void pre_skew(double sx, double sy);
    void pre_translate(double x, double y);
    void parallelogram(double x1, double y1, double x2, double y2, const double* para);
    void viewport(double worldX1,  double worldY1,  double worldX2,  double worldY2,
                  double screenX1, double screenY1, double screenX2, double screenY2,
                  ViewportOption opt=XMidYMid);

    // Basic Shapes
    //-----------------------
    void line(double x1, double y1, double x2, double y2);
    void point(double x1, double y1);
    void triangle(double x1, double y1, double x2, double y2, double x3, double y3);
    void rectangle(double x1, double y1, double x2, double y2);
    void roundedRect(double x1, double y1, double x2, double y2, double r);
    void roundedRect(double x1, double y1, double x2, double y2, double rx, double ry);
    void roundedRect(double x1, double y1, double x2, double y2,
                     double rxBottom, double ryBottom,
                     double rxTop,    double ryTop);
    void ellipse(double cx, double cy, double rx, double ry);
    void arc(double cx, double cy, double rx, double ry, double start, double sweep, ArcType type = ArcOpen);
    void star(double cx, double cy, double r1, double r2, double startAngle, int numRays);
    void curve(double x1, double y1, double x2, double y2, double x3, double y3);
    void curve(double x1, double y1, double x2, double y2, double x3, double y3, double x4, double y4);
    void polygon(double* xy, int numPoints);
    void polyline(double* xy, int numPoints);
    void path(agg::path_storage *path);


    // Text
    //-----------------------
    void   flipText(bool flip);
    // Returns false when the font cannot be loaded; there is no font then.
    // From font data in memory (FreeType only), which must stay alive while
    // the face is in use; the key names the face in the engine's cache.
    bool   fontMemory(const char* key, const unsigned char* data, long size,
                      double height, FontCacheType ch = RasterFontCache);
    bool   font(const char* fileName, double height,
                bool bold = false,
                bool italic = false,
                FontCacheType ch = RasterFontCache,
                double angle = 0.0);
    bool   hasFont() const { return m_hasFont; }
    double fontHeight() const;
    void   fontHeight(double height);
    void   textAlignment(TextAlignment alignX, TextAlignment alignY);
    bool   textHints() const;
    void   textHints(bool hints);
    double textWidth(const char* str);
    // `vectorial`: the glyphs are drawn like any shape (filled when the fill
    // is on, stroked when the pen is on); else only filled, with the current
    // fill even when the filling is off.
    void   text(double x, double y, const char* str, bool roundOff=false, double dx=0.0, double dy=0.0, bool vectorial=false);

    // Path commands
    //-----------------------
    void resetPath();

    void moveTo(double x, double y);
    void moveRel(double dx, double dy);

    void lineTo(double x, double y);
    void lineRel(double dx, double dy);

    void horLineTo(double x);
    void horLineRel(double dx);

    void verLineTo(double y);
    void verLineRel(double dy);

    void arcTo(double rx, double ry,
               double angle,
               bool largeArcFlag,
               bool sweepFlag,
               double x, double y);

    void arcRel(double rx, double ry,
                double angle,
                bool largeArcFlag,
                bool sweepFlag,
                double dx, double dy);

    void quadricCurveTo(double xCtrl, double yCtrl,
                         double xTo,   double yTo);
    void quadricCurveRel(double dxCtrl, double dyCtrl,
                         double dxTo,   double dyTo);
    void quadricCurveTo(double xTo, double yTo);
    void quadricCurveRel(double dxTo, double dyTo);

    void cubicCurveTo(double xCtrl1, double yCtrl1,
                      double xCtrl2, double yCtrl2,
                      double xTo,    double yTo);

    void cubicCurveRel(double dxCtrl1, double dyCtrl1,
                       double dxCtrl2, double dyCtrl2,
                       double dxTo,    double dyTo);

    void cubicCurveTo(double xCtrl2, double yCtrl2,
                      double xTo,    double yTo);

    void cubicCurveRel(double xCtrl2, double yCtrl2,
                       double xTo,    double yTo);

    void addEllipse(double cx, double cy, double rx, double ry, Direction dir);
    void closePolygon();

    void drawPath(DrawPathFlag flag = FillAndStroke);
    void drawPath(int flags = FillFlag | StrokeFlag);
    void drawPathNoTransform(DrawPathFlag flag = FillAndStroke);

    template<class GradientFunctionType>
    void drawGradient(GradientFunctionType& gradientFunction, bool asFill=true);


    // Image Transformations
    //-----------------------
    void imageFilter(ImageFilter f);
    ImageFilter imageFilter() const;

    void imageResample(ImageResample f);
    ImageResample imageResample() const;

    void transformImage(const Image& img,
                           int imgX1,    int imgY1,    int imgX2,    int imgY2,
                        double dstX1, double dstY1, double dstX2, double dstY2);

    void transformImage(const Image& img,
                        double dstX1, double dstY1, double dstX2, double dstY2);

    void transformImage(const Image& img,
                        int imgX1, int imgY1, int imgX2, int imgY2,
                        const double* parallelogram);

    void transformImage(const Image& img, const double* parallelogram);
    // The image bent along each subpath of the path (in user units), and
    // stretched to its length: its width along the path, its height across.
    void imageAlongPath(const Image& img, agg::path_storage& path);


    void transformImagePath(const Image& img,
                               int imgX1,    int imgY1,    int imgX2,    int imgY2,
                            double dstX1, double dstY1, double dstX2, double dstY2);

    void transformImagePath(const Image& img,
                            double dstX1, double dstY1, double dstX2, double dstY2);

    void transformImagePath(const Image& img,
                            int imgX1, int imgY1, int imgX2, int imgY2,
                            const double* parallelogram);

    void transformImagePath(const Image& img, const double* parallelogram);


    // Image Blending (no transformations available)
    void blendImage(Image& img,
                    int imgX1, int imgY1, int imgX2, int imgY2,
                    double dstX, double dstY, unsigned alpha=255);
    void blendImage(Image& img, double dstX, double dstY, unsigned alpha=255);


    // Copy image directly, together with alpha-channel
    void copyImage(Image& img,
                   int imgX1, int imgY1, int imgX2, int imgY2,
                   double dstX, double dstY);
    void copyImage(Image& img, double dstX, double dstY);


    // Auxiliary
    //-----------------------
    static double pi() { return agg::pi; }
    static double deg2Rad(double v) { return v * agg::pi / 180.0; }
    static double rad2Deg(double v) { return v * 180.0 / agg::pi; }

    // Stack
    void pushState();
    void popState();

private:
    void render(bool fillColor);
    void gradientSetup(RenderType type, double x, double y, double a, double b,
                       double fdx, double fdy, agg::trans_affine& mtx,
                       double& d1, double& d2, agg::point_d& focus, double& repeat) const;
    void render(FontRasterizer& ras, FontScanline& sl);

    void addLine(double x1, double y1, double x2, double y2);
    void updateRasterizerGamma();
    // `extend`: what is beyond the edges of the image (a blit extends the
    // edge pixels; an image fill is repeated by default).
    void renderImage(const Image& img, int x1, int y1, int x2, int y2, const double* parl, ImageExtend extend=ExtendPad);

    agg::rendering_buffer           m_rbuf;
    agg::rendering_buffer           m_rbuf_fill;
    Image                           m_img_fill;
    ImageExtend                     m_img_fill_extend;
    PixFormat                       m_pixFormat;
    PixFormatComp                   m_pixFormatComp;
    PixFormatPre                    m_pixFormatPre;
    PixFormatCompPre                m_pixFormatCompPre;
    RendererBase                    m_renBase;
    RendererBaseComp                m_renBaseComp;
    RendererBasePre                 m_renBasePre;
    RendererBaseCompPre             m_renBaseCompPre;
    RendererSolid                   m_renSolid;
    RendererSolidComp               m_renSolidComp;

    SpanAllocator                   m_allocator;
    RectD                           m_clipBox;

    BlendMode                       m_blendMode;
    BlendMode                       m_imageBlendMode;
    Color                           m_imageBlendColor;

    agg::scanline_u8                m_scanline;
    agg::rasterizer_scanline_aa<>   m_rasterizer;

    double                          m_masterAlpha;
    double                          m_antiAliasGamma;

    bool                            m_hasStroke;
    bool                            m_hasFill;
    RenderType                      m_strokeType;
    RenderType                      m_fillType;

    Color                           m_fillColor;
    Color                           m_lineColor;

    LineCap                         m_lineCap;
    LineJoin                        m_lineJoin;

    Color                           m_arrow_color;
    int                             m_arrow_head;
    int                             m_arrow_tail;

    // Gradient related...
    GradientArray                   m_fillGradient;        // 256 colors
    GradientArray                   m_lineGradient;
    AdaptorType                     m_fillGradientAdaptor; // pad/repeat/reflect
    AdaptorType                     m_lineGradientAdaptor;
    agg::trans_affine               m_fillGradientMatrix;
    agg::trans_affine               m_lineGradientMatrix;
    double                          m_fillGradientD1;
    double                          m_lineGradientD1;
    double                          m_fillGradientD2;
    double                          m_lineGradientD2;
    agg::point_d                    m_fillGradientFocus;   // radial focal point, in the gradient's space
    agg::point_d                    m_lineGradientFocus;
    double                          m_fillGradientRepeat;  // conic repeat count
    double                          m_lineGradientRepeat;

    double                          m_textAngle;
    TextAlignment                   m_textAlignX;
    TextAlignment                   m_textAlignY;
    bool                            m_textHints;
    double                          m_fontHeight;
    double                          m_fontAscent;
    double                          m_fontDescent;
    FontCacheType                   m_fontCacheType;
    bool                            m_hasFont;   // the last `font` was loaded

    ImageFilter                     m_imageFilter;
    ImageResample                   m_imageResample;
    agg::image_filter_lut           m_imageFilterLut;

    agg::span_interpolator_linear<> m_fillGradientInterpolator;
    agg::span_interpolator_linear<> m_lineGradientInterpolator;

    agg::gradient_x                 m_linearGradientFunction;
    agg::gradient_circle            m_radialGradientFunction;
    agg::gradient_conic             m_conicGradientFunction;

    double                          m_lineWidth;
    bool                            m_evenOddFlag;

    agg::point_d                    m_pointRadius;

    agg::path_storage               m_path;
    agg::trans_affine               m_transform;

    ConvCurve                       m_convCurve;
    ConvStroke                      m_convStroke;

    PathTransform                   m_pathTransform;
    StrokeTransform                 m_strokeTransform;

#ifndef AGG2D_USE_FREETYPE
    HDC                             m_fontDC;
#endif
    FontEngine                      m_fontEngine;
    FontCacheManager                m_fontCacheManager;

    std::vector<Agg2DState>         m_stateStack;
};


inline bool operator == (const Agg2D::Color& c1, const Agg2D::Color& c2)
{
   return c1.r == c2.r && c1.g == c2.g && c1.b == c2.b && c1.a == c2.a;
}

inline bool operator != (const Agg2D::Color& c1, const Agg2D::Color& c2)
{
   return !(c1 == c2);
}


#endif


