import base64, json, sys, os
from playwright.sync_api import sync_playwright

URL = sys.argv[1]
USER = os.environ["BFH_POC_USER"]
PASS = os.environ["BFH_POC_PASS"]
OUT = sys.argv[2]
os.makedirs(OUT, exist_ok=True)

logs, errs, fails = [], [], []
with sync_playwright() as pw:
    b = pw.chromium.launch_args = None
    browser = pw.chromium.launch(executable_path="/usr/bin/google-chrome", headless=True,
        args=["--no-sandbox","--disable-dev-shm-usage","--enable-unsafe-webgpu",
              "--enable-features=Vulkan","--use-angle=vulkan","--disable-vulkan-surface",
              "--enable-unsafe-swiftshader","--autoplay-policy=no-user-gesture-required"])
    ctx = browser.new_context(viewport={"width":1280,"height":800},
        http_credentials={"username": USER, "password": PASS})
    page = ctx.new_page()
    page.on("console", lambda m: logs.append(f"{m.type}: {m.text}"[:400]))
    page.on("pageerror", lambda e: errs.append(str(e)[:400]))
    page.on("requestfailed", lambda r: fails.append(f"{r.url[:120]} {r.failure}"[:300]))
    page.goto(URL, wait_until="domcontentloaded", timeout=90000)
    page.wait_for_timeout(25000)
    page.screenshot(path=f"{OUT}/01-launcher.png", full_page=False)
    # click start
    try:
        page.click("#start")
        page.wait_for_timeout(40000)
    except Exception as e:
        errs.append("click: " + str(e)[:200])
    page.screenshot(path=f"{OUT}/02-app.png", full_page=False)
    state = page.evaluate("""() => ({
        url: location.href,
        rootHtml: (document.getElementById('root')?.innerText||'').slice(0,600),
        canvases: [...document.querySelectorAll('canvas')].map(c=>({w:c.width,h:c.height,cw:c.clientWidth,ch:c.clientHeight})),
        bs: typeof window.__BS__ === 'object' ? Object.keys(window.__BS__) : null,
        workerReady: !!window.worker,
    })""")
    print(json.dumps({"state": state, "errors": errs[:25], "failed": fails[:20],
                      "console": [l for l in logs if 'error' in l.lower()][:25]}, indent=2)[:6000])
    browser.close()
