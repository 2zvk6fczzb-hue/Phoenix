 # Phoenix development log
- M1: ELF reader tested on Linux CI. PASSED. PS4 not tested yet.
- M1.5 DONE: hello_world PKG installed and launched on PS4 fw 14.02. Returned to home normally, no crash.
- M2: PCE staged diagnostic PKG built on GitHub Actions. PS4 test: pending.
- M2 DONE: PCE v0.1 ran on PS4 fw 14.02. AMD family 0x16. AVX=1 FMA=0 AVX2=0 BMI1=1 BMI2=0. xcr0=0x7 (AVX enabled). Matches Jaguar prediction.
- M3a: src/emu (bmi2.h, fma.h, selftest.h) + tests/test_emu.cpp. Local Linux test: PEXT/PDEP 0 mismatches / 200036; FMA dekker 0/100000 (incl. cancellation cases), naive 24902/100000. GitHub CI result: pending. PS4 checksum test (M3b): pending.
- M3a: src/emu + tests/test_emu.cpp added. EMU test workflow: green on GitHub. Numbers: pending verification (see CI log).
- M3a DONE: GitHub CI matches local results exactly. checksum_bmi2=a19f0fe836fc83fe checksum_fma=7de16c345ebb0d65. PEXT/PDEP 0/200036 mismatches. FMA dekker 0/100000, naive 24902/100000. PS4 test (M3b): pending.
- M3b DONE (evidence: photo of /data/pce_stage.txt on PS4 fw 14.02): PS4 emulation checksums match CI exactly. bmi2=a19f0fe836fc83fe fma=7de16c345ebb0d65. Open issue: app shows an error on launch/exit (CE code not captured yet). Performance not measured yet.
- Open issue: app shows CE-34878-0 after finishing (stage 8 written). Hypothesis: return from main. Experiment: idle loop after stage 8. Result: pending.
