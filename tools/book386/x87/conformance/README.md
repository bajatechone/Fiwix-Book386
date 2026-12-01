# Repeatable 80387 conformance capture

This corpus is an independently runnable test, not a claim of total compatibility. It is organized around instruction families from the Intel 80387 Programmer's Reference Manual (May 1987), chapter 4; historical manual: https://mark-ogden.uk/files/intel/publications/231917-001%2080387%20Programmers%20Reference%20Manual-May87.pdf . The generated manifest lists every case and its comparison mask. This is not an exhaustive encoding or operand-space enumeration.

## Real hardware

Use an actual 386 system with a known working, enabled physical 80387/80387SX (or document the exact third-party coprocessor separately). Run `X87CAP.COM` in DOS 3.0+ from a writable directory without an existing X87REF.BIN. It creates a new `X87REF.BIN` (205480 bytes, 934 records). Do not run on a machine with no coprocessor: FWAIT may hang or trap. The program uses 386 instructions and no 486+ FPU instructions, no OS math library. It masks hardware exceptions; unmasked delivery is tested separately by the Fiwix suite. Do not label 86Box emulated FPU output or a modern CPU as physical 80387. Record the coprocessor manufacturer, model/stepping if known, CPU, and whether the machine uses a physical FPU. Copy the output onto the Pop!_OS host. The file has case IDs but no trustworthy hardware identity; provenance is your responsibility.

## Compare (host)

Run `x87conformance` in Fiwix and copy `/var/tmp/x87-conformance.bin` to the host. From this directory, compare it with the independent reference.

```
python3 compare.py /path/to/X87REF.BIN /path/to/x87-conformance.bin --reference-kind physical-80387 --json physical-comparison.json
```

If the reference came from 86Box or a different software emulator, use `--reference-kind other`. `build-capture.sh --native` generates `modern-reference.bin` using the building host's x87 implementation. Comparison prints every missing case or difference, exits nonzero on any discrepancy (including transcendental differences), and emits optional JSON. It rejects truncated streams and unknown or duplicate IDs. `sha256sum -c SHA256SUMS` checks matching capture program and manifest. Do not mix generations.

## What is compared

220-byte little-endian record: 4-byte case ID, 108-byte FNSAVE state, 108-byte scratch memory for output stores. Compare control bits 0x1f3f, per-case defined status bits, all tags, and full 80-bit bytes of each live logical register. Empty register payload, reserved bits, and absolute instruction/data pointers are intentionally not compared; real-mode DOS and flat protected-mode Fiwix have different address semantics. For saved environments, compare defined CW/SW/tag fields and live register payloads. For FPREM partial reductions, quotient bits are undefined while C2=1, so those bits are ignored; different allowed partial reductions may still generate a difference requiring review. Output bytes from memory conversions are compared exactly. ROM-DIFF is a failing review category, not an exemption or proof that the difference is caused by ROM. Some transcendental domain cases are exploratory (in particular FYL2XP1 outside its documented range); do not interpret undefined-result differences as a documented instruction failure without reviewing the original manual. Modern x87 may differ from a 1987 387.

934 cases include all 12 PC/RC combinations for real/integer memory arithmetic and stores, documented D8/DC/DE register arithmetic indices, load/exchange/free/compare/pop indices, special values, constants, all direct transcendental families, FWAIT, FNSTENV/FLDENV and FNSAVE/FRSTOR 14/28-byte environments, BCD, and stack overflow/underflow. Existing guest oracle adds 2112 exact arithmetic cases and six deferred exception probes. Overlap exists; do not add counts as independent proof of completeness.

## Reproduce the host harness

`bash build-capture.sh --native` regenerates the corpus and capture executables using GNU binutils and Python 3. The `--native` option runs the modern 64-bit wrapper; it is not part of the 386 executable. `bash run-mock.sh` executes the matching ELF32 instruction bytes against the mock emulator. Compare output with `modern-reference.bin`. This is useful to identify bugs before booting, but the arithmetic shim cannot certify the actual SoftFloat-linked kernel.

## Exit criteria for broader compatibility

1. Previous Fiwix regression suite passes, benchmark goal independently measured, real applications work.
2. All 934 cases captured without execution errors; defined results compared with a provenance-recorded physical 80387. Review mismatches against documented behavior; do not suppress failures just to reach 100%.
3. Extend corpus with remaining special-value combinations, extreme finite and subnormal transcendentals, all legal addressing modes/prefix combinations, wrapped results, exception priorities/masks, full signal ABI and saved instruction/data pointer semantics. Test on physical Book386 with and without actual coprocessor where applicable.
4. Review the implementation and original 80387 manual, including allowed approximation bounds and model-specific behavior, before claiming documented compatibility. Universal bit-exact compatibility for every input is not established by a finite test suite.
