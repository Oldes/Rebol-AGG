Rebol [
    title: "AGG Draw dialect"
    version: 0.1.0
]

;; An invalid command (an unknown word, or arguments which do not fit) is
;; skipped, and the evaluation goes on - see `set-log-level` for a warning
;; or an error instead.

;; A keyword argument (written here as 'word) is a word or a lit-word: `butt`
;; and `'butt` are the same. It is recognized before it would be evaluated, so
;; a native or a variable named the same does not hide it. A word whose value is
;; a keyword is also taken as that keyword; a get-word is always just its value.
;; A word which is not a keyword valid at that position makes the command skipped.

;; Between the commands there may be blocks and set-words (as in Red): a block
;; is drawn as if its commands were written in its place (the state is not
;; isolated, unlike in `push`), and a set-word only marks a position in the
;; block, so it is skipped. The block may be kept in a variable: a word (which
;; is not a command name) or a get-word whose value is a block is the same.

;- State Attributes (setup before drawing) -------------------------------------
fill:
fill-pen: [
    "Set fill color, pattern or gradient, or toggle filling, for subsequent path rendering (no fill by default)"
    color [
        tuple!  "RGBA color value"
        logic!  "true=enabled false=disabled"
        none!   "Disabled"
        [
            "Image pattern, from the origin of the current coordinates"
            image  [image! "With premultiplied alpha (see `premultiply`)"]
            extend [
                'pad           "Beyond the edges are the edge pixels"
                'tile          "Repeated (default)"
                'flip          "Mirrored"
                'tile-y        "Repeated vertically, the edge pixels horizontally"
                'flip-y        "Mirrored vertically, the edge pixels horizontally"
                'tile-x        "Repeated horizontally, the edge pixels vertically"
                'tile-x-flip-y "Repeated horizontally, mirrored vertically"
                'flip-x        "Mirrored horizontally, the edge pixels vertically"
                'flip-x-tile-y "Mirrored horizontally, repeated vertically"
                optional
            ]
        ]
        [
            "Gradient"
            type   ['linear 'radial 'conic "Gradient type"]
            spread ['pad 'repeat 'reflect "Beyond the ends (default 'pad)" optional]
            colors [
                block!   "Evenly spaced [color1 color2 ...], or [color1 offset1 color2 offset2 ...] with offsets 0.0-1.0"
                tuple! + "The same colors (and offsets) inline, without a block, like in Red"
            ]
            start  [pair!   "Start point ('linear), center ('radial, 'conic: the colors go over the full turn, clockwise)"]
            end    [pair!   "End point ('linear only)"]
            focal  [pair!   "Focal point, where the first color is ('radial only; default the center)" optional]
            radius [number! "Radius ('radial only)"]
            angle  [number! "Start angle in radians, clockwise from the x axis ('conic only; default 0)" optional]
            repeat [number! "How many times the colors go around ('conic only; default 1)" optional]
        ]
    ]
]

pen:
line-color: [
    "Set stroke color or gradient, or toggle stroking, for subsequent path rendering"
    color [
        tuple!  "RGBA color value"
        logic!  "true=enabled false=disabled"
        none!   "Disabled"
        [
            "Gradient"
            type   ['linear 'radial 'conic "Gradient type"]
            spread ['pad 'repeat 'reflect "Beyond the ends (default 'pad)" optional]
            colors [
                block!   "Evenly spaced [color1 color2 ...], or [color1 offset1 color2 offset2 ...] with offsets 0.0-1.0"
                tuple! + "The same colors (and offsets) inline, without a block, like in Red"
            ]
            start  [pair!   "Start point ('linear), center ('radial, 'conic: the colors go over the full turn, clockwise)"]
            end    [pair!   "End point ('linear only)"]
            focal  [pair!   "Focal point, where the first color is ('radial only; default the center)" optional]
            radius [number! "Radius ('radial only)"]
            angle  [number! "Start angle in radians, clockwise from the x axis ('conic only; default 0)" optional]
            repeat [number! "How many times the colors go around ('conic only; default 1)" optional]
        ]
    ]
]

line-width: [
    "Set line width for subsequent path rendering"
    width [number! "Line thickness in pixels/world units"]
]

line-join: [
    "Set line join style for subsequent path rendering"
    mode [
        'miter        "Sharp corners, clipped beyond the miter limit"
        'miter 'bevel "Sharp corners, beveled beyond the miter limit (as in Blend2D)"
        'miter 'round "Sharp corners, rounded beyond the miter limit (as in Blend2D)"
        'bevel        "Bevel (cut-off corners)"
        'round        "Round corners"
        'miter-round  "The same as 'miter 'round"
        'miter-revert "The same as 'miter 'bevel"
        integer!      "Raw numeric join enum value"
    ]
]

line-cap: [
    "Set line cap style for path endpoints"
    cap [
        'butt         "Flat end perpendicular to line direction"
        'square       "Square extension beyond endpoint"
        'round        "Circular semicircle at endpoint"
        'round-in     "Inner circular semicircle"
        'triangle     "Triangle pointing away from endpoint"
        'triangle-in  "Inner triangle"
        integer!      "Raw numeric cap enum value"
    ]
    end-cap [
        'butt 'square 'round 'round-in 'triangle 'triangle-in integer!
        "Ignored (AGG uses one cap for both ends)"
        optional
    ]
]

alpha: [
    "Set master alpha for subsequent drawing operations"
    value [number! "Alpha multiplier (0.0=transparent, 1.0=opaque)"]
]

anti-alias: [
    "Set anti-aliasing gamma control"
    gamma [
        number! "Gamma value (0.5-4.0 typical)"
        logic!  "TRUE=normal (1.0), FALSE=off (1000.0)"
        none!   "Disable anti-aliasing"
    ]
]

point-size: [
    "Set point size for subsequent point drawing operations"
    size [
        number! "Diameter"
        pair!   "Width/height"
    ]
]

blend: [
    "Set Porter-Duff/SVG compositing mode for subsequent drawing"
    mode [
        'clear            "No output (dest cleared)"
        'source-copy      "Source only (Src)"
        'destination-copy "Destination only (Dst)" 
        'source-over      "Source over destination (SrcOver)"
        'destination-over "Destination over source (DstOver)"
        'source-in        "Source clipped by destination (SrcIn)"
        'destination-in   "Destination clipped by source (DstIn)"
        'source-out       "Source where dest is transparent (SrcOut)"
        'destination-out  "Destination where source is transparent (DstOut)"
        'source-atop      "Source clipped to dest, dest behind (SrcAtop)"
        'destination-atop "Dest clipped to source, source behind (DstAtop)"
        'xor              "Exclusive OR (Src XOR Dst)"
        'plus             "Addition (S + D), as in Blend2D"
        'add              "The same as 'plus"
        'minus            "Subtraction (D - S)"
        'modulate         "Multiplication including the alpha (S * D)"
        'multiply         "Multiply source * destination"
        'screen           "Screen blend (1 - (1-S)*(1-D))"
        'overlay          "Overlay (brighter/darker regions)"
        'darken           "Darker of source/destination"
        'lighten          "Lighter of source/destination"
        'color-dodge      "Color dodge"
        'color-burn       "Color burn"
        'linear-burn      "Linear burn (S + D - 1)"
        'linear-light     "Linear light (D + 2S - 1)"
        'pin-light        "Pin light (darker of D and 2S, or lighter of D and 2S - 1)"
        'hard-light       "Hard light"
        'soft-light       "Soft light"
        'difference       "Absolute difference"
        'exclusion        "Exclusion blend"
        none!            "Back to the default 'source-over (so does off)"
    ]
]




;- Basic Shapes ----------------------------------------------------------------
line: [
    "Draw open polyline from sequence of points (stroke only)"
    coords [
        "Flexible coordinate input supporting multiple points"
        pair! +   "Sequential pairs: moveTo first, lineTo rest"
        vector!   "Vector of x/y coordinates (2 values per point)"
        block!    "Block of pair coordinates"
    ]
]

polygon: [
    "Draw closed polygon from sequence of points"
    coords [
        "Flexible coordinate input supporting multiple points"
        pair! +   "Individual pair coordinates (fewer than 3 are only stroked)"
        vector!   "Vector of x/y coordinates (2 values per point)"
        block!    "Block of pair coordinates"
    ]
]

triangle: [
    "Draw one or more triangles from vertex coordinates"
    coords [
        "Flexible triangle vertex input (groups of 3 points)"
        pair! 3 + "Sequential triplets: triangle(p0,p1,p2) repeated" 
        vector!   "Flattened x1 y1 x2 y2 x3 y3 ... (6 values per triangle)"
        block!    "Block of 3-pair triplets"
    ]
]

point: [
    "Draw one or more points at specified coordinates"
    "Point size set by preceding point-size command"
    coords [
        "Flexible coordinate input supporting multiple points"
        pair! +   "One or more individual pair coordinates"
        vector!   "Vector of x/y coordinates (2 values per point)"
        block!    "Block of pair coordinates"
    ]
]

box: [
    "Draw rectangle (optionally rounded)"
    top-left     [pair!  "Top-left corner"]
    bottom-right [pair!  "Bottom-right corner"]
    radius-x     [number! "Horizontal corner radius" optional]
    radius-y     [number! "Vertical corner radius (defaults to radius-x)" optional]
]

rect:
rectangle: [
    "Draw rectangle (optionally rounded)"
    top-left     [pair!  "Top-left corner"]
    size         [pair!  "Width/height"]
    radius-x     [number! "Horizontal corner radius" optional]
    radius-y     [number! "Vertical corner radius (defaults to radius-x)" optional]
]

circle: [
    "Draw ellipse/circle with optional elliptical radius"
    center [pair!  "Ellipse center (x,y)"]
    radius-x [number! "Horizontal radius"]
    radius-y [number! "Vertical radius (defaults to radius-x)" optional]
]

ellipse: [
    "Draw ellipse defined by top-left corner and size"
    top-left [pair!  "Top-left bounding box corner"]
    size     [pair!  "Width/height of ellipse bounding box"]
]
arc: [
    "Draw elliptical arc (pie/chord capable)" 
    center [pair!   "Center point of the ellipse"]
    radius [pair!   "Elliptical radius"]
    begin  [number! "Starting angle in degrees"]
    sweep  [number! "Sweep angle in degrees"]
    type   [
        'open  "Open arc (no fill closure)"
        'pie   "Pie slice (radial lines to center)"
        'closed "Same as 'pie"
        'chord "Chord (connects arc ends)"
        optional
    ]
]

;- Curves ----------------------------------------------------------------------
cubic: [
    "Draw cubic Bézier spline (moveTo + cubicCurveTo segments)"
    start [pair! "Initial position (moveTo)"]
    segments [
        "Sets of 3 pairs per cubic segment: control1 control2 end"
        pair! 3 + "Sequential cubic Bézier segments"
    ]
]
cubic-by: [
    "Draw cubic Bézier spline, the segments relative to their start"
    start [pair! "Initial position (moveTo)"]
    segments [
        "Sets of 3 pairs per cubic segment: control1 control2 end, relative to the segment's start"
        pair! 3 + "Sequential cubic Bézier segments"
    ]
]
quad: [
    "Draw quadratic Bézier spline (moveTo + quadricCurveTo segments)"
    start [pair! "Initial position (moveTo)"]
    segments [
        "Sets of 2 pairs per quadratic segment: control end"
        pair! 2 + "Sequential quadratic Bézier segments"
    ]
]
quad-by: [
    "Draw quadratic Bézier spline, the segments relative to their start"
    start [pair! "Initial position (moveTo)"]
    segments [
        "Sets of 2 pairs per quadratic segment: control end, relative to the segment's start"
        pair! 2 + "Sequential quadratic Bézier segments"
    ]
]

;- Transformations -------------------------------------------------------------
translate: [
    "Translate coordinate system by offset vector"
    offset [pair! "Translation vector (dx, dy)"]
    commands [block! "Drawn with it, and only them (as in Red): in an isolated state, like in `push`; also from a word (not a command name) or a get-word" optional]
]
scale: [
    "Scale coordinate system"
    factors [
        number! "Uniform scaling (sx=sy)"
        pair!   "Non-uniform scaling (sx, sy)"
    ]
    commands [block! "Drawn with it, and only them (as in Red): in an isolated state, like in `push`; also from a word (not a command name) or a get-word" optional]
]
skew: [
    "Apply skew/shear transformation"
    angles [
        pair!   "Skew angles sx,sy in degrees"
        number! "Skew angle sx in degrees (sy is 0)"
    ]
    pivot [pair! "Optional pivot point for skew, in the current coordinates" optional]
    commands [block! "Drawn with it, and only them (as in Red): in an isolated state, like in `push`; also from a word (not a command name) or a get-word" optional]
]
rotate: [
    "Apply rotation transformation"
    angle  [number! "Rotation angle in degrees (auto-converted to radians)"]
    center [pair!   "Optional rotation center/pivot, in the current coordinates" optional]
    commands [block! "Drawn with it, and only them (as in Red): in an isolated state, like in `push`; also from a word (not a command name) or a get-word" optional]
]
transform: [
    "Apply affine transformation relative to optional center"
    "(moves the center to the origin, scales, rotates, and moves it back plus the offset)"
    center    [pair!   "Rotation/scale pivot point, in the current coordinates" optional]
    rotate    [number! "Angle in degrees"]
    scale-x   [number! "X scale factor"]
    scale-y   [number! "Y scale factor"]
    translate [pair!   "Translation offset"]
    commands [block! "Drawn with it, and only them (as in Red): in an isolated state, like in `push`; also from a word (not a command name) or a get-word" optional]
]

matrix: [
    "Set full 2D affine transformation matrix"
    matrix [
        vector! "At least 6 float64 values: [sx shy shx sy tx ty] (uses first 6)"
        block!  "6 numbers: [sx shy shx sy tx ty]"
        ;@@TODO: matrix as a handle!
    ]
]

invert-matrix: [
    "Invert current transformation matrix"
]
reset-matrix: [
    "Reset transformation matrix to identity"
]

;- Clipping and Clearing -------------------------------------------------------
clip: [
    "Set rectangular clipping region"
    top-left [
        pair!  "Top-left clip corner"
        none!  "The whole image again (with off; no bottom-right follows)"
    ]
    bottom-right [pair! "Bottom-right clip corner"]
    commands [block! "Drawn with it, and only them (as in Red): in an isolated state, like in `push`; also from a word (not a command name) or a get-word" optional]
]
clear: [
    "Make a rectangle transparent (like an eraser), through the matrix and within the clip area; the fill, pen, alpha and blend mode are not used"
    top-left     [pair! "Top-left corner"]
    bottom-right [pair! "Bottom-right corner"]
]
clear-all: [
    "Clear entire surface to transparent black"
]
fill-all: [
    "Fill the whole image with the current fill (only the fill, never the stroke), ignoring the matrix; within the clip area, in the current blend mode"
]
clear-clip: [
    "Replace the pixels of the clip area with a color, without blending"
    color [tuple! "RGBA color (default transparent)" optional]
]

;- Scoping ---------------------------------------------------------------------
push: [
    "Push state, execute block, then pop state (scoping group)"
    block [block! "Drawing commands executed in isolated state"]
]

;- Text ------------------------------------------------------------------------
font: [
    "Load a font (TrueType, OpenType, ...); invalid when it cannot be loaded"
    source [
        file!   "Font file, relative to the current directory"
        string! "Font file as a local path"
        binary! "Font data, from its position"
        handle! "Font loaded by `agg/font` (the file is not read again)"
    ]
]
text: [
    "Draw text at position with optional height, filled with the current fill (black at first, also when the filling is off) and not stroked; invalid without a font (see `font`)"
    mode [
        'vectorial "Drawn like a shape instead: filled when the fill is on, stroked when the pen is on"
        optional
    ]
    position [pair! "X/Y coordinates"]
    height [number! "Font height in pixels" optional]
    content [string! "Text to render"]
]

;- Paths -----------------------------------------------------------------------
shape: [
    "Define shape path from block of commands"
    path-data [block! "Path commands: move line curve close etc."]
]

;- Image -----------------------------------------------------------------------
image: [
    "Draw an image at its size, or scaled, through the current matrix"
    img      [image! "Source image, with premultiplied alpha (see `premultiply`)"]
    position [pair!  "Top-left destination position"]
    scale [
        optional
        percent! "Relative scale factor"
        pair!    "Absolute destination image size"
    ]
]

brush: [
    "Stamp an image (a dab), centered, at points along a path - like a brush stroke; through the current matrix, with the current alpha and blend mode"
    dab     [image! "With premultiplied alpha (see `premultiply`)"]
    spacing [
        optional
        percent! "Distance between the dabs as a part of the dab's width (default 25%)"
        number!  "Distance between the dabs in user units"
    ]
    mode [
        optional
        'align   "Dabs rotated with the path's direction (else upright)"
        'stretch "No dabs: the image bent along each subpath once, stretched to its length - its width along the path, its height across (centered, the top on the left of the direction); the spacing is not used"
    ]
    path    [block! "Path commands, as in `shape`; the dabs start at the first point of each subpath"]
]
