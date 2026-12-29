#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="482 2 446.2"
exec tools/fahrschule/launch
