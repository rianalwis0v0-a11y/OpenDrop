#!/usr/bin/env bash
set -euo pipefail

REPO="rianalwis0v0-a11y/OpenDrop"
MANIFEST_URL="https://github.com/${REPO}/releases/latest/download/index.json"
INSTALL_DIR="${OPENDROP_INSTALL_DIR:-${HOME}/.local/lib/opendrop}"
VERSION_FILE="${XDG_STATE_HOME:-${HOME}/.local/state}/opendrop/version"

command -v curl >/dev/null || { echo "curl is required" >&2; exit 1; }
command -v python3 >/dev/null || { echo "python3 is required" >&2; exit 1; }
command -v sha256sum >/dev/null || { echo "sha256sum is required" >&2; exit 1; }

tmp="$(mktemp -d)"
backup="${tmp}/backup"
stage="${tmp}/stage"
mkdir -p "$backup" "$stage"
cleanup() { rm -rf "$tmp"; }
trap cleanup EXIT

curl --fail --silent --show-error --location --proto '=https' --tlsv1.2 \
  --max-time 30 "$MANIFEST_URL" -o "$tmp/index.json"

if python3 - "$tmp/index.json" "$VERSION_FILE" "$tmp/assets.tsv" <<'PY'
import json, pathlib, re, sys
manifest_path, version_path, output_path = map(pathlib.Path, sys.argv[1:])
m = json.loads(manifest_path.read_text(encoding="utf-8"))
if m.get("schema_version") != 1 or m.get("product") != "OpenDrop":
    raise SystemExit("Unsupported update manifest")
version = m.get("version", "")
if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?", version):
    raise SystemExit("Invalid release version")
def ver(v):
    core, _, pre = v.partition("-")
    nums = tuple(int(x) for x in core.split("."))
    return nums, not bool(pre), pre
current = version_path.read_text().strip() if version_path.exists() else "0.0.0"
if ver(version) <= ver(current):
    print(f"Already current: {current}")
    raise SystemExit(3)
assets = m.get("platforms", {}).get("linux-x86_64", [])
expected = {"opendrop-linux-x86_64-driver", "opendrop-linux-x86_64-controller"}
selected = [a for a in assets if a.get("name") in expected]
if {a.get("name") for a in selected} != expected:
    raise SystemExit("Release is missing Linux binaries")
with output_path.open("w", encoding="utf-8") as f:
    for a in selected:
        url, digest, size, name = a.get("url",""), a.get("sha256",""), a.get("size",0), a.get("name","")
        if not url.startswith("https://github.com/rianalwis0v0-a11y/OpenDrop/releases/download/"):
            raise SystemExit("Rejected asset URL")
        if not re.fullmatch(r"[0-9a-f]{64}", digest) or not isinstance(size, int) or size <= 0 or size > 256*1024*1024:
            raise SystemExit("Invalid asset metadata")
        f.write("\t".join((name,url,digest,str(size)))+"\n")
(output_path.parent / "version.txt").write_text(version, encoding="utf-8")
PY
then
  :
else
  status=$?
  if [ "$status" -eq 3 ]; then exit 0; fi
  exit "$status"
fi

version="$(cat "$tmp/version.txt")"
while IFS=$'\t' read -r name url digest size; do
  [ -n "$name" ] || continue
  curl --fail --silent --show-error --location --proto '=https' --tlsv1.2 \
    --max-time 300 "$url" -o "$stage/$name"
  actual_size="$(wc -c < "$stage/$name" | tr -d ' ')"
  [ "$actual_size" = "$size" ] || { echo "Size mismatch: $name" >&2; exit 1; }
  printf '%s  %s\n' "$digest" "$stage/$name" | sha256sum --check --status || {
    echo "SHA-256 mismatch: $name" >&2; exit 1;
  }
  chmod 0755 "$stage/$name"
done < "$tmp/assets.tsv"

mkdir -p "$INSTALL_DIR" "$(dirname "$VERSION_FILE")"
for name in opendrop-linux-x86_64-driver opendrop-linux-x86_64-controller; do
  if pgrep -x "$name" >/dev/null 2>&1; then
    echo "Close $name before updating; no files were replaced." >&2
    exit 1
  fi
done

changed=()
rollback() {
  for name in "${changed[@]}"; do
    rm -f "$INSTALL_DIR/$name"
    if [ -f "$backup/$name" ]; then mv "$backup/$name" "$INSTALL_DIR/$name"; fi
  done
}
for name in opendrop-linux-x86_64-driver opendrop-linux-x86_64-controller; do
  if [ -f "$INSTALL_DIR/$name" ]; then mv "$INSTALL_DIR/$name" "$backup/$name"; fi
  if ! mv "$stage/$name" "$INSTALL_DIR/$name"; then rollback; exit 1; fi
  changed+=("$name")
done
printf '%s\n' "$version" > "$VERSION_FILE.tmp"
mv "$VERSION_FILE.tmp" "$VERSION_FILE"
echo "OpenDrop $version installed in $INSTALL_DIR"
