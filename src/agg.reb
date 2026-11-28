REBOL [
	Title:   "Rebol AGG Extension"
	Name:    agg
	Version: 0.1.0
	Needs:   3.22.5
	Author:  @Oldes
	License: MIT
	Url:     https://github.com/Oldes/Rebol-AGG
	Options: [delay]
	Purpose: {
		2D vector graphics using the AGG (Anti-Grain Geometry) library -
		a `draw` dialect writing directly into Rebol images.

		Data only - never evaluated. The C header (gen-agg.h) and the
		command table (gen-agg.c) are generated from this file by
		make-extension.r3, which also refreshes the reference sections of
		%README.md.
	}
]

;; ---------------------------------------------------------------------------
;; Banner put on top of the generated files.
logo: {//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// Project: Rebol/AGG extension
// SPDX-License-Identifier: MIT
// =============================================================================
// NOTE: auto-generated file, do not modify!}

;; ---------------------------------------------------------------------------
;; C-side configuration
;;
;; The generated header is included from C++ sources too (wrapped in
;; `extern "C"` by agg-commands.h), so nothing C++ specific may go here.
c-header: {
#include <math.h>   // floor() - used by ROUND_TO_INT
#include <stdio.h>

// Symbol of the registered handle type; defined in agg.c
extern REBCNT Handle_AGGFontFace;

// The data of a font handle: a copy of the font file, which FreeType reads
// the face from (it must stay alive while the face is in use), and the info
// read from the face when the handle was made. The file it was read from
// (if any) is kept in the handle's series, as a Rebol value.
typedef struct {
	REBYTE *data;
	REBCNT  size;
	char    family[64];
	char    style[64];
	REBINT  glyphs;
	REBINT  units_per_em;
	REBINT  ascender;
	REBINT  descender;
	REBINT  height;
	REBFLG  fixed_width;
} AGG_FONT_FACE;
}

;; ---------------------------------------------------------------------------
;; Words resolved at init time through RL_MAP_WORDS.
;;
;; `cmd` holds the words of the `draw` and `shape` dialects, `arg` the words
;; used as their arguments. Unlike in Blend2D, the generated W_AGG_ARG_*
;; values are only compared in `switch` statements - never used as offsets
;; into AGG's enumerations - so the order is not significant. A word may be
;; listed only ONCE per list (each becomes an enum value).
words: [
	cmd: [
		move
		line
		curve
		curv
		cubic
		quad
		hline
		vline
		qcurve
		qcurv
		arc
		;- relative variants
		move-by
		line-by
		curve-by
		curv-by
		cubic-by
		quad-by
		hline-by
		vline-by
		qcurve-by
		qcurv-by
		arc-by

		polygon
		shape
		box
		rect
		rectangle
		circle
		ellipse

		image
		text
		fill-all ; fills all context area
		clear
		clear-all
		clear-clip
		point
		point-size
		triangle

		pen
		fill
		line-width
		line-color
		line-cap
		line-join
		alpha
		blend     ; blend-mode?
		composite ; composite-mode?
		anti-alias

		matrix
		reset-matrix
		invert-matrix
		rotate
		scale
		skew
		translate
		transform
		close

		clip

		font

		push

		brush    ; an image stamped along a path
		;- aliases (for compatibility)
		fill-pen ; alias for `fill`
	]
	arg: [
		;- pattern/gradient modes
		pad
		tile
		flip
		tile-y
		flip-y
		tile-x
		tile-x-flip-y
		flip-x
		flip-x-tile-y
		;- gradient types:
		linear
		radial
		conic

		repeat
		reflect
		;- blend modes:
		source-over
		source-copy
		source-in
		source-out
		source-atop
		destination-over
		destination-copy
		destination-in
		destination-out
		destination-atop
		xor
		clear
		plus
		minus
		modulate
		multiply
		screen
		overlay
		darken
		lighten
		color-dodge
		color-burn
		linear-burn
		linear-light
		pin-light
		hard-light
		soft-light
		difference
		exclusion
		add
		;- line-join:
		miter        ; Sharp corners
		bevel        ; Bevel (cut-off corners)
		round        ; Round corners (also a line-cap)
		miter-round  ; Miter with rounded truncation
		miter-revert ; Miter with revert-to-bevel fallback
		;- arc types:
		open
		pie
		closed ; same as pie
		chord
		sweep
		large
		;- line-cap (`round` is listed with line-join):
		butt         ; Flat end perpendicular to line direction
		square       ; Square extension beyond endpoint
		round-in     ; Inner circular semicircle
		triangle     ; Triangle pointing away from endpoint
		triangle-in  ; Inner triangle
		vectorial    ; text drawn like a shape
		align        ; brush dabs rotated with the path
		stretch      ; brush image bent along the path, stretched to its length
	]
]

;; ---------------------------------------------------------------------------
;; Handle types registered by this extension (as AGGFontFace on the C side).
;;
;;     NAME  GET-types  SET-types  "description"
handles: [
	font-face: [
		"AGG font face (AGGFontFace)"
		;NAME         GET           SET   DESCRIPTION
		family        string!       none  "Family name (like Noto Sans)"
		style         string!       none  "Style name (like Regular or Bold Italic)"
		file          [file! none!] none  "File the font was read from"
		size          integer!      none  "Size of the font data in bytes"
		glyphs        integer!      none  "Number of glyphs"
		units-per-em  integer!      none  "Font units per EM square (the units of the metrics below)"
		ascender      integer!      none  "Height above the baseline, in font units"
		descender     integer!      none  "Depth below the baseline (negative), in font units"
		height        integer!      none  "Distance between two baselines, in font units"
		fixed-width   logic!        none  "Whether all glyphs have the same width"
	]
]

;; ---------------------------------------------------------------------------
;; Commands.
;; The `_init` command is injected as the first one by the generator.
commands: [
	draw: [
		{Draws scalable vector graphics to an image}
		image    [image! pair!] "Target image, or a size of a new one"
		commands [block!]       "The draw dialect"
	]
	premultiply: [
		{Multiplies the colour channels of an image by its alpha, in place}
		image [image!] "Modified (all pixels, even when not at its head)"
		/back "Undoes the premultiplication instead"
	]
	font: [
		{Loads a font once, for the draw `font` command (so the draw does not read the file)}
		source [file! binary!] "Font file (TrueType, OpenType, ...), or its data"
	]
	log-level: [
		"Returns how `draw` reports invalid commands (see `set-log-level`)"
	]
	set-log-level: [
		"Sets how `draw` reports invalid commands. Returns the previous level."
		level [integer!] "0 = silent (skipped), 1 = warning (printed and skipped), 2 = error (thrown), 3 = debug (as 2, and every command is traced)"
	]
	;; A scratch pad for quick native experiments - not part of the module's
	;; interface. Enable it here AND in the nest file (which leaves
	;; %src/agg-commands-test.cpp out of the build) at the same time; the
	;; command must stay LAST, so that enabling it cannot move the indices of
	;; the commands above.
	;test: [
	;	{Draws a hardcoded test scene into an image (used for quick native experiments)}
	;	image [image! pair!] "Target image, or a size of a new one"
	;]
]
