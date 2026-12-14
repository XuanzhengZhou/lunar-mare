#!/usr/bin/env bash
set -eu
mkdir -p build
cd build
url=https://imbrium.mit.edu/DATA/SLDEM2015/TILES/FLOAT_IMG/SLDEM2015_512_00N_30N_000_045_FLOAT.IMG
curl --retry 2 --max-time 140 -fsSL -D dem.header --range 73728000-294911999 "$url" -o swath.bin
test $(wc -c < swath.bin) -eq 221184000
python3 -c 'import numpy as np; a=np.memmap("swath.bin",dtype="<f4",mode="r",shape=(2400,23040));a[:,:1200].tofile("mare.raw")'
echo 'a6e6a79045d9c8a85c9b978def22bd3db6c0b46d443b4df5c7082c4d76333073  mare.raw' | sha256sum -c -
mv mare.raw ../mare.raw
