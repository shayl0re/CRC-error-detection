# CRC Error Detection

A C++ implementation of **Cyclic Redundancy Check (CRC)** — a standard error-detection technique used in digital communication and data storage. Includes an interactive web visualizer, unit tests, and support for multiple CRC standards.

---

## Features

- **CRC-4, CRC-8, CRC-16, CRC-32, CRC-CCITT** preset generator polynomials + custom input
- **Modulo-2 division** with optional step-by-step XOR trace
- **Error injection** — single-bit, burst, and random multi-bit errors with visual bit-diff
- **Statistics mode** — measures detection rate across thousands of trials
- **File mode** — encode and verify any binary file
- **Unit tests** — 10 test cases covering core functions
- **Web visualizer** — interactive browser tool, no build needed

---

## Quick Start

```bash
git clone https://github.com/shayl0re/crc-error-detection
cd crc-error-detection
make build
./crc
```

Run tests:
```bash
make test
```

---

## Usage

### Interactive Mode (default)
```bash
./crc
```
Choose a preset generator polynomial, enter binary data, and optionally enable a verbose step-by-step XOR trace.

### Statistics Mode
```bash
./crc --stats <data> <generator>
```
Example:
```bash
./crc --stats 10110101 100000111
```
Reports single-bit, double-bit, burst, and random error detection rates.

### File Mode
```bash
./crc --file myfile.bin --preset CRC-16
```
Encodes a binary file, writes `myfile.bin.crc`, and verifies on read-back.

---

## Example Output

```
  ╔══════════════════════════════════════════╗
  ║        CRC Error Detection — Enhanced      ║
  ╚══════════════════════════════════════════╝

  ══ SENDER SIDE ════════════════════════════
  Original data      : 10011101
  Generator poly     : 100000111
  CRC checksum       : 00100110
  Transmitted frame  : 10011101|00100110
                       (data)   (crc)

  ══ RECEIVER — Test 2: Single-Bit Error ════
  Original:  1001110100100110
  Corrupted: 0001110100100110
  Diff:      ^
  ✘ Error detected! Frame rejected.

  ┌─ Detection Statistics ────────────────────────┐
  │  Frame length   : 16 bits
  │  Single-bit errors detected  : 16/16 (100.0%)
  │  Double-bit errors detected  : 1000/1000 (100.0%)
  │  Burst-4 errors detected     : 12/12 (100.0%)
  │  Random 3-bit errors detected: 962/1000 (96.2%)
  └───────────────────────────────────────────────┘
```

---

## Web Visualizer

Open `web/index.html` in any browser — no server or build step required.

- Animated step-by-step XOR division with per-bit coloring
- Clickable bits for manual error injection
- Single / burst / random error simulation modes
- Live detection rate statistics

---

## Project Structure

```
crc-error-detection/
├── src/
│   └── crc.cpp          # Main program
├── tests/
│   └── test_crc.cpp     # Unit tests
├── web/
│   └── index.html       # Interactive visualizer
├── Makefile
└── README.md
```

---

## Code Structure

| Function | Description |
|---|---|
| `xorStrings(a, b)` | XOR two equal-length binary strings |
| `mod2Division(dividend, divisor, verbose)` | Modulo-2 long division with optional trace |
| `encodeCRC(data, generator, verbose)` | Computes CRC and returns the full transmitted frame |
| `checkCRC(received, generator, verbose)` | Returns true if remainder is zero (no error) |
| `injectError(frame, type, ...)` | Injects single / multi / burst / random errors |
| `runStatistics(data, generator, trials)` | Measures detection rate across error types |
| `runFileMode(file, generator)` | Encode and verify binary files |

---

## Generator Polynomial Presets

| Name | Polynomial (binary) | Common Use |
|---|---|---|
| CRC-4 | `10011` | Short messages, ITU-T |
| CRC-8 | `100000111` | Embedded systems |
| CRC-16 | `11000000000000101` | USB, Bluetooth |
| CRC-CCITT | `10001000000100001` | HDLC, X.25 |
| CRC-32 | `100000100110000010001110110110111` | Ethernet, ZIP, PNG |

---

## How CRC Works

**Sender:**
1. Append `n` zeros to the data (where `n` = degree of the generator polynomial)
2. Divide the augmented data by the generator using modulo-2 (XOR) division
3. The remainder is the **CRC checksum**
4. Transmit: `original data + CRC`

**Receiver:**
1. Divide the received frame by the same generator
2. Remainder = `000...` → no error, frame accepted
3. Remainder ≠ `000...` → error detected, frame rejected

---

## Requirements

- g++ with C++17 support
- Any modern browser for the web visualizer

---

## License

MIT
