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

#ifndef NOMINMAX
#define NOMINMAX  // Disables min/max macros
#endif

#include <cstdint>
// The generated header declares the command functions, Agg_Init() and the
// word lists; C linkage, because the command table (gen-agg.c) is C.
extern "C" {
#include <stdio.h>
#include "agg-utils.h"
}

// AGG's headers mix size_t and 64-bit integers with int (harmless here). MSVC
// reports such a warning where a template is instantiated - mostly at the end
// of the including file - so it stays disabled for the rest of it (push/pop
// around the includes would not cover that).
#ifdef _MSC_VER
#pragma warning(disable: 4244)  // conversion, possible loss of data
#pragma warning(disable: 4267)  // conversion from 'size_t' to a smaller type
#endif

// reb-ext-common.h defines `trace(str)` as a function-like macro (empty
// unless USE_TRACES), which would break any AGG member named `trace` - such
// as trans_affine::trace(). Hide it while the AGG headers are parsed.
#pragma push_macro("trace")
#undef trace

#include <agg_ellipse.h>
#include <agg_pixfmt_rgba.h>
#include <agg_rasterizer_scanline_aa.h>
#include <agg_renderer_base.h>
#include <agg_renderer_scanline.h>
#include <agg_scanline_p.h>
#include <agg_rounded_rect.h>
#include <agg_conv_stroke.h>
#include <agg_conv_transform.h>
#include <agg_span_allocator.h>
#include <agg_span_interpolator_linear.h>
#include <agg_span_gradient.h>
#include <agg_path_storage.h>
#include <agg_conv_stroke.h>
#include <agg_blur.h>
#include <agg_path_storage.h>
#include "agg2d.h"

#ifdef AGG2D_USE_FREETYPE
#include "agg_font_freetype.h"
typedef agg::font_engine_freetype_int32 FontEngine;
#else
#include "agg_font_win32_tt.h"
typedef agg::font_engine_win32_tt_int32 FontEngine;
#endif

#pragma pop_macro("trace")

#define AGG_NAMESPACE_START namespace agg {
#define AGG_NAMESPACE_END }


typedef agg::pixfmt_bgra32  PixelFormat;
typedef agg::renderer_base<PixelFormat> RendererBaseType;



// FRM_IS_HANDLE, RETURN_HANDLE, RETURN_ERROR, APPEND_STRING, ARG_Double and
// friends come from reb-ext-common.h (part of the amalgamated header).

// Returns false when an invalid command stops the evaluation (see the log level).
bool agg_init_path_from_block(agg::path_storage *path, REBSER* cmds, REBCNT index);
