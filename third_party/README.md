# Third-party components

## Open Wireless Link (OWL)

OWL is pinned as a Git submodule at `third_party/owl` (upstream commit `0ee3263f944ea721c355f826aa90d636d012a512`). It provides the C AWDL protocol implementation. Initialize it with:

```sh
git submodule update --init --recursive
```

Upstream: https://github.com/SEEMOO-Lab/owl
License: GPL-3.0-or-later only if the upstream project grants that; the upstream repository declares GPL-3.0. OpenDrop therefore adopts GPL-3.0 for the combined distribution. Keep upstream copyright notices and license text intact.

OWL is experimental and requires Wi-Fi hardware/driver support for active monitor mode and frame injection. Its upstream daemon is Linux/macOS-specific; the portable AWDL protocol core is distinct from OS radio integration. Do not claim that adding the submodule enables AWDL on every adapter.
