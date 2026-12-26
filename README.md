# fastaudio
FastAudio is a project to help with audio operations on byte array buffers on micro controllers: Raspberry Pico, ESP32.

## Usage

```python
import fastaudio
from array import array
```

## Examples

### Combine 32-bit words with OR

`or32()` returns the bitwise OR of every 32-bit word in the buffer.
The buffer length must be a multiple of 4 bytes.

```python
words = array("I", [0x00000001, 0x00000100, 0x10000000])

result = fastaudio.or32(words)
print(hex(result))  # 0x10000101
```

### Apply a mask before combining with OR

`or_masked()` masks every 32-bit word, then ORs the masked values.

```python
words = array("I", [0x12F4007C, 0xABC4003A])

result = fastaudio.or_masked(words, 0x000000FF)
print(hex(result))  # 0x7e
```

### Check whether a masked bit is present

`any_bits()` checks for any match and returns a boolean. It can stop as soon as a matching 32-bit word is found.

```python
words = array("I", [0, 0, 0x00000040])

print(fastaudio.any_bits(words, 0x00000040))  # True
print(fastaudio.any_bits(words, 0x00000080))  # False
```

### Combine 32-bit words with AND

`and32()` returns the bitwise AND of every 32-bit word.

```python
words = array("I", [0xFFFFFFF7, 0xFFFFF7FF, 0xFFFFFFFF])

result = fastaudio.and32(words)
print(hex(result))  # 0xfffff7f7
```

### Count words containing any bit from a mask

`count_bits()` counts 32-bit words that contain at least one bit from the mask.

```python
words = array("I", [0x00000001, 0x00000002, 0x00000003, 0])

count = fastaudio.count_bits(words, 0x00000003)
print(count)  # 3
```

### Measure 24-bit I2S audio level

`rms_dbfs()` measures DC-removed RMS level in dBFS. It expects 24-bit samples stored in 32-bit little-endian words with the sample aligned to the high 24 bits and the low byte used as padding.

```python
# Example: two 24-bit samples packed into 32-bit I2S words.
i2s = array("I", [0x7FFFFF00, 0x80000000])

level = fastaudio.rms_dbfs(i2s)
print(level)  # dBFS
```

An empty, constant, or silent buffer is handled as follows:

- An empty buffer raises `ValueError`.
- A buffer with no variation returns `-inf` dBFS.

### Detect a tone in 32-bit I2S samples

`detect_tone()` expects at least 512 signed 32-bit I2S words. It uses the upper 16 bits of each word and returns:

1. the dominant frequency in Hz,
2. the fraction of total FFT power within two bins of the target frequency, and
3. `True` if that target-frequency fraction is greater than `0.5`.

```python
# I2S should contain at least 512 32-bit samples.
i2s = array("i", (0 for _ in range(512)))

# Replace i2s with samples from a microphone or I2S input.
dominant_hz, target_ratio, detected = fastaudio.detect_tone(
    i2s,
    16000,  # sample rate
    1000,   # target frequency
)

print("Dominant frequency:", dominant_hz, "Hz")
print("Target power ratio:", target_ratio)
print("Tone detected:", detected)
```

The target frequency must be positive and below half the sample rate. Only the first 512 samples are analyzed.

## Compiling MicroPython with FastAudio

Clone or place this module in a directory that will be passed as `USER_C_MODULES`. The example below assumes it is available at `~/development/my-micropython/modules/fastaudio` and that the MicroPython source is in `~/development/micropython`.

### ESP32

```sh
cd ~/development/micropython/ports/esp32

make BOARD=ESP32_GENERIC \
  USER_C_MODULES=~/development/my-micropython/modules \
  -j2
```

### Raspberry Pi Pico 2 W

```sh
cd ~/development/micropython/ports/rp2

make BOARD=RPI_PICO2_W \
  USER_C_MODULES=~/development/my-micropython/modules \
  -j2
```

The module directory must contain `micropython.cmake`, and the complete build must be run from the selected MicroPython port directory. Example content:
```
include(${CMAKE_CURRENT_LIST_DIR}/fastaudio/micropython.cmake)
```

## Buffer requirements

- `or32`, `or_masked`, `any_bits`, `and32`, `count_bits`, and `rms_dbfs` require a buffer with a length divisible by 4 bytes.
- `rms_dbfs` requires 24-bit I2S samples stored in 32-bit words.
- `detect_tone` requires at least 512 signed 32-bit I2S words (2048 bytes); only the upper 16 bits are analyzed.


## Third-party dependencies

FastAudio uses KissFFT for Fast Fourier Transform calculations.

KissFFT:
https://github.com/mborgerding/kissfft

Copyright (c) Mark Borgerding and contributors.

Licensed under BSD-3-Clause.
See kissfft/COPYING and kissfft/LICENSES/BSD-3-Clause.