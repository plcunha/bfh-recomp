#!/bin/bash
# One Chromium for the acceptance run: virtual display, SwiftShader->WebGPU, nice 19 (this box
# also serves production, so the emulator must never win a CPU fight).
#
# --accept-lang carries the "poc-test" hint the Magma POC reads to hand out POC-TOKEN-0002 /
# POCTest, so an automated login can never take over the owner's POCHero session.
set -e
export DISPLAY=:99
pkill -f "Xvfb :99" 2>/dev/null || true
sleep 1
setsid nice -n 19 Xvfb :99 -screen 0 1400x1050x24 -nolisten tcp >/root/bfh-work/poc/xvfb88.log 2>&1 &
sleep 2
PROF=/root/bfh-poc/chrome-profile          # reused on purpose: reloads with a warm OPFS is the bug A case
mkdir -p "$PROF"
setsid nice -n 19 /usr/bin/google-chrome \
  --remote-debugging-port=9333 \
  --user-data-dir="$PROF" \
  --no-first-run --no-default-browser-check \
  --accept-lang=poc-test,en-US,en \
  --disable-features=Translate,CalculateNativeWinOcclusion \
  --disable-backgrounding-occluded-windows \
  --autoplay-policy=no-user-gesture-required \
  --window-size=1400,1050 \
  --no-sandbox --disable-dev-shm-usage \
  --enable-unsafe-webgpu --enable-features=Vulkan \
  --use-angle=vulkan \
  --enable-unsafe-swiftshader \
  about:blank > /root/bfh-work/poc/chrome88.log 2>&1 &
for i in $(seq 1 40); do
  if curl -s -m 2 http://127.0.0.1:9333/json/version >/dev/null 2>&1; then echo "CDP up after ${i}s"; break; fi
  sleep 1
done
curl -s http://127.0.0.1:9333/json/version | head -c 200; echo
