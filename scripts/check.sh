#!/bin/sh
# 统一检查入口：提交前手动跑，CI 每次推送自动跑。
# 新项目按 docs/stacks.md 选好技术栈后，把对应命令填到「项目检查」下面。
set -e

sh scripts/guard.sh

for f in scripts/*.sh; do
    if head -n1 "$f" | grep -q bash;then bash -n "$f";else sh -n "$f";fi
done
bin=$(sh scripts/build.sh)
echo "$bin"
exe="$bin/CreatorsDesk.exe"
"$exe" --test
for args in "640 360 0 1 0 1" "640 360 1 1 1 0" "639 360 0 1153 1 1"; do
    if "$exe" --render $args; then exit 1; fi
done
"$exe" --music > "$bin/music.pcm"
test "$(wc -c < "$bin/music.pcm")" -eq 9216000
if [ "${CI:-}" != true ]; then "$exe" --smoke; fi
"$exe" --render 640 360 24 1152 96 1 > "$bin/samples.bgra"
test "$(wc -c < "$bin/samples.bgra")" -eq 11059200
. scripts/paths.sh
ffmpeg -v error -f rawvideo -video_size 640x360 -pixel_format bgra -i "$bin/samples.bgra" -vf 'signalstats,metadata=print:key=lavfi.signalstats.YAVG:file=-' -f null - |
  awk -F= '/YAVG/ {n++;if($2+0>22&&$2+0<238)ok++;if($2+0>hi)hi=$2+0;if(n==1||$2+0<lo)lo=$2+0} END{exit !(n==12&&ok==12&&hi-lo>12)}'
echo "check: OK $bin"
