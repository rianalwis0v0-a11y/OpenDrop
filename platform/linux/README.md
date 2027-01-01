# Linux backend

Target: native Linux userspace. The build now compiles the pinned OWL **AWDL protocol core** as `opendrop_owl_core` when the submodule is initialized. Verify linkage with:

```sh
./build/opendrop --owl-version
```

This is not yet the OWL radio daemon and does not transmit or receive 802.11 frames. The next integration stage must connect OWL's event loop and radio I/O to a dedicated Linux adapter. Upstream dependencies for that daemon include libpcap, libev and libnl. OWL requires active monitor mode and frame injection; test the exact adapter/driver with `iw` before enabling it. Run privileged radio setup separately from the unprivileged transfer service where possible.

Build/test target: Ubuntu 24.04 x86_64 first; then Debian/Fedora. WSL and ordinary VM virtual NICs are not supported by upstream OWL.
