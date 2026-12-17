# Firmware

Both sketches are sourced from the supplied Appendix B text. PDF page markers and marginal annotations were removed, a wrapped HTML string joined, and indentation normalised. The master uses the original control logic, including `motorOk()` as named in the paste; the finger controller retains its original function names.

For public sharing, the Wi-Fi password was replaced and the original three music schedules substituted with short, synthetic test events. Operator-facing song labels were changed to test labels; internal identifiers were retained. The test events are illustrative and have not been run.

The master stops on `BUSY` or a reply timeout in the supplied code, although the original state diagram depicts retry paths. The position planner ranks candidates by consecutive events, then number of notes, then shortest movement.

Neither sketch has been compiled or hardware-tested as packaged. Compare with the original Arduino IDE files. This is educational prototype code, not safety-certified software. Review ownership, publication permission and hardware configuration before sharing or operating.

Dependencies: Arduino ESP32 board package and AccelStepper (master).
