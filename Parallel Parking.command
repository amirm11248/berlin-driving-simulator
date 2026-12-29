#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="398 2 62.5"
exec tools/fahrschule/launch
