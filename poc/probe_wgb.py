import json, os, sys, time
from playwright.sync_api import sync_playwright

URL = sys.argv[1]; OUT = sys.argv[2]
USER = os.environ["BFH_POC_USER"]; PASS = os.environ["BFH_POC_PASS"]
os.makedirs(OUT, exist_ok=True)
reqs = []
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path="/usr/bin/google-chrome", headless=True,
        args=["--no-sandbox","--disable-dev-shm-usage","--enable-unsafe-webgpu",
              "--enable-features=Vulkan","--use-angle=vulkan","--disable-vulkan-surface",
              "--enable-unsafe-swiftshader","--autoplay-policy=no-user-gesture-required"])
    ctx = browser.new_context(viewport={"width":1280,"height":800},
        http_credentials={"username": USER, "password": PASS})
    page = ctx.new_page()
    page.on("request", lambda r: reqs.append(("REQ", r.url[:150], r.method, dict(r.headers).get("range"))) if "__wgb" in r.url else None)
    page.on("response", lambda r: reqs.append(("RES", r.url[:150], r.status, r.headers.get("content-range"))) if "__wgb" in r.url else None)
    page.on("requestfailed", lambda r: reqs.append(("FAIL", r.url[:150], r.failure, None)) if "__wgb" in r.url else None)
    page.on("console", lambda m: reqs.append(("LOG", m.text[:250], m.type, None)) if "wgb" in m.text.lower() or "bundle" in m.text.lower() else None)
    page.goto(URL, wait_until="domcontentloaded", timeout=90000)
    page.wait_for_timeout(30000)
    print(json.dumps(reqs[:60], indent=1)[:7000])
    page.screenshot(path=f"{OUT}/03.png")
    browser.close()
