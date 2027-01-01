#!/bin/bash
# tune.sh I_LINES I_TRIG D_LINES D_ADDR D_SIZE D_LINE : build, flash and time one loader variant
cd "$(dirname "$0")/.." || exit 1
cat > loader/bootloader_components/main/tune.h <<X
#define TUNE_I_LINES $1
#define TUNE_I_TRIG $2
#define TUNE_D_LINES $3
#define TUNE_D_ADDR $4
#define TUNE_D_SIZE $5
#define TUNE_D_LINE $6
#define TUNE_TEXT_KB ${7:-0}
X
loader/build.sh 2>&1 | grep -E 'error|undefined'; ./flash.sh loader 2>&1 | grep -E 'rror|fatal'; echo "$* => $(tools/bench.sh "${STOP:-Kernel panic}" 3)"
