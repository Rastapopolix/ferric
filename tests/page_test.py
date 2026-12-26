#!/usr/bin/env python3
"""The page in a browser, as a hand would use it (Playwright; after web/build.sh)."""
import pathlib, sys
from playwright.sync_api import sync_playwright
R = pathlib.Path(__file__).resolve().parents[1]; bad = 0
def ok(n, v):
    global bad; print("ok  " if v else "FAIL", n); bad |= not v
with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
    for name, vp, touch in (("wide", (1100, 900), False), ("phone", (390, 844), True)):
        c = b.new_context(viewport={"width": vp[0], "height": vp[1]}, has_touch=touch, is_mobile=touch); g = c.new_page(); err = []
        g.on("pageerror", lambda e: err.append(str(e))); g.on("console", lambda m: err.append(m.text) if m.type == "error" and "ERR_" not in m.text else None)
        g.goto((R / "build/ferric.html").as_uri()); g.wait_for_timeout(500); g.click("text=SWITCH ON"); g.wait_for_timeout(300)
        g.screenshot(path=str(R / f"build/page-{name}-1.png"))
        hit = lambda t: g.locator(f'.hit[aria-label^="{t}"]').first
        hit("PLAY").click(); g.wait_for_timeout(1500); hit("REC").click(); g.wait_for_timeout(3000)
        ok(f"{name}: REC, on the bar", g.evaluate("_x.wrec()") == 1)
        for k in (7, 11, 14):
            g.evaluate(f"_x.key({k},1)"); g.wait_for_timeout(300); g.evaluate(f"_x.key({k},0)")
        hit("REC").click(); g.wait_for_timeout(3000); ok("  and out", g.evaluate("_x.wrec()") == 0)
        for _ in range(6): g.evaluate("_x.enc(2,-1)")
        peak = g.evaluate("""async () => { let m = 0; for (let i = 0; i < 90; i++) { await new Promise(r => setTimeout(r, 50)); for (const v of new Float32Array(_x.memory.buffer, _x.out(), 1024)) m = Math.max(m, Math.abs(v)); } return m; }""")
        ok(f"  wound back: the tape plays it ({peak:.2f})", 0.05 < peak < 1.2)
        hit("SEQ").click(); g.wait_for_timeout(2900); hit("SEQ").click(); g.wait_for_timeout(3200); g.screenshot(path=str(R / f"build/page-{name}-2.png"))
        spy = g.inner_text("#spy"); ok("  a loop, its lines shown", "w.loop_start()" in spy and "w.loop_end()" in spy)
        g.click("#crow"); g.wait_for_timeout(300); g.screenshot(path=str(R / f"build/page-{name}-3.png")); g.click("#crow")
        ok("  nothing wider than the screen", g.evaluate("document.documentElement.scrollWidth <= innerWidth"))
        ok("  no errors" + (": " + err[0] if err else ""), not err); g.screenshot(path=str(R / f"build/page-{name}-full.png"), full_page=True); c.close()
    b.close()
sys.exit(bad)
