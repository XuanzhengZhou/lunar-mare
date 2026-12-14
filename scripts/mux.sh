set -euo pipefail
for i in $(awk '{print $1}' parts/ranges);do test -f parts/shot$i.ok; done
(cd parts; for n in $(awk '{print $1}' ranges); do sha256sum -c "shot$n.sha"; done > ../review/checksum.log)
awk '{print "file shot"$1".mp4"}' parts/ranges >parts/list
title='review/越过月海-V19-全曲4K60.mp4'
ffmpeg -v error -xerror -nostdin -y -f concat -safe 0 -i parts/list -i "${1:?Provide the original audio file}" -map 0:v -map 1:a:0 -map_metadata -1 -metadata artist=Frums -metadata title="the end of this world, and the girl who crossed the moon's oceans." -c:v copy -tag:v hvc1 -af 'apad,atrim=duration=332.05' -c:a aac -b:a 320k -movflags +faststart "$title"
ffprobe -v error -show_entries stream=codec_name,profile,pix_fmt,width,height,start_time,duration,nb_frames,r_frame_rate,color_space -of compact "$title" |tee review/streams.log
