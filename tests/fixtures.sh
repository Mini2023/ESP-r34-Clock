#!/bin/bash
set -eu
mkdir -p .test-output
cd .test-output
magick -size 320x240 xc:'#0b1019' -fill white -font DejaVu-Sans-Bold -pointsize 23 -gravity center -annotate +0-48 'CYD Studio' \
 -fill '#ff0000' -draw 'rectangle 55,110 120,135' -fill '#00ff00' -draw 'rectangle 127,110 192,135' \
 -fill '#0000ff' -draw 'rectangle 199,110 264,135' -fill '#303440' -draw 'rectangle 55,169 264,172' PNG24:test.png
magick test.png -quality 91 test.jpeg
for i in {0..15}; do
    x=$((65 + (8 - (i>8 ? i-8 : 8-i)) * 23))
    magick test.png -fill '#9aefcc' -draw "circle $x,170 $((x+9)),170" "frame-$(printf '%02d' "$i").png"
done
magick -delay 18 frame-00.png -delay 7 frame-0[1-7].png -delay 21 frame-08.png -delay 7 frame-09.png frame-1*.png -loop 0 -layers Optimize test.gif
magick -size 170x180 plasma:fractal -interlace GIF interlaced.gif
magick -size 120x90 xc:none -fill red -draw 'rectangle 5,6 55,45' red.png
magick -size 120x90 xc:none -fill blue -draw 'rectangle 70,50 99,65' blue.png
magick -delay 5 -dispose None red.png -delay 11 -dispose Previous blue.png -delay 8 -dispose Background red.png blue.png disposal.gif
# A busy, deterministic GIF exceeds the old LittleFS partition after packing.
magick -seed 47 -size 320x5760 xc: +noise Random -crop 320x240 +repage -colors 256 -set delay 12 -loop 0 sd.gif
# A synthetic square baseline JPEG for the optional ESP32 ROM decoder check.
magick -size 64x64 xc:'#604599' -fill '#c44288' -draw 'rectangle 0,12 63,26' \
  -fill '#ff7490' -draw 'rectangle 0,23 63,47' -fill '#ffe699' -draw 'circle 32,30 45,30' \
  -fill '#542576' -draw 'polygon 0,28 16,37 38,50 56,36 63,33 63,63 0,63' \
  -fill '#171d49' -draw 'polygon 0,47 14,50 39,42 63,49 63,63 0,63' -sampling-factor 4:2:0 -define jpeg:optimize-coding=false -quality 91 spotify.jpg
