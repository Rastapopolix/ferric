/* The site's WebAssembly in Node: it imports nothing, plays on its stand-in tape, draws the site's pictures and answers what the pages call. */
import { readFileSync } from "node:fs";
import assert from "node:assert";
const { instance: { exports: x } } = await WebAssembly.instantiate(readFileSync("build/ferric.wasm"), {});
const fb = () => new Uint8Array(x.memory.buffer, x.screen(), 28800), lit = (n = 14400) => fb().subarray(0, n).reduce((a, b) => a + (b > 0), 0);
const run = (s) => { let pk = 0; for (let i = 0; i < s * 30; i++) { x.render(1024); x.render(448); x.draw(); for (const v of new Float32Array(x.memory.buffer, x.out(), 448)) pk = Math.max(pk, Math.abs(v)); } return pk; };
x.boot(); x.crow(1); x.btn(10, 1); x.btn(10, 0); run(2); x.btn(11, 1); x.btn(11, 0); run(3); assert.equal(x.wrec(), 1, "REC records"); x.key(7, 1); assert(run(1) > 0.03, "sound"); x.key(7, 0);
assert(new TextDecoder().decode(new Uint8Array(x.memory.buffer, x.lines_at(), x.lines())).includes("w.record(1)"), "the lines to crow");
x.btn(11, 1); x.btn(11, 0); run(3); assert.equal(x.wrec(), 0, "and stops"); assert(lit() > 700, "the TAPE page");
/* the install: the left pack empties as the right one fills; cut off, the tape hangs below its line; done, no marks run */
{ const at = (px, py) => fb()[py * 120 + px], width = (cx) => { let n = 0; for (let i = -28; i <= 28; i++) n += at(cx + i, 38) > 0; return n; }, to = (p, f = 0) => { x.prog(p, f); for (let i = 0; i < 120; i++) x.draw(); };
  x.view(2); to(0); const a = [width(30), width(90)]; to(0.5); const b = [width(30), width(90)]; assert(at(45, 82) === 1, "the tape is tight"); to(0.5, 1); assert(at(45, 82) === 0 && at(36, 89) === 1, "cut off: slack"); to(0); to(1); const c = [width(30), width(90)];
  assert(a[0] > b[0] && b[0] > c[0] && a[1] < b[1] && b[1] < c[1], "pack to pack " + [a, b, c]);
  x.calm(1); to(0.3); const one = fb().slice(0, 14400); for (let i = 0; i < 9; i++) x.draw(); assert.deepEqual(fb().slice(0, 14400), one, "calm: nothing moves by itself"); x.calm(0); }
x.view(1); x.draw(); assert(lit(24000) > 3000, "the wide picture"); x.view(0); x.draw(); assert(fb().subarray(14400).every((v) => !v), "the panel is 120 x 120 again");
for (const f of ["docs/ferric.js", "web/pages/try.html", "web/pages/install.html"]) for (const m of readFileSync(f, "utf8").matchAll(/\b(?:x|way)\??\.(\w+)\(/g)) assert(x[m[1]], f + " calls " + m[1]);
console.log("ok   the site's WebAssembly");
