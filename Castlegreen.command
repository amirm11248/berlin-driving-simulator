#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_MAP=castlegreen.terrn2
exec tools/fahrschule/launch
