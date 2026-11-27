Rebol [
	Title:   "Rebol/AGG extension CI test"
	Needs:   3.22.5
	Purpose: {
		Exercises the `draw` dialect of the extension.

		The drawing checks read the pixels back out of the target image.
		Only fully opaque fills are compared by value; the sampled pixels are
		kept away from antialiased edges, so the suite does not depend on
		AGG's exact rasterization.

		Usage:
			r3 ci-test.r3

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
;; use current directory as a modules location
system/options/modules: what-dir

;; import the extension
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
;; Fixtures
;;=============================================================================

;; Pixel accessors. X and Y are ZERO based, like the coordinates of the draw
;; dialect itself; the image index is one based.
px: func ["Returns the RGB of one pixel" img [image!] x [integer!] y [integer!] /local t][
	t: img/(1 + x + (y * img/width))
	to tuple! reduce [t/1 t/2 t/3]
]
pa: func ["Returns the alpha of one pixel" img [image!] x [integer!] y [integer!]][
	pick img/(1 + x + (y * img/width)) 4
]

;; A 4x4 fully opaque green image, used as a fill pattern.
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
