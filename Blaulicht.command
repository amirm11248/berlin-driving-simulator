#!/bin/bash
cd "$(dirname "$0")" || exit 1
export SCHULE_ENCOUNTER=response
exec tools/fahrschule/launch
