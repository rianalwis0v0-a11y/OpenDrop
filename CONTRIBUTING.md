# Contributing

1. Keep the portable core independent of OS headers and radio hardware.
2. Put platform calls behind interfaces in `platform/`.
3. Do not add kernel drivers. Use documented user-space OS APIs.
4. Add hardware-independent unit tests for parsers and protocol state machines.
5. Never auto-accept incoming transfers.
6. Do not copy third-party source until its license and attribution requirements have been reviewed.
7. Run the CMake build and CTest suite before submitting changes.

For wireless bug reports, include OS version, adapter model/chipset, driver version, regulatory domain, and logs with private identifiers removed.
