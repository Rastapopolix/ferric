#!/bin/sh
# Ferric's changes to Tessera's platform, over the commit build.sh pins: platform/*.patch, once each, then the USB host's own test.
#   usb-again.patch   crow (or any device) lost behind a hub with its cable still in is looked for again by itself
set -e
cd "$(dirname "$0")/.."
for p in platform/*.patch; do
  if git -C tessera apply --reverse --check "../$p" 2>/dev/null; then echo "$p: there already"; else git -C tessera apply "../$p"; echo "$p: applied"; fi
done
mkdir -p build
gcc -w -g -O1 -fsanitize=address,undefined -DUH_MULTI=1 -DUH_CDC=1 tessera/tests/usb_host_test.c -o build/usb_host_test
./build/usb_host_test | tail -1
