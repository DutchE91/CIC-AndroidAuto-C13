#!/bin/bash
# Build the c64avc H.264 DSP blob (h264blob.bin) for the C13 DSP image 2356132.
#
# usage: dsp/build.sh <bmw-cic-mmi checkout at 91ef794 with the patches in dsp/ applied>
# needs: TI_CGT = TI C6000 Code Generation Tools 7.4.24 (cl6x), python3, bash (Git Bash works on Windows)
set -o pipefail
: "${TI_CGT:?set TI_CGT to the TI C6000 CGT 7.4.24 folder}"
cd "$1" || exit 1
export TI_CGT
export DSP_BUILD="$PWD/build/dsp"
python3 --version
python3 -c "import sys; sys.path.insert(0,'cpl/tools'); import build; d,i=build.h264_blob('2356132'); open('h264blob.bin','wb').write(d); print(i)"
rc=$?
echo "EXIT=$rc"
[ -f h264blob.bin ] && { ls -l h264blob.bin; sha256sum h264blob.bin; }
exit $rc
