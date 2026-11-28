//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// SPDX-License-Identifier: MIT
// =============================================================================
// Rebol/AGG extension commands
// =============================================================================

#include "agg-commands.h"
#include <algorithm>  // For std::sort, std::min, std::max

#define GRADIENT_COLORS 1024 // number of entries in a gradient color ramp

struct Stop {
    Agg2D::GradientColor color;
    double offset;
};

template<class Array>
static int fill_color_array_multistop(Array& array, REBSER* block, REBCNT* p_index) {
    RXIARG  arg[2];
    REBCNT  type;
    REBCNT& index = *p_index;
    std::vector<Stop> stops;
    Agg2D::GradientColor color1, color2;
    unsigned idx = index;
    unsigned size = array.size();
    unsigned start, end, len = 0;
    Stop st;

    // First try, if the array is just from tuples...
    for(idx = index; RXT_TUPLE == RL_GET_VALUE(block, idx, &arg[0]) ;idx++){}

    len = idx - index;
    debug_print("%u %u num tuples: %u\n", idx, index, len);
    
    if (len == 0) return false; // the block must start with tuple!
    if (len > 1) {
        // expect data in format [tuple1 tuple2 ... tupleN]
        stops.reserve(len);
        double increment = 1.0 / (double)(len - 1);
        double offset = 0.0;
        debug_print("increment: %lf\n", increment);
        for(;;){
            type = RL_GET_VALUE(block, index, &arg[0]);
            if (type != RXT_TUPLE) break;
            st.color = ARG_COLOR(0);
            st.offset = offset;
            offset += increment;
            stops.push_back(st);
            index++;
        }
    } else {
        // expect data with offsets: [tuple1 offset1 tuple2 offset2 ...]
        stops.reserve(len / 2);
        for(;;){
            type = RL_GET_VALUE(block, index, &arg[0]);
            if (type != RXT_TUPLE) break;
            st.color = ARG_COLOR(0);
            type = RL_GET_VALUE(block, index+1, &arg[1]);
            if (!TYPE_IS_NUMBER) {
                // The last missing number may be interpreted like 1.0
                st.offset = 1.0;
                stops.push_back(st);
                break;
            }

            st.offset = ARG_NUMBER(1);
            debug_print("color offs: %lf\n", st.offset);
            stops.push_back(st);
            index += 2;
        }
    }

    if (stops.size() < 2) {
        // In case that there is just one color, add a transparent one
        st.color = agg::rgba8(255,255,255,0);
        st.offset = 1.0;
        stops.push_back(st);    
        // This code may be use to clear the array completely:
        //while(idx < array.size()) array[idx++] = agg::rgba8(255,255,255,0);
    } else {
        // Sort stops according offsets.
        std::sort(stops.begin(), stops.end(), [](const Stop& a, const Stop& b) {
            return a.offset < b.offset;
        });
    }
    // Validate edge offsets.
    stops[0].offset = std::max(0.0, stops[0].offset);
    stops.back().offset = std::min(1.0, stops.back().offset);

    debug_print("array size:%u\n", array.size());
    // Populate array:
    start = static_cast<unsigned>(size * stops[0].offset);
    idx = 0;
    while(idx < start) array[idx++] = stops[0].color;
    for(size_t s = 0; s < stops.size() - 1 && idx < size; ++s) {
        start = static_cast<unsigned>(size * stops[s].offset);
        end = static_cast<unsigned>(size * stops[s+1].offset);
        unsigned len = end - start;
        if (len <= 0) continue;
        double k = 1.0 / len;
        color1 = stops[s].color;
        color2 = stops[s+1].color;
        // The segments are contiguous, so `idx` is `start + j` here.
        for(unsigned j = 0; j < len; ++j) {
            array[idx++] = color1.gradient(color2, double(j) * k);
        }
    }
    // Use the last color to fill the rest if needed.
    while(idx < array.size()) array[idx++] = stops.back().color;
    trace("array done");
    return true;
}


//== keyword arguments ========================================================
// Each table lists the keywords valid at one position (see agg_fetch_keyword).

static const AGG_KEYWORD kw_line_cap[] = {
    {W_AGG_ARG_BUTT,        Agg2D::CapButt},
    {W_AGG_ARG_SQUARE,      Agg2D::CapSquare},
    {W_AGG_ARG_ROUND,       Agg2D::CapRound},
    {W_AGG_ARG_ROUND_IN,    Agg2D::CapRoundIn},
    {W_AGG_ARG_TRIANGLE,    Agg2D::CapTriangle},
    {W_AGG_ARG_TRIANGLE_IN, Agg2D::CapTriangleIn},
    {0, 0}
};
static const AGG_KEYWORD kw_line_join[] = {
    {W_AGG_ARG_MITER,        Agg2D::JoinMiter},
    {W_AGG_ARG_BEVEL,        Agg2D::JoinBevel},
    {W_AGG_ARG_ROUND,        Agg2D::JoinRound},
    {W_AGG_ARG_MITER_ROUND,  Agg2D::JoinMiterRound},
    {W_AGG_ARG_MITER_REVERT, Agg2D::JoinMiterRevert},
    {0, 0}
};
// `miter bevel` and `miter round`: what a miter beyond the limit becomes
// (as in Blend2D); a plain miter is clipped at the limit
static const AGG_KEYWORD kw_miter_fallback[] = {
    {W_AGG_ARG_BEVEL, Agg2D::JoinMiterRevert},
    {W_AGG_ARG_ROUND, Agg2D::JoinMiterRound},
    {0, 0}
};
static const AGG_KEYWORD kw_blend[] = {
    {W_AGG_ARG_CLEAR,            Agg2D::BlendClear},
    {W_AGG_ARG_SOURCE_COPY,      Agg2D::BlendSrc},
    {W_AGG_ARG_DESTINATION_COPY, Agg2D::BlendDst},
    {W_AGG_ARG_SOURCE_OVER,      Agg2D::BlendSrcOver},
    {W_AGG_ARG_DESTINATION_OVER, Agg2D::BlendDstOver},
    {W_AGG_ARG_SOURCE_IN,        Agg2D::BlendSrcIn},
    {W_AGG_ARG_DESTINATION_IN,   Agg2D::BlendDstIn},
    {W_AGG_ARG_SOURCE_OUT,       Agg2D::BlendSrcOut},
    {W_AGG_ARG_DESTINATION_OUT,  Agg2D::BlendDstOut},
    {W_AGG_ARG_SOURCE_ATOP,      Agg2D::BlendSrcAtop},
    {W_AGG_ARG_DESTINATION_ATOP, Agg2D::BlendDstAtop},
    {W_AGG_ARG_XOR,              Agg2D::BlendXor},
    {W_AGG_ARG_PLUS,             Agg2D::BlendAdd},   // as in Blend2D
    {W_AGG_ARG_ADD,              Agg2D::BlendAdd},
    {W_AGG_ARG_MINUS,            Agg2D::BlendMinus},
    {W_AGG_ARG_MODULATE,         Agg2D::BlendModulate},
    {W_AGG_ARG_MULTIPLY,         Agg2D::BlendMultiply},
    {W_AGG_ARG_SCREEN,           Agg2D::BlendScreen},
    {W_AGG_ARG_OVERLAY,          Agg2D::BlendOverlay},
    {W_AGG_ARG_DARKEN,           Agg2D::BlendDarken},
    {W_AGG_ARG_LIGHTEN,          Agg2D::BlendLighten},
    {W_AGG_ARG_COLOR_DODGE,      Agg2D::BlendColorDodge},
    {W_AGG_ARG_COLOR_BURN,       Agg2D::BlendColorBurn},
    {W_AGG_ARG_LINEAR_BURN,      Agg2D::BlendLinearBurn},
    {W_AGG_ARG_LINEAR_LIGHT,     Agg2D::BlendLinearLight},
    {W_AGG_ARG_PIN_LIGHT,        Agg2D::BlendPinLight},
    {W_AGG_ARG_HARD_LIGHT,       Agg2D::BlendHardLight},
    {W_AGG_ARG_SOFT_LIGHT,       Agg2D::BlendSoftLight},
    {W_AGG_ARG_DIFFERENCE,       Agg2D::BlendDifference},
    {W_AGG_ARG_EXCLUSION,        Agg2D::BlendExclusion},
    {0, 0}
};
static const AGG_KEYWORD kw_gradient[] = {
    {W_AGG_ARG_LINEAR, Agg2D::RTGradientLinear},
    {W_AGG_ARG_RADIAL, Agg2D::RTGradientRadial},
    {W_AGG_ARG_CONIC,  Agg2D::RTGradientConic},
    {0, 0}
};
static const AGG_KEYWORD kw_spread[] = {
    {W_AGG_ARG_PAD,     Agg2D::AdaptorPad},
    {W_AGG_ARG_REPEAT,  Agg2D::AdaptorRepeat},
    {W_AGG_ARG_REFLECT, Agg2D::AdaptorReflect},
    {0, 0}
};
// Beyond the edges of an image fill (as in Blend2D)
static const AGG_KEYWORD kw_extend[] = {
    {W_AGG_ARG_PAD,           Agg2D::ExtendPad},
    {W_AGG_ARG_TILE,          Agg2D::ExtendTile},
    {W_AGG_ARG_FLIP,          Agg2D::ExtendFlip},
    {W_AGG_ARG_TILE_Y,        Agg2D::ExtendPadXTileY},
    {W_AGG_ARG_FLIP_Y,        Agg2D::ExtendPadXFlipY},
    {W_AGG_ARG_TILE_X,        Agg2D::ExtendTileXPadY},
    {W_AGG_ARG_TILE_X_FLIP_Y, Agg2D::ExtendTileXFlipY},
    {W_AGG_ARG_FLIP_X,        Agg2D::ExtendFlipXPadY},
    {W_AGG_ARG_FLIP_X_TILE_Y, Agg2D::ExtendFlipXTileY},
    {0, 0}
};
static const AGG_KEYWORD kw_brush[] = {
    {W_AGG_ARG_ALIGN,   1},
    {W_AGG_ARG_STRETCH, 2},
    {0, 0}
};
static const AGG_KEYWORD kw_text[] = {
    {W_AGG_ARG_VECTORIAL, 1},
    {0, 0}
};
static const AGG_KEYWORD kw_arc[] = {
    {W_AGG_ARG_OPEN,   Agg2D::ArcOpen},
    {W_AGG_ARG_PIE,    Agg2D::ArcPie},
    {W_AGG_ARG_CLOSED, Agg2D::ArcPie},
    {W_AGG_ARG_CHORD,  Agg2D::ArcChord},
    {0, 0}
};

// The rest of `fill <gradient-type> ...` (or `pen ...`, when `line` is set):
// [spread] (block! | colors...) start [end-point | [focal-point] radius]
static bool process_gradient(Agg2D *gc, REBSER *cmds, REBCNT &index, int kind, bool line) {
    RXIARG arg[2];
    REBCNT type;
    int spread;

    if (agg_fetch_keyword(cmds, &index, kw_spread, &spread)) {
        if (line) gc->lineGradientAdaptor((Agg2D::AdaptorType)spread);
        else      gc->fillGradientAdaptor((Agg2D::AdaptorType)spread);
    }
    RESOLVE_ARG(0)
    if (type == RXT_BLOCK || type == RXT_TUPLE) {
        Agg2D::GradientRamp ga(GRADIENT_COLORS);
        REBCNT idx;
        bool ok;
        if (type == RXT_BLOCK) {
            // tuple/number pairs to populate the color array
            idx = ARG_INDEX(0);
            ok = fill_color_array_multistop(ga, ARG_SERIES(0), &idx);
        } else {
            // For Red's compatibility colors directly in commands block
            index--;
            ok = fill_color_array_multistop(ga, cmds, &index);
        }
        if (ok) {
            if (line) gc->lineGradient(ga);
            else      gc->fillGradient(ga);
        }
        // next value...
        RESOLVE_ARG(0)
    }
    // Offset must be a pair.
    if (type != RXT_PAIR) goto error;
    // The rest depends on type of the gradient...
    switch (kind) {
    case Agg2D::RTGradientLinear:
        RESOLVE_ARG_PAIR(1)  // ending point
        //TODO: start/end could be optional like in Red
        if (line) gc->lineGradient(Agg2D::RTGradientLinear, ARG_PAIR(0), ARG_PAIR(1));
        else      gc->fillGradient(Agg2D::RTGradientLinear, ARG_PAIR(0), ARG_PAIR(1));
        break;
    case Agg2D::RTGradientRadial:
        {
            // the optional focal point (as in Blend2D), then the radius
            double fdx = 0, fdy = 0;
            RESOLVE_ARG(1)
            if (type == RXT_PAIR) {
                fdx = ARG_PAIR_X(1) - ARG_PAIR_X(0);
                fdy = ARG_PAIR_Y(1) - ARG_PAIR_Y(0);
                RESOLVE_ARG(1)
            }
            if (!TYPE_IS_NUMBER) goto error;
            if (line) gc->lineGradient(Agg2D::RTGradientRadial, ARG_PAIR(0), ARG_NUMBER(1), 0, fdx, fdy);
            else      gc->fillGradient(Agg2D::RTGradientRadial, ARG_PAIR(0), ARG_NUMBER(1), 0, fdx, fdy);
        }
        break;
    case Agg2D::RTGradientConic:
        {
            // the optional start angle (radians) and repeat count (as in Blend2D)
            double angle = 0, repeat = 1;
            RESOLVE_ARG(1)
            if (TYPE_IS_NUMBER) {
                angle = ARG_NUMBER(1);
                RESOLVE_ARG(1)
                if (TYPE_IS_NUMBER) repeat = ARG_NUMBER(1);
                else index--;
            }
            else index--;
            if (line) gc->lineGradient(Agg2D::RTGradientConic, ARG_PAIR(0), angle, repeat);
            else      gc->fillGradient(Agg2D::RTGradientConic, ARG_PAIR(0), angle, repeat);
        }
        break;
    }
    return true;
error:
    return false;
}

// The `brush` command: the image (a dab) drawn centered at points along the
// path, `step` user units apart (from the start of each subpath, so a path of
// one point gets one dab); rotated with the path when `align` is set.
#define BRUSH_MAX_DABS 1000000
static void brush_along(Agg2D *gc, const Agg2D::Image &dab, agg::path_storage &path, double step, bool align) {
    double w = dab.renBuf.width(), h = dab.renBuf.height();
    double scale = gc->worldToScreen(1.0);
    if (scale <= 0) return;
    // at least half a pixel apart; so is the curve flattened
    if (step < 0.5 / scale) step = 0.5 / scale;

    agg::conv_curve<agg::path_storage> curve(path);
    curve.approximation_scale(scale);

    long dabs = 0;
    double x = 0, y = 0, sx = 0, sy = 0; // the current and the subpath's first point
    double dist = 0, next = 0;            // along the subpath: so far, and of the next dab
    bool open = false, drawn = false;     // in a subpath; a segment of it was stamped

    auto stamp = [&](double cx, double cy, double angle) {
        double c = cos(angle), s = sin(angle);
        double parl[6];
        parl[0] = cx - c * w / 2 + s * h / 2;  // top-left
        parl[1] = cy - s * w / 2 - c * h / 2;
        parl[2] = parl[0] + c * w;             // top-right
        parl[3] = parl[1] + s * w;
        parl[4] = parl[2] - s * h;             // bottom-right
        parl[5] = parl[3] + c * h;
        gc->transformImage(dab, parl);
        dabs++;
    };
    auto segment = [&](double x2, double y2) {
        double dx = x2 - x, dy = y2 - y;
        double len = sqrt(dx * dx + dy * dy);
        if (len <= 0) return;
        double angle = align ? atan2(dy, dx) : 0;
        while (next <= dist + len && dabs < BRUSH_MAX_DABS) {
            double t = (next - dist) / len;
            stamp(x + dx * t, y + dy * t, angle);
            next += step;
        }
        dist += len;
        x = x2; y = y2;
        drawn = true;
    };
    auto finish = [&]() {
        if (open && !drawn) stamp(x, y, 0); // a single point
        open = false;
    };

    unsigned cmd;
    double vx, vy;
    curve.rewind(0);
    while (!agg::is_stop(cmd = curve.vertex(&vx, &vy)) && dabs < BRUSH_MAX_DABS) {
        if (agg::is_move_to(cmd)) {
            finish();
            x = sx = vx; y = sy = vy;
            dist = next = 0;
            open = true; drawn = false;
        }
        else if (agg::is_vertex(cmd)) {
            if (!open) { x = sx = vx; y = sy = vy; dist = next = 0; open = true; drawn = false; }
            else segment(vx, vy);
        }
        else if (agg::is_close(cmd)) {
            segment(sx, sy);
        }
    }
    finish();
}

static bool process_draw(Agg2D *gc, REBSER *cmds, REBCNT index);

// A block of commands at the position: a block, or a word (which is not a
// command) or a get-word whose value is a block - so a block of commands may
// be kept in a variable and reused.
static bool fetch_block(REBSER *cmds, REBCNT index, RXIARG *blk) {
    REBCNT type = RL_GET_VALUE(cmds, index, blk);
    if (type == RXT_BLOCK) return true;
    if (type == RXT_GET_WORD || (type == RXT_WORD && !RL_FIND_WORD(Agg_cmd_words, blk->int32a))) {
        return RXT_BLOCK == RL_GET_VALUE_RESOLVED(cmds, index, blk);
    }
    return false;
}

// The optional block after a transformation or a clip (as in Red; also from
// a variable, see fetch_block): when it
// is there, the commands in it are drawn with the new matrix (or clip) in an
// isolated state, like in `push`, and the matrix and clip are restored after
// it - so the transformation applies only to the block. Returns false when an
// invalid command stops the evaluation.
static bool scoped_block(Agg2D *gc, REBSER *cmds, REBCNT *index,
                         const Agg2D::Transformations &tr, const Agg2D::RectD &clip) {
    RXIARG blk;
    bool ok;
    if (!fetch_block(cmds, *index, &blk)) return true; // none
    (*index)++;
    gc->pushState();
    ok = process_draw(gc, (REBSER*)blk.series, blk.index);
    gc->popState();
    gc->transformations(tr);
    gc->clipBox(clip.x1, clip.y1, clip.x2, clip.y2);
    return ok;
}

// The matrix and clip before a scoped command, and the check of its block
#define SCOPE_BEGIN  tr_before = gc->transformations(); clip_before = gc->clipBox();
#define SCOPE_END    if (!scoped_block(gc, cmds, &index, tr_before, clip_before)) return false;

// Returns false when an invalid command stops the evaluation (see the log level).
static bool process_draw(Agg2D *gc, REBSER *cmds, REBCNT index) {
    RXIARG arg[ARG_BUFFER_SIZE];
    REBDEC doubles[DOUBLE_BUFFER_SIZE];
    REBCNT cmd_pos = index, cmd, type;
    Agg2D::ArcType   arc_type;
    Agg2D::LineJoin join_type;
    Agg2D::LineCap   cap_type;
    double rot, rx, ry, cx, cy, sx, sy, tx, ty;
    REBCNT idx, num, avail;
    int kw; // a keyword's value
    Agg2D::Transformations tr, tr_before;
    Agg2D::RectD clip_before;
    REBSER *ser;


    //printf("index: %u, tail: %u\n", index, cmds->tail);
    while (index < cmds->tail) {
        // Between the commands (as in Red): a block (also from a variable) is
        // drawn as if its commands were here (the state is not isolated,
        // unlike in `push`), and a set-word only marks a position in the
        // block, so it is skipped.
        type = RL_GET_VALUE(cmds, index, &arg[0]);
        if (type == RXT_SET_WORD) { index++; continue; }
        if (fetch_block(cmds, index, &arg[0])) {
            index++;
            if (!process_draw(gc, (REBSER*)arg[0].series, arg[0].index)) return false;
            continue;
        }
        if (!agg_fetch_word(cmds, index++, Agg_cmd_words, &cmd)) {
            cmd = 0;         // not a command
            cmd_pos = index; // resume right after the value which is not one
            goto error;
        }
    process_cmd: // label is used from error loop which skip all args until it reaches valid command

        cmd_pos = index; // past the command; used to report an error
        if (agg_log_level >= AGG_LOG_DEBUG) agg_trace_command("draw", cmds, cmd_pos - 1);
        switch (cmd) {
        ///////////////////////////////////////////////////////////////////////////
        case W_AGG_CMD_FILL:
        case W_AGG_CMD_FILL_PEN:
            // Set fill color or toggle for subsequent path rendering
            if (agg_fetch_keyword(cmds, &index, kw_gradient, &kw)) {
                if (!process_gradient(gc, cmds, index, kw, false)) goto error;
                break;
            }
            RESOLVE_ARG(0) /// color
            if (type == RXT_TUPLE) {
                gc->fillColor(AS_RGBA(arg[0])); // RGBA color value
            }
            else if (TYPE_IS_LOGIC) {
                gc->fillColor(ARG_BOOL(0));     // true=enabled false=disabled
            }
            else if (type == RXT_IMAGE) {
                REBYTE* pixels = ((REBSER*)arg[0].image)->data;
                int w = arg[0].width;
                int h = arg[0].height;
                // the optional extend mode; repeated by default
                if (!agg_fetch_keyword(cmds, &index, kw_extend, &kw)) kw = Agg2D::ExtendTile;
                gc->fillImage(pixels, w, h, w * PixelFormat::pix_width, (Agg2D::ImageExtend)kw);
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set stroke color or toggle for subsequent path rendering
        case W_AGG_CMD_PEN:
        case W_AGG_CMD_LINE_COLOR:
            if (agg_fetch_keyword(cmds, &index, kw_gradient, &kw)) {
                if (!process_gradient(gc, cmds, index, kw, true)) goto error;
                break;
            }
            RESOLVE_ARG(0) /// color
            if (type == RXT_TUPLE) {
                gc->lineColor(AS_RGBA(arg[0])); // RGBA color value   
            }
            else if (type == RXT_LOGIC || type == RXT_NONE) {
                gc->lineColor(ARG_BOOL(0));     // true=enabled false=disabled
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set line width for subsequent path rendering
        case W_AGG_CMD_LINE_WIDTH:
            RESOLVE_ARG(0)
            /// Line thickness in pixels/world units
            if (type == RXT_INTEGER) {
                gc->lineWidth((double)ARG_INT64(0));
            }
            else if (type == RXT_DECIMAL || type == RXT_PERCENT) {
                gc->lineWidth(ARG_DOUBLE(0));
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set line join style for subsequent path rendering
        case W_AGG_CMD_LINE_JOIN:
            if (agg_fetch_keyword(cmds, &index, kw_line_join, &kw)) {
                if (kw == Agg2D::JoinMiter) agg_fetch_keyword(cmds, &index, kw_miter_fallback, &kw);
                join_type = static_cast<Agg2D::LineJoin>(kw);
            }
            else {
                RESOLVE_ARG(0)
                /// Raw numeric join enum value
                if (type == RXT_INTEGER) {
                    join_type = static_cast<Agg2D::LineJoin>(ARG_INT64(0));
                }
                else goto error;
            }
            gc->lineJoin(join_type);
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set line cap style for path endpoints
        case W_AGG_CMD_LINE_CAP:
            if (agg_fetch_keyword(cmds, &index, kw_line_cap, &kw)) {
                cap_type = static_cast<Agg2D::LineCap>(kw);
            }
            else {
                RESOLVE_ARG(0)
                /// Raw numeric cap enum value
                if (type == RXT_INTEGER) {
                    cap_type = static_cast<Agg2D::LineCap>(ARG_INT64(0));
                }
                else goto error;
            }
            gc->lineCap(cap_type);
            // AGG cannot set different START/END caps like Blend2D,
            // so the optional second cap is consumed and ignored.
            if (!agg_fetch_keyword(cmds, &index, kw_line_cap, &kw)) {
                RESOLVE_INT_ARG_OPTIONAL(1); // end cap
            }
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set master alpha for subsequent drawing operations
        case W_AGG_CMD_ALPHA:
            RESOLVE_ARG(0)
            /// Alpha multiplier (0.0=transparent, 1.0=opaque)
            if (TYPE_IS_NUMBER) {
                gc->masterAlpha(ARG_NUMBER(0));
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set anti-aliasing gamma control
        case W_AGG_CMD_ANTI_ALIAS:
            RESOLVE_ARG(0)
            if (TYPE_IS_NUMBER) {
                gc->antiAliasGamma(ARG_NUMBER(0));
            }
            else if (TYPE_IS_LOGIC) {
                gc->antiAliasGamma(ARG_BOOL(0) ? 1.0 : 1000.0);   
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set point size for subsequent point drawing operations
        case W_AGG_CMD_POINT_SIZE:
            /// Point radius or Diameter/extent
            RESOLVE_NUMBER_OR_PAIR_ARG(0, 0);
            gc->pointSize(doubles[0], doubles[1]);
            break;

        ///////////////////////////////////////////////////////////////////////////
        ///////////////////////////////////////////////////////////////////////////
        case W_AGG_CMD_BLEND:
            if (agg_fetch_keyword(cmds, &index, kw_blend, &kw)) {
                gc->blendMode(static_cast<Agg2D::BlendMode>(kw));
                break;
            }
            RESOLVE_ARG(0)
            /// none or off restores the default
            if (TYPE_IS_LOGIC && !ARG_BOOL(0)) gc->blendMode(Agg2D::BlendSrcOver);
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Draw open polyline from sequence of points (stroke only)
        case W_AGG_CMD_LINE:
        ///////////////////////////////////////////////////////////////////////////
        /// Draw closed polygon from sequence of points
        case W_AGG_CMD_POLYGON:    
            /// Flexible coordinate input supporting multiple points
            gc->resetPath();
            RESOLVE_ARG(0)
            /// Sequential pairs: moveTo first, lineTo rest
            if (type == RXT_PAIR) {
                gc->moveTo(ARG_PAIR(0));
                type = RL_GET_VALUE(cmds, index, &arg[0]);
                while (RXT_PAIR == type) {
                    gc->lineTo(ARG_PAIR(0));
                    type = RL_GET_VALUE(cmds, ++index, &arg[0]);
                }
            }
            /// Vector of pair coordinates
            else if (RXT_VECTOR == type) {
                ser = (REBSER*)arg[0].series;
                if (RXI_VECTOR_TYPE(arg[0].vector.info) != VTSF64) goto error; // only double values are allowed
                idx = arg[0].index;
                // NOTE: the position may be past the tail (when the vector was
                // shortened after it was taken) - never subtract it blindly.
                avail = idx < ser->tail ? ser->tail - idx : 0;
                num = avail >> 1;   // 2 values per point
                if (num == 0) goto error; // not even one point
                REBDEC* data = (REBDEC*)ser->data + idx; // the value may not be at head
                gc->moveTo(data[0], data[1]);
                num--; data += 2;
                while(num-- > 0) {
                    gc->lineTo(data[0], data[1]);
                    data += 2;
                }
            }
            /// Block of pair coordinates
            else if (type == RXT_BLOCK) {
                ser = ARG_SERIES(0);
                num = ARG_INDEX(0);
                type = RL_GET_VALUE(ser, num, &arg[0]);
                if (RXT_PAIR != type) goto error;
                gc->moveTo(ARG_PAIR(0));
                type = RL_GET_VALUE(ser, ++num, &arg[0]);
                while (RXT_PAIR == type) {
                    gc->lineTo(ARG_PAIR(0));
                    type = RL_GET_VALUE(ser, ++num, &arg[0]);
                }
            }
            else goto error;
            if (cmd == W_AGG_CMD_LINE) {
                gc->drawPath(Agg2D::StrokeFlag);
            }
            else {
                gc->closePolygon();
                gc->drawPath(Agg2D::FillAndStrokeFlag);
            }
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Draw Bézier spline from the start point: cubic segments (3 pairs:
        /// control1 control2 end), or quadratic ones (2 pairs: control end);
        /// with -by relative to each segment's start
        case W_AGG_CMD_CUBIC:
        case W_AGG_CMD_CUBIC_BY:
        case W_AGG_CMD_QUAD:
        case W_AGG_CMD_QUAD_BY:
            gc->resetPath();
            RESOLVE_ARG(0)
            /// Initial position (moveTo)
            if (type == RXT_PAIR) {
                gc->moveTo(ARG_PAIR(0));
            }
            else goto error;
            if (cmd == W_AGG_CMD_CUBIC || cmd == W_AGG_CMD_CUBIC_BY) {
                while (FETCH_3_PAIRS(cmds, index, arg[1], arg[2], arg[3])) {
                    if (cmd == W_AGG_CMD_CUBIC) gc->cubicCurveTo (ARG_PAIR(1), ARG_PAIR(2), ARG_PAIR(3));
                    else                        gc->cubicCurveRel(ARG_PAIR(1), ARG_PAIR(2), ARG_PAIR(3));
                    index += 3;
                }
            }
            else {
                while (FETCH_2_PAIRS(cmds, index, arg[1], arg[2])) {
                    if (cmd == W_AGG_CMD_QUAD) gc->quadricCurveTo (ARG_PAIR(1), ARG_PAIR(2));
                    else                       gc->quadricCurveRel(ARG_PAIR(1), ARG_PAIR(2));
                    index += 2;
                }
            }
            gc->drawPath(Agg2D::FillAndStrokeFlag);
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Draw rectangle with optional rounded corners
        case W_AGG_CMD_BOX:
            RESOLVE_ARG(0) /// Top-left corner
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(1) /// Bottom-right corner
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(2) /// Corner radius (defaults to 0=sharp)
            if (!TYPE_IS_NUMBER) {
                index--;
                gc->rectangle(ARG_PAIR(0), ARG_PAIR(1));
                break;
            }
            RESOLVE_ARG(3) /// Vertical corner radius (defaults to radius-x)
            if (!TYPE_IS_NUMBER) {
                index--;
                gc->roundedRect(ARG_PAIR(0), ARG_PAIR(1), ARG_NUMBER(2));
            }
            else {
                gc->roundedRect(ARG_PAIR(0), ARG_PAIR(1), ARG_NUMBER(2), ARG_NUMBER(3));
            }
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Draw rectangle with optional rounded corners
        case W_AGG_CMD_RECT:
        case W_AGG_CMD_RECTANGLE:
            RESOLVE_ARG(0) /// Top-left corner
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(1) /// Width-height
            if (type != RXT_PAIR) goto error;
            tx = ARG_PAIR_X(0) + ARG_PAIR_X(1);
            ty = ARG_PAIR_Y(0) + ARG_PAIR_Y(1);
            RESOLVE_ARG(2) /// Corner radius (defaults to 0=sharp)
            if (!TYPE_IS_NUMBER) {
                index--;
                gc->rectangle(ARG_PAIR(0), tx, ty);
                break;
            }
            RESOLVE_ARG(3) /// Vertical corner radius (defaults to radius-x)
            if (!TYPE_IS_NUMBER) {
                index--;
                gc->roundedRect(ARG_PAIR(0), tx, ty, ARG_NUMBER(2));
            }
            else {
                gc->roundedRect(ARG_PAIR(0), tx, ty, ARG_NUMBER(2), ARG_NUMBER(3));
            }
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Draw ellipse/circle with optional elliptical radius
        case W_AGG_CMD_CIRCLE:
            RESOLVE_ARG(0) /// Ellipse center (x,y)
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(1) /// Horizontal radius
            if (!TYPE_IS_NUMBER) goto error;
            rx = ARG_NUMBER(1);
            ry = rx;
            RESOLVE_ARG(2) /// Vertical radius (defaults to radius-x)
            if (TYPE_IS_NUMBER) {
                ry = ARG_NUMBER(2);
            } else index--;
            gc->ellipse(ARG_PAIR(0), rx, ry);        
            break;


        ///////////////////////////////////////////////////////////////////////////
        /// Draw ellipse defined by top-left corner and size
        case W_AGG_CMD_ELLIPSE:
            RESOLVE_ARG(0) /// Top-left bounding box corner
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(1) /// Width/height of ellipse bounding box
            if (type != RXT_PAIR) goto error;
            rx = ARG_PAIR_X(1) * 0.5;
            ry = ARG_PAIR_Y(1) * 0.5;
            gc->ellipse(ARG_PAIR_X(0) + rx, ARG_PAIR_Y(0) + ry, rx, ry);
            break;


        ///////////////////////////////////////////////////////////////////////////
        /// Draw one or more triangles from vertex coordinates
        case W_AGG_CMD_TRIANGLE:
            /// Flexible triangle vertex input (groups of 3 points)
            RESOLVE_ARG(0)
            /// Sequential triplets: triangle(p0,p1,p2) repeated
            if (type == RXT_PAIR) {
                index--;
                while (FETCH_3_PAIRS(cmds, index, arg[0], arg[1], arg[2])) {
                    gc->triangle(ARG_PAIR(0), ARG_PAIR(1), ARG_PAIR(2));
                    index += 3;
                }
            }
            /// Flattened x1 y1 x2 y2 x2 y3 ... (6 values per triangle)
            else if (type == RXT_VECTOR) {
                ser = (REBSER*)arg[0].series;
                if (RXI_VECTOR_TYPE(arg[0].vector.info) != VTSF64) goto error; // only double values are allowed
                idx = arg[0].index;
                // NOTE: the position may be past the tail (when the vector was
                // shortened after it was taken) - never subtract it blindly.
                avail = idx < ser->tail ? ser->tail - idx : 0;
                num = avail / 6; // 6 values per triangle (3 points)
                if (num == 0) goto error; // not even one triangle
                REBDEC* data = (REBDEC*)ser->data + idx;
                while (num-- > 0) {
                    gc->triangle(data[0], data[1], data[2], data[3], data[4], data[5]);
                    data += 6;
                }
            }
            /// Block of 3-pair triplets
            else if (type == RXT_BLOCK) {
                ser = (REBSER*)arg[0].series;
                idx = arg[0].index;
                while (FETCH_3_PAIRS(ser, idx, arg[0], arg[1], arg[2])) {
                    gc->triangle(ARG_PAIR(0), ARG_PAIR(1), ARG_PAIR(2));
                    idx += 3;
                }
            }
            else goto error;
            break;


        ///////////////////////////////////////////////////////////////////////////
        /// Draw elliptical arc (pie/chord capable)
        case W_AGG_CMD_ARC:
            RESOLVE_ARG(0) /// Center point of the ellipse
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(1) /// Elliptical radius
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(2) /// Starting angle in degrees
            if (!TYPE_IS_NUMBER) goto error;
            RESOLVE_ARG(3) /// Sweep angle in degrees
            if (!TYPE_IS_NUMBER) goto error;
            arc_type = Agg2D::ArcOpen; /// Open arc (no fill closure)
            // The optional type. Only a word which IS one is consumed - any
            // other word belongs to what follows (`triangle` and `clear` are
            // argument words and command names at the same time).
            if (agg_fetch_keyword(cmds, &index, kw_arc, &kw)) {
                arc_type = static_cast<Agg2D::ArcType>(kw); /// open, pie (closed) or chord
            }
            gc->arc(ARG_PAIR(0), ARG_PAIR(1), AS_RADIANS(ARG_NUMBER(2)), AS_RADIANS(ARG_NUMBER(3)), arc_type);
            break;     

/*
        case W_AGG_CMD_ARC:
            RESOLVE_ARG_PAIR_DOUBLES(0, 0);  // center (cx, cy) -> doubles[0,1]
            RESOLVE_ARG_PAIR_DOUBLES(1, 2);  // radius (rx, ry) -> doubles[2,3]
            RESOLVE_NUMBER_ARG(2, 4); // begin angle -> doubles[4]
            RESOLVE_NUMBER_ARG(3, 5); // sweep angle -> doubles[5]

            TO_RADIANS(doubles[4]);  // start radians
            TO_RADIANS(doubles[5]);  // sweep radians

            // arc, pie, or chord?
            arc_type = Agg2D::ArcOpen;
            //type = RL_GET_VALUE(cmds, index, &arg[4]);
            if (agg_fetch_word(cmds, index, Agg_arg_words, &cmd) && 
                cmd >= W_AGG_ARG_PIE && cmd <= W_AGG_ARG_CHORD) {
                index++;
                arc_type = (cmd == W_AGG_ARG_CHORD) ? Agg2D::ArcChord : Agg2D::ArcPie;
            }
            gc->arc(ARG_PAIR(0), ARG_PAIR(1), doubles[4], doubles[5], arc_type);
            break;
*/


        ///////////////////////////////////////////////////////////////////////////
        /// Draw one or more points at specified coordinates
        /// Point size set by preceding point-size command
        case W_AGG_CMD_POINT:
            /// Flexible coordinate input supporting multiple points
            RESOLVE_ARG(0)
            /// One or more individual pair coordinates
            if (type == RXT_PAIR) {
                while (type == RXT_PAIR) {
                    gc->point(ARG_PAIR(0));
                    RESOLVE_ARG_PAIR_DOUBLES_OPTIONAL(0, 0);
                }
            }
            /// Vector of x/y coordinates (2 values per point)
            else if (type == RXT_VECTOR) {
                ser = (REBSER*)arg[0].series;
                if (RXI_VECTOR_TYPE(arg[0].vector.info) != VTSF64) goto error; // only double values are allowed
                idx  = arg[0].index;
                // NOTE: the position may be past the tail (when the vector was
                // shortened after it was taken) - never subtract it blindly.
                avail = idx < ser->tail ? ser->tail - idx : 0;
                num  = avail >> 1;   // 2 values per point
                if (num == 0) goto error; // not even one point
                REBDEC* data = (REBDEC*)ser->data + idx; // the value may not be at head
                while(num-- > 0) {
                    gc->point(data[0], data[1]);
                    data += 2;
                }
            }
            /// Block of pair coordinates
            else if (type == RXT_BLOCK) {
                ser = (REBSER*)arg[0].series;
                idx = arg[0].index;
                type = RL_GET_VALUE(ser, idx, &arg[0]);
                if (RXT_PAIR != type) goto error;
                while (RXT_PAIR == type) {
                    gc->point(ARG_PAIR(0));
                    type = RL_GET_VALUE(ser, ++idx, &arg[0]);
                }
            }
            else goto error;
            break;


        ///////////////////////////////////////////////////////////////////////////
        /// Translate coordinate system by offset vector
        case W_AGG_CMD_TRANSLATE:
            SCOPE_BEGIN
            RESOLVE_ARG_PAIR(0)  /// Translation vector (dx, dy)
            gc->pre_translate(ARG_PAIR(0));
            SCOPE_END
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Scale coordinate system
        case W_AGG_CMD_SCALE:
            SCOPE_BEGIN
            RESOLVE_ARG(0)
            /// Uniform scaling (sx=sy)
            if (TYPE_IS_NUMBER) {
                gc->pre_scale(ARG_NUMBER(0), ARG_NUMBER(0));
            }
            /// Non-uniform scaling (sx, sy)
            else if (type == RXT_PAIR) {
                gc->pre_scale(ARG_PAIR(0));
            }
            else goto error;
            SCOPE_END
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Apply skew/shear transformation
        case W_AGG_CMD_SKEW:
            SCOPE_BEGIN
            RESOLVE_NUMBER_OR_PAIR_ARG(0, 0); /// Skew angles sx,sy in degrees
            if (type != RXT_PAIR) doubles[1] = 0; /// a number is the x angle only
            TO_RADIANS(doubles[0]);           /// converted to radians
            TO_RADIANS(doubles[1]);
            RESOLVE_ARG_PAIR_DOUBLES_OPTIONAL(1, 2);
            if (type == RXT_PAIR) {
                // The pivot is in the current coordinates, so the steps are
                // PRE-multiplied, in the reverse order of their application:
                // move the pivot to the origin, skew, move it back.
                gc->pre_translate(doubles[2], doubles[3]);
                gc->pre_skew(doubles[0], doubles[1]);
                gc->pre_translate(-doubles[2], -doubles[3]);
            }
            else {
                gc->pre_skew(doubles[0], doubles[1]);
            }
            SCOPE_END
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Apply rotation transformation
        case W_AGG_CMD_ROTATE:
            SCOPE_BEGIN
            RESOLVE_NUMBER_ARG(0, 0); /// Rotation angle in degrees
            TO_RADIANS(doubles[0]);   /// converted to radians
            RESOLVE_ARG_PAIR_DOUBLES_OPTIONAL(1, 1);
            if (RXT_PAIR == type) {
                // The pivot is in the current coordinates, so the steps are
                // PRE-multiplied, in the reverse order of their application:
                // move the pivot to the origin, rotate, move it back.
                gc->pre_translate(doubles[1], doubles[2]);
                gc->pre_rotate(doubles[0]);
                gc->pre_translate(-doubles[1], -doubles[2]);
            } else {
                gc->pre_rotate(doubles[0]);              // Rotate
            }
            SCOPE_END
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Apply affine transformation relative to optional center
        case W_AGG_CMD_TRANSFORM:
            SCOPE_BEGIN
            RESOLVE_ARG(0); // optional rotation/scale pivot point
            if (type == RXT_PAIR) {
                cx = ARG_PAIR_X(0);
                cy = ARG_PAIR_Y(0);
            } else {
                cx = cy = 0;
                index--;
            }
            RESOLVE_ARG_NUMBER(1); // Angle in degrees
            rot = AS_RADIANS(ARG_NUMBER(1));
            RESOLVE_ARG_NUMBER(2); // X scale factor
            sx = ARG_NUMBER(2);
            RESOLVE_ARG_NUMBER(3); // Y scale factor
            sy = ARG_NUMBER(3);
            RESOLVE_ARG_PAIR(4);   // Translation offset
            gc->transform(cx, cy, rot, sx, sy, ARG_PAIR(4));
            SCOPE_END
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set full 2D affine transformation matrix
        case W_AGG_CMD_MATRIX:
            RESOLVE_ARG(0);
            if (type == RXT_VECTOR) {
                ser = (REBSER*)arg[0].series;
                idx = arg[0].index;
                // NOTE: the position may be past the tail (when the vector was
                // shortened after it was taken) - never subtract it blindly.
                avail = idx < ser->tail ? ser->tail - idx : 0;
                // Validate that vector has at least 6 double values.
                if (RXI_VECTOR_TYPE(arg[0].vector.info) != VTSF64 || avail < 6) goto error;
                double* data = (double*)ser->data + idx;
                std::copy(data, data + 6, tr.affineMatrix);
            }
            else if (type == RXT_BLOCK) {
                // Resolve 6 numbers [sx, shy, shx, sy, tx, ty] from the block
                ser = (REBSER*)arg[0].series;
                idx = arg[0].index;
                for(int i=0; i<6; i++, idx++) {
                    type = RL_GET_VALUE(ser, idx, &arg[0]);
                    if (!TYPE_IS_NUMBER) goto error;
                    tr.affineMatrix[i] = ARG_NUMBER(0);
                }
                
            } else goto error;
            gc->transformations(tr);
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Reset transformation matrix to identity
        case W_AGG_CMD_RESET_MATRIX:
            gc->resetTransformations();
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Invert current transformation matrix
        case W_AGG_CMD_INVERT_MATRIX:
            gc->invertTransformations();
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Set rectangular clipping region
        case W_AGG_CMD_CLIP:
            SCOPE_BEGIN
            RESOLVE_ARG(0)
            /// none or off restores the whole image
            if (TYPE_IS_LOGIC && !ARG_BOOL(0)) {
                gc->resetClipBox();
                break;
            }
            index--;
            RESOLVE_ARG_PAIR(0); /// Top-left clip corner
            RESOLVE_ARG_PAIR(1); /// Bottom-right clip corner
            gc->clipBox(ARG_PAIR(0), ARG_PAIR(1));
            SCOPE_END
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Clear entire surface to transparent black
        case W_AGG_CMD_CLEAR_ALL:
            gc->clearAll(0,0,0,0);
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Clear a rectangle to transparent (as in Blend2D)
        case W_AGG_CMD_CLEAR:
            RESOLVE_ARG(0) /// Top-left corner
            if (type != RXT_PAIR) goto error;
            RESOLVE_ARG(1) /// Bottom-right corner
            if (type != RXT_PAIR) goto error;
            gc->clearRect(ARG_PAIR(0), ARG_PAIR(1));
            break;

        case W_AGG_CMD_FILL_ALL:
            gc->fillAll();
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Clear clipping region with optional fill color
        case W_AGG_CMD_CLEAR_CLIP:
            RESOLVE_ARG(0)
            /// RGBA background color to fill before clearing
            if (type == RXT_TUPLE) {
                gc->clearClipBox(AS_RGBA(arg[0]));
            }
            /// Clear to transparent without fill (full surface)
            else {
                index--; // revert optional
                gc->clearClipBox(0,0,0,0);
            }
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Push state, execute block, then pop state (scoping group)
        case W_AGG_CMD_PUSH:
            RESOLVE_ARG(0)
            /// Drawing commands executed in isolated state
            if (type == RXT_BLOCK) {
                bool ok;
                gc->pushState();
                ok = process_draw(gc, (REBSER*)arg[0].series, arg[0].index);
                gc->popState();
                if (!ok) return false;
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Load font from file path or string, its data, or a font handle
        case W_AGG_CMD_FONT:
            RESOLVE_ARG(0)
            if (type == RXT_HANDLE || type == RXT_BINARY) {
                // From memory, which stays alive for the whole draw (nothing
                // is evaluated, so neither the handle nor the binary is
                // collected). The key names the face in the font engine's
                // cache, so the same data is loaded once per draw.
                const unsigned char *data;
                long size;
                char key[64];
                if (type == RXT_HANDLE) {
                    AGG_FONT_FACE *face;
                    if (arg[0].handle.type != Handle_AGGFontFace) goto error;
                    face = (AGG_FONT_FACE*)arg[0].handle.hob->data;
                    if (!face || !face->data) goto error; // released
                    data = face->data;
                    size = (long)face->size;
                }
                else {
                    REBSER *bin = (REBSER*)arg[0].series;
                    if (arg[0].index >= SERIES_TAIL(bin)) goto error;
                    data = SERIES_DATA(bin) + arg[0].index;
                    size = (long)(SERIES_TAIL(bin) - arg[0].index);
                }
                snprintf(key, sizeof(key), "mem:%p:%ld", (const void*)data, size);
                if (!gc->fontMemory(key, data, size, 14, Agg2D::VectorFontCache)) goto error;
            }
            else if (type == RXT_FILE || type == RXT_STRING) {
                // As a local, UTF-8 encoded path, from the value's position.
                // A file is made absolute (it is relative to Rebol's current
                // directory); a string is taken as a local path already.
                // NOTE: both used to be passed from their head, and a file in
                // its Rebol form, which is not a local path on Windows.
                REBSER *path = RL_TO_LOCAL_PATH(&arg[0], type == RXT_FILE, TRUE);
                if (!path) goto error;
                if (!gc->font(SERIES_TEXT(path), 14, false, false, Agg2D::VectorFontCache)) goto error;
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Draw text at position with optional height
        case W_AGG_CMD_TEXT:
            /// Optional mode: vectorial = drawn like a shape (Rebol 2 draw)
            if (!agg_fetch_keyword(cmds, &index, kw_text, &kw)) kw = 0;
            RESOLVE_ARG_PAIR(0) /// X/Y coordinates
            RESOLVE_ARG(1)      /// Font height in pixels
            if (TYPE_IS_NUMBER) {
                gc->fontHeight(ARG_NUMBER(1));
            }
            else {index--;} // revert optional
            RESOLVE_ARG(2)      /// Text to render
            if (type == RXT_STRING) {
                if (!gc->hasFont()) goto error; // no font loaded
                // Formed from its position, as UTF-8.
                // NOTE: it used to be drawn from the head of its series.
                REBSER *str = (REBSER*)RL_MAKE_STRING(64, FALSE);
                if (RL_FORM_VALUE(str, arg[2], RXT_STRING, 0, 0) < 0) goto error;
                gc->text(ARG_PAIR(0), SERIES_TEXT(str), false, 0.0, 0.0, kw == 1);
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Define shape path from block of commands
        case W_AGG_CMD_SHAPE:
            RESOLVE_ARG(0)
            /// Path commands: move line curve close etc.
            if (type == RXT_BLOCK) {
                agg::path_storage path;
                path.remove_all();
                if (!agg_init_path_from_block(&path, (REBSER*)arg[0].series, arg[0].index)) return false;
                gc->path(&path);
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Blit image at position or scaled to destination rect
        case W_AGG_CMD_IMAGE:
            RESOLVE_ARG(0);
            if (type == RXT_IMAGE) {
                
                RESOLVE_ARG_PAIR(1); // position

                REBYTE* pixels = ((REBSER*)arg[0].image)->data;
                int w = arg[0].width;
                int h = arg[0].height;

                // NOTE: the source is taken as premultiplied (see `premultiply`)
                // and never modified. It used to be premultiplied here, in place,
                // so every draw changed the caller's image once more.
                Agg2D::Image image(pixels, w, h, w * PixelFormat::pix_width);
                
                // Check for scaled rect
                type = RL_GET_VALUE(cmds, index, &arg[2]);
                if (type == RXT_PAIR || type == RXT_PERCENT) {
                    double dstX1 = ARG_PAIR_X(1);
                    double dstY1 = ARG_PAIR_Y(1);
                    double dstX2;
                    double dstY2;
                    if (type == RXT_PERCENT) {
                        dstX2 = dstX1 + ARG_DOUBLE(2) * w;
                        dstY2 = dstY1 + ARG_DOUBLE(2) * h;
                    }
                    else {
                        dstX2 = dstX1 + ARG_PAIR_X(2);
                        dstY2 = dstY1 + ARG_PAIR_Y(2); 
                    }
                    gc->transformImage(image, 0,0,w,h, dstX1, dstY1, dstX2, dstY2);
                    index++;
                } else {
                    // Position only: the image's own size, through the whole
                    // matrix. Under a plain translation it is copied exactly.
                    // NOTE: it used to be copied 1:1 at the transformed
                    // position under any matrix, so it was never scaled,
                    // rotated or skewed.
                    Agg2D::Transformations tr = gc->transformations();
                    if (tr.affineMatrix[0] == 1.0 && tr.affineMatrix[1] == 0.0 &&
                        tr.affineMatrix[2] == 0.0 && tr.affineMatrix[3] == 1.0) {
                        gc->blendImage(image, ARG_PAIR(1), (int)(gc->masterAlpha()*255));
                    }
                    else {
                        gc->transformImage(image, 0, 0, w, h,
                            ARG_PAIR_X(1), ARG_PAIR_Y(1), ARG_PAIR_X(1) + w, ARG_PAIR_Y(1) + h);
                    }
                }
            }
            else goto error;
            break;

        ///////////////////////////////////////////////////////////////////////////
        /// Image stamped along a path: brush image [spacing] ['align] path
        case W_AGG_CMD_BRUSH:
            RESOLVE_ARG(0);
            if (type == RXT_IMAGE) {
                REBYTE* pixels = ((REBSER*)arg[0].image)->data;
                int w = arg[0].width;
                int h = arg[0].height;
                double step = 0.25 * w; // a quarter of the dab's width by default
                bool align = false, stretch = false;
                // the optional spacing and mode, in any order
                for (;;) {
                    if (agg_fetch_keyword(cmds, &index, kw_brush, &kw)) {
                        if (kw == 1) align = true; else stretch = true;
                        continue;
                    }
                    RESOLVE_ARG(1)
                    if (type == RXT_PERCENT)  step = ARG_DOUBLE(1) * w; // of the dab's width
                    else if (TYPE_IS_NUMBER) step = ARG_NUMBER(1);       // user units
                    else break;
                }
                if (type != RXT_BLOCK || step <= 0 || w <= 0 || h <= 0) goto error;
                agg::path_storage path;
                if (!agg_init_path_from_block(&path, (REBSER*)arg[1].series, arg[1].index)) return false;
                Agg2D::Image image(pixels, w, h, w * PixelFormat::pix_width);
                if (stretch) gc->imageAlongPath(image, path); // the spacing is not used
                else brush_along(gc, image, path, step, align);
            }
            else goto error;
            break;


        default:
            cmd = 0; // a word of the other dialect
            goto error;
        } // switch end
        continue;
    error:
        // An invalid command is skipped, so the remaining ones are still
        // processed - unless the log level says to stop.
        if (agg_report_error("draw", cmds, cmd_pos, index, cmd != 0)) return false;
        index = cmd_pos;
        // find next valid command name
        while (index < cmds->tail) {
            if (agg_fetch_word(cmds, index++, Agg_cmd_words, &cmd)) {
                goto process_cmd;
            }
        }
    } // while end
    return true;
}

COMMAND cmd_agg_draw(RXIFRM *frm, void *reb_ctx) {
    REBXYF size;
    REBINT w, h;
    REBSER *reb_img = 0;

    if (RXA_TYPE(frm, 1) == RXT_PAIR) {
        size = RXA_PAIR(frm, 1);
        w = ROUND_TO_INT(size.x);
        h = ROUND_TO_INT(size.y);
        reb_img = (REBSER *)RL_MAKE_IMAGE(w,h);
    }
    else {
        w = RXA_IMAGE_WIDTH(frm, 1);
        h = RXA_IMAGE_HEIGHT(frm, 1);
        reb_img = (REBSER *)RXA_ARG(frm,1).image;
    }

    RXA_TYPE(frm, 1) = RXT_IMAGE;
    RXA_ARG(frm, 1).width  = w;
    RXA_ARG(frm, 1).height = h;
    RXA_ARG(frm, 1).image = reb_img;

    const int pixelSize = PixelFormat::pix_width;

    Agg2D gc;
    gc.attach(SERIES_DATA(reb_img), w, h, w * pixelSize);
    gc.flipText(true);

    if (!process_draw(&gc, (REBSER*)RXA_SERIES(frm, 2), RXA_INDEX(frm, 2))) RETURN_ERROR(agg_error);

    return RXR_VALUE;
}