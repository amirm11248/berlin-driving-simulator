#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="1024 2 640"
exec tools/fahrschule/launch
