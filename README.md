# Power Quality Waveform Analyser
**UGMFGT-15-1 Programming for Engineers | UWE Bristol | 2025–26**

A C99 command-line tool that reads a 3-phase power quality log CSV file,
computes waveform metrics per phase, and writes a structured report.

---

## Files

| File | Purpose |
|------|---------|
| `main.c` | Entry point — argument handling, orchestration, memory lifecycle |
| `waveform.c/h` | Analysis functions: RMS, peak-to-peak, DC offset, clipping, std dev |
| `io.c/h` | CSV loader (dynamic allocation) and report writer |
| `CMakeLists.txt` | Build configuration for CLion / CMake |

---

## Building with CLion

1. Open CLion and choose **Open** → select this folder.
2. CLion detects `CMakeLists.txt` automatically and configures the project.
3. Click the green **Run** button or press `Shift+F10`.
4. Set the programme argument in **Run → Edit Configurations → Program arguments**:
   ```
   power_quality_log.csv
   ```
   (use the full path if the CSV is not in the working directory)

---

## Building from the command line (GCC)

```bash
gcc -std=c99 -Wall -Wextra -o power_quality_analyser \
    main.c waveform.c io.c -lm
```

### Running

```bash
./power_quality_analyser power_quality_log.csv
```

The program prints the report to the terminal and writes `results.txt`
in the current directory.

---

## Expected output (Phase A)

```
  Phase A
  --------
  RMS voltage      :  229.xxxx V
  Peak-to-peak     :  650.xxxx V
  DC offset        :  +0.000000 V
  Std deviation    :  162.xxxx V
  Clipped samples  :  X
  EN 50160 status  :  COMPLIANT (207-253 V)
  Status flags     :  0x00  (no faults)
```

---

## Viva preparation notes

- **Why square before averaging for RMS?**  
  Plain average of AC is zero (positive and negative halves cancel).
  Squaring makes all values positive, capturing energy content.
  The square root then restores correct voltage units.

- **Function-pointer accessor pattern** — `get_phase_A/B/C` are passed
  to generic functions so the same `compute_rms()` works for all phases
  without code duplication.

- **Bitwise status flags** — `uint8_t status_flags` encodes faults
  compactly: bit 0 = clipping, bit 1 = out of tolerance.

- **Memory** — `malloc` in `load_csv`, `realloc` to grow if needed,
  `free` in `main` before exit. No global or static buffers.
