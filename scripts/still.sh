set -eo pipefail
export OMP_NUM_THREADS=48 OMP_WAIT_POLICY=passive
QUICK=1 build/lens 3840 2 48 0 0 655 3303 5140 17300 7936 13999 14220 18100 19451 11640 4700 15520 | ffmpeg -nostdin -v error -f rawvideo -pix_fmt rgb48le -s 3840x2160 -i - -q:v 1 -pix_fmt yuvj444p -y review/still%02d.jpg
(cd review && sha256sum still*.jpg > still.sha)
