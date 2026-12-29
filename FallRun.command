#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_MAP=fall_run_detailed.terrn2
exec tools/fahrschule/launch
