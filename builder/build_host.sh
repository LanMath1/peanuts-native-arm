#!/bin/sh
# Builds one nxhost for a game profile:  build_host.sh <titleID> <output binary>
# nxb looks for build_host.sh beside itself first: this one hands over to host/build_host.sh (the root from PEANUTS_ROOT or the checkout)
exec sh "$(cd "$(dirname "$0")" && pwd)/../host/build_host.sh" "$@"
