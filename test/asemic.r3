Rebol [
	title: "Asemic writing"
	purpose: {
		A demo of the AGG `brush` command: a page of asemic writing - text
		which looks like writing, but has no meaning. Every stroke is an ink
		image bent along a random curve (`brush 'stretch`), so it is thin at
		its ends and full in the middle, like a stroke of a pen or a brush.

		The size of the image may be given on the command line:
			r3 asemic.r3 1920x1080
	}
	file: %asemic.r3
]

agg: import 'agg

random/seed 2026 ;; the same page each time (use `now/precise` for another one)

;-- brushes ---------------------------------------------------------------------

;; An ink stroke: a long lens shape, so the stroke tapers at both ends, with
;; its start a little heavier (where the pen touches the paper) and a few
;; lighter streaks along it (the dry brush).
make-ink: func [h [integer!] color [tuple!] /local w c2][
	w: 200
	c2: color + 0.0.0.0  c2/4: 180               ;; the end of the stroke a bit lighter
	agg/draw as-pair w h compose/deep [
		clear-all pen off
		fill linear (color) 0 (color) 0.6 (c2) 1 0x0 (as-pair w 0)
		shape [
			move  (as-pair 0 h / 2)
			curve (as-pair w * 0.15 -1) (as-pair w * 0.6 1) (as-pair w h / 2)
			curve (as-pair w * 0.6 h - 1) (as-pair w * 0.15 h + 1) (as-pair 0 h / 2)
		]
		fill 250.245.230.70
		box (as-pair 30 h * 0.35) (as-pair 190 h * 0.35 + 1)
		box (as-pair 60 h * 0.62) (as-pair 180 h * 0.62 + 1)
	]
]
ink: 30.25.45
pen-thin: make-ink 4 ink
pen-bold: make-ink 6 ink
pen-red:  make-ink 5 150.30.30

;; A round blot for the dots, soft at its edge
blot: agg/draw 8x8 compose [
	clear-all pen off
	fill radial (ink) 0 (ink) 0.5 (ink + 0.0.0.0) 1 4x4 4 fill-all   ;; to transparent
]

;-- words -----------------------------------------------------------------------

rnd: func [min [number!] max [number!]][min + random (max - min) * 1.0]

;; A word: one continuous cursive stroke along the baseline (y = 0), each of
;; its letters a cubic curve from where the previous one ended - a loop up
;; (like l or e), an arch (like n), a hook down (like g or y), or a low wave.
;; Returns the path and its width.
cursive: func [letters [integer!] /local path x w h kind][
	path: reduce ['move as-pair 0 rnd -2 2]
	x: 0
	loop letters [
		w: rnd 9 16
		kind: random 10
		repend path ['curve] append path case [
			kind <= 3 [h: rnd 20 30  reduce [as-pair x + (w * 1.8) 0 - h  as-pair x - (w * 0.9) 0 - h]] ;; tall loop
			kind <= 6 [h: rnd 9 13   reduce [as-pair x 0 - h  as-pair x + w 0 - h]]                     ;; arch
			kind <= 7 [h: rnd 16 24  reduce [as-pair x + (w * 1.5) h  as-pair x - (w * 0.8) h]]         ;; descender
			true      [h: rnd 5 9    reduce [as-pair x + (w / 3) 0 - h  as-pair x + (w / 2) h / 2]]     ;; wave
		]
		x: x + w
		append path as-pair x rnd -1 1
	]
	reduce [path x]
]

;; A word with its marks: now and then a bar across it, and a dot above it
word: func [letters [integer!] /local out p bar][
	p: cursive letters
	out: reduce ['brush either 1 = random 5 [pen-bold][pen-thin] 'stretch p/1]
	if 1 = random 3 [
		bar: rnd 0 p/2 - 10
		repend out ['brush pen-thin 'stretch reduce [
			'move as-pair bar - 6 rnd -14 -10  'qcurve as-pair bar + 4 rnd -20 -14 as-pair bar + 16 rnd -16 -12
		]]
	]
	if 1 = random 3 [
		repend out ['brush blot reduce ['move as-pair rnd 0 p/2 rnd -22 -16]]
	]
	reduce [out p/2]
]

;-- page ------------------------------------------------------------------------

;; the size of the image, from the command line (like 1920x1080), or a page
args: system/script/args
page: any [
	attempt [to pair! load either block? args [first args][args]]
	800x1000
]

;; The writing is laid out for a page 1000 units high, and scaled to the
;; image - so a wide image (a banner) gets longer lines, not a smaller hand.
k: page/y / 1000
size: page / k
margin: 70

cmds: compose [
	;; the paper (in pixels, as fill-all does not use the matrix)
	fill radial 252.248.238 0 236.226.204 1 (page / 2) (0.8 * max page/x page/y)
	fill-all
]
text: copy []

;; the title: one bigger, red word, centered
w: word 6
replace/all w/1 pen-thin pen-red
replace/all w/1 pen-bold pen-red
append text compose/deep [translate (as-pair size/x - (w/2 * 2.5) / 2 120) [scale 2.5 skew -10 [(w/1)]]]

;; the lines of text
y: 210
while [y < (size/y - 140)][
	x: margin + either y = 210 [40][0]           ;; the first line indented
	slant: rnd -16 -6                            ;; each line written a bit differently
	while [x < (size/x - margin - 60)][
		w: word 2 + random 6
		if x + w/2 > (size/x - margin) [break]    ;; no room for it
		base: y + (3 * sine x / 2)               ;; the line wanders a little
		append text compose/deep [translate (as-pair x base) [skew (slant) [(w/1)]]]
		x: x + w/2 + rnd 14 26                   ;; and the space between words
	]
	y: y + 54
	if 1 = random 6 [y: y + 30]                  ;; a new paragraph
]

;; a signature: one long flourish, and a dot after it
append text compose/deep [
	brush (pen-bold) 'stretch [
		move  (as-pair size/x - 330 size/y - 60)
		curve (as-pair size/x - 300 size/y - 130) (as-pair size/x - 240 size/y + 10) (as-pair size/x - 200 size/y - 70)
		curv  (as-pair size/x - 120 size/y - 20 ) (as-pair size/x - 90 size/y - 80)
	]
	brush (blot) [move (as-pair size/x - 70 size/y - 55)]
]

;; the writing, scaled to the image
append cmds compose/only [scale (k) (text)]

img: agg/draw page cmds
attempt [
	print ["Saved:" to-local-file/full save %asemic.png img]
]
