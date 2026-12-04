# HAB OBDH — SAIRUS | v5.0 research baseline

[Português](README.pt-BR.md)

Experimental modular firmware and formal-model archive for the IFSP Boituva high-altitude balloon OBDH. Public release label **v5.0** identifies the frozen research package; the original firmware identifier remains **6.0.0-alpha.2**, and the formal baseline is **UPPAAL 5.8.1** (19 scenario models). **Not qualified for flight.** Previous flight releases remain unchanged: [SAIRUS I v1.10](https://github.com/mariopin80/HAB_OBDH/releases/tag/v1.10), [SAIRUS II v2.7](https://github.com/mariopin80/HAB_OBDH/releases/tag/v2.7).

## Start here

- [Engineering report (Portuguese)](docs/ENGINEERING_REPORT.pt-BR.md): decisions, model evolution, architecture, abstraction, regression, implementation, traceability and threats to validity.
- [Original implementation notes](docs/IMPLEMENTATION_ORIGINAL.pt-BR.md): hardware, dependencies and compatibility. The original notes predate the final Arduino compilation; see the engineering report for observed memory results.
- `HAB_OBDH/`: unmodified modular source; open `HAB_OBDH/HAB_OBDH.ino` in Arduino IDE. External 3.3 V AREF requires suitably prepared hardware.
- `formal/history/`: intermediate XMLs; `formal/campaigns/`: full verification campaigns, matrices, manifests and scripts. Use the 5.8.1 audit package for the final formal baseline; earlier models are historical only.
- `archive/`: original input sketch and ZIPs; `evidence/`: original 5.8 CSV, redacted execution screenshots, compilation screenshots and reproduced host-test log; `tests/`: C++11 tests and mocks.

## Verification status

The recorded 5.8 run satisfied 308/313 queries; five failed in the SD reset scenario. The corrected 5.8.1 campaign was reported and shown in a screenshot as 313/313 satisfied, zero failures/inconclusive and exit code 0. The detailed final CSV was not recovered; the original matrix is preserved without changing its pending entries. All 19 final XML SHA-256 hashes and the 313-query count were checked during consolidation. The host tests were rerun: 14 PASS groups. The Arduino Uno compiler screenshot shows 30,252 B Flash and 1,312 B global SRAM. UPPAAL and AVR compilation were not rerun during consolidation. Hardware integration, model–firmware conformance and flight validation remain pending. No claim of complete correctness or AI productivity improvement is made.

## Reproduction

In `formal/campaigns/HAB_OBDH_5.8.1_auditoria/HAB_OBDH_5.8.1_auditoria/` run `Executar_Verificacao_5.8.1.bat` on Windows with a licensed UPPAAL `verifyta.exe`. Archive fresh output and version details. Run `bash tests/run_tests.sh` with g++ on Linux/WSL. For AVR compilation, use the original dependency list and record core/library versions. See the report for limitations and planned HIL tests.
