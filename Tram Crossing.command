#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="1086.35 2 1054"
export SCHULE_ROT=90
exec tools/fahrschule/launch
