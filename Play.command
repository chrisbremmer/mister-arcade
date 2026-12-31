#!/bin/sh
# Finder entry point for an already prepared Mac checkout.
set -eu
cd "$(dirname "$0")"
export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"
exec make play
