import json, os, sys
from playwright.sync_api import sync_playwright

URL = sys.argv[1]; OUT = sys.argv[2]; WAIT = int(sys.argv[3])
USER = os.environ["BFH_POC_USER"]; PASS = os.environ["BFH_POC_PASS"]
os.makedirs(OUT, exist_ok=True)
logs = []
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path="/usr/bin/google-chrome", headless=True,
        args=["--no-sandbox","--disable-dev-shm-usage","--enable-unsafe-webgpu",
              "--enable-features=Vulkan","--use-angle=vulkan","--disable-vulkan-surface",
              "--enable-unsafe-swiftshader","--autoplay-policy=no-user-gesture-required"])
    ctx = browser.new_context(viewport={"width":1280,"height":800},
        http_credentials={"username": USER, "password": PASS})
    page = ctx.new_page()
    page.on("console", lambda m: logs.append(f"[{m.type}] {m.text}"[:200]))
    page.on("pageerror", lambda e: logs.append(f"[PAGEERROR] {e}"[:200]))
    page.goto(URL, wait_until="domcontentloaded", timeout=90000)
    for i in range(WAIT // 20):
        page.wait_for_timeout(20000)
        st = page.evaluate("""() => {
            const c = document.querySelector('canvas');
            const px = c ? (() => { try { const g=c.getContext('2d'); return null; } catch { return null; } })() : null;
            return {t: Math.round(performance.now()/1000),
              canvas: c ? [c.width,c.height] : null,
              text: (document.querySelector('.emu-dev-panel')?'devpanel':'') + (document.querySelector('#root')?.innerText||'').replace(/\\s+/g,' ').slice(0,150)};
        }""")
        print(f"--- t={st['t']}s canvas={st['canvas']} {st['text'][:110]}", flush=True)
        page.screenshot(path=f"{OUT}/t{st['t']}.png")
    print(json.dumps([l for l in logs if 'error' in l.lower() or 'bfh' in l.lower() or 'bundle' in l.lower()][-25:], indent=1)[:3000])
    browser.close()
