#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="739 2 190.2"
exec tools/fahrschule/launch
