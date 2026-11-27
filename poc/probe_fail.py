import json, os, sys
from playwright.sync_api import sync_playwright
URL = sys.argv[1]; OUT = sys.argv[2]
USER = os.environ["BFH_POC_USER"]; PASS = os.environ["BFH_POC_PASS"]
os.makedirs(OUT, exist_ok=True)
res = []
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path="/usr/bin/google-chrome", headless=True,
        args=["--no-sandbox","--disable-dev-shm-usage","--enable-unsafe-webgpu",
              "--enable-features=Vulkan","--use-angle=vulkan","--disable-vulkan-surface",
              "--enable-unsafe-swiftshader","--autoplay-policy=no-user-gesture-required"])
    ctx = browser.new_context(viewport={"width":1280,"height":800},
        http_credentials={"username": USER, "password": PASS})
    page = ctx.new_page()
    def on_resp(r):
        u = r.url
        if "__wgb" in u: return
        res.append(("RES", r.status, u.split("/bfh-poc-c967a6352558c694")[-1][:110]))
    def on_fail(r):
        if "__wgb" in r.url: return
        res.append(("FAIL", str(r.failure)[:60], r.url.split("/bfh-poc-c967a6352558c694")[-1][:110]))
    page.on("response", on_resp)
    page.on("requestfailed", on_fail)
    page.on("console", lambda m: res.append(("LOG", m.type, m.text[:170])) if m.type in ("error","warning") else None)
    page.goto(URL, wait_until="domcontentloaded", timeout=90000)
    page.wait_for_timeout(150000)
    bad = [r for r in res if (r[0]=="FAIL") or (r[0]=="RES" and r[1]>=400) or r[0]=="LOG"]
    for r in bad[:45]: print(r)
    print("TOTAL non-200/fail/log:", len(bad))
    page.screenshot(path=f"{OUT}/final.png")
    browser.close()
