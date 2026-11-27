#!/bin/bash
# Launch Xvfb + Chrome (Vulkan/SwiftShader WebGPU) for BottleShip, detached.
export DISPLAY=:99
pkill -f "Xvfb :99" 2>/dev/null; sleep 1
setsid Xvfb :99 -screen 0 1400x1050x24 -nolisten tcp >/root/bfh-work/poc/xvfb.log 2>&1 &
sleep 2
PROF=/root/bfh-work/poc/bs-chrome-profile
mkdir -p "$PROF"
setsid /usr/bin/google-chrome \
  --remote-debugging-port=9333 \
  --user-data-dir="$PROF" \
  --no-first-run --no-default-browser-check \
  --disable-features=Translate,CalculateNativeWinOcclusion \
  --disable-backgrounding-occluded-windows \
  --autoplay-policy=no-user-gesture-required \
  --window-size=1400,1050 \
  --no-sandbox --disable-dev-shm-usage \
  --enable-unsafe-webgpu --enable-features=Vulkan \
  --use-angle=vulkan \
  --enable-unsafe-swiftshader \
  about:blank > /root/bfh-work/poc/bs-chrome.log 2>&1 &
echo "launched; waiting"
for i in $(seq 1 40); do
  if curl -s -m 2 http://127.0.0.1:9333/json/version >/dev/null 2>&1; then echo "CDP up after ${i}"; break; fi
  sleep 1
done
curl -s http://127.0.0.1:9333/json/version | head -c 300; echo
