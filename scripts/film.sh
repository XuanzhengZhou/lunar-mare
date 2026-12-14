#!/bin/bash
set -euo pipefail
export OMP_WAIT_POLICY=passive OMP_NUM_THREADS=26
mkdir -p parts
render_shot(){
 local lo=$1 hi=$2 name=shot$1
 if test -e parts/$name.ok; then return; fi
 QUICK=1 nice -n 5 build/lens 3840 2 26 "$lo" "$hi" 2>build/$name.log | nice -n 6 ffmpeg -nostdin -v error -y -f rawvideo -pix_fmt rgb48le -s 3840x2160 -r 60 -i - -filter_threads 3 -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p10le -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx265 -preset fast -x265-params 'pools=11:frame-threads=4:log-level=error' -crf 16 -video_track_timescale 60000 -tag:v hvc1 "parts/$name.mp4"
 test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 parts/$name.mp4)" -eq "$((hi-lo))"
 (cd parts && sha256sum "$name.mp4" > "$name.sha")
 touch parts/$name.ok
}
export -f render_shot
# Render the five review intervals first.
echo '0 422 810 990 1266 1476 1872 2479 3085 3691 4298 4904 5034 5214 5510 6117 6723 7329 7936 8542 9148 9755 10361 10967 11532 11742 12180 12786 13392 13980 14100 14605 15211 15818 16424 17030 17637 18243 18546 18883 19200 19560 19923' | awk '{for(j=1;j<NF;j++)print $j,$(j+1)}' > parts/ranges
awk '$1==810||$1==1266||$1==5034||$1==11532||$1==13980' parts/ranges >parts/order
if [ "${1:-all}" = all ]; then
 awk '$1!=810&&$1!=1266&&$1!=5034&&$1!=11532&&$1!=13980' parts/ranges >>parts/order
fi
xargs -P 5 -n 2 bash -euo pipefail -c 'render_shot "$@"' _ <parts/order
if [ "${1:-all}" != all ]; then exit 0;fi
awk '{print "file shot"$1".mp4"}' parts/ranges >parts/list
ffmpeg -nostdin -v error -f concat -safe 0 -i parts/list -c copy -tag:v hvc1 -y review/mare.mp4
cd review
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 mare.mp4)" -eq 19923
sha256sum mare.mp4 > mare.sha
