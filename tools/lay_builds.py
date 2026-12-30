#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The install page's packages, from this repository's build releases, laid into the site (the workflow's pages job):
  ferric.fwsc, build.json    the newest build of main
  builds/                    the ones before it (KEEP at most) and the test build to try next, and builds.json, what each is
A build release is tagged build-N (main's) or next-build (the branch next's), has ferric.fwsc, and its text's first line says what
changed: edit it on GitHub, and the page has it at the next deploy. lay_builds.py SITE; lay_builds.py --test"""
import json, os, pathlib, re, subprocess, sys
KEEP = 4
FIRST = 47                                              # the builds before it wipe crow's own script as they connect: never offered
def pick(rels):
    """the releases -> (the newest, the ones before it, the one to try or None)"""
    mine = sorted((r for r in rels if re.fullmatch(r"build-\d+", r["tag_name"]) and int(r["tag_name"][6:]) >= FIRST and pkg(r)), key=lambda r: -int(r["tag_name"][6:]))
    return mine[:1], mine[1:1 + KEEP], [r for r in rels if r["tag_name"] == "next-build" and pkg(r)]
def pkg(r): return next((a["id"] for a in r["assets"] if a["name"] == "ferric.fwsc" and a.get("state", "uploaded") == "uploaded"), None)
def about(r, file):
    n = re.search(r"\d+", r["name"] or r["tag_name"])
    return {"build": n[0] if n else "", "date": r["published_at"][:10], "commit": r["target_commitish"], "what": ((r["body"] or "").strip().splitlines() or [""])[0], "file": file}
def gh(*a, raw=False): return subprocess.run(["gh", "api", *a], check=True, capture_output=True, text=not raw).stdout
def main(site):
    repo = os.environ["GITHUB_REPOSITORY"]
    new, old, nxt = pick(json.loads(gh(f"repos/{repo}/releases?per_page=100")))
    if not new: sys.exit("no build of main to offer")
    if nxt and json.loads(gh(f"repos/{repo}/compare/main...{nxt[0]['target_commitish']}"))["ahead_by"] == 0: nxt = []   # (it is in main by now)
    (site / "builds").mkdir(parents=True, exist_ok=True)
    def lay(r, file):
        (site / file).write_bytes(gh("-H", "Accept: application/octet-stream", f"repos/{repo}/releases/assets/{pkg(r)}", raw=True))
        return about(r, file)
    now = lay(new[0], "ferric.fwsc")
    (site / "build.json").write_text(json.dumps(now) + "\n")
    out = {"before": [lay(r, f"builds/ferric-{r['tag_name'][6:]}.fwsc") for r in old], "next": [lay(r, "builds/ferric-next.fwsc") for r in nxt]}
    (site / "builds/builds.json").write_text(json.dumps(out, indent=1) + "\n")
    print(json.dumps({"now": now} | out, indent=1))
def test():
    r = lambda t, name=None, assets=("ferric.fwsc",): {"tag_name": t, "name": name or t, "assets": [{"id": 1, "name": a} for a in assets], "published_at": "2026-12-30T01:02:03Z", "target_commitish": "abc", "body": "What changed\nmore"}
    n, o, x = pick([r("build-58"), r("build-46"), r("build-100"), r("next-build", "Build 59"), r("build-47"), r("build-60", assets=()), r("v1.0"), r("build-55"), r("build-51"), r("build-48")])
    assert [q["tag_name"] for q in n + o] == ["build-100", "build-58", "build-55", "build-51", "build-48"] and len(x) == 1
    assert about(x[0], "f") == {"build": "59", "date": "2026-12-30", "commit": "abc", "what": "What changed", "file": "f"}
    assert pick([r("build-46")]) == ([], [], [])
    print("lay_builds: which builds the install page offers: ok")
if __name__ == "__main__": test() if sys.argv[1:] == ["--test"] else main(pathlib.Path(sys.argv[1]))
