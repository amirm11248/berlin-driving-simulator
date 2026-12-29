#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="958.5 2 286"
export SCHULE_ROT=90
exec tools/fahrschule/launch
