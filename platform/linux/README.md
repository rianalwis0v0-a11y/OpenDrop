# Linux backend

Target: native Linux userspace. Integrate OWL's C AWDL engine and Linux daemon only behind OpenDrop's platform interface. Dependencies in upstream OWL include libpcap, libev and libnl. OWL requires active monitor mode and frame injection; test the exact adapter/driver with `iw` before enabling it. Run privileged radio setup separately from the unprivileged transfer service where possible.

Build/test target: Ubuntu 24.04 x86_64 first; then Debian/Fedora. WSL and ordinary VM virtual NICs are not supported by upstream OWL.
