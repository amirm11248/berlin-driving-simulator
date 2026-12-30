#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_ENCOUNTER=works
exec tools/fahrschule/launch
