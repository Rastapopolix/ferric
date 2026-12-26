#!/usr/bin/env python3
"""The site in a browser, as a hand would use it (Playwright; after web/build.sh). Pictures in build/page-*.png."""
import functools, http.server, pathlib, re, sys, threading
from playwright.sync_api import sync_playwright
R = pathlib.Path(__file__).resolve().parents[1]; S = R / "build/site"; bad = 0
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(H, directory=str(S))); threading.Thread(target=srv.serve_forever, daemon=True).start()
U = f"http://127.0.0.1:{srv.server_port}/"
def ok(n, v):
    global bad; print("ok  " if v else "FAIL", n); bad |= not v
for f in S.rglob("index.html"):                 # every link within the site leads somewhere
    for a in re.findall(r'(?:href|src)="([^"#:]+)(?:#([^"]+))?"', f.read_text()):
        t = (f.parent / a[0]).resolve(); t = t / "index.html" if t.is_dir() else t
        if not t.exists() or (a[1] and f'id="{a[1]}"' not in t.read_text()): ok(f"{f.relative_to(S)}: {a}", 0)
with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
    for name, vp, touch in (("wide", (1100, 900), False), ("phone", (390, 844), True)):
        c = b.new_context(viewport={"width": vp[0], "height": vp[1]}, has_touch=touch, is_mobile=touch, accept_downloads=True); g = c.new_page(); err = []
        g.route(re.compile("^https://"), lambda r: r.abort())
        g.on("pageerror", lambda e: err.append(str(e))); g.on("console", lambda m: err.append(m.text) if m.type == "error" and "ERR_FAILED" not in m.text and "404" not in m.text else None)
        for page in ("", "install/", "manual/", "try/"):
            for look in ("night", "day"):
                g.goto(U + page); g.wait_for_timeout(300)
                if (g.inner_text("#theme") == "DAY") == (look == "day"): g.click("#theme")
                g.wait_for_timeout(500)
                ok(f"{name} {page or 'home'} {look}: fits, pictures there", g.evaluate("document.documentElement.scrollWidth <= innerWidth && [...document.images].every(i => i.complete && i.naturalWidth)"))
                g.screenshot(path=str(R / f"build/page-{name}-{page.strip('/') or 'home'}-{look}.png"), full_page=True)
        g.goto(U + "manual/"); ok("  the hub's warning can be read, shut and open", g.evaluate("(() => { const w = document.querySelector('.warnbox'), bg = getComputedStyle(w).backgroundColor; w.open = true; return [...w.querySelectorAll('summary, b, p, a')].every(e => getComputedStyle(e).color !== bg); })()"))
        g.goto(U + "try/"); g.wait_for_timeout(500); g.click("#theme"); g.click("text=SWITCH ON"); g.wait_for_timeout(300)
        hit = lambda t: g.locator(f'.hit[aria-label^="{t}"]').first
        hit("PLAY").click(); g.wait_for_timeout(1500); hit("REC").click(); g.wait_for_timeout(3000); ok("  REC, on the bar", g.evaluate("_x.wrec()") == 1)
        for k in (7, 11, 14): g.evaluate(f"_x.key({k},1)"); g.wait_for_timeout(300); g.evaluate(f"_x.key({k},0)")
        hit("REC").click(); g.wait_for_timeout(3000); ok("  and out", g.evaluate("_x.wrec()") == 0)
        for _ in range(6): g.evaluate("_x.enc(2,-1)")
        peak = g.evaluate("async () => { let m = 0; for (let i = 0; i < 90; i++) { await new Promise(r => setTimeout(r, 50)); for (const v of new Float32Array(_x.memory.buffer, _x.out(), 1024)) m = Math.max(m, Math.abs(v)); } return m; }")
        ok(f"  wound back: the tape plays it ({peak:.2f})", 0.05 < peak < 1.2)
        for what in ("SCREEN", "WHOLE FM-1"):
            g.click(f"text=THE {what}"); g.click("#rec"); g.wait_for_timeout(1800)
            with g.expect_download() as d: g.click("#rec")
            f = R / f"build/rec-{name}-{what[:5].lower()}.webm"; d.value.save_as(f); ok(f"  RECORD, the {what.lower()}: {d.value.suggested_filename}, {f.stat().st_size // 1024} KB", f.stat().st_size > 20000)
        hit("SEQ").click(); g.wait_for_timeout(2900); hit("SEQ").click(); g.wait_for_timeout(3200)
        spy = g.inner_text("#spy"); ok("  a loop, its lines shown", "w.loop_start()" in spy and "w.loop_end()" in spy)
        g.screenshot(path=str(R / f"build/page-{name}-playing.png")); g.click("#crow"); g.wait_for_timeout(200); g.click("#crow")
        g.goto(U + "install/"); g.wait_for_timeout(600); ok("  install: no build beside it, and it says so", "didn't load" in g.inner_text("#rel-build") and g.is_disabled("#rel-go"))
        g.set_input_files("#local", {"name": "x.fwsc", "mimeType": "application/octet-stream", "buffer": b"nothing" * 99}); g.wait_for_timeout(200); ok("  a file that isn't Ferric is refused", g.inner_text("#status").startswith("x.fwsc:") and g.is_disabled("#local-go"))
        ok("  no errors" + (": " + err[0] if err else ""), not err); c.close()
    b.close()
sys.exit(bad)
