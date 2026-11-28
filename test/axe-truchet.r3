Rebol [
	title:  "Axe - Truchet"
	author: "Galen Ivanov"
	file: %axe-truchet.r3
	url:  https://github.com/GalenIvanov/Graphics-Red/blob/master/Axe-Truchet.red
]

agg: import 'agg

S: 128
 
shape1: agg/draw 1x1 * S compose [
    pen off
    line-width 0
    fill-pen water
    circle (1x1 * S / 2) (S / 2) 
    fill-pen white
    circle 0x0 (S / 2)
    circle (1x1 * S) (S / 2) 
]
    
shape2: agg/draw 1x1 * S compose [
    pen off
    line-width 0
    fill-pen water
    circle (1x1 * S / 2) (S / 2)
    fill-pen white
    circle (1x0 * S) (S / 2)
    circle (0x1 * S) (S / 2)
] 

tiles: collect [
    repeat y 1024 / S [
        repeat x 1024 / S [
            ;keep reduce ['image shape1 as-pair x - 1 * S y - 1 * s] ; simple
            ;keep reduce ['image pick [shape1 shape2] x % 2 + 1 as-pair x - 1 * S y - 1 * s] ; horizontal waves
            ;keep reduce ['image pick [shape1 shape2] x + y % 2 + 1 as-pair x - 1 * S y - 1 * s] ; diagonal
            keep reduce ['image pick [shape1 shape2] ((to 1 x / 2 % 2) + (to 1 y / 2 % 2)) % 2 + 1 as-pair x - 1 * S y - 1 * s] ; flowers
        ]
    ]
]

img: agg/draw 1024x1024 tiles
attempt [
	print ["Saved:" to-local-file/full save %axe-truchet.png img]
]
