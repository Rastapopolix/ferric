/* SPDX-License-Identifier: GPL-3.0-only
 * The site's pictures: the firmware's own C (ferric.wasm) with a stand-in crow and W/, one for each canvas with data-fe; by day
 * (theme.js) in the firmware's own DAY. */
const VIEW = { panel: 0, wide: 1, install: 2 };
const still = matchMedia("(prefers-reduced-motion: reduce)");
export const look = (x) => x.day(document.documentElement.classList.contains("day") ? 1 : 0);
let mod;
export const load = () => mod ??= fetch(new URL("ferric.wasm", import.meta.url)).then((r) => { if (!r.ok) throw new Error(`HTTP ${r.status}`); return r.arrayBuffer(); }).then((b) => WebAssembly.compile(b));
export const css = (v) => "#" + v.toString(16).padStart(6, "0");
export function painter(x, cv, w = 120, h = 120) {
  cv.width = w; cv.height = h;
  const cx = cv.getContext("2d"), im = cx.createImageData(w, h), px = new Uint32Array(im.data.buffer);
  return () => { const p = Array.from({ length: 32 }, (_, i) => { const c = x.rgb(i); return (0xff000000 | (c & 255) << 16 | (c & 0xff00) | c >> 16) >>> 0; }), f = new Uint8Array(x.memory.buffer, x.screen(), w * h); for (let i = 0; i < px.length; i++) px[i] = p[f[i]]; cx.putImageData(im, 0, 0); };
}
/* a hand on the panel: [seconds in, what]. PLAY rolls, a take, a loop; then the page the picture is of */
const tap = (x, b) => { x.btn(b, 1); x.btn(b, 0); }, note = (x, k) => { x.key(k, 1); x.key(k, 0); };
const TAKE = [[0.2, (x) => tap(x, 10)], [2, (x) => tap(x, 11)], ...[7, 11, 14, 19, 14, 11, 7, 4, 7, 11, 16, 14].map((k, i) => [5 + i * 0.67, (x) => note(x, k)]), [5.4, (x) => tap(x, 9)]].sort((a, b) => a[0] - b[0]);
const LOOP = [...TAKE, [10.8, (x) => tap(x, 9)], [14, (x) => tap(x, 11)]].sort((a, b) => a[0] - b[0]);
const keep = (x, k) => { x.btn(7, 1); note(x, k); x.btn(7, 0); };
const DO = {
  loop: [LOOP, 21],
  places: [[...LOOP, [20, (x) => keep(x, 10)], [21, (x) => { tap(x, 9); }], [24, (x) => { for (let i = 0; i < 4; i++) x.enc(2, 4); }], [26, (x) => keep(x, 13)], [27, (x) => { for (let i = 0; i < 4; i++) x.enc(2, 4); }], [29, (x) => keep(x, 15)], [30, (x) => { x.enc(1, 1); x.enc(0, 1); }]], 32],
  shore: [[...LOOP, [20, (x) => keep(x, 10)], [21, (x) => tap(x, 8)]], 24],
};
export async function live(cv) {
  const { exports: x } = await WebAssembly.instantiate(await load(), {});
  const v = VIEW[cv.dataset.fe] ?? 0, wide = v === 1, paint = painter(x, cv, wide ? 240 : 120, wide ? 100 : 120), [todo, from] = DO[cv.dataset.do] || [[], 0];
  x.boot(); x.crow(1); look(x); x.view(v); x.calm(still.matches ? 1 : 0);
  let t = 0, n = 0, last = 0, seen = true;
  const run = (dt) => { t += dt; while (n < todo.length && todo[n][0] <= t) todo[n++][1](x); if (!v) for (let m = Math.round(dt * 44100); m > 0; m -= 1024) x.render(Math.min(m, 1024) & ~31); x.draw(); };
  while (t < from) run(1 / 30);                                /* (already in use when you see it, also where nothing may move) */
  run(1 / 30); paint();
  addEventListener("themechange", () => { look(x); x.draw(); paint(); });
  still.addEventListener("change", () => x.calm(still.matches ? 1 : 0));
  new IntersectionObserver((e) => { seen = e[0].isIntersecting; }).observe(cv);
  const frame = (now) => {
    requestAnimationFrame(frame); if ((still.matches && v !== 2) || !seen || now - last < 32) return;
    const dt = Math.min((now - last) / 1000, 0.1); last = now; run(dt);
    if (cv.dataset.do === "shore" && Math.random() < dt * 0.7) note(x, [2, 4, 6, 7, 9, 11, 14, 16, 19, 23][Math.random() * 10 | 0]);
    paint();
  };
  requestAnimationFrame(frame);
  return x;
}
for (const cv of document.querySelectorAll("canvas[data-fe]")) cv.fe = live(cv).catch(() => {});
