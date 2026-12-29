#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_POS="786 2 126"
exec tools/fahrschule/launch
