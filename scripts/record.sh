#!/bin/bash
# 两个版本均重新设定镜头，并从同一个内存世界直接输出。
set -euo pipefail
. scripts/paths.sh
exe=$1; out=$2
[[ -f $exe && -d $out ]] || exit 2
scratch=$(mktemp -d build/capture-XXXXXXXX)
"$exe" --music > "$scratch/score.pcm"
test "$(wc -c < "$scratch/score.pcm")" = 9216000
for view in wide tall; do
    w=1920; h=1080
    if [[ $view == tall ]];then w=1080; h=1920;fi
    name="$out/Desk-$view.mp4"
    [[ ! -e $name && ! -L $name ]] || exit 2
    "$exe" --render "$w" "$h" 0 1152 1 1 | ffmpeg -nostdin -v error -n \
        -f rawvideo -pixel_format bgra -video_size "${w}x$h" -framerate 24 -i pipe:0 \
        -f s16le -ar 48000 -ac 2 -i "$scratch/score.pcm" \
        -vf 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p' \
        -af 'afade=t=out:st=47:d=1,volume=1.5dB' -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
        -c:v libx264 -threads 5 -crf 16 -preset fast -c:a aac -b:a 256k -movflags +faststart "$name"
    ffmpeg -v error -n -ss 4.18 -i "$name" -frames:v 1 -q:v 2 "$out/Desk-$view.jpg"
done
"$exe" --render 1920 1080 48 49 1 2 | ffmpeg -v error -n -f rawvideo -pixel_format bgra -video_size 1920x1080 -i pipe:0 -frames:v 1 "$out/Desktop.png"
