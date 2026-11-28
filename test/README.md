## Rebol/AGG `draw` dialect code examples

Using following assets:
```rebol
texture: load %assets/texture.jpeg
plan:  premultiply load %assets/Plan31.png
fish:  premultiply load %assets/fish.png
gnome: premultiply load %assets/gnome.png
noto:  agg/font %assets/NotoSans-Regular.ttf  ;; a font handle (the file is read once)
noto-data: read %assets/NotoSans-Regular.ttf   ;; font data
dab-soft: agg/draw 24x24 [clear-all pen off fill radial 30.60.160.255 0 30.60.160.0 1 12x12 12 fill-all]
dab-arrow: agg/draw 16x8 [clear-all pen off fill 200.40.40 box 0x0 16x8 fill 255.200.40 triangle 0x0 16x4 0x8]
dab-bristle: agg/draw 6x30 [clear-all pen off fill 20.20.20.90 box 0x0 6x30 fill 20.20.20.160 box 0x2 6x5 box 0x10 6x12 box 0x18 6x23 box 0x26 6x28]
bold-stroke: agg/draw 400x48 [                   ;; a bold brush line, fading to the right
	clear-all pen off
	fill linear 25.45.120.255 0 35.70.170.240 0.55 45.100.210.0 1 0x0 400x0
	box 0x8 400x40
	fill linear 25.45.120.200 0 25.45.120.0 1 0x0 330x0  box 0x3 330x8
	fill linear 25.45.120.200 0 25.45.120.0 1 0x0 270x0  box 0x40 270x45
	fill linear 250.245.235.120 0 250.245.235.0 1 0x0 400x0  box 60x16 400x17  box 20x30 400x31
	fill linear 15.30.90.180 0 15.30.90.0 1 0x0 360x0  box 0x22 360x24
]
motif: agg/draw 40x40 [pen off fill linear 255.210.80 230.70.60 0x0 40x0 fill-all fill 40.50.130 triangle 6x6 34x20 6x34 fill 255.255.255 circle 31x8 4]
text: "The quick brown fox jumps over the lazy dog. 123456780"

grid10x10: agg/draw 20x20 [pen off fill 215.215.215 box 0x0 10x10 box 10x10 20x20]
center:  240x240
points:  #(f64! [100 100  100 380  380 380  380 100])
points2: skip points 2
points-in-block: [
	0x200 2x198.056 4x196.544 6x195.464 8x194.816 10x194.6 12x194.816 14x195.464 16x196.544 18x198.056
	20x200 22x196.073 24x192.628 26x189.667 28x187.188 30x185.191 32x183.677 34x182.646 36x182.098 38x182.032
	40x182.449 42x183.348 44x184.73 46x186.595 48x188.943 50x191.773 52x195.086 54x198.881 56x195.296 58x189.142
	60x183.35 62x177.922 64x172.856 66x168.154 68x163.814 70x159.838 72x156.224 74x152.974 76x150.086 78x147.562
	80x145.4 82x143.602 84x142.166 86x141.094 88x140.384 90x140.038 92x140.054 94x140.434 96x141.176 98x142.282
	100x143.75 102x145.582 104x147.776 106x150.334 108x153.254 110x156.538 112x160.184 114x164.194 116x168.566 118x173.302
	120x178.4 122x183.862 124x189.686 126x195.874 128x196.02 130x185.281 132x174.845 134x164.711 136x154.88 138x145.351
	140x136.125 142x127.201 144x118.58 146x110.261 148x102.245 150x94.531 152x87.12 154x80.011 156x73.205 158x66.701
	160x60.5 162x54.601 164x49.005 166x43.711 168x38.72 170x34.031 172x29.645 174x25.561 176x21.78 178x18.301
	180x15.125 182x12.251 184x9.68 186x7.411 188x5.445 190x3.781 192x2.42 194x1.361 196x0.605 198x0.151
	200x0
]
triangles: [50x50 240x240 50x430 430x50 240x240 430x430]
rotate-45-around-center: #(f64! [0.707107 0.707107 -0.707107 0.707107 240.000000 -99.411255])

```
* * * *


### Text 01
```rebol
draw 480x480 [
    pen off fill black
    font %assets/NotoSans-Regular.ttf
    text 1x12  12 :text
    text 1x40  18 :text
    text 1x74  24 :text
    text 1x120 36 :text
    text 1x178 48 :text
    text 1x248 60 :text
    text 1x330 72 :text
    fill red
    text 1x444 104 :text
]
```
![](assets/gen/text-01.png)


### Fill texture
```rebol
draw 480x480 [
    fill :texture
    circle 240x240 200
]
```
![](assets/gen/fill-texture.png)


### Fill radial
```rebol
draw 480x480 [
    fill radial 255.255.255 0 95.175.223 0.5 47.95.223 1 240x240 120x120 215
    circle 240x240 200
]
```
![](assets/gen/fill-radial.png)


### Fill linear
```rebol
draw 480x480 [
    fill linear 255.255.255 0 95.175.223 0.5 47.95.223 1 0x480 0x0
    fill-all
]
```
![](assets/gen/fill-linear.png)


### Fill conic
```rebol
draw 480x480 [
    pen off
    fill conic 255.255.255 0 95.175.223 0.5 255.255.255 1 240x240
    fill-all
    fill conic 255.255.255 0 95.175.223 0.5 255.255.255 1 240x240 3.14 ;; rotated
    circle 240x240 200
    fill conic 255.255.255 0 95.175.223 0.5 255.255.255 1 240x240 0 12 ;; repeated
    circle 240x240 100
]
```
![](assets/gen/fill-conic.png)


### Clip
```rebol
draw 480x480 [
    line-width 10 pen black
    fill :grid10x10	fill-all
    clip 100x100 380x380
    fill :texture
    fill-all
    alpha 50%
    line 0x0 480x480
    clip off
    line 0x480 480x0
]
```
![](assets/gen/clip.png)


### Line join
```rebol
draw 480x480 [
    line-width 20 pen gray
    line-join miter        line 140x20   40x80  140x80
    line-join round        line 300x20  200x80  300x80
    line-join bevel        line 460x20  360x80  460x80

    line-join miter        line 140x120  40x180 140x180
    line-join miter        line 300x140 200x180 300x180
    line-join miter        line 460x150 360x180 460x180

    line-join miter round  line 140x220  40x280 140x280
    line-join miter round  line 300x240 200x280 300x280
    line-join miter round  line 460x250 360x280 460x280

    line-join miter bevel  line 140x320  40x380 140x380
    line-join miter bevel  line 300x340 200x380 300x380
    line-join miter bevel  line 460x350 360x380 460x380

    line-join miter
    line-width 1 pen black
    line 140x20   40x80 140x80
    line 300x20  200x80 300x80
    line 460x20  360x80 460x80

    line 140x120  40x180 140x180
    line 300x140 200x180 300x180
    line 460x150 360x180 460x180

    line 140x220  40x280 140x280
    line 300x240 200x280 300x280
    line 460x250 360x280 460x280

    line 140x320  40x380 140x380
    line 300x340 200x380 300x380
    line 460x350 360x380 460x380
]
```
![](assets/gen/line-join.png)


### Line cap
```rebol
draw 480x480 [
    pen 0.0.100
    line-width 20
    line-cap 0 line 20x20 460x20
    line-cap 1 line 20x50 460x50
    line-cap 2 line 20x80 460x80
    line-cap 3 line 20x110 460x110
    line-cap 4 line 20x140 460x140
    line-cap 5 line 20x170 460x170
    ;; AGG cannot use different start and end caps (`line-cap 5 0`)
]
```
![](assets/gen/line-cap.png)


### Line width
```rebol
draw 480x480 [
    pen 0.0.0
    line-width 1  line 10x0   470x0
    line-width 3  line 10x40  470x40
    line-width 5  line 10x80  470x80
    line-width 7  line 10x120 470x120
    line-width 9  line 10x160 470x160
    line-width 11 line 10x200 470x200
    line-width 13 line 10x240 470x240
    line-width 15 line 10x280 470x280
    line-width 17 line 10x320 470x320
    line-width 19 line 10x360 470x360
    line-width 21 line 10x400 470x400
    line-width 23 line 10x440 470x440
    line-width 25 line 10x480 470x480
]
```
![](assets/gen/line-width.png)


### Polygon
```rebol
draw 480x480 [
    pen 200.60.60 line-width 4
    fill 200.200.200.100
    polygon 10x10 470x10 470x470 10x470
    fill off
    polygon 10x10 240x100 470x10 380x240 470x470 240x380 10x470 100x240
    fill 255.0.0
    polygon 10x10 240x200 470x10 280x240 470x470 240x280 10x470 200x240
]
```
![](assets/gen/polygon.png)


### Polygon translate join
```rebol
draw 480x480 [
    pen red fill-pen orange
    line-width 10 line-join round
    translate 10x0
    polygon 50x100 50x200 150x100 150x200
    translate 130x0 line-join miter
    polygon 50x100 50x200 150x100 150x200
    translate 130x0 line-join bevel
    polygon 50x100 50x200 150x100 150x200
]
```
![](assets/gen/polygon-translate-join.png)


### Polygon translate
```rebol
draw 480x480 [
    line-width 3
    pen red
    reset-matrix
    translate 100x100
    scale 1.5
    polygon 50x5 62x40 95x40 68x60 80x95 50x74 20x95 32x60 5x40 38x40

    reset-matrix
    translate 100x100
    polygon 50x5 62x40 95x40 68x60 80x95 50x74 20x95 32x60 5x40 38x40

    reset-matrix
    translate 100x100
    scale .5
    polygon 50x5 62x40 95x40 68x60 80x95 50x74 20x95 32x60 5x40 38x40

    reset-matrix
    translate 100x100
    scale .2
    polygon 50x5 62x40 95x40 68x60 80x95 50x74 20x95 32x60 5x40 38x40

    reset-matrix
    pen blue
    polygon 50x5 62x40 95x40 68x60 80x95 50x74 20x95 32x60 5x40 38x40
]
```
![](assets/gen/polygon-translate.png)


### Image alpha
```rebol
draw 480x480 [
    alpha 30%
    image :texture 0x0
    alpha 60%
    image :texture 40x40 400x400
    alpha 100%
    image :texture 80x80 320x320
    blend 'clear
    fill black
    circle 240x240 200
]
```
![](assets/gen/image-alpha.png)


### Image scale rotate
```rebol
draw 480x480 [
                        image :plan 00x100
    scale 0.8 rotate 10 image :plan 50x100
    scale 0.8 rotate 10 image :plan 50x100
    scale 0.8 rotate 10 image :plan 50x100
    scale 0.8 rotate 10 image :plan 50x100
]
```
![](assets/gen/image-scale-rotate.png)


### Image blend 1
```rebol
draw 480x480 [
    clear-all
    translate 30x30
    scale 0.5
    blend 'source-copy      image :fish  0x0
    blend 'source-over      image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'source-copy      image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'source-in        image :gnome 0x0

    translate -560x280
    blend 'source-copy      image :fish  0x0
    blend 'source-out       image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'source-atop      image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'destination-over image :gnome 0x0

    translate -560x280
    blend 'source-copy      image :fish  0x0
    blend 'destination-in   image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'destination-out  image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'destination-atop image :gnome 0x0
]
```
![](assets/gen/image-blend-1.png)


### Image blend 2
```rebol
draw 480x480 [
    clear-all
    translate 30x30
    scale 0.5
    blend 'source-copy      image :fish  0x0
    blend 'xor              image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'plus             image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'minus            image :gnome 0x0

    translate -560x280
    blend 'source-copy      image :fish  0x0
    blend 'modulate         image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'multiply         image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'screen           image :gnome 0x0

    translate -560x280
    blend 'source-copy      image :fish  0x0
    blend 'overlay          image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'darken           image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'lighten          image :gnome 0x0
]
```
![](assets/gen/image-blend-2.png)


### Image blend 3
```rebol
draw 480x480 [
    clear-all
    translate 30x30
    scale 0.5
    blend 'source-copy      image :fish  0x0
    blend 'color-dodge      image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'color-burn       image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'linear-burn      image :gnome 0x0

    translate -560x280
    blend 'source-copy      image :fish  0x0
    blend 'linear-light     image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'pin-light        image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'hard-light       image :gnome 0x0

    translate -560x280
    blend 'source-copy      image :fish  0x0
    blend 'soft-light       image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'difference       image :gnome 0x0
    translate 280x0
    blend 'source-copy      image :fish  0x0
    blend 'exclusion        image :gnome 0x0
]
```
![](assets/gen/image-blend-3.png)


### Box rotate
```rebol
draw 480x480 [
    fill 200.0.0.100 pen 0.0.0.100 line-width 10
    box 20x20 460x460
    rotate 45 240x240
    box 20x20 460x460
    reset-matrix
    box 100x100 380x380
]
```
![](assets/gen/box-rotate.png)


### Ellipse
```rebol
draw 480x480 [
    line-width 4
    pen 200.60.60
    ellipse 10x10  460x460
    ellipse 10x100 460x280
    ellipse 10x200 460x80
    pen 60.60.200
    ellipse 100x10 280x460
    ellipse 200x10 80x460
]
```
![](assets/gen/ellipse.png)


### Point
```rebol
draw 480x480 [
    line-width 4
    pen  red
    fill orange
    point-size 30
    point 240x240

    line-width 2
    fill 100.0.0.128
    point-size 40
    point [100x100  100x380  380x380  380x100]

    line-width 0
    fill blue
    point-size 20
    point :points ;; multiple points from vector value

    point-size 10
    fill purple
    point 240x350 

    point-size 4
    fill black
    point 230x360 240x360 250x360 240x370 ;; multiple points
]
```
![](assets/gen/point.png)


### Graph
```rebol
draw 480x480 [
    translate 15x20
    scale 2
    ;; axis
    line-width 1 pen black
    line 0x0 0x200 210x200  ;; axis
    ;; graph
    line-width 0.5 pen red
    line  :points-in-block
    fill blue
    point-size 3
    point :points-in-block
]
```
![](assets/gen/graph.png)


### Triangle
```rebol
draw 480x480 [
    line-width 4
    ;; single triangle
    pen  red
    fill orange
    triangle 100x100 100x380 380x380
    ;; two triangles using raw pairs
    pen  off
    fill olive
    triangle 370x100 110x100 240x230  380x110 380x370 250x240

    ;; triangle from a vector value
    fill 200.100.100.100
    triangle :points2

    ;; triangles from a block
    fill 100.200.100.100
    triangle :triangles
]
```
![](assets/gen/triangle.png)


### Arc
```rebol
draw 480x480 [
    pen 200.60.60
    fill 100.200.100.100
    line-width 8 
    arc 240x240 200x200 0 240 'chord
    line-width 6
    arc 240x240 150x150 0 240
    line-width 4
    fill 100.100.200.100
    arc 240x240 100x100 0 240 'pie
]
```
![](assets/gen/arc.png)


### Cubic
```rebol
draw 480x480 [
    pen 200.60.60 line-width 4
    cubic 10x470 100x10 380x470 470x10
    pen 60.60.200 line-width 4.0
    cubic 470x10 10x100 470x380 10x470
]
```
![](assets/gen/cubic.png)


### Shape 1
```rebol
draw 480x480 [
    fill :grid10x10	fill-all
    pen 200.60.60 line-width 10
    shape [
    	move 100x300 arc  380x300 100 150 0 sweep close
    	move 100x330 line 380x330
    ]
]
```
![](assets/gen/shape-1.png)


### Shape 2
```rebol
; preprocessed shape path
my-shape: [
    move 100x300 arc  380x300 100 150 0 sweep close
    move 100x330 line 380x330
]
```
```rebol
== [
    move 100x300 arc 380x300 100 150 0 sweep close
    move 100x330 line 380x330
]
```

```rebol
draw 480x480 [
    fill :grid10x10	fill-all
    ; drawing shape with some semitransparent fill
    fill 10.10.10.100
    pen 200.60.60 line-width 10
    shape :my-shape
    ; and again with different stroke color and width
    pen 60.60.200 line-width 5
    ; translated a little bit down
    translate 0x50
    shape :my-shape
]
```
![](assets/gen/shape-2.png)


### Shape arc
```rebol
draw 480x480 [
    line-width 10
    line-join  miter-round
    line-cap   2
    pen orange shape [move 100x200 arc 380x200 220 100 0]
    pen green  shape [move 100x200 arc 380x200 220 100 0 large]
    pen blue   shape [move 100x200 arc 380x200 220  50 0 sweep]
    pen red    shape [move 100x200 arc 380x200 220  50 0 sweep large]
    ; complex shape:
    pen black
    shape [
    	move 0x399
    	line 42x357
    	arc 84x315 25 20 -45 sweep
    	line 126x273
    	arc  168x231 25 40 -45 sweep
    	line 210x189
    	arc  252x147 25 60 -45 sweep
    	line 294x105
    	arc  336x63 25 80 -45 sweep
    	line 399x0
    	move 0x0
    ]
]
```
![](assets/gen/shape-arc.png)


### Shape curve
```rebol
draw 480x480 [
    ; A cubic Bézier curve is defined by a start point, an end point, and two control points.
    line-width 2 pen black
    shape [
    	move 0x0   curve 0x480 480x480 480x0
    	move 0x480 curve 0x0   480x0   480x480
    ]
    ; and a shape with multiple curves using just one keyword

    line-width 10
    line-cap   2
    line-join  miter-round
    pen red
    shape [
    	move  100x50
    	curve 100x450 380x450 380x50  300x250 180x250 100x50
    ]
    ; Control points and lines for the red path:
    pen 0.0.0.100
    line-width 2
    line 100x50 100x450
    line 380x50 380x450
    line 100x50 180x250
    line 380x50 300x250
    pen off fill 0.0.200.200
    point-size 16 point 100x50 100x450 380x450 380x50 300x250 180x250
]
```
![](assets/gen/shape-curve.png)


### Shape curv
```rebol
draw 480x480 [
    line-width 10
    line-join  miter-round
    line-cap   2
    pen red
    shape [
    	move 100x100
    	vline 380
    	curv 380x380 380x100
    ]
    ; Control points and lines for the curved path:
    pen 0.0.0.100
    line-width 2
    line 100x380 380x380 380x100
    pen off fill 0.0.200.200
    point-size 16 point 100x380 380x380 380x100
]
```
![](assets/gen/shape-curv.png)


### Shape qcurve
```rebol
draw 480x480 [
    line-width 10
    line-join  miter-round
    line-cap   2
    pen red
    shape [
    	move 100x50	qcurve 240x430 380x50
    ]
    pen orange line-width 3
    shape [
    	move 0x240 line 240x240 qcurve 480x240 480x0
    ]
    ; Control points and lines for the red path:
    pen 0.0.0.100
    line-width 2
    line 100x50 240x430 380x50
    pen off fill 0.0.200.200
    point-size 16 point 100x50 240x430 380x50
]
```
![](assets/gen/shape-qcurve.png)


### Shape qcurv
```rebol
draw 480x480 [
    line-width 10
    line-join  miter-round
    line-cap   2
    pen red
    shape [
    	move     0x240
    	qcurve 120x450 240x240
    	qcurv  480x240
    ]
    pen blue line-width 5
    shape [
    	move 0x240
    	qcurve 60x-80 120x240
    	qcurv 240x240 360x240 480x240
    ]
    ; Control points:
    pen off fill 0.0.200.200
    point-size 16 point 0x240 240x240 480x240
]
```
![](assets/gen/shape-qcurv.png)


### Shape hline vline
```rebol
draw 480x480 [
    line-width 10
    line-join  miter-round
    line-cap   2
    pen red
    shape [
    	move 100x100 hline 380
    	move 100x150 hline 280
    	move 100x200 hline 180
    ]
    pen blue
    shape [
    	move 380x100 vline 380
    	move 280x150 vline 280
    	move 180x200 vline 180
    ]
]
```
![](assets/gen/shape-hline-vline.png)


### Triangle block
```rebol
draw 480x480 [
    ;; triangles from a block of pairs
    pen off
    fill 100.200.100.100
    triangle :triangles
]
```
![](assets/gen/triangle-block.png)


### Shape qcurv relative
```rebol
draw 480x480 [
    fill off
    line-width 10
    pen red
    shape [
    	move        0x240
    	qcurve-by 120x210 240x0
    	qcurv-by  240x0
    ]
    pen blue line-width 5
    shape [
    	move    0x240
    	qcurve-by 30x-80 60x0
    	qcurv-by 60x0 60x0 60x0
    	qcurve-by 15x-200 30x0
    	qcurv-by 30x0 30x0 30x0 30x0 30x0 30x0 30x0
    ]
    ; Control points:
    pen off fill 0.0.200.200
    point-size 16 point 0x240 240x240 480x240
]
```
![](assets/gen/shape-qcurv-relative.png)


### Quad
```rebol
draw 480x480 [
    ;; quadratic Bézier splines: control end, control end...
    line-width 8 line-join 'round line-cap 'round
    pen red    quad 40x200 120x40 200x200 280x360 360x200
    ;; the same shape, each segment relative to its start
    pen blue   quad-by 40x300 80x-160 160x0 80x160 160x0
    ;; control points
    pen 0.0.0.100 line-width 2
    line 40x200 120x40 200x200 280x360 360x200
    pen off fill 0.0.200.200
    point-size 14 point 40x200 120x40 200x200 280x360 360x200
]
```
![](assets/gen/quad.png)


### Cubic by
```rebol
draw 480x480 [
    ;; cubic Bézier spline, each segment relative to its start
    line-width 8 line-join 'round line-cap 'round
    pen red cubic-by 40x240 40x-200 160x-200 200x0  40x200 160x200 200x0
    pen 0.0.0.100 line-width 2
    line 40x240 80x40 200x40 240x240
    line 240x240 280x440 400x440 440x240
    pen off fill 0.0.200.200
    point-size 14 point 40x240 80x40 200x40 240x240 280x440 400x440 440x240
]
```
![](assets/gen/cubic-by.png)


### Shape pentagram
```rebol
; preprocessed shape path
pentagram: [
    move 0x-150        ;; top point
    line-by 88x271     ;; to bottom-right
    line-by -231x-167  ;; to left
    line-by 286x0      ;; to right
    line-by -231x167   ;; to bottom-left
    line-by 88x-271    ;; back to top
]
```
```rebol
== [
    move 0x-150
    line-by 88x271
    line-by -231x-167
    line-by 286x0
    line-by -231x167
    line-by 88x-271
]
```

```rebol
draw 480x480 [
    translate 240x240
    pen green fill off line-width 6
    shape :pentagram
    scale 120%
    pen red
    shape :pentagram
]
```
![](assets/gen/shape-pentagram.png)


### Push
```rebol
draw 480x480 [
    fill 200.0.0.128
    point-size 480
    point 240x0
    line-width 5
    box 10x10 470x470
    push [
    	line-width 2
    	box 200x200 280x280 10
    	fill green line-width 10
    	skew 30x0 240x240
    	rotate 45 240x240
    	box 200x200 280x280 10
    ]
    box 100x100 200x200 20
]
```
![](assets/gen/push.png)


### Rotate
```rebol
draw 480x480 [
    translate 100x100
    fill blue  box 30x30 130x130
    rotate 25 [fill gray box 30x30 130x130]          ;; only the block is rotated
    fill blue  box 150x30 250x130
    rotate 25 200x80 [fill gray box 150x30 250x130]  ;; around the box's center
]
```
![](assets/gen/rotate.png)


### Block variables
```rebol
; blocks of commands, reused
petal: [ellipse -18x-110 36x96]
flower: [
    pen 120.40.80 line-width 3
    fill 255.130.170
    rotate   0 petal  rotate  30 petal  rotate  60 petal  rotate  90 petal
    rotate 120 petal  rotate 150 petal  rotate 180 petal  rotate 210 petal
    rotate 240 petal  rotate 270 petal  rotate 300 petal  rotate 330 petal
    fill 255.210.80 circle 0x0 34   ;; (the matrix is not rotated here)
]
```
```rebol
== [
    pen 120.40.80 line-width 3
    fill 255.130.170
    rotate 0 petal rotate 30 petal rotate 60 petal rotate 90 petal
    rotate 120 petal rotate 150 petal rotate 180 petal rotate 210 petal
    rotate 240 petal rotate 270 petal rotate 300 petal rotate 330 petal
    fill 255.210.80 circle 0x0 34
]
```

```rebol
draw 480x480 [
    ;; blocks of commands kept in variables (see the code above), and the
    ;; transformations and clip which apply only to the block after them
    fill 250.245.235 fill-all
    translate 240x200 flower                ;; only the flower is moved
    translate 90x400 [scale 0.4 flower]
    translate 390x400 [scale 0.4 rotate 15 flower]
    clip 190x320 240x480 [translate 240x400 [scale 0.4 flower]]   ;; its left half
]
```
![](assets/gen/block-variables.png)


### Skew
```rebol
draw 480x480 [
    fill 200.0.0.100
    box 140x140 340x340
    skew 20 240x240     ;; x only
    fill 0.0.200.100
    box 140x140 340x340
    reset-matrix
    skew 0x20 240x240   ;; y only
    fill 0.200.0.100
    box 140x140 340x340
]
```
![](assets/gen/skew.png)


### Transform
```rebol
draw 480x480 [
    line-width 3
    pen red
    fill off
    transform 30 1 1 240x240
    box -100x-100 100x100
    push [
    	reset-matrix
    	pen green
    	box 140x140 340x340
    	transform 240x240 60 1 1 0x0
    	pen blue
    	box 140x140 340x340
    ]
    box -50x-50 50x50
    rotate -30 240x240
    fill gold
    box -20x-20 20x20
]
```
![](assets/gen/transform.png)


### Matrix
```rebol
draw 480x480 [
    line-width 3
    pen red
    push [
    	matrix :rotate-45-around-center
    	fill 100.200.200.50
    	box 40x40 440x440
    ]
    fill off
    matrix [0.866025 0.5 -0.5 0.866025 240 240]
    box -100x-100 100x100
    push [
    	reset-matrix
    	pen green
    	box 140x140 340x340
    	matrix [0.5 0.866025 -0.866025 0.5 327.846097 -87.846097]
    	pen blue
    	box 140x140 340x340
    ]
    box -50x-50 50x50
    rotate -30 240x240
    fill gold
    box -20x-20 20x20
]
```
![](assets/gen/matrix.png)


### Invert matrix
```rebol
draw 480x480 [
    line-width 5 fill none     ;; thick outline only (no fill) for clear edges
    pen red                    ;; the original box
    rectangle 190x190 100x100  ;; top-left 190x190, size 100x100
    translate 100x100          ;; moves the following drawing right and down
    pen orange
    rectangle 190x190 100x100  ;; drawn at 290x290
    invert-matrix              ;; replaces the matrix with its inverse (a -100x-100 translation)
    pen blue
    rectangle 190x190 100x100  ;; drawn at 90x90
]
```
![](assets/gen/invert-matrix.png)


### Rectangle
```rebol
draw 480x480 [
    fill 100.200.200.100
    rect 100x100 200x200       ;; top-left and size
    rectangle 100x100 300x300  ;; the same as rect
    fill 200.200.100.100 pen red
    box  100x100 200x200       ;; top-left and bottom-right
]
```
![](assets/gen/rectangle.png)


### Anti alias
```rebol
draw 480x480 [
    line-width 5
    translate 10x0 anti-alias 0.0  line 0x0 200x480
    translate 10x0 anti-alias 0.5  line 0x0 200x480
    translate 10x0 anti-alias 5.0  line 0x0 200x480
    translate 10x0 anti-alias 7.0  line 0x0 200x480
    translate 10x0 anti-alias 9.0  line 0x0 200x480
    translate 10x0 anti-alias 11.0 line 0x0 200x480
    translate 10x0 anti-alias 13.0 line 0x0 200x480
    translate 10x0 anti-alias 15.0 line 0x0 200x480
    translate 10x0 anti-alias 17.0 line 0x0 200x480
    translate 10x0 anti-alias 19.0 line 0x0 200x480
    translate 10x0 anti-alias 21.0 line 0x0 200x480
    translate 10x0 anti-alias 23.0 line 0x0 200x480
    translate 10x0 anti-alias 25.0 line 0x0 200x480
    translate 10x0 anti-alias 27.0 line 0x0 200x480
    translate 10x0 anti-alias 29.0 line 0x0 200x480
    translate 10x0 anti-alias 31.0 line 0x0 200x480
    translate 10x0 anti-alias 33.0 line 0x0 200x480
    translate 10x0 anti-alias 35.0 line 0x0 200x480
    translate 10x0 anti-alias 37.0 line 0x0 200x480
    translate 10x0 anti-alias 39.0 line 0x0 200x480

    reset-matrix
    fill red line-width 10
    anti-alias on  circle 120x120 100
    translate 240x0
    anti-alias 0.1 circle 120x120 100
]
```
![](assets/gen/anti-alias.png)


### Blend clear
```rebol
draw 480x480 [
    scale 50%          ;; the scale does not change fill-all
    fill :texture      ;; an image as the fill
    fill-all           ;; fills the whole target
    reset-matrix
    fill gray
    blend 'clear       ;; a transparent hole...
    circle 240x240 200 ;; ...in the shape of a circle
]
```
![](assets/gen/blend-clear.png)


### Image
```rebol
draw 480x480 [
    image :gnome 0x0
    image :gnome 250x0 50%
    image :gnome 250x125 50x50
]
```
![](assets/gen/image.png)


### Image fill
```rebol
draw 480x480 [
    alpha 30%
    image :texture 0x0
    alpha 100%
    fill :texture
    pen red line-width 4
    scale 50%
    circle 240x240 200
]
```
![](assets/gen/image-fill.png)


### Fill image extend
```rebol
draw 480x480 [
    ;; the motif starts at the origin, so it is moved into the middle of each box
    pen 0.0.0 line-width 1
    font :noto
    reset-matrix translate 50x35   fill :motif 'pad           box -40x-30 100x92  fill 0.0.0 text -40x112 15 "pad"
    reset-matrix translate 210x35  fill :motif 'tile          box -40x-30 100x92  fill 0.0.0 text -40x112 15 "tile"
    reset-matrix translate 370x35  fill :motif 'flip          box -40x-30 100x92  fill 0.0.0 text -40x112 15 "flip"
    reset-matrix translate 50x190  fill :motif 'tile-x        box -40x-30 100x92  fill 0.0.0 text -40x112 15 "tile-x"
    reset-matrix translate 210x190 fill :motif 'tile-y        box -40x-30 100x92  fill 0.0.0 text -40x112 15 "tile-y"
    reset-matrix translate 370x190 fill :motif 'tile-x-flip-y box -40x-30 100x92  fill 0.0.0 text -40x112 15 "tile-x-flip-y"
    reset-matrix translate 50x345  fill :motif 'flip-x        box -40x-30 100x92  fill 0.0.0 text -40x112 15 "flip-x"
    reset-matrix translate 210x345 fill :motif 'flip-y        box -40x-30 100x92  fill 0.0.0 text -40x112 15 "flip-y"
    reset-matrix translate 370x345 fill :motif 'flip-x-tile-y box -40x-30 100x92  fill 0.0.0 text -40x112 15 "flip-x-tile-y"
]
```
![](assets/gen/fill-image-extend.png)


### Brush
```rebol
draw 480x480 [
    ;; images (dabs) stamped along paths
    fill 250.245.235 fill-all
    brush :dab-soft 10% [move 30x80 curve 150x0 300x160 450x60]     ;; soft, dense
    brush :dab-soft 60% [move 30x160 curve 150x80 300x240 450x140]  ;; soft, sparse
    brush :dab-arrow 120% 'align [move 30x260 curve 150x180 300x340 450x240]
    brush :dab-bristle 15% 'align [move 30x360 curve 150x280 300x440 450x340]
    alpha 50%
    brush :dab-soft [move 60x440 line 420x440]                      ;; 25% by default
]
```
![](assets/gen/brush.png)


### Brush stretch
```rebol
draw 480x480 [
    ;; one image bent along each path, stretched to its length
    fill 250.245.235 fill-all
    brush :bold-stroke 'stretch [move 40x90 curve 160x-10 320x190 440x60]
    brush :bold-stroke 'stretch [move 40x260 curve 120x150 200x150 240x240 curve 280x330 360x330 440x220]
    scale 0.6 translate 60x500
    brush :bold-stroke 'stretch [move 40x150 curve 200x-20 500x-20 660x150]
]
```
![](assets/gen/brush-stretch.png)


### Clear
```rebol
draw 480x480 [
    ;; transparent rectangles cut out of the drawing
    fill :motif fill-all
    clear 40x40 200x200
    rotate 30 340x140
    clear 280x80 400x200
    reset-matrix
    clip 40x280 440x440
    clear 0x320 480x400
]
```
![](assets/gen/clear.png)


### Blend modes
```rebol
draw 480x480 [
    ;; a gray ramp blended onto colors (the first two rows are the modes like in Blend2D)
    pen off
    fill linear 255.40.40 255.220.40 40.200.90 40.120.255 0x0 480x0
    fill-all
    font :noto
    translate 0x5
    fill linear 0.0.0 255.255.255 0x0 0x120
    blend 'plus         circle 80x60 55
    blend 'minus        circle 240x60 55
    blend 'modulate     circle 400x60 55
    translate 0x160
    fill linear 0.0.0 255.255.255 0x0 0x120
    blend 'linear-burn  circle 80x60 55
    blend 'linear-light circle 240x60 55
    blend 'pin-light    circle 400x60 55
    translate 0x160
    fill linear 0.0.0 255.255.255 0x0 0x120
    blend 'multiply     circle 80x60 55
    blend 'screen       circle 240x60 55
    blend 'overlay      circle 400x60 55
    blend none
    reset-matrix
    fill 0.0.0
    text 54x148 16 "plus"         text 214x148 16 "minus"        text 362x148 16 "modulate"
    text 36x308 16 "linear-burn"  text 194x308 16 "linear-light" text 362x308 16 "pin-light"
    text 46x468 16 "multiply"     text 214x468 16 "screen"       text 370x468 16 "overlay"
]
```
![](assets/gen/blend-modes.png)


### Text vectorial
```rebol
draw 480x480 [
    ;; text drawn like a shape: gradient fill, and a stroke
    fill :grid10x10 fill-all
    font :noto
    line-join 'round
    fill linear 255.230.90 0 255.110.40 0.6 190.20.90 1 0x90 0x220
    pen 60.10.50 line-width 8
    text vectorial 40x220 170 "AGG"
    fill off
    pen 30.90.200 line-width 3
    text vectorial 40x420 170 "Text"
]
```
![](assets/gen/text-vectorial.png)


### Text rotated
```rebol
draw 480x480 [
    ;; the font handle - the file is not read again
    fill 20.24.40 fill-all
    font :noto
    translate 240x240
              fill 255.90.90     text 40x10 30 "Rebol/AGG"
    rotate 30 fill 255.160.70    text 40x10 30 "Rebol/AGG"
    rotate 30 fill 255.230.90    text 40x10 30 "Rebol/AGG"
    rotate 30 fill 170.230.90    text 40x10 30 "Rebol/AGG"
    rotate 30 fill 90.220.140    text 40x10 30 "Rebol/AGG"
    rotate 30 fill 80.210.220    text 40x10 30 "Rebol/AGG"
    rotate 30 fill 90.160.255    text 40x10 30 "Rebol/AGG"
    rotate 30 fill 130.110.255   text 40x10 30 "Rebol/AGG"
    rotate 30 fill 190.100.240   text 40x10 30 "Rebol/AGG"
    rotate 30 fill 240.100.200   text 40x10 30 "Rebol/AGG"
    rotate 30 fill 255.100.140   text 40x10 30 "Rebol/AGG"
    rotate 30 fill 255.255.255   text 40x10 30 "Rebol/AGG"
]
```
![](assets/gen/text-rotated.png)


### Text shadow
```rebol
draw 480x480 [
    ;; the font directly from its data
    fill radial 255.255.255 0 200.215.235 1 240x240 340
    fill-all
    font :noto-data
    fill 0.0.40.60    text 36x276 110 "Shadow"
    fill linear 90.170.255 0 20.60.160 1 0x170 0x270
    text 30x270 110 "Shadow"
    fill 0.0.40.60    text 66x416 60 "from binary!"
    fill 20.60.160    text 62x412 60 "from binary!"
]
```
![](assets/gen/text-shadow.png)


### Fill spread
```rebol
draw 480x480 [
    ;; what is beyond the gradient's ends
    pen 0.0.0 line-width 2
    fill linear 'pad     255.255.255 47.95.223 180x0 300x0  box 20x20  460x100
    fill linear 'repeat  255.255.255 47.95.223 180x0 300x0  box 20x120 460x200
    fill linear 'reflect 255.255.255 47.95.223 180x0 300x0  box 20x220 460x300
    fill radial 'reflect 255.230.90 190.20.90 240x390 30
    box 20x320 460x460
]
```
![](assets/gen/fill-spread.png)


### Pen gradient
```rebol
draw 480x480 [
    ;; gradients work for the pen too
    fill :grid10x10 fill-all
    line-width 36 line-cap 'round
    pen linear 255.60.60 255.200.40 60.200.110 40.120.255 160.60.240 50x0 430x0
    shape [move 50x200 curve 150x-60 330x340 430x80]
    line-width 24
    pen radial 255.255.255 30.60.160 130x350 90x310 90
    circle 130x350 80
    pen conic 255.60.60 255.200.40 60.200.110 40.120.255 160.60.240 255.60.60 350x350
    circle 350x350 80
]
```
![](assets/gen/pen-gradient.png)


### Blend reset
```rebol
draw 480x480 [
    fill 255.255.255 fill-all
    pen off
    blend 'multiply
    fill 255.90.90   circle 190x190 130
    fill 90.200.255  circle 290x190 130
    fill 255.230.80  circle 240x290 130
    blend none       ;; back to the default (source-over)
    fill off pen 40.40.40 line-width 4
    circle 190x190 130
    circle 290x190 130
    circle 240x290 130
]
```
![](assets/gen/blend-reset.png)

* * * *
This file was generated using [examples.r3](examples.r3) script.
