#!/usr/bin/env bash
# Run only in the isolated 800 x 600 Xvfb display created by CI.
set -eu
wine profile.exe
wine smoke.exe &
scene=$!
for i in $(seq 1 500); do
  if [ -f ready.flag ]; then
    import -window root hud.png
    touch done.flag
    break
  fi
  if ! kill -0 "$scene" 2>/dev/null; then break; fi
  sleep 0.1
done
wait "$scene"
grep -F '1.10.3-SA-0.6-cpu' smoke_d3d9.log
test -s hud.png
