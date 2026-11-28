Rebol [
	Title:   "Rebol/AGG extension CI test"
	Needs:   3.22.5
	Purpose: {
		Exercises the `draw` dialect of the extension.

		The drawing checks read the pixels back out of the target image.
		Only fully opaque fills are compared by value; the sampled pixels are
		kept away from antialiased edges, so the suite does not depend on
		AGG's exact rasterization.

		Nothing here needs a display or writes a file. One test starts a
		child interpreter to see what the extension prints; it is skipped
		when no child process can be started.

		Usage:
			r3 ci-test.r3            ;; full run
			r3 ci-test.r3 --quick    ;; skips the tests which start a process

		Exits with 1 if any assertion failed, so it can gate CI.
	}
]

print ["Running test on Rebol build:" mold to-block system/build]
system/options/quiet: false
system/options/log/rebol: 4

;; make sure that we load a fresh extension - the module directory may hold a
;; previously installed copy, which would import cleanly and quietly make
;; every test below meaningless.
try [system/modules/agg: none]

if CI?: any [
	"true" = get-env "CI"
	"true" = get-env "GITHUB_ACTIONS"
	"true" = get-env "TRAVIS"
	"true" = get-env "CIRCLECI"
	"true" = get-env "GITLAB_CI"
][
	;; configure modules location for the CI test
	system/options/modules: dirize to-rebol-file any [
		get-env 'REBOL_MODULES_DIR
		system/options/modules
	]
]

;; Honour an explicit directory outside CI as well, so a local run can be
;; pointed at the build output without pretending to be a CI runner.
if all [not CI?  modules-dir: get-env 'REBOL_MODULES_DIR][
	system/options/modules: dirize to-rebol-file modules-dir
]

;; NOTE: nothing is exported; the commands are reached through the module.
;; `draw` is bound here so the tests read like the docs.
agg: import 'agg

print as-yellow "Content of the module..."
? agg

draw: :agg/draw

;;=============================================================================
;; Minimal self-contained harness
;;=============================================================================

test-count: 0
fail-count: 0
skip-count: 0
failed: copy []

group: func ["Starts a named group of tests" name [string!]][
	print ajoin [lf as-yellow "== " as-yellow name]
]

;; NOTE: plain `func` with explicit locals - `function` would collect the
;; counter set-words as locals and the totals would never move.
;;
;; A test block must EVALUATE to true; anything else counts as a failure and
;; is printed as the detail, so a check can hand back a string saying what
;; went wrong. Never use `return` inside one - it would return from
;; `--test--` itself and the result would never be counted.
--test--: func [
	"Passes when the code block evaluates to true"
	name [string!]
	code [block!]
	/local result
][
	test-count: test-count + 1
	result: try code
	case [
		error? :result [
			fail-count: fail-count + 1
			append failed name
			print [as-red "[FAIL]" name]
			print [as-red "      " mold/flat :result]
		]
		:result = true [
			print [as-green "[ ok ]" name]
		]
		true [
			fail-count: fail-count + 1
			append failed name
			print [as-red "[FAIL]" name "=>" mold/flat/part :result 60]
		]
	]
	:result
]

--skip--: func ["Counts a test which cannot run here" name [string!]][
	skip-count: skip-count + 1
	print [as-purple "[skip]" name]
]

--rejects--: func [
	"Checks that the code is refused with an error"
	label [string!]
	code  [block!]
][
	--test-- ajoin [label " is refused"] compose/only [error? try (code)]
]

;; Compares a result with what it should be and hands back the actual value
;; when they differ, so the failure line shows it.
is?: func ["Compares a value with the expected one" value expected][
	any [value == expected  ajoin ["got " mold/flat value]]
]

summary: does [
	print ajoin [lf as-yellow "-----------------------------------------------------------------------------"]
	print [
		"tests:" test-count
		as-green ajoin ["passed: " test-count - fail-count - skip-count]
		either fail-count > 0 [as-red ajoin ["failed: " fail-count]][ajoin ["failed: " fail-count]]
		as-purple ajoin ["skipped: " skip-count]
	]
	if fail-count > 0 [
		print as-red ajoin ["^/Failed tests:^/  " mold/flat failed]
	]
	print ""
	quit/return either fail-count > 0 [1][0]
]

;;=============================================================================
;; Options and fixtures
;;=============================================================================

args: system/options/args
quick?: did find args "--quick" ;; skips the tests which start a process

;; Pixel accessors. X and Y are ZERO based, like the coordinates of the draw
;; dialect itself; the image index is one based.
;; A fetched pixel is always a four byte tuple (see Set_Tuple_Pixel in the
;; interpreter), so the alpha is always there.
px: func ["Returns the RGB of one pixel" img [image!] x [integer!] y [integer!] /local t][
	t: img/(1 + x + (y * img/width))
	t/4: none ;; removes alpha
	t
]
pa: func ["Returns the alpha of one pixel" img [image!] x [integer!] y [integer!]][
	img/(1 + x + (y * img/width))/4
]

;; Colors which come out of a gradient are sampled at the pixel's center, so
;; even the pixel over the first stop is already a step into the gradient.
near?: func [
	"Compares two colors, allowing for a small difference in each channel"
	color [tuple!] expected [tuple!]
	/within diff [integer!]
	/local n
][
	n: 0
	repeat i 3 [n: max n absolute color/:i - expected/:i]
	any [
		n <= any [diff 6]
		ajoin ["got " mold color " instead of " mold expected]
	]
]

;; For antialiased edges: which color dominates a pixel.
red?:   func ["Mostly red?"   c [tuple!]][all [c/1 > 200  c/2 < 60  c/3 < 60]]
white?: func ["Mostly white?" c [tuple!]][all [c/1 > 200  c/2 > 200  c/3 > 200]]

;; A 4x4 fully opaque green image, used as a fill pattern.
;; NOTE: made by `make image!`, not by `draw`, so that the fixtures do not
;; depend on the code under test.
src: make image! reduce [4x4 0.255.0]

;;=============================================================================
group "Module surface"
;;=============================================================================

--test-- "module imported"   [module? agg]
--test-- "draw is a command" [command? :agg/draw]
;; `_init` is generated, called once when the module body evaluates and then
;; protected/hidden - it must not be reachable from the outside.
--test-- "_init is hidden"   [none? in agg '_init]
;; `test` is a scratch pad for native experiments and is commented out in
;; the specification - a build which exposes it was made with it enabled.
--test-- "test is not part of the module" [none? in agg 'test]
--test-- "premultiply is a command" [command? :agg/premultiply]
--test-- "init-words is gone" [none? in agg 'init-words]
--test-- "draw documents itself" [
	spec: spec-of :agg/draw
	all [string? first spec  not empty? first spec]
]

;;=============================================================================
group "draw: the target image"
;;=============================================================================

--test-- "a pair! makes a new image" [image? img: draw 8x8 [pen off fill 255.0.0 box 0x0 8x8]]
--test-- "the new image has the size given" [is? img/size 8x8]
--test-- "the new image is filled"  [is? (px img 4 4) 255.0.0]
--test-- "an image! is drawn into in place" [
	im: make image! 8x8
	draw im [pen off fill 0.0.255 box 0x0 8x8]
	is? (px im 4 4) 0.0.255
]
--test-- "the image which was drawn into is the one returned" [
	im: make image! 4x4
	out: draw im [pen off fill 255.0.0 box 0x0 4x4]
	all [image? out  (px out 2 2) == 255.0.0  (px im 2 2) == 255.0.0]
]
--test-- "an empty dialect leaves the image alone" [
	im: make image! 4x4
	draw im []
	is? (px im 0 0) 255.255.255
]

--rejects-- "draw with a string as the target" [draw "nope" []]
--rejects-- "draw with a string as commands"   [draw 8x8 "nope"]

;; The scene the extension was first tested with.
--test-- "pentagram scene" [
	texture: any [
		attempt [load %test/assets/texture.jpeg]
		src ;; a host without a JPEG codec
	]
	unless image? texture [texture: src]
	pentagram: [
		move 0x-150        ;; Top point
		line-by 88x271     ;; To bottom-right
		line-by -231x-167  ;; To left
		line-by 286x0      ;; To right
		line-by -231x167   ;; To bottom-left
		line-by 88x-271    ;; Back to top
	]
	image? draw 480x480 [
		alpha 30%
		fill :texture fill-all
		alpha 100%
		translate 240x240
		pen green fill off line-width 6
		shape :pentagram
		scale 120%
		pen red
		shape :pentagram
	]
]

;;=============================================================================
group "draw: geometry"
;;=============================================================================

;; NOTE: the ellipse's center used to take its y from the corner's x, so the
;; shape was misplaced whenever the two differed.
--test-- "ellipse is placed by its top-left corner" [
	d: draw 16x16 [pen off fill 255.0.0 ellipse 2x8 12x6]
	all [
		(px d 8 11) == 255.0.0      ;; center: 2 + 6, 8 + 3
		(px d 8 5) == 255.255.255   ;; where a center at 2 + 3 would be
	]
]
--test-- "ellipse fits its bounding box" [
	d: draw 16x16 [pen off fill 255.0.0 ellipse 2x8 12x6]
	all [
		(px d 3 11) == 255.0.0       ;; near the left end
		(px d 12 11) == 255.0.0      ;; near the right end
		(px d 8 7) == 255.255.255    ;; above the box
		(px d 8 15) == 255.255.255   ;; below the box
	]
]
--test-- "circle is placed by its center" [
	d: draw 16x16 [pen off fill 255.0.0 circle 4x11 3]
	all [(px d 4 11) == 255.0.0  (px d 11 4) == 255.255.255]
]
--test-- "circle takes an optional second radius" [
	d: draw 16x16 [pen off fill 255.0.0 circle 8x8 7 2]
	all [(px d 2 8) == 255.0.0  (px d 8 3) == 255.255.255]
]
;; Arcs: the quarter from 0 to 90 degrees is the lower right one (y grows
;; downwards). Around the center (8, 8) with radius 7, the pixel (10, 10) is
;; inside a pie but outside a chord (x + y = 23), (12, 12) is inside both.
;; Both are near an edge, so only the dominant color is checked.
--test-- "a filled arc without a type is closed by a chord" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90]
	all [red? px d 12 12  white? px d 10 10]
]
--test-- "arc open" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 open]
	all [red? px d 12 12  white? px d 10 10]
]
--test-- "arc pie" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 pie]
	all [red? px d 12 12  red? px d 10 10]
]
--test-- "arc chord" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 chord]
	all [red? px d 12 12  white? px d 10 10]
]
--test-- "arc closed is the same as pie" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 closed]
	all [red? px d 12 12  red? px d 10 10]
]
--test-- "the type may be a lit-word" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 'pie]
	red? px d 10 10
]
;; NOTE: any argument word after an arc used to be taken for its type - and
;; one which was not a type dropped the arc. `triangle` and `clear` are such
;; words, being command names as well.
--test-- "an arc followed by a triangle draws both" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 triangle 0x0 4x0 0x4]
	all [red? px d 12 12  red? px d 1 1]
]
--test-- "an arc with a type followed by a triangle draws both" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 pie triangle 0x0 4x0 0x4]
	all [red? px d 10 10  red? px d 1 1]
]
--test-- "an arc at the end of the block" [
	d: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90]
	red? px d 12 12
]
--test-- "box takes two corners" [
	d: draw 16x16 [pen off fill 255.0.0 box 2x8 6x14]
	all [(px d 4 11) == 255.0.0  (px d 4 4) == 255.255.255  (px d 10 11) == 255.255.255]
]
--test-- "rect takes a corner and a size" [
	d: draw 16x16 [pen off fill 255.0.0 rect 2x8 4x6]
	all [(px d 4 11) == 255.0.0  (px d 7 11) == 255.255.255  (px d 4 15) == 255.255.255]
]

;; NOTE: the spec used to call a number given to point-size a radius.
dot: func [size] [draw 16x16 compose [pen off fill 255.0.0 point-size (size) point 8x8]]
--test-- "point-size is the diameter" [
	d: dot 8   ;; 4 to 12
	all [red? px d 5 8  red? px d 10 8  white? px d 2 8  white? px d 13 8]
]
--test-- "point-size as a pair is the width and height" [
	d: dot 8x4 ;; 4 to 12, 6 to 10
	all [red? px d 5 8  red? px d 8 7  white? px d 8 4  white? px d 8 11]
]
--test-- "several points at once" [
	d: draw 16x16 [pen off fill 255.0.0 point-size 4 point 4x4 12x12]
	all [red? px d 4 4  red? px d 12 12  white? px d 8 8]
]

;; NOTE: the spec asked for three or more polygon points; fewer are taken
;; too, and are only stroked, as there is nothing to fill.
--test-- "a polygon of two points is stroked" [
	d: draw 16x16 [pen 0.0.0 fill 255.0.0 line-width 2 polygon 2x8 14x8]
	all [(px d 8 8) == 0.0.0  white? px d 8 4]
]
--test-- "polygon points as pairs, a block or a vector" [
	a: draw 16x16 [pen off fill 255.0.0 polygon 2x2 14x2 8x14]
	b: draw 16x16 [pen off fill 255.0.0 polygon [2x2 14x2 8x14]]
	c: draw 16x16 [pen off fill 255.0.0 polygon #(float64! [2 2 14 2 8 14])]
	all [a == b  a == c  red? px a 8 6]
]
--test-- "triangle vertices as pairs, a block or a vector" [
	a: draw 16x16 [pen off fill 255.0.0 triangle 2x2 14x2 8x14]
	b: draw 16x16 [pen off fill 255.0.0 triangle [2x2 14x2 8x14]]
	c: draw 16x16 [pen off fill 255.0.0 triangle #(float64! [2 2 14 2 8 14])]
	all [a == b  a == c  red? px a 8 6]
]

;; Bézier splines from a start point: cubic (control1 control2 end) or quad
;; (control end) segments; with -by, relative to each segment's start.
curves: func [spec] [draw 20x20 compose [fill off pen 255.0.0 line-width 2 (spec)]]
--test-- "cubic is the path's curve" [
	(curves [cubic 2x18 2x2 18x2 18x18]) == curves [shape [move 2x18 curve 2x2 18x2 18x18]]
]
--test-- "quad is the path's qcurve" [
	a: curves [quad 2x18 10x2 18x18]
	all [
		a == curves [shape [move 2x18 qcurve 10x2 18x18]]
		a <> curves [cubic 2x18 10x2 10x2 18x18]   ;; (not the same curve)
		red? px a 10 10
	]
]
--test-- "quad with several segments" [
	(curves [quad 2x10 6x2 10x10 14x18 18x10])
	== curves [shape [move 2x10 qcurve 6x2 10x10 14x18 18x10]]
]
--test-- "cubic-by is relative to each segment's start" [
	(curves [cubic-by 2x18 0x-16 16x-16 16x0]) == curves [cubic 2x18 2x2 18x2 18x18]
]
--test-- "cubic-by with several segments" [
	(curves [cubic-by 2x10 0x-8 8x-8 8x0  0x8 8x8 8x0])
	== curves [cubic 2x10 2x2 10x2 10x10 10x18 18x18 18x10]
]
--test-- "quad-by is relative to each segment's start" [
	(curves [quad-by 2x10 4x-8 8x0 4x8 8x0]) == curves [quad 2x10 6x2 10x10 14x18 18x10]
]
--test-- "quad and quad-by fill" [
	d: draw 20x20 [pen off fill 255.0.0 quad-by 2x18 8x-16 16x0]
	all [red? px d 10 14  white? px d 10 2]
]

;;=============================================================================
group "draw: colors"
;;=============================================================================

;; NOTE: colors used to be converted from sRGB to linear on their way to the
;; renderer (Agg2D's user color type was srgba8), which changed 73 of the 256
;; levels of each channel.
--test-- "a fill draws every gray level as given" [
	bad: copy []
	repeat v 256 [
		c: as-color v - 1 v - 1 v - 1
		d: draw 4x4 compose [pen off fill (c) box 0x0 4x4]
		if c <> px d 2 2 [append bad v - 1]
	]
	any [empty? bad  reform [length? bad "levels changed, first:" mold copy/part bad 8]]
]
--test-- "a fill keeps the channels apart" [
	d: draw 4x4 [pen off fill 75.150.225 box 0x0 4x4]
	is? (px d 2 2) 75.150.225
]
--test-- "a pen draws every gray level as given" [
	bad: copy []
	repeat v 256 [
		c: as-color v - 1 v - 1 v - 1
		d: draw 8x8 compose [fill off pen (c) line-width 6 line 0x4 8x4]
		if c <> px d 4 4 [append bad v - 1]
	]
	any [empty? bad  reform [length? bad "levels changed, first:" mold copy/part bad 8]]
]
--test-- "clear makes a rectangle transparent" [
	d: draw 16x16 [pen off fill 255.0.0 fill-all clear 4x4 12x12]
	all [0 == pa d 8 8  255 == pa d 2 2  255 == pa d 13 8  red? px d 2 2]
]
--test-- "clear does not use the fill, alpha or blend mode" [
	a: draw 16x16 [pen off fill 255.0.0 fill-all clear 4x4 12x12]
	b: draw 16x16 [pen off fill 255.0.0 fill-all  fill 0.255.0 alpha 50% blend multiply  clear 4x4 12x12]
	a == b
]
--test-- "clear keeps the state" [
	a: draw 16x16 [pen off fill 0.0.255 alpha 50% clear 0x0 2x2 box 4x4 12x12]
	b: draw 16x16 [pen off fill 0.0.255 alpha 50% box 4x4 12x12]
	all [(px a 8 8) == px b 8 8  (pa a 8 8) == pa b 8 8  0 == pa a 1 1]
]
--test-- "clear through the matrix" [
	d: draw 16x16 [pen off fill 255.0.0 fill-all translate 4x4 scale 2 clear 0x0 2x2]
	all [0 == pa d 6 6  255 == pa d 9 9  255 == pa d 3 3]
]
--test-- "clear within the clip area" [
	d: draw 16x16 [pen off fill 255.0.0 fill-all clip 0x0 8x16 clear 0x0 16x16]
	all [0 == pa d 4 8  255 == pa d 12 8]
]
--test-- "clear's antialiased edge is partly cleared" [
	a: pa draw 16x16 [pen off fill 255.0.0 fill-all clear 4x4 8.5x12] 8 8
	all [a > 0  a < 255]
]
--test-- "clear-clip uses the color as given" [
	d: draw 4x4 [clear-clip 75.150.225]
	is? (px d 2 2) 75.150.225
]
--test-- "a translucent fill is blended with the image" [
	d: draw 4x4 [pen off fill 255.0.0.128 box 0x0 4x4]
	near?/within (px d 2 2) 255.127.127 2
]

;;=============================================================================
group "draw: the matrix"
;;=============================================================================

;; `transform center angle scale-x scale-y offset` moves the center to the
;; origin, scales, rotates, and moves it back plus the offset - all in the
;; current coordinates, like the single commands.
;; NOTE: it used to be applied after the current matrix, in screen coordinates.
--test-- "transform without an earlier matrix" [
	d: draw 16x16 [transform 0x0 0 1 1 4x4 pen off fill 255.0.0 box 0x0 4x4]
	all [(px d 6 6) == 255.0.0  (px d 2 2) == 255.255.255]
]
--test-- "transform scales in the current coordinates" [
	;; the box 0x0..2x2 scaled by 2 is 0x0..4x4, which the translate moves to 8x8..12x12
	d: draw 16x16 [translate 8x8 transform 0x0 0 2 2 0x0 pen off fill 255.0.0 box 0x0 2x2]
	all [(px d 10 10) == 255.0.0  (px d 2 2) == 255.255.255  (px d 14 14) == 255.255.255]
]
--test-- "transform rotates around a center in the current coordinates" [
	a: draw 16x16 [translate 4x4 transform 4x4 180 1 1 0x0 pen off fill 255.0.0 box 0x0 4x4]
	b: draw 16x16 [translate 4x4 rotate 180 4x4 pen off fill 255.0.0 box 0x0 4x4]
	a == b
]
--test-- "transform is the same as its single steps" [
	a: draw 32x32 [
		translate 2x3
		transform 4x4 90 2 1 3x2
		pen off fill 255.0.0 box 0x0 4x2
	]
	b: draw 32x32 [
		translate 2x3
		translate 7x6 rotate 90 scale 2x1 translate -4x-4  ;; offset + center, ..., -center
		pen off fill 255.0.0 box 0x0 4x2
	]
	a == b
]
--test-- "the center is optional" [
	a: draw 16x16 [translate 8x8 transform 90 2 1 0x0 pen off fill 255.0.0 box 0x0 2x2]
	b: draw 16x16 [translate 8x8 transform 0x0 90 2 1 0x0 pen off fill 255.0.0 box 0x0 2x2]
	a == b
]
;; Each transform works in the current coordinates - the ones the following
;; commands are drawn in - like in SVG, Canvas or PostScript. So a block keeps
;; its shape under any transform set before it.
--test-- "translate after scale is in the scaled units" [
	d: draw 16x16 [clear-all scale 2 translate 4x0 pen off fill 255.0.0 box 0x0 2x2]
	all [(px d 9 1) == 255.0.0  0 == pa d 5 1]
]
--test-- "scale after translate keeps the translation" [
	d: draw 16x16 [clear-all translate 4x0 scale 2 pen off fill 255.0.0 box 0x0 2x2]
	all [(px d 5 1) == 255.0.0  (px d 7 3) == 255.0.0  0 == pa d 9 1]
]
--test-- "a rotate pivot is in the current coordinates" [
	;; 0x0..2x2 turned around (2, 2) is 2x2..4x4, scaled to 4x4..8x8
	d: draw 16x16 [clear-all scale 2 rotate 180 2x2 pen off fill 255.0.0 box 0x0 2x2]
	all [(px d 6 6) == 255.0.0  0 == pa d 1 1]
]
;; A pivot is a point in the current coordinates, like everything else.
;; NOTE: the pivot forms used to be applied after the current matrix - in
;; screen coordinates - so an earlier translate or scale moved the drawing.
--test-- "rotate around the origin is rotate without a pivot" [
	a: draw 16x16 [translate 8x8 rotate 90 pen off fill 255.0.0 box 0x0 4x2]
	b: draw 16x16 [translate 8x8 rotate 90 0x0 pen off fill 255.0.0 box 0x0 4x2]
	a == b
]
--test-- "rotate around a pivot after a translate" [
	;; the box 0x0..4x4 turned by 180 degrees around (4, 4) is 4x4..8x8,
	;; which the translate moves to 8x8..12x12
	d: draw 16x16 [translate 4x4 rotate 180 4x4 pen off fill 255.0.0 box 0x0 4x4]
	all [(px d 10 10) == 255.0.0  (px d 6 6) == 255.255.255]
]
--test-- "rotate around a pivot after a scale" [
	;; the box 0x0..2x2 turned by 180 degrees around (2, 2) is 2x2..4x4,
	;; which the scale makes 4x4..8x8
	d: draw 16x16 [scale 2 rotate 180 2x2 pen off fill 255.0.0 box 0x0 2x2]
	all [(px d 6 6) == 255.0.0  (px d 2 2) == 255.255.255  (px d 10 10) == 255.255.255]
]
;; NOTE: the translations below have a y part - an x shear and a translation
;; along x alone commute, so they could not show the difference.
--test-- "skew around the origin is skew without a pivot" [
	a: draw 32x16 [translate 8x4 skew 30x0 pen off fill 255.0.0 box 0x0 4x8]
	b: draw 32x16 [translate 8x4 skew 30x0 0x0 pen off fill 255.0.0 box 0x0 4x8]
	a == b
]
--test-- "skew around a pivot after a translate" [
	;; (x, y) -> (x + y - 8, y), then moved by 8x4: at the local y = 6 (the
	;; screen y = 10) the box spans the screen x = 6..10
	d: draw 32x16 [translate 8x4 skew 45x0 0x8 pen off fill 255.0.0 box 0x0 4x8]
	all [(px d 7 10) == 255.0.0  (px d 12 10) == 255.255.255]
]
;; NOTE: a single number used to set both angles, and `skew 45` collapsed
;; everything onto a line (the matrix [1 1; 1 1] is degenerate). It is the
;; x angle only.
--test-- "skew with a number is the x angle" [
	a: draw 32x16 [pen off fill 255.0.0 skew 45 box 0x0 4x16]
	b: draw 32x16 [pen off fill 255.0.0 skew 45x0 box 0x0 4x16]
	a == b
]
--test-- "skew 45 does not collapse the drawing" [
	;; (x, y) -> (x + y, y): at y = 2 the box spans x = 2..6, at y = 12 x = 12..16
	d: draw 32x16 [pen off fill 255.0.0 skew 45 box 0x0 4x16]
	all [(px d 3 2) == 255.0.0  (px d 13 12) == 255.0.0  (px d 3 12) == 255.255.255]
]
--test-- "skew with a number and a pivot" [
	a: draw 32x16 [pen off fill 255.0.0 skew 45 0x8 box 0x0 4x16]
	b: draw 32x16 [pen off fill 255.0.0 skew 45x0 0x8 box 0x0 4x16]
	a == b
]
;; NOTE: the skew angles are in degrees, but they used to be passed on as
;; radians - so `skew 45x0` sheared by tan(45 rad), about 1.62, not by 1.
;; A shear by 45 degrees moves a point sideways by its distance from the axis.
--test-- "skew x is in degrees" [
	;; (x, y) -> (x + y, y): at y = 12 the box spans x = 12..16
	d: draw 32x16 [pen off fill 255.0.0 skew 45x0 box 0x0 4x16]
	all [(px d 13 12) == 255.0.0  (px d 2 12) == 255.255.255  (px d 18 12) == 255.255.255]
]
--test-- "skew y is in degrees" [
	;; (x, y) -> (x, y + x): at x = 12 the box spans y = 12..16
	d: draw 16x32 [pen off fill 255.0.0 skew 0x45 box 0x0 16x4]
	all [(px d 12 13) == 255.0.0  (px d 12 2) == 255.255.255  (px d 12 18) == 255.255.255]
]
--test-- "skew around a pivot is in degrees" [
	;; (x, y) -> (x + y - 8, y): at y = 12 the box spans x = 4..8
	d: draw 32x16 [pen off fill 255.0.0 skew 45x0 0x8 box 0x0 4x16]
	all [(px d 5 12) == 255.0.0  (px d 1 12) == 255.255.255  (px d 10 12) == 255.255.255]
]
--test-- "a small skew is a small shear" [
	;; 10 degrees: at y = 15 the box is shifted by about 2.6 pixels
	d: draw 16x16 [pen off fill 255.0.0 skew 10x0 box 0x0 8x16]
	all [(px d 4 15) == 255.0.0  (px d 9 15) == 255.0.0  (px d 1 15) == 255.255.255]
]

;;=============================================================================
group "draw: gradients and the matrix"
;;=============================================================================

;; A gradient is defined in the same coordinates as the shape it fills, so it
;; must be transformed together with it. The checks compare two points which
;; are at the same distance from the gradient's center (or at the same angle)
;; in those coordinates - they must get the same color.
;; NOTE: radial and conic gradients used to take only the translation from
;; the matrix (and a radius scaled by the average), so a non-uniform scale
;; left a screen-space circle under the ellipse, and a rotation did not turn
;; the conic gradient's start.
--test-- "a linear gradient is translated with the shape" [
	d: draw 16x16 [translate 8x0 pen off fill 'linear [255.0.0 0.0.255] 0x0 8x0 box 0x0 8x16]
	l: px d 9 8
	r: px d 14 8
	any [all [l/1 > l/3  r/3 > r/1]  reform ["left" mold l "right" mold r]]
]
--test-- "a linear gradient is rotated with the shape" [
	;; rotated by 90 degrees, the gradient runs from the top to the bottom
	d: draw 16x16 [
		translate 8x8 rotate 90
		pen off fill 'linear [255.0.0 0.0.255] -8x0 8x0 box -8x-8 8x8
	]
	t: px d 8 1
	b: px d 8 14
	any [
		all [t/1 > t/3  b/3 > b/1  (px d 2 4) == (px d 13 4)]
		reform ["top" mold t "bottom" mold b]
	]
]
--test-- "a radial gradient is translated with the shape" [
	d: draw 16x16 [translate 4x4 pen off fill 'radial [255.0.0 0.0.255] 4x4 4 box -4x-4 12x12]
	c: px d 8 8
	e: px d 15 15
	any [all [c/1 > c/3  e/3 > e/1]  reform ["center" mold c "corner" mold e]]
]
--test-- "a radial gradient is scaled with the shape" [
	d: draw 32x32 [scale 2 pen off fill 'radial [0.0.0 255.255.255] 8x8 8 box 0x0 16x16]
	;; 8 screen pixels from the center at (16, 16) is half the radius
	near?/within (px d 24 16) 128.128.128 16
]
;; NOTE: the half pixel translation puts the center onto the center of the
;; pixel (16, 8), where `px` samples - so the two pixels compared are exactly
;; half the radius away, one along each axis.
--test-- "a radial gradient follows a non-uniform scale" [
	;; the circle becomes an ellipse 16 wide and 8 high
	d: draw 32x16 [
		translate 0.5x0.5 scale 2x1
		pen off fill 'radial [0.0.0 255.255.255] 8x8 8 box 0x0 16x16
	]
	near?/within (px d 24 8) (px d 16 12) 6
]
--test-- "a radial pen gradient follows a non-uniform scale" [
	d: draw 32x16 [
		translate 0.5x0.5 scale 2x1
		fill off pen 'radial [0.0.0 255.255.255] 8x8 8
		line-width 16 line 0x8 16x8   ;; covers the whole image
	]
	near?/within (px d 24 8) (px d 16 12) 6
]
--test-- "a conic gradient is rotated with the shape" [
	;; rotated by 90 degrees, the start (the red) points down, not right
	;; (just after it clockwise, as the start is where the end meets it)
	d: draw 16x16 [
		translate 8x8 rotate 90
		pen off fill 'conic [255.0.0 0.0.255] 0x0 box -8x-8 8x8
	]
	down:  px d 6 14
	right: px d 14 8
	any [
		all [down/1 > down/3  down/1 > (right/1 + 60)]
		reform ["down" mold down "right" mold right]
	]
]

;;=============================================================================
group "draw: fill-all"
;;=============================================================================

;; NOTE: fill-all used to draw a stroked rectangle and then fill the lower
;; right triangle once more, so the pen drew a border and a translucent fill
;; was blended twice in that triangle.
--test-- "fill-all fills the whole image" [
	d: draw 8x8 [fill 255.0.0 fill-all]
	all [
		(px d 0 0) == 255.0.0
		(px d 7 0) == 255.0.0
		(px d 0 7) == 255.0.0
		(px d 7 7) == 255.0.0
	]
]
--test-- "fill-all does not stroke" [
	d: draw 8x8 [pen 0.0.0 line-width 4 fill 255.0.0 fill-all]
	all [
		(px d 0 0) == 255.0.0
		(px d 4 0) == 255.0.0
	]
]
--test-- "a translucent fill-all is the same everywhere" [
	d: draw 8x8 [fill 255.0.0.128 fill-all]
	all [
		(px d 1 6) == (px d 6 1)
		(px d 6 6) == (px d 1 1)
		near?/within (px d 4 4) 255.127.127 2
	]
]
--test-- "fill-all with alpha is the same everywhere" [
	d: draw 8x8 [alpha 50% fill 255.0.0 fill-all]
	all [
		(px d 1 6) == (px d 6 1)
		(px d 6 6) == (px d 1 1)
	]
]
--test-- "fill-all ignores the matrix" [
	d: draw 8x8 [translate 4x4 scale 0.5 fill 255.0.0 fill-all]
	all [(px d 0 0) == 255.0.0  (px d 7 7) == 255.0.0]
]
--test-- "fill-all keeps the matrix for what follows" [
	d: draw 8x8 [translate 4x4 fill 255.0.0 fill-all pen off fill 0.255.0 box 0x0 2x2]
	all [(px d 5 5) == 0.255.0  (px d 1 1) == 255.0.0]
]
--test-- "fill-all is clipped" [
	d: draw 8x8 [clip 0x0 4x4 fill 255.0.0 fill-all]
	all [(px d 1 1) == 255.0.0  (px d 6 6) == 255.255.255]
]
--test-- "fill-all with an image fill" [
	d: draw 8x8 [fill src fill-all]
	all [(px d 0 0) == 0.255.0  (px d 3 3) == 0.255.0]
]
--test-- "fill-all with a gradient" [
	d: draw 16x16 [fill 'linear [255.0.0 0.0.255] 0x0 16x0 fill-all]
	l: px d 1 2
	r: px d 14 13
	any [all [l/1 > l/3  r/3 > r/1]  reform ["left" mold l "right" mold r]]
]

;;=============================================================================
group "draw: gradients"
;;=============================================================================

;; NOTE: the spread (pad/repeat/reflect) is optional and defaults to pad. It
;; used to be read from an uninitialized member, so a gradient without an
;; explicit spread drew nothing at all - or something, depending on garbage.
;; Only the direction is checked here, not the colors' precision.
--test-- "a linear fill gradient draws without a spread" [
	d: draw 16x16 [pen off fill 'linear [255.0.0 0.0.255] 0x0 16x0 box 0x0 16x16]
	l: px d 1 8
	r: px d 14 8
	any [
		all [l/1 > l/3  r/3 > r/1  l/2 < 50  r/2 < 50]
		reform ["left" mold l "right" mold r]
	]
]
--test-- "a linear pen gradient draws without a spread" [
	d: draw 16x16 [fill off pen 'linear [255.0.0 0.0.255] 0x0 16x0 line-width 8 line 0x8 16x8]
	l: px d 1 8
	r: px d 14 8
	any [
		all [l/1 > l/3  r/3 > r/1]
		reform ["left" mold l "right" mold r]
	]
]
--test-- "a radial fill gradient draws without a spread" [
	d: draw 16x16 [pen off fill 'radial [255.0.0 0.0.255] 8x8 8 box 0x0 16x16]
	c: px d 8 8
	e: px d 0 0
	any [
		all [c/1 > c/3  e/3 > e/1]
		reform ["center" mold c "corner" mold e]
	]
]
;; Like in Blend2D, a conic gradient goes over the full turn, clockwise from
;; the right, and takes an optional start angle (in radians) and repeat count.
;; NOTE: it used to be symmetric around the x axis (AGG's gradient_conic uses
;; the absolute angle), so it went to the end color and back over the turn.
conic-at: func [spec] [
	draw 16x16 compose [pen off fill 'conic [255.0.0 0.0.255] 8x8 (spec) box 0x0 16x16]
]
--test-- "a conic fill gradient goes over the full turn" [
	d: conic-at []
	r: px d 14 9   ;; just after the start: red
	u: px d 14 6   ;; just before the end: blue
	l: px d 1 8    ;; halfway
	any [
		all [r/1 > 200  r/3 < 50  u/3 > 200  u/1 < 50  40 > absolute l/1 - l/3]
		reform ["right" mold r "up" mold u "left" mold l]
	]
]
--test-- "a conic gradient's start angle" [
	d: conic-at [1.5707963]   ;; starts down
	b: px d 6 14              ;; just after the start (clockwise): red
	a: px d 9 14              ;; just before the end: blue
	any [
		all [b/1 > 200  b/3 < 50  a/3 > 200  a/1 < 50]
		reform ["after" mold b "before" mold a]
	]
]
--test-- "a conic gradient's repeat count" [
	d: conic-at [0 2]         ;; the half turns are the same
	all [
		true == near?/within (px d 8 14) (px d 7 1) 12
		true == near?/within (px d 13 13) (px d 2 2) 12
		string? near?/within (px d 8 14) (px d 13 13) 40
	]
]
--test-- "a conic gradient without the repeat count" [
	(conic-at [0]) == conic-at [0 1]
]
--test-- "a conic gradient's angle and repeat in a pen" [
	d: draw 16x16 [fill off pen conic [255.0.0 0.0.255] 8x8 0 2 line-width 4 box 2x2 14x14]
	near?/within (px d 8 13) (px d 7 2) 12
]
;; Like in the Blend2D extension, a radial gradient takes an optional focal
;; point between its center and radius.
;; NOTE: a focal point used to make the whole fill skipped.
bw: [255.255.255 0.0.0]
radial-at: func [focal] [
	draw 16x16 compose/deep [pen off fill radial [(bw)] 8x8 (focal) 8 box 0x0 16x16]
]
--test-- "a focal point at the center is the plain radial gradient" [
	a: radial-at 8x8
	b: draw 16x16 compose/deep [pen off fill radial [(bw)] 8x8 8 box 0x0 16x16]
	all [
		near?/within (px a 8 8)  (px b 8 8)  2
		near?/within (px a 3 8)  (px b 3 8)  2
		near?/within (px a 12 5) (px b 12 5) 2
	]
]
--test-- "the focal point is where the gradient starts" [
	d: radial-at 4x8
	l: px d 4 8  r: px d 12 8
	any [all [l/1 > 230  r/1 < (l/1 - 60)]  reform ["at the focus" mold l "opposite" mold r]]
]
--test-- "the gradient still ends on the circle" [
	a: radial-at 4x8
	b: radial-at 8x8
	;; outside the circle both are the last color
	all [(px a 15 15) == 0.0.0  (px b 15 15) == 0.0.0]
]
--test-- "the focal point is transformed with the shape" [
	a: draw 16x16 compose/deep [pen off fill radial [(bw)] 8x8 4x8 8 box 0x0 16x16]
	b: draw 16x16 compose/deep [translate 4x4 pen off fill radial [(bw)] 4x4 0x4 8 box -4x-4 12x12]
	near?/within (px a 4 8) (px b 4 8) 2
]
--test-- "a focal point outside the circle is moved onto it" [
	d: radial-at -20x8
	t: px d 1 8
	any [t/1 > 200  reform ["got" mold t]]
]
--test-- "a pen gradient takes a focal point too" [
	d: draw 16x16 compose/deep [fill off pen radial [(bw)] 8x8 4x8 8 line-width 4 line 0x8 16x8]
	l: px d 4 8  r: px d 12 8
	any [l/1 > (r/1 + 60)  reform ["got" mold l mold r]]
]
--test-- "the Blend2D form with inline colors" [
	d: draw 48x48 [fill radial 255.255.255 0 95.175.223 0.5 47.95.223 1 24x24 12x12 21 circle 24x24 20]
	all [(px d 12 12) <> (px d 36 36)  (px d 12 12) <> 128.128.128]
]

--test-- "a gradient without a spread draws the same each time" [
	blk: [pen off fill 'linear [255.0.0 0.0.255] 0x0 16x0 box 0x0 16x16]
	a: draw 16x16 blk
	b: draw 16x16 blk
	a == b
]
--test-- "pad is the default spread" [
	a: draw 16x16 [pen off fill 'linear [255.0.0 0.0.255] 4x0 12x0 box 0x0 16x16]
	b: draw 16x16 [pen off fill 'linear 'pad [255.0.0 0.0.255] 4x0 12x0 box 0x0 16x16]
	a == b
]
--test-- "repeat and reflect are accepted" [
	a: draw 16x16 [pen off fill 'linear 'repeat  [255.0.0 0.0.255] 0x0 4x0 box 0x0 16x16]
	b: draw 16x16 [pen off fill 'linear 'reflect [255.0.0 0.0.255] 0x0 4x0 box 0x0 16x16]
	all [
		(px a 8 8) <> 255.255.255
		(px b 8 8) <> 255.255.255
	]
]

;; The ramp's first entry must be exactly the first stop, so the part padded
;; before the gradient's start is that color. (Its entries used to be computed
;; from an index which was also incremented in the same expression, so the
;; result depended on the compiler's evaluation order.)
--test-- "the area padded before the start is the first color" [
	d: draw 16x16 [pen off fill 'linear [255.0.0 0.0.255] 8x0 16x0 box 0x0 16x16]
	is? (px d 2 8) 255.0.0
]
--test-- "the area padded before the start is the first color (with offsets)" [
	d: draw 16x16 [pen off fill 'linear [255.0.0 0.0 0.0.255 1.0] 8x0 16x0 box 0x0 16x16]
	is? (px d 2 8) 255.0.0
]
--test-- "the area padded after the end is the last color" [
	d: draw 16x16 [pen off fill 'linear [255.0.0 0.0.255] 0x0 8x0 box 0x0 16x16]
	near?/within (px d 14 8) 0.0.255 2
]
;; NOTE: the ramp had only four entries, so a long gradient came out in four
;; flat bands - and it was converted to sRGB and back on its way to the
;; renderer, which merged some of the levels in the highlights.
--test-- "a long gradient is smooth" [
	d: draw 256x4 [pen off fill 'linear [0.0.0 255.255.255] 0x0 256x0 box 0x0 256x4]
	seen: make map! []
	repeat x 256 [seen/(px d x - 1 2): true]
	any [250 < length? seen  reform ["only" length? seen "distinct colors"]]
]
--test-- "a gradient interpolates the stop values as given" [
	;; the middle of black to white is the middle of 0..255, not a gamma value
	d: draw 256x4 [pen off fill 'linear [0.0.0 255.255.255] 0x0 256x0 box 0x0 256x4]
	near?/within (px d 128 2) 128.128.128 2
]
--test-- "a pen gradient is smooth too" [
	d: draw 256x8 [fill off pen 'linear [0.0.0 255.255.255] 0x0 256x0 line-width 8 line 0x4 256x4]
	seen: make map! []
	repeat x 254 [seen/(px d x 4): true]
	any [240 < length? seen  reform ["only" length? seen "distinct colors"]]
]
--test-- "three stops run through the middle one" [
	d: draw 32x16 [pen off fill 'linear [255.0.0 0.255.0 0.0.255] 0x0 32x0 box 0x0 32x16]
	l: px d 1 8
	m: px d 16 8
	r: px d 30 8
	any [
		all [l/1 > l/2  m/2 > m/1  m/2 > m/3  r/3 > r/2]
		reform ["left" mold l "middle" mold m "right" mold r]
	]
]

;;=============================================================================
group "draw: fill and pen"
;;=============================================================================

;; Nothing is filled until a fill is set, like in the Blend2D extension.
;; NOTE: every shape used to be filled grey by default.
--test-- "no fill by default" [
	all [
		0 == pa draw 16x16 [clear-all pen off box 2x2 14x14] 8 8
		0 == pa draw 16x16 [clear-all pen off circle 8x8 6] 8 8
		0 == pa draw 16x16 [clear-all pen off polygon 2x2 14x2 14x14 2x14] 8 8
		0 == pa draw 16x16 [clear-all pen off shape [move 2x2 line 14x2 14x14 2x14 close]] 8 8
		0 == pa draw 16x16 [clear-all pen off triangle 2x2 14x2 8x14] 8 6
		0 == pa draw 16x16 [clear-all pen off point-size 8 point 8x8] 8 8
	]
]
--test-- "a shape is still stroked by default" [
	d: draw 16x16 [clear-all box 2x2 14x14]
	all [0 == pa d 8 8  0 < pa d 2 8]
]
--test-- "fill on fills with the last color" [
	d: draw 16x16 [clear-all pen off fill 255.0.0 fill off fill on box 2x2 14x14]
	(px d 8 8) == 255.0.0
]

--test-- "fill-pen is fill" [
	(draw 8x8 [pen off fill-pen 255.0.0 box 0x0 8x8]) == (draw 8x8 [pen off fill 255.0.0 box 0x0 8x8])
]
--test-- "line-color is pen" [
	(draw 8x8 [fill off line-color 255.0.0 line-width 4 line 0x4 8x4])
	== (draw 8x8 [fill off pen 255.0.0 line-width 4 line 0x4 8x4])
]
--test-- "fill none does not fill" [is? (px draw 8x8 [pen off fill none box 0x0 8x8] 4 4) 255.255.255]
--test-- "pen none does not stroke" [
	is? (px draw 8x8 [fill off pen none line-width 4 line 0x4 8x4] 4 4) 255.255.255
]
--test-- "pen does not take an image" [
	;; skipped, so the pen stays red
	t: make image! 2x2
	is? (px draw 8x8 [fill off pen 255.0.0 pen t line-width 4 line 0x4 8x4] 4 4) 255.0.0
]
--test-- "gradient colors inline are the same as in a block" [
	(draw 16x4 [pen off fill linear 255.0.0 0.0.255 0x0 16x0 box 0x0 16x4])
	== (draw 16x4 [pen off fill linear [255.0.0 0.0.255] 0x0 16x0 box 0x0 16x4])
]
--test-- "pen gradient colors inline are the same as in a block" [
	(draw 16x8 [fill off pen linear 255.0.0 0.0.255 0x0 16x0 line-width 8 line 0x4 16x4])
	== (draw 16x8 [fill off pen linear [255.0.0 0.0.255] 0x0 16x0 line-width 8 line 0x4 16x4])
]
--test-- "gradient colors with offsets" [
	;; blue from the middle on
	d: draw 16x4 [pen off fill linear [255.0.0 0 0.0.255 0.5] 0x0 16x0 box 0x0 16x4]
	all [(px d 10 2) == 0.0.255  (px d 14 2) == 0.0.255  (px d 4 2) <> 0.0.255]
]
--test-- "inline gradient colors with offsets" [
	(draw 16x4 [pen off fill linear 255.0.0 0 0.0.255 0.5 0x0 16x0 box 0x0 16x4])
	== (draw 16x4 [pen off fill linear [255.0.0 0 0.0.255 0.5] 0x0 16x0 box 0x0 16x4])
]
--test-- "a conic pen gradient" [
	d: draw 16x16 [fill off pen conic [255.0.0 0.0.255] 8x8 line-width 4 box 2x2 14x14]
	(px d 3 8) <> (px d 13 8)
]

;;=============================================================================
group "draw: keyword arguments"
;;=============================================================================

;; A keyword argument is a word - like in the Blend2D extension, Rebol 2 and
;; Red draw - and a lit-word works as well. It is recognized before it would
;; be evaluated, so a native named the same (`round`) or a variable named the
;; same (`linear`) does not hide it. A word whose value is a keyword works too,
;; and a get-word always means the value.
;; NOTE: `line-cap` used to take no words at all (only integers), and `blend`
;; and the gradient type and spread only lit-words.

;; The end of a 4 wide line from 4x4 to 8x4: the pixel (9, 4) is covered by
;; a square cap, partly by a round one, not by a butt one.
cap-at: func [cap] [px draw 16x8 compose [pen 0.0.0 line-width 4 line-cap (cap) line 4x4 8x4] 9 4]
--test-- "line-cap butt"      [is? cap-at 'butt 255.255.255]
--test-- "line-cap square"    [is? cap-at 'square 0.0.0]
--test-- "line-cap round"     [t: cap-at 'round  all [t <> 0.0.0  t <> 255.255.255]]
--test-- "line-cap as a lit-word" [is? cap-at to lit-word! 'square 0.0.0]
--test-- "line-cap as an integer" [is? cap-at 1 0.0.0]
--test-- "line-cap from a variable" [
	cap: 'square
	is? (px draw 16x8 [pen 0.0.0 line-width 4 line-cap cap line 4x4 8x4] 9 4) 0.0.0
]
--test-- "a line-join is not a line-cap" [
	;; skipped, so the default (round) cap stays
	(cap-at 'miter) == (cap-at 'round)
]

;; A right angle drawn 8 wide: the outer corner pixel (13, 2) is covered by a
;; miter join only.
join-at: func [join] [px draw 16x16 compose [pen 0.0.0 line-width 8 line-join (join) line 2x6 10x6 10x14] 13 3]
--test-- "line-join miter"  [is? join-at 'miter 0.0.0]
--test-- "line-join bevel"  [is? join-at 'bevel 255.255.255]
--test-- "line-join round is the join, not the native" [(join-at 'round) <> (join-at 'miter)]
--test-- "line-join as a lit-word" [is? join-at to lit-word! 'miter 0.0.0]
;; Like in Blend2D, `miter` may be followed by what the miter becomes beyond
;; the miter limit: `bevel` or `round` (else it is clipped at the limit).
sharp: func [join] [draw 40x16 compose [pen 0.0.0 line-width 6 line-join (join) line 2x4 30x8 2x12]]
--test-- "line-join miter bevel" [(sharp [miter bevel]) == sharp 'miter-revert]
--test-- "line-join miter round" [(sharp [miter round]) == sharp 'miter-round]
--test-- "line-join miter with lit-words" [(sharp ['miter 'round]) == sharp 'miter-round]
--test-- "the miter variants differ" [
	all [
		(sharp 'miter) <> sharp [miter bevel]
		(sharp 'miter) <> sharp [miter round]
		(sharp [miter bevel]) <> sharp [miter round]
	]
]
--test-- "line-join miter alone is still followed by a command" [
	d: draw 8x8 [line-join miter pen off fill 255.0.0 box 0x0 8x8]
	(px d 4 4) == 255.0.0
]

--test-- "blend with a word" [
	a: draw 4x4 [pen off fill 128.128.128 box 0x0 4x4 blend multiply box 0x0 4x4]
	is? (px a 2 2) 64.64.64
]
--test-- "blend with a lit-word" [
	a: draw 4x4 [pen off fill 128.128.128 box 0x0 4x4 blend 'multiply box 0x0 4x4]
	is? (px a 2 2) 64.64.64
]
--test-- "blend with a word which is not a mode is skipped" [
	a: draw 4x4 [pen off fill 128.128.128 box 0x0 4x4 blend round box 0x0 4x4]
	is? (px a 2 2) 128.128.128
]

--test-- "a gradient type and spread as words" [
	a: draw 16x4 [pen off fill linear repeat [255.0.0 0.0.255] 0x0 4x0 box 0x0 16x4]
	b: draw 16x4 [pen off fill 'linear 'repeat [255.0.0 0.0.255] 0x0 4x0 box 0x0 16x4]
	all [a == b  (px a 5 2) <> (px a 7 2)]
]
--test-- "a pen gradient type as a word" [
	a: draw 16x8 [fill off pen linear [255.0.0 0.0.255] 0x0 16x0 line-width 8 line 0x4 16x4]
	b: draw 16x8 [fill off pen 'linear [255.0.0 0.0.255] 0x0 16x0 line-width 8 line 0x4 16x4]
	all [a == b  (px a 1 4) <> (px a 14 4)]
]
--test-- "a variable named like a keyword does not hide it" [
	use [linear] [
		linear: 0.255.0
		d: draw 16x4 [pen off fill linear [255.0.0 0.0.255] 0x0 16x0 box 0x0 16x4]
	]
	t: px d 1 2
	any [t/1 > t/2  reform ["got" mold t]]
]
--test-- "a get-word is always the value" [
	use [linear] [
		linear: 0.255.0
		d: draw 4x4 [pen off fill :linear box 0x0 4x4]
	]
	is? (px d 2 2) 0.255.0
]
--test-- "a gradient type from a variable" [
	kind: 'linear
	a: draw 16x4 [pen off fill kind [255.0.0 0.0.255] 0x0 16x0 box 0x0 16x4]
	b: draw 16x4 [pen off fill linear [255.0.0 0.0.255] 0x0 16x0 box 0x0 16x4]
	a == b
]
--test-- "an arc type from a variable" [
	kind: 'pie
	a: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 kind]
	b: draw 16x16 [pen off fill 255.0.0 arc 8x8 7x7 0 90 pie]
	a == b
]
;;=============================================================================
group "draw: resetting blend and clip"
;;=============================================================================
;; Like in the Blend2D extension, `none` (or `off`) puts the default back.

grey: [pen off fill 128.128.128 box 0x0 4x4]
--test-- "blend none restores source-over" [
	is? (px draw 4x4 compose [(grey) blend multiply blend none (grey)] 2 2) 128.128.128
]
--test-- "blend off restores source-over" [
	is? (px draw 4x4 compose [(grey) blend multiply blend off (grey)] 2 2) 128.128.128
]
--test-- "blend true is not a mode" [
	;; skipped, so multiply stays
	is? (px draw 4x4 compose [(grey) blend multiply blend true (grey)] 2 2) 64.64.64
]
--test-- "clip limits the drawing" [
	d: draw 8x8 [clear-all clip 0x0 4x4 pen off fill 255.0.0 fill-all]
	all [(px d 1 1) == 255.0.0  0 == pa d 6 6]
]
--test-- "clip none restores the whole area" [
	d: draw 8x8 [clear-all clip 0x0 4x4 clip none pen off fill 255.0.0 fill-all]
	all [255 == pa d 1 1  255 == pa d 7 7]
]
--test-- "clip off restores the whole area" [
	d: draw 8x8 [clear-all clip 0x0 4x4 clip off pen off fill 255.0.0 fill-all]
	all [255 == pa d 1 1  255 == pa d 7 7]
]
--test-- "clip none in a push ends with it" [
	d: draw 8x8 [clear-all clip 0x0 4x4 push [clip none] pen off fill 255.0.0 fill-all]
	all [255 == pa d 1 1  0 == pa d 6 6]
]
;;=============================================================================
group "draw: blend modes of Blend2D"
;;=============================================================================
;; The modes which AGG did not have, so that the names are the same as in the
;; Blend2D extension. On opaque colors (0-255):
;;   plus: S + D, minus: D - S, modulate: S * D, linear-burn: S + D - 1,
;;   linear-light: D + 2S - 1, pin-light: min(D, 2S) or max(D, 2S - 1)

blended: func [dst src mode /local d] [
	d: draw 4x4 compose [pen off fill (dst) box 0x0 4x4 blend (mode) fill (src) box 0x0 4x4]
	px d 2 2
]
dst: 200.100.50
--test-- "blend plus" [
	near?/within blended dst 128.128.128 'plus 255.228.178 2
]
--test-- "plus is add" [
	(blended dst 60.60.60 'plus) == blended dst 60.60.60 'add
]
--test-- "blend minus" [
	near?/within blended dst 128.60.20 'minus 72.40.30 2
]
--test-- "blend modulate" [
	near?/within blended dst 128.128.128 'modulate 100.50.25 2
]
--test-- "blend linear-burn" [
	near?/within blended dst 128.200.255 'linear-burn 73.45.50 2
]
--test-- "blend linear-light" [
	near?/within blended dst 200.60.128 'linear-light 255.0.51 2
]
--test-- "blend pin-light" [
	all [
		true == near?/within blended dst 60.60.60 'pin-light 120.100.50 2    ;; dark: min
		true == near?/within blended dst 255.255.200 'pin-light 255.255.145 2 ;; light: max
	]
]
--test-- "linear-burn onto a transparent image is the source" [
	d: draw 4x4 [clear-all blend linear-burn pen off fill 255.0.0 box 0x0 4x4]
	all [(px d 2 2) == 255.0.0  255 == pa d 2 2]
]
--test-- "modulate is limited to the shape" [
	d: draw 8x8 [pen off fill dst box 0x0 8x8 blend modulate fill 128.128.128 box 0x0 4x8]
	all [
		true == near?/within (px d 2 4) 100.50.25 2
		(px d 6 4) == dst
	]
]
;; NOTE: AGG's source-atop computed the blue channel from the destination's
;; green, so a blue destination got darker.
--test-- "blend source-atop" [
	d: draw 4x4 [
		pen off fill 40.120.255 box 0x0 4x4
		blend source-atop fill 255.0.0.128 box 0x0 4x4
	]
	near?/within (px d 2 2) 147.60.127 2
]
--test-- "source-atop keeps the destination where the source is transparent" [
	d: draw 4x4 [
		pen off fill 40.120.255 box 0x0 4x4
		blend source-atop fill 255.0.0.0 box 0x0 4x4
	]
	(px d 2 2) == 40.120.255
]
;; NOTE: gradients used to be drawn ignoring the blend mode.
--test-- "a gradient fill is drawn in the blend mode" [
	d: draw 4x4 [
		pen off fill 128.128.128 box 0x0 4x4
		blend multiply fill linear 128.128.128 128.128.128 0x0 4x0 box 0x0 4x4
	]
	near?/within (px d 2 2) 64.64.64 2
]
--test-- "a gradient pen is drawn in the blend mode" [
	d: draw 8x8 [
		pen off fill 128.128.128 box 0x0 8x8 fill off
		blend multiply pen linear 128.128.128 128.128.128 0x0 8x0 line-width 4 line 0x4 8x4
	]
	near?/within (px d 4 4) 64.64.64 2
]
--test-- "modulate's antialiased edge is between" [
	d: draw 8x8 [pen off fill dst box 0x0 8x8 blend modulate fill 0.0.0 box 0x0 4.5x8]
	c: px d 4 4
	all [c/1 > 60  c/1 < 140]
]

;;=============================================================================
group "shape: path commands"
;;=============================================================================

stroke: func [path] [draw 16x16 compose/only [pen 0.0.0 fill off line-width 2 shape (path)]]
--test-- "the arc's flags in any order" [
	(stroke [move 2x8 arc 14x8 8 8 0 sweep large]) == (stroke [move 2x8 arc 14x8 8 8 0 large sweep])
]
--test-- "the arc's flags as lit-words" [
	(stroke [move 2x8 arc 14x8 8 8 0 sweep large]) == (stroke [move 2x8 arc 14x8 8 8 0 'large 'sweep])
]
--test-- "the arc's flags change it" [
	a: stroke [move 2x8 arc 14x8 8 8 0]
	all [a <> stroke [move 2x8 arc 14x8 8 8 0 sweep]  a <> stroke [move 2x8 arc 14x8 8 8 0 large]]
]
--test-- "arc-by flags in any order" [
	(stroke [move 2x8 arc-by 12x0 8 8 0 sweep large]) == (stroke [move 2x8 arc-by 12x0 8 8 0 large sweep])
]
;; NOTE: the spec had the smooth curves' arguments wrong.
--test-- "curv: the second control point, then the end point" [
	;; ends at 14x14; with the pairs swapped it would end at 14x2 and
	;; never come near 14x13
	t: px stroke [move 2x2 curv 14x2 14x14] 14 13
	any [t/1 < 64  reform ["got" mold t]]
]
--test-- "curv-by: both relative" [
	(stroke [move 2x2 curv 10x2 14x14]) == (stroke [move 2x2 curv-by 8x0 12x12])
]
--test-- "qcurv: the pair is the end point" [
	;; the control point is the current one, so it is a straight line
	t: px stroke [move 2x2 qcurv 14x14] 8 8
	any [t/1 < 64  reform ["got" mold t]]
]
--test-- "qcurv-by: a relative end point" [
	(stroke [move 2x2 qcurve 8x2 8x8 qcurv 14x14]) == (stroke [move 2x2 qcurve 8x2 8x8 qcurv-by 6x6])
]

;;=============================================================================
group "draw: vector arguments"
;;=============================================================================

;; NOTE: a vector shorter than one point used to be read past its end - for
;; `line` and `polygon` the point counter then wrapped around and the loop ran
;; for about 4 billion points. A position past the tail (a vector cleared after
;; the position was taken) wrapped the length the same way in all readers.
;; Such an argument is skipped and the evaluation continues.
empty-v: make vector! [f64! 0]
one-v:   #(f64! [1.0])
stale-v: at v: #(f64! [0.0 0.0 8.0 8.0 0.0 8.0 8.0 0.0 1.0 1.0 0.0 0.0]) 3
clear v

foreach [label vec] reduce ["an empty vector" empty-v  "a single number" one-v  "a position past the tail" stale-v][
	foreach cmd [line polygon point triangle matrix][
		;; NOTE: only the dialect is composed - a `compose/deep` of the whole
		;; test would evaluate the `(px d 4 4)` paren before the draw.
		blk: compose [(cmd) (vec) pen off fill 255.0.0 box 0x0 8x8]
		--test-- ajoin [mold cmd " with " label " is skipped"] [
			d: draw 8x8 blk
			is? (px d 4 4) 255.0.0
		]
	]
]
--test-- "a line from a vector" [
	d: draw 16x16 [pen 255.0.0 line-width 4 line #(f64! [0.0 8.0 16.0 8.0])]
	is? (px d 8 8) 255.0.0
]
--test-- "a polygon from a vector" [
	d: draw 16x16 [pen off fill 255.0.0 polygon #(f64! [0.0 0.0 16.0 0.0 16.0 16.0 0.0 16.0])]
	is? (px d 8 8) 255.0.0
]
--test-- "a vector given at a position" [
	d: draw 16x16 compose [pen off fill 255.0.0 polygon (at #(f64! [99.0 99.0 0.0 0.0 16.0 0.0 16.0 16.0 0.0 16.0]) 3)]
	is? (px d 8 8) 255.0.0
]

;;=============================================================================
group "draw: error recovery"
;;=============================================================================

;; A value which cannot be understood is skipped; the evaluation resumes at
;; the next word which names a command.
;; NOTE: when the very first value was not a word, the position to resume
;; from was read uninitialized (draw) or was the head of the series instead
;; of the position the block was given at (shape).
--test-- "an unknown command is skipped" [
	d: draw 8x8 [nonsense 1 2 pen off fill 255.0.0 box 0x0 8x8]
	is? (px d 4 4) 255.0.0
]
--test-- "values before the first command are skipped" [
	d: draw 8x8 [1 "two" 3x3 pen off fill 255.0.0 box 0x0 8x8]
	is? (px d 4 4) 255.0.0
]
--test-- "a value between commands is skipped" [
	d: draw 8x8 [pen off "x" fill 255.0.0 box 0x0 8x8]
	is? (px d 4 4) 255.0.0
]
--test-- "a value at the end is skipped" [
	d: draw 8x8 [pen off fill 255.0.0 box 0x0 8x8 99]
	is? (px d 4 4) 255.0.0
]
--test-- "draw starts where the block is positioned" [
	blk: [pen off fill 255.0.0 box 0x0 8x8  99  pen off fill 0.255.0 box 0x0 2x2]
	d: draw 8x8 find blk 99
	all [(px d 1 1) == 0.255.0  (px d 5 5) == 255.255.255]
]
--test-- "shape starts where the block is positioned" [
	blk: [move 0x0 line 16x0 16x16 0x16 close  99  move 0x0 line 4x0 4x4 0x4 close]
	d: draw 16x16 compose/only [pen off fill 255.0.0 shape (find blk 99)]
	all [(px d 2 2) == 255.0.0  (px d 10 10) == 255.255.255]
]
--test-- "values before the first path command are skipped" [
	d: draw 16x16 [pen off fill 255.0.0 shape [1 "two" move 0x0 line 4x0 4x4 0x4 close]]
	all [(px d 2 2) == 255.0.0  (px d 10 10) == 255.255.255]
]

;;=============================================================================
group "draw: text"
;;=============================================================================
thrown: func [code [block!] /local e] [all [error? e: try code  form e]]
;; Needs a font - the first one found of these.
test-font: none
foreach f [
	%test/assets/NotoSans-Regular.ttf
	%/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf  ;; Linux
	%/c/Windows/Fonts/arial.ttf                       ;; Windows
	%/System/Library/Fonts/Supplemental/Arial.ttf     ;; macOS
	%/Library/Fonts/Arial.ttf
][if exists? f [test-font: f break]]

ink: func ["Number of dark pixels" img [image!] /local n] [
	n: 0 foreach p img [if p/1 < 128 [n: n + 1]] n
]
text-ink: func [font [file! string!] /local d] [
	d: draw 40x40 compose [pen off fill 0.0.0 font (font) text 5x30 24 "A"]
	ink d
]
either test-font [
	--test-- "a font file" [0 < text-ink test-font]
	;; NOTE: the font's file and string used to be passed from their head,
	;; and a file in Rebol's form, which is not a local path on Windows.
	--test-- "a font file at its position" [
		(text-ink test-font) == (text-ink next join %X test-font)
	]
	--test-- "a font file relative to the current directory" [
		dir: what-dir
		change-dir first split-path test-font
		n: text-ink second split-path test-font
		change-dir dir
		n == text-ink test-font
	]
	;; NOTE: the text used to be drawn from the head of its string.
	--test-- "a text at its position" [
		a: draw 80x40 compose [pen off fill 0.0.0 font (test-font) text 5x30 24 "AB"]
		b: draw 80x40 compose [pen off fill 0.0.0 font (test-font) text 5x30 24 (next "XAB")]
		a == b
	]
	;; NOTE: the text used to be drawn byte by byte, so a character which is
	;; not ASCII was two or more boxes of the font's missing glyph. Two letters
	;; with the same first UTF-8 byte (Ж and И are D0 96 and D0 98) so drew the
	;; same thing.
	glyph: func [s] [draw 40x40 compose [pen off fill 0.0.0 font (test-font) text 5x30 24 (s)]]
	--test-- "a text in UTF-8" [
		all [(glyph "Ж") <> (glyph "И")  (glyph "č") <> (glyph "ď")]
	]
	--test-- "a font as a local path string at its position" [
		(text-ink test-font) == (text-ink next join "X" to-local-file test-font)
	]
	;; Like in the Blend2D extension, a text is filled with the current fill
	;; (black at first, and even when the filling is off) and never stroked.
	;; NOTE: it used to be filled and stroked like a shape, so with no fill set
	;; it was only outlined by the pen.
	tx: func [code] [draw 60x40 compose [(code) font (test-font) text 5x32 30 "H"]]
	--test-- "a text is black by default" [
		(tx []) == (tx [pen off fill 0.0.0])
	]
	--test-- "a text is not stroked" [
		(tx [pen 255.0.0 line-width 3 fill 0.0.0]) == (tx [pen off fill 0.0.0])
	]
	--test-- "a text is filled when the filling is off" [
		(tx [fill 255.0.0 fill off]) == (tx [fill 255.0.0])
	]
	--test-- "a text with a gradient" [
		d: tx [fill linear [255.0.0 0.0.255] 5x0 25x0]
		;; the left stem is redder than the right one
		(first px d 8 20) > (first px d 22 20)
	]
	;; `text vectorial` draws the glyphs like any shape: filled when the fill
	;; is on, stroked when the pen is on (as in Rebol 2 draw).
	txv: func [code /lit] [
		draw 60x40 compose [(code) font (test-font) text (either lit [to lit-word! 'vectorial]['vectorial]) 5x32 30 "H"]
	]
	has-red?: func [img /local r] [r: false  foreach p img [if red? p [r: true break]]  r]
	--test-- "text vectorial is stroked by the pen" [
		has-red? txv [pen 255.0.0 line-width 3 fill 0.0.0]
	]
	--test-- "text vectorial is not filled when the filling is off" [
		;; only the outline: less ink than the filled text
		(ink txv [pen 0.0.0 line-width 1 fill off]) < (ink tx [pen off fill 0.0.0])
	]
	--test-- "text vectorial without a pen is the plain text" [
		(txv [pen off fill 0.0.0]) == (tx [pen off fill 0.0.0])
	]
	--test-- "text vectorial as a lit-word" [
		(txv/lit [pen 255.0.0 line-width 3 fill 0.0.0]) == (txv [pen 255.0.0 line-width 3 fill 0.0.0])
	]
	--test-- "fill on uses black before any color" [
		is? (px draw 8x8 [pen off fill on box 0x0 8x8] 4 4) 0.0.0
	]
	;; A font can be loaded once into a handle (like in the Blend2D extension),
	;; or given as its data; `draw` then does not read the file.
	ref: draw 60x40 compose [font (test-font) text 5x32 30 "Hg"]
	--test-- "agg/font returns a font handle" [
		h: agg/font test-font
		handle? h
	]
	--test-- "a font handle draws like the file" [
		ref == draw 60x40 compose [font (h) text 5x32 30 "Hg"]
	]
	--test-- "a font handle from the data" [
		h2: agg/font read test-font
		ref == draw 60x40 compose [font (h2) text 5x32 30 "Hg"]
	]
	--test-- "a font as data in draw" [
		ref == draw 60x40 compose [font (read test-font) text 5x32 30 "Hg"]
	]
	--test-- "the data from its position" [
		ref == draw 60x40 compose [font (next join #{00} read test-font) text 5x32 30 "Hg"]
	]
	--test-- "a font handle's size" [
		h/size == length? read test-font
	]
	--test-- "a font handle's names" [
		all [string? h/family  not empty? h/family  string? h/style  not empty? h/style]
	]
	--test-- "a font handle's file" [
		all [h/file == test-font  none? h2/file]   ;; h2 is from the data
	]
	--test-- "a font handle's metrics" [
		all [
			h/glyphs > 0
			h/units-per-em > 0
			h/ascender > 0
			h/descender <= 0
			h/height >= (h/ascender - h/descender)
			logic? h/fixed-width
		]
	]
	--test-- "a font handle from the data has the same info" [
		all [
			h/family == h2/family  h/style == h2/style
			h/glyphs == h2/glyphs  h/height == h2/height
		]
	]
	--test-- "a font handle molds with its names" [
		to logic! find mold h ajoin [h/family " " h/style]
	]
	--test-- "a font handle's fields are read-only" [
		error? try [h/family: "x"]
	]
	--test-- "a font handle used many times" [
		loop 20 [draw 60x40 compose [font (h) text 5x32 30 "Hg"]]
		ref == draw 60x40 compose [font (h) text 5x32 30 "Hg" font (h)]
	]
	--rejects-- "agg/font of a missing file" [agg/font %no-such-font.ttf]
	--rejects-- "agg/font of data which is not a font" [agg/font #{00010203}]
	agg/set-log-level 2
	--test-- "a font as invalid data in draw is an error" [
		m: thrown [draw 40x40 [font #{00010203}]]
		all [string? m  find m "font"  true]
	]
	agg/set-log-level 0
	;; NOTE: a font which could not be loaded, and a text without a font, used
	;; to draw nothing without a word - not even with a higher log level.
	agg/set-log-level 2
	--test-- "a missing font file is an error" [
		m: thrown [draw 40x40 [font %no-such-font.ttf]]
		all [string? m  find m "font"  true]
	]
	--test-- "a text without a font is an error" [
		m: thrown [draw 40x40 [pen off fill 0.0.0 text 5x30 24 "A"]]
		all [string? m  find m "text"  true]
	]
	--test-- "a text with a font is no error" [
		image? draw 40x40 compose [font (test-font) text 5x30 24 "A"]
	]
	agg/set-log-level 0
	--test-- "silent: a text without a font is skipped" [
		image? draw 40x40 [text 5x30 24 "A" pen off fill 255.0.0 box 0x0 4x4]
	]
	--test-- "silent: no font after a font which failed" [
		;; not the one loaded before it either
		0 == ink draw 40x40 compose [pen off fill 0.0.0 font (test-font) font %no-such-font.ttf text 5x30 24 "A"]
	]
][
	--skip-- "text: no font found"
]

;;=============================================================================
group "log level"
;;=============================================================================
;; An invalid command is skipped by default. A higher log level prints it
;; (1) or throws an error (2, and 3, which also traces every command) - for
;; debugging. The level is shared by all draws.

thrown: func [code [block!] /local e] [
	all [error? e: try code  form e]
]
--test-- "the level is silent by default"   [0 == agg/log-level]
--test-- "set-log-level returns the previous level" [
	all [0 == agg/set-log-level 2  2 == agg/log-level  2 == agg/set-log-level 0]
]
--test-- "a level is kept in its range" [
	agg/set-log-level 10
	r: agg/log-level
	agg/set-log-level -1
	all [r == 3  0 == agg/log-level]
]
--test-- "silent: an invalid command is skipped" [
	d: draw 8x8 [pen off fill 255.0.0 box 0x0 8x8 blend round fill 0.0.255 box 0x0 4x4]
	is? (px d 2 2) 0.0.255
]
agg/set-log-level 1
--test-- "warning: an invalid command is skipped" [
	d: draw 8x8 [pen off fill 255.0.0 box 0x0 8x8 blend round fill 0.0.255 box 0x0 4x4]
	is? (px d 2 2) 0.0.255
]
agg/set-log-level 2
--test-- "error: invalid arguments are an error" [
	m: thrown [draw 8x8 [pen off box 1x1 foo fill 255.0.0]]
	all [string? m  find m "draw"  find m "box 1x1 foo"  true]
]
--test-- "error: a value which is not a command" [
	m: thrown [draw 8x8 [pen off 10x10 box 1x1 2x2]]
	all [string? m  find m "10x10"  true]
]
--test-- "error: an unknown word" [
	m: thrown [draw 8x8 [pen off boxx 1x1 2x2]]
	all [string? m  find m "boxx"  true]
]
--test-- "error: inside push" [
	m: thrown [draw 8x8 [push [blend round] box 1x1 2x2]]
	all [string? m  find m "blend round"  true]
]
--test-- "error: inside shape" [
	m: thrown [draw 8x8 [shape [move 1x1 line foo]]]
	all [string? m  find m "shape"  find m "line foo"  true]
]
--test-- "error: a valid draw is no error" [
	image? draw 8x8 [pen off fill 255.0.0 box 1x1 4x4 push [box 0x0 1x1] shape [move 1x1 line 2x2 close]]
]
--test-- "error: a draw after the error works" [
	try [draw 8x8 [box foo]]
	image? draw 8x8 [box 1x1 2x2]
]
agg/set-log-level 0

;;=============================================================================
group "premultiply"
;;=============================================================================

premultiply: :agg/premultiply

;; The same results as the Blend2D extension's `premultiply`.
--test-- "premultiply scales the colour by the alpha" [
	i: make image! 1x1  i/1: 255.255.255.128
	premultiply i
	is? i/1 128.128.128.128
]
--test-- "/back undoes it" [
	i: make image! 1x1  i/1: 128.128.128.128
	premultiply/back i
	is? i/1 255.255.255.128
]
--test-- "an opaque pixel is left alone" [
	i: make image! 1x1  i/1: 10.20.30
	premultiply i
	is? i/1 10.20.30.255
]
--test-- "the forward step truncates, like the PREMULTIPLY native" [
	i: make image! 1x1  i/1: 100.200.255.100   ;; 39.2  78.4  100
	premultiply i
	is? i/1 39.78.100.100
]
--test-- "a transparent pixel is left alone by /back" [
	i: make image! 1x1  i/1: 0.0.0.0
	premultiply/back i
	is? i/1 0.0.0.0
]
--test-- "/back is clamped" [
	i: make image! 1x1  i/1: 200.10.10.100   ;; color above alpha - not premultiplied data
	premultiply/back i
	is? i/1 255.27.27.100
]
;; At an alpha below 255 several colors premultiply to the same value, so a
;; round trip cannot be exact - but going back and forth again from the
;; premultiplied side must not change anything.
--test-- "premultiplied values survive /back and premultiply" [
	bad: copy []
	foreach a [1 2 3 64 100 128 200 254][
		repeat p a + 1 [
			c: as-color p - 1 p - 1 p - 1
			c/4: a
			i: make image! 1x1  i/1: c
			premultiply/back i
			premultiply i
			if i/1 <> c [append bad c]
		]
	]
	any [empty? bad  reform [length? bad "changed, first:" mold copy/part bad 4]]
]
--test-- "a round trip is off by less than 255 / alpha / 2 + 1" [
	bad: copy []
	foreach a [16 64 128 200 254 255][
		limit: 255 / a / 2 + 1
		repeat v 256 [
			c: as-color v - 1 v - 1 v - 1
			c/4: a
			i: make image! 1x1  i/1: c
			premultiply i
			premultiply/back i
			if limit <= absolute i/1/1 - c/1 [append bad reduce [c i/1]]
		]
	]
	any [empty? bad  reform [(length? bad) / 2 "too far, first:" mold copy/part bad 4]]
]
--test-- "an opaque round trip is exact" [
	i: make image! 1x1  i/1: 10.20.30
	premultiply i
	premultiply/back i
	is? i/1 10.20.30.255
]
--test-- "premultiply returns the image" [
	i: make image! 2x2
	same? i premultiply i
]
--test-- "all pixels are converted, even when not at the head" [
	i: make image! 2x1  i/1: 255.255.255.128  i/2: 255.255.255.128
	premultiply next i
	is? i/1 128.128.128.128
]

;;=============================================================================
group "draw: brush"
;;=============================================================================
;; An image (a dab) stamped along a path: from its first point, at a spacing in
;; user units or as a percent of the dab's width (25% by default); rotated with
;; the path when 'align is used.

dab: make image! [4x4 255.0.0]
bar: make image! [8x2 255.0.0]   ;; horizontal
--test-- "brush stamps the dabs at the spacing" [
	d: draw 104x20 [brush dab 50 [move 2x10 line 102x10]]
	all [
		red? px d 2 10    white? px d 27 10
		red? px d 52 10   white? px d 77 10
		red? px d 101 10
	]
]
--test-- "brush spacing as a percent of the dab's width" [
	(draw 104x20 [brush dab 1250% [move 2x10 line 102x10]])
	== draw 104x20 [brush dab 50 [move 2x10 line 102x10]]
]
--test-- "brush spacing is 25% by default" [
	(draw 104x20 [brush dab [move 2x10 line 102x10]])
	== draw 104x20 [brush dab 25% [move 2x10 line 102x10]]
]
--test-- "brush with a path of one point" [
	d: draw 20x20 [brush dab [move 10x10]]
	all [red? px d 10 10  white? px d 15 10]
]
--test-- "brush follows curves" [
	d: draw 60x60 [brush dab 10% [move 5x55 qcurve 5x5 55x5]]
	all [red? px d 17 17  white? px d 5 5  white? px d 40 40]   ;; the middle, not the control point
]
--test-- "brush along a closed path" [
	d: draw 60x60 [brush dab 10% [move 10x10 line 50x10 line 50x50 close]]
	red? px d 30 30   ;; on the closing diagonal
]
--test-- "brush without 'align keeps the dabs upright" [
	d: draw 20x40 [brush bar 100 [move 10x10 line 10x30]]
	all [red? px d 13 10  white? px d 10 13]
]
--test-- "brush with 'align rotates the dabs with the path" [
	d: draw 20x40 [brush bar 100 'align [move 10x10 line 10x30]]
	all [red? px d 10 13  white? px d 13 10]
]
--test-- "brush 'align and the spacing in any order" [
	(draw 20x40 [brush bar 'align 100 [move 10x10 line 10x30]])
	== draw 20x40 [brush bar 100 'align [move 10x10 line 10x30]]
]
--test-- "brush follows the matrix" [
	d: draw 40x40 [scale 2 brush dab [move 10x10]]
	all [red? px d 17 20  red? px d 23 20  white? px d 26 20]   ;; 8 pixels wide
]
--test-- "brush path from a word" [
	stroke: [move 2x10 line 102x10]
	(draw 104x20 [brush dab 50 stroke]) == draw 104x20 [brush dab 50 [move 2x10 line 102x10]]
]
;; With 'stretch the image is bent along the path once, stretched to its
;; length: its width along the path, its height across (centered, the top on
;; the left side of the path's direction).
lr: make image! [20x4 0.0.255]  repeat y 4 [repeat x 10 [poke lr (y - 1 * 20 + x) 255.0.0]]   ;; left half red
tb: make image! [20x4 0.0.255]  repeat i 40 [poke tb i 255.0.0]                     ;; top half red
blue?: func [c] [all [c/3 > 200  c/1 < 60  c/2 < 60]]
--test-- "brush 'stretch: the image along the path" [
	d: draw 20x20 [brush lr 'stretch [move 0x10 line 20x10]]
	all [red? px d 5 10  blue? px d 15 10  white? px d 10 14  white? px d 10 6]
]
--test-- "brush 'stretch: stretched to the path's length" [
	d: draw 40x20 [brush lr 'stretch [move 0x10 line 40x10]]
	all [red? px d 15 10  blue? px d 25 10]
]
--test-- "brush 'stretch: the image's top is on the left of the direction" [
	a: draw 20x20 [brush tb 'stretch [move 0x10 line 20x10]]
	b: draw 20x20 [brush tb 'stretch [move 20x10 line 0x10]]
	all [red? px a 10 8  blue? px a 10 11  blue? px b 10 8  red? px b 10 11]
]
--test-- "brush 'stretch: along a curve" [
	d: draw 60x60 [brush lr 'stretch [move 5x55 qcurve 5x5 55x5]]
	all [red? px d 6 45  blue? px d 45 6  white? px d 40 40]
]
--test-- "brush 'stretch: each subpath gets the image" [
	d: draw 20x40 [brush lr 'stretch [move 0x10 line 20x10 move 0x30 line 20x30]]
	all [red? px d 5 30  blue? px d 15 30  red? px d 5 10]
]
--test-- "brush 'stretch: the spacing is not used" [
	(draw 20x20 [brush lr 5 'stretch [move 0x10 line 20x10]])
	== draw 20x20 [brush lr 'stretch [move 0x10 line 20x10]]
]
--test-- "brush 'stretch: follows the matrix" [
	d: draw 40x40 [scale 2 brush lr 'stretch [move 0x10 line 20x10]]
	all [red? px d 10 17  blue? px d 30 22  white? px d 20 26]   ;; 8 pixels across
]
--test-- "brush 'stretch: with the alpha" [
	d: draw 20x20 [alpha 50% brush lr 'stretch [move 0x10 line 20x10]]
	c: px d 5 10
	all [c/1 > 240  c/2 > 100  c/2 < 156]   ;; red over white, half
]
--test-- "brush without a path is skipped" [
	d: draw 8x8 [brush dab pen off fill 0.0.255 box 0x0 8x8]
	(px d 4 4) == 0.0.255
]
--test-- "brush with no spacing is skipped" [
	d: draw 8x8 [brush dab 0 [move 4x4] pen off fill 0.0.255 box 0x0 8x8]
	(px d 4 4) == 0.0.255
]

;;=============================================================================
group "draw: images"
;;=============================================================================

;; NOTE: `draw` takes image sources as premultiplied, like the Blend2D
;; extension. It used to premultiply them itself - in place, so every draw
;; changed the caller's image once more.
half: make image! reduce [2x2 255.0.0.128]   ;; straight alpha
--test-- "a blit does not modify its source" [
	copy-of: copy half
	draw 4x4 [image half 0x0]
	draw 4x4 [image half 0x0]
	half == copy-of
]
--test-- "a scaled blit does not modify its source" [
	copy-of: copy half
	draw 8x8 [image half 0x0 8x8]
	draw 8x8 [image half 0x0 200%]
	half == copy-of
]
--test-- "an image fill does not modify its source" [
	copy-of: copy half
	draw 4x4 [fill half box 0x0 4x4]
	half == copy-of
]

;; An image fill repeats the image, like in the Blend2D extension, starting at
;; the origin of the current coordinates.
;; NOTE: it used to repeat only its edge pixels beyond the image.
rb: make image! [2x1 0.0.0]  rb/1: 255.0.0  rb/2: 0.0.255
--test-- "an image fill repeats the image" [
	d: draw 8x2 [pen off fill rb box 0x0 8x2]
	all [(px d 0 0) == 255.0.0  (px d 3 0) == 0.0.255  (px d 4 0) == 255.0.0  (px d 7 1) == 0.0.255]
]
--test-- "an image fill starts at the origin" [
	d: draw 8x2 [pen off translate 1x0 fill rb box -1x0 8x2]
	all [(px d 1 0) == 255.0.0  (px d 2 0) == 0.0.255  (px d 0 0) == 0.0.255  (px d 5 0) == 255.0.0]
]
--test-- "an image fill follows the scale" [
	;; filtered, so only mostly red or blue: each texel is 4 pixels wide
	d: draw 16x4 [pen off scale 4 fill rb box 0x0 4x1]
	r?: func [t] [t/1 > (t/3 + 128)]  b?: func [t] [t/3 > (t/1 + 128)]
	all [r? px d 1 2  b? px d 5 2  r? px d 9 2  b? px d 13 2]
]
;; Like in Blend2D, an image fill takes an optional extend mode: what is beyond
;; the edges of the image - the edge pixels (pad), the image repeated (tile)
;; or mirrored (flip), or a mode for each axis (the other axis is padded).
q: make image! [2x2 0.0.0]  q/1: 255.0.0  q/2: 0.255.0  q/3: 0.0.255  q/4: 255.255.255
quad-fill: func [mode] [draw 8x8 compose [pen off fill q (mode) box 0x0 8x8]]
red: 255.0.0  green: 0.255.0  blue: 0.0.255  white: 255.255.255
--test-- "image fill: pad" [
	d: quad-fill 'pad
	all [(px d 5 0) == green  (px d 0 5) == blue  (px d 5 5) == white]
]
--test-- "image fill: tile" [
	d: quad-fill 'tile
	all [(px d 2 0) == red  (px d 3 0) == green  (px d 0 2) == red  (px d 3 3) == white]
]
--test-- "image fill: tile is the default" [
	(quad-fill 'tile) == quad-fill []
]
--test-- "image fill: flip" [
	d: quad-fill 'flip
	all [(px d 2 0) == green  (px d 3 0) == red  (px d 0 2) == blue  (px d 0 3) == red]
]
--test-- "image fill: tile-y" [
	d: quad-fill 'tile-y
	all [(px d 5 0) == green  (px d 0 2) == red  (px d 0 3) == blue]
]
--test-- "image fill: flip-y" [
	d: quad-fill 'flip-y
	all [(px d 5 0) == green  (px d 0 2) == blue  (px d 0 3) == red]
]
--test-- "image fill: tile-x" [
	d: quad-fill 'tile-x
	all [(px d 2 0) == red  (px d 3 0) == green  (px d 0 5) == blue]
]
--test-- "image fill: tile-x-flip-y" [
	d: quad-fill 'tile-x-flip-y
	all [(px d 2 0) == red  (px d 0 2) == blue  (px d 0 3) == red]
]
--test-- "image fill: flip-x" [
	d: quad-fill 'flip-x
	all [(px d 2 0) == green  (px d 3 0) == red  (px d 0 5) == blue]
]
--test-- "image fill: flip-x-tile-y" [
	d: quad-fill 'flip-x-tile-y
	all [(px d 2 0) == green  (px d 0 2) == red  (px d 0 3) == blue]
]
--test-- "image fill: the mode as a word" [
	(draw 8x8 [pen off fill q flip box 0x0 8x8]) == quad-fill 'flip
]
--test-- "push restores the image fill's mode" [
	(draw 8x8 [pen off fill q pad push [fill q flip] box 0x0 8x8]) == quad-fill 'pad
]
--test-- "a blit does not repeat the image" [
	d: draw 8x2 [clear-all image rb 0x0 4x2]
	all [255 == pa d 3 0  0 == pa d 4 0]
]
--test-- "the same blit gives the same result twice" [
	pre: premultiply copy half
	a: draw 4x4 [image pre 0x0]
	b: draw 4x4 [image pre 0x0]
	a == b
]
;; NOTE: an image at a position only used to be copied 1:1 at the transformed
;; position, so the matrix moved it but did not scale, rotate or skew it.
red8: make image! [8x8 255.0.0]
--test-- "an image follows the scale" [
	d: draw 16x16 [scale 0.5 image red8 0x0]
	all [red? px d 2 2  white? px d 6 6]
]
--test-- "an image at a position follows the scale like a sized one" [
	(draw 16x16 [scale 0.5 translate 4x4 image red8 0x0])
	== (draw 16x16 [scale 0.5 translate 4x4 image red8 0x0 8x8])
]
--test-- "an image follows the rotation" [
	d: draw 16x16 [rotate 90 8x8 image red8 0x0]
	;; the top left quarter turns into the top right one
	all [red? px d 12 4  white? px d 4 4]
]
--test-- "an image is still exact under a translation" [
	d: draw 16x16 [clear-all translate 4x4 image red8 0x0]
	all [(px d 4 4) == 255.0.0  255 == pa d 4 4  (px d 11 11) == 255.0.0  255 == pa d 11 11  0 == pa d 12 12  0 == pa d 3 3]
]

;; NOTE: an unscaled blit used to be blended twice - once always and once
;; more in the chosen blend mode - so a translucent image came out too strong.
--test-- "a translucent image is blended once" [
	pre: premultiply make image! reduce [4x4 255.0.0.128]
	d: draw 4x4 [image pre 0x0]
	near?/within (px d 2 2) 255.127.127 2
]
--test-- "alpha applies to a blit once" [
	d: draw 4x4 [alpha 50% image src 0x0]
	near?/within (px d 2 2) 127.255.127 2
]
--test-- "an unscaled and a scaled blit of the same image agree" [
	pre: premultiply make image! reduce [4x4 255.0.0.128]
	a: draw 4x4 [image pre 0x0]
	b: draw 4x4 [image pre 0x0 4x4]
	near?/within (px a 2 2) (px b 2 2) 2
]
--test-- "a blend mode blends a blit once" [
	pre: premultiply make image! reduce [4x4 255.0.0.128]
	a: draw 4x4 [image pre 0x0]
	b: draw 4x4 [blend 'source-over image pre 0x0]
	near?/within (px a 2 2) (px b 2 2) 2
]
--test-- "an opaque image is blitted as it is" [
	d: draw 8x8 [image src 2x2]
	all [(px d 3 3) == 0.255.0  (px d 0 0) == 255.255.255]
]
--test-- "an opaque image is scaled as it is" [
	d: draw 8x8 [image src 0x0 8x8]
	all [(px d 1 1) == 0.255.0  (px d 6 6) == 0.255.0]
]

;;=============================================================================
group "draw: the premultiplied target"
;;=============================================================================

;; Like the Blend2D extension, `draw` treats the target image as premultiplied
;; (PRGB32): a translucent pixel in it is stored with its colour already
;; multiplied by its alpha. (AGG's `blender_rgba`, which Agg2D renders shapes
;; with, blends plain colours INTO a premultiplied buffer; images go through
;; `blender_rgba_pre`.) Opaque pixels are the same either way, so only the
;; translucent ones are checked here.
;; The image `draw` makes can therefore be drawn again as it is - it is
;; already what `image` and `fill` expect as a source.
;; `raw` reads a whole pixel (alpha included) as it is stored.
raw: func ["Returns a pixel as stored" img [image!] x [integer!] y [integer!]][
	img/(1 + x + (y * img/width))
]

--test-- "a translucent fill is stored premultiplied" [
	d: draw 4x4 [clear-all pen off fill 255.0.0.128 box 0x0 4x4]
	near?/within (raw d 2 2) 128.0.0.128 1
]
--test-- "a translucent pen is stored premultiplied" [
	d: draw 8x8 [clear-all fill off pen 0.0.255.128 line-width 8 line 0x4 8x4]
	near?/within (raw d 4 4) 0.0.128.128 1
]
;; NOTE: the spec said clear-clip without a color clears the full surface.
;; Both forms replace the pixels of the clip area only - nothing is blended.
red-bg: [pen off fill 255.0.0 fill-all clip 0x0 4x4]
--test-- "clear-clip clears only the clip area" [
	d: draw 8x8 compose [(red-bg) clear-clip]
	all [0 == pa d 1 1  (raw d 6 6) == 255.0.0.255]
]
--test-- "clear-clip with a color replaces the clip area with it" [
	d: draw 8x8 compose [(red-bg) clear-clip 0.0.255.128]
	all [near?/within (raw d 1 1) 0.0.128.128 1  (raw d 6 6) == 255.0.0.255]
]
--test-- "clear-clip and the matrix" [
	;; the clip area is in device coordinates
	d: draw 8x8 compose [(red-bg) translate 4x4 clear-clip]
	all [0 == pa d 1 1  255 == pa d 6 6]
]
--test-- "alpha gives a premultiplied pixel" [
	d: draw 4x4 [clear-all alpha 50% pen off fill 0.255.0 box 0x0 4x4]
	t: raw d 2 2
	any [
		all [t/4 > 120  t/4 < 135  2 >= absolute t/2 - t/4]
		reform ["got" mold t]
	]
]
--test-- "a translucent gradient is stored premultiplied" [
	d: draw 16x4 [clear-all pen off fill 'linear [255.0.0.128 255.0.0.128] 0x0 16x0 box 0x0 16x4]
	near?/within (raw d 8 2) 128.0.0.128 1
]
--test-- "fill-all is stored premultiplied" [
	d: draw 4x4 [clear-all fill 255.0.0.128 fill-all]
	near?/within (raw d 2 2) 128.0.0.128 1
]
--test-- "translucent over translucent is source-over in premultiplied terms" [
	;; d = s + d * (1 - sa): 128.0.0.128 under 0.0.128.128 gives 64.0.128.192
	d: draw 4x4 [clear-all pen off fill 255.0.0.128 box 0x0 4x4 fill 0.0.255.128 box 0x0 4x4]
	t: raw d 2 2
	any [
		all [2 >= absolute t/1 - 64  t/2 = 0  2 >= absolute t/3 - 128  2 >= absolute t/4 - 192]
		reform ["got" mold t]
	]
]
--test-- "a shape and a blit of the same colour store the same pixels" [
	a: draw 4x4 [clear-all pen off fill 255.0.0.128 box 0x0 4x4]
	pre: premultiply make image! reduce [4x4 255.0.0.128]
	b: draw 4x4 [clear-all image pre 0x0]
	near?/within (raw a 2 2) (raw b 2 2) 1
]
--test-- "a drawn image can be drawn again as it is" [
	;; drawing it into a white image must equal drawing the box there directly
	layer:  draw 4x4 [clear-all pen off fill 255.0.0.128 box 0x0 4x4]
	direct: draw 4x4 [pen off fill 255.0.0.128 box 0x0 4x4]
	via:    draw 4x4 [image layer 0x0]
	near?/within (px via 2 2) (px direct 2 2) 2
]
--test-- "premultiply/back gives the straight colour of a drawn pixel" [
	d: draw 4x4 [clear-all pen off fill 255.0.0.128 box 0x0 4x4]
	premultiply/back d
	near?/within (raw d 2 2) 255.0.0.128 2
]
--test-- "opaque drawing is the same as before" [
	d: draw 4x4 [clear-all pen off fill 75.150.225 box 0x0 4x4]
	is? (raw d 2 2) 75.150.225.255
]

;;=============================================================================
group "draw: scoped transformations and clip"
;;=============================================================================
;; As in Red, a transformation or a clip may be followed by a block: only the
;; commands in it are drawn with it, in an isolated state (like in `push`).

dot-at: [pen off fill 255.0.0 box 0x0 2x2]
--test-- "translate with a block" [
	(draw 16x16 compose/deep [translate 8x8 [(dot-at)] (dot-at)])
	== draw 16x16 compose/deep [push [translate 8x8 (dot-at)] (dot-at)]
]
--test-- "the matrix is restored after the block" [
	d: draw 16x16 compose/deep [translate 8x8 [] (dot-at)]
	all [red? px d 1 1  white? px d 9 9]
]
--test-- "the state is isolated in the block" [
	d: draw 16x16 [translate 4x4 [pen off fill 255.0.0] box 8x8 12x12]
	white? px d 10 10   ;; no fill after the block
]
--test-- "scale, rotate, skew and transform with a block" [
	all [
		(draw 16x16 compose/deep [scale 2 [(dot-at)]])          == draw 16x16 compose/deep [push [scale 2 (dot-at)]]
		(draw 16x16 compose/deep [scale 2x3 [(dot-at)]])        == draw 16x16 compose/deep [push [scale 2x3 (dot-at)]]
		(draw 16x16 compose/deep [rotate 90 8x8 [(dot-at)]])    == draw 16x16 compose/deep [push [rotate 90 8x8 (dot-at)]]
		(draw 16x16 compose/deep [rotate 45 [(dot-at)]])        == draw 16x16 compose/deep [push [rotate 45 (dot-at)]]
		(draw 16x16 compose/deep [skew 20 [(dot-at)]])          == draw 16x16 compose/deep [push [skew 20 (dot-at)]]
		(draw 16x16 compose/deep [transform 30 1 1 4x4 [(dot-at)]]) == draw 16x16 compose/deep [push [transform 30 1 1 4x4 (dot-at)]]
	]
]
--test-- "clip with a block" [
	d: draw 16x16 [clip 0x0 8x16 [pen off fill 255.0.0 fill-all] pen off fill 0.0.255 box 0x0 16x16]
	all [(px d 4 8) == 0.0.255  (px d 12 8) == 0.0.255]
]
--test-- "clip with a block is limited to it" [
	d: draw 16x16 [clip 0x0 8x16 [pen off fill 255.0.0 fill-all] pen off fill 0.0.255 box 0x0 16x2]
	all [red? px d 4 8  white? px d 12 8  (px d 12 1) == 0.0.255]
]
--test-- "nested scoped blocks" [
	(draw 16x16 compose/deep [translate 4x0 [translate 0x4 [(dot-at)] (dot-at)] (dot-at)])
	== draw 16x16 compose/deep [push [translate 4x0 push [translate 0x4 (dot-at)] (dot-at)] (dot-at)]
]
--test-- "a scope from a variable" [
	b: [box 0x0 2x2]
	a: draw 16x16 [pen off fill 255.0.0 translate 8x8 b box 0x0 2x2]
	all [
		a == draw 16x16 [pen off fill 255.0.0 translate 8x8 :b box 0x0 2x2]
		a == draw 16x16 [pen off fill 255.0.0 translate 8x8 [box 0x0 2x2] box 0x0 2x2]
		red? px a 9 9  red? px a 1 1
	]
]
--test-- "a command after a transformation is not its scope" [
	;; (`box` is a command name, so it is not taken as a variable)
	d: draw 16x16 [pen off fill 255.0.0 translate 8x8 box 0x0 2x2]
	all [red? px d 9 9  white? px d 1 1]
]

;;=============================================================================
group "draw: blocks and set-words between commands"
;;=============================================================================
;; As in Red: a block is drawn as if its commands were in its place (the state
;; is not isolated), and a set-word is skipped.

--test-- "a block between commands" [
	(draw 16x16 [pen off [fill 255.0.0 box 0x0 8x8] box 8x8 16x16])
	== draw 16x16 [pen off fill 255.0.0 box 0x0 8x8 box 8x8 16x16]
]
--test-- "a block does not isolate the state" [
	d: draw 16x16 [[pen off fill 255.0.0] box 4x4 12x12]
	red? px d 8 8
]
--test-- "nested and empty blocks" [
	(draw 16x16 [[] pen off [[fill 255.0.0] [] [box 0x0 8x8]]])
	== draw 16x16 [pen off fill 255.0.0 box 0x0 8x8]
]
--test-- "a block of commands from compose" [
	cmds: [fill 255.0.0 box 0x0 8x8]
	(draw 16x16 compose/only [pen off (cmds)]) == draw 16x16 [pen off fill 255.0.0 box 0x0 8x8]
]
--test-- "a block of commands from a variable" [
	sq: [box 0x0 4x4]
	all [
		(draw 16x16 [pen off fill 255.0.0 sq translate 8x8 sq])
		== draw 16x16 [pen off fill 255.0.0 box 0x0 4x4 translate 8x8 box 0x0 4x4]
		(draw 16x16 [pen off fill 255.0.0 :sq]) == draw 16x16 [pen off fill 255.0.0 box 0x0 4x4]
	]
]
--test-- "a variable which is not a block is not a command" [
	n: 42
	(draw 16x16 [pen off fill 255.0.0 n box 0x0 4x4]) == draw 16x16 [pen off fill 255.0.0 box 0x0 4x4]
]
--test-- "set-words are skipped" [
	(draw 16x16 [start: pen off fill 255.0.0 here: box 0x0 8x8 end:])
	== draw 16x16 [pen off fill 255.0.0 box 0x0 8x8]
]
--test-- "a block argument is still taken by its command" [
	(draw 16x16 [pen off fill 255.0.0 shape [move 0x0 line 8x0 8x8 close]])
	== draw 16x16 [pen off fill 255.0.0 polygon 0x0 8x0 8x8]
]

;;=============================================================================
group "draw: push"
;;=============================================================================

;; Each test changes one part of the state inside `push` and then draws with
;; it outside - the drawing must use the state from before the `push`.
--test-- "push restores the fill" [
	d: draw 16x16 [pen off fill 255.0.0 push [fill 0.255.0] box 0x0 16x16]
	is? (px d 8 8) 255.0.0
]
--test-- "push restores a disabled fill" [
	d: draw 16x16 [pen off fill off push [fill 0.255.0] box 0x0 16x16]
	is? (px d 8 8) 255.255.255
]
--test-- "push restores the pen" [
	d: draw 16x16 [fill off pen 255.0.0 line-width 4 push [pen 0.255.0] line 0x8 16x8]
	is? (px d 8 8) 255.0.0
]
--test-- "push restores a disabled pen" [
	d: draw 16x16 [fill off pen off line-width 4 push [pen 0.255.0] line 0x8 16x8]
	is? (px d 8 8) 255.255.255
]
--test-- "push restores the line width" [
	d: draw 16x16 [fill off pen 255.0.0 line-width 2 push [line-width 12] line 0x8 16x8]
	is? (px d 8 2) 255.255.255
]
--test-- "push restores the matrix" [
	d: draw 16x16 [pen off fill 255.0.0 push [translate 8x8] box 0x0 4x4]
	all [
		(px d 2 2) == 255.0.0
		(px d 10 10) == 255.255.255
	]
]
--test-- "push restores the clip" [
	d: draw 16x16 [pen off fill 255.0.0 push [clip 0x0 4x4] box 0x0 16x16]
	is? (px d 12 12) 255.0.0
]
--test-- "push restores the alpha" [
	d: draw 16x16 [pen off fill 255.0.0 push [alpha 0.2] box 0x0 16x16]
	is? (px d 8 8) 255.0.0
]
--test-- "push restores the blend mode" [
	d: draw 16x16 [pen off fill 255.0.0 push [blend 'clear] box 0x0 16x16]
	all [
		(px d 8 8) == 255.0.0
		255 == pa d 8 8
	]
]
;; NOTE: the spread is explicit and only the direction of the gradient is
;; checked - this test is about `push`, not about the gradient's precision.
--test-- "push restores a fill gradient" [
	d: draw 16x16 [
		pen off fill 'linear 'pad [255.0.0 0.0.255] 0x0 16x0
		push [fill 'linear 'pad [0.255.0 0.255.0] 0x0 16x0]
		box 0x0 16x16
	]
	l: px d 1 8
	r: px d 14 8
	any [
		all [l/2 < 50  r/2 < 50  l/1 > r/1  r/3 > l/3]
		reform ["left" mold l "right" mold r]
	]
]
--test-- "push restores an image fill" [
	red: make image! reduce [4x4 255.0.0]
	d: draw 16x16 [pen off fill red push [fill src] box 0x0 16x16]
	is? (px d 2 2) 255.0.0
]
--test-- "push nests" [
	d: draw 16x16 [
		pen off fill 255.0.0
		push [fill 0.255.0 push [fill 0.0.255] box 0x0 8x16]
		box 8x0 16x16
	]
	all [
		(px d 4 8)  == 0.255.0
		(px d 12 8) == 255.0.0
	]
]
--test-- "the state set inside push is used inside it" [
	d: draw 16x16 [pen off fill 255.0.0 push [fill 0.255.0 box 0x0 16x16]]
	is? (px d 8 8) 0.255.0
]

summary
