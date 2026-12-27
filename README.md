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

### Measure signed PCM16 audio level

`rms16()` measures DC-removed RMS level in dBFS from signed 16-bit samples. The buffer length must be a multiple of 2 bytes.

```python
pcm16 = array("h", [0, 1000, -1000, 0])

level = fastaudio.rms16(pcm16)
print(level)  # dBFS
```

An empty buffer raises `ValueError`. A buffer with no variation returns `-inf` dBFS.

### Normalize a 32-bit I2S buffer

`normalize32()` increases quiet microphone samples in-place to use the full signed 32-bit range. It returns the original absolute peak.

```python
i2s = array("i", (0 for _ in range(256)))
# Replace i2s with samples from a microphone or I2S input.

original_peak = fastaudio.normalize32(i2s)
print("Original peak:", original_peak)
```

A silent buffer is left unchanged and returns `0`. Normalizing before windowing or FFT analysis makes distant microphone signals easier to detect.

### Convert signed PCM32 to PCM16

`convert_pcm32_to_pcm16()` converts signed 32-bit samples to packed signed 16-bit samples in a `bytearray`. It rounds to the nearest representable value, with half-way cases rounded away from zero, and saturates at the signed 16-bit limits. The input buffer length must be a multiple of 4 bytes.

```python
pcm32 = array("i", [0, 0x0000FFFF, 0x7FFFFFFF, -0x80000000])
pcm16_bytes = fastaudio.convert_pcm32_to_pcm16(pcm32)
```

To convert samples read directly into a byte buffer by I2S, pass the buffer (or a view of the bytes read) to the function:

```python
audio_buffer = bytearray(BUFFER_SIZE)
bytes_read = i2s.readinto(audio_buffer)

pcm16_bytes = fastaudio.convert_pcm32_to_pcm16(
  memoryview(audio_buffer)[:bytes_read]
)
```

`BUFFER_SIZE` must be a multiple of 4, and `bytes_read` must contain complete 32-bit samples. The original I2S buffer is unchanged; the function returns a separate packed PCM16 `bytearray`.

### Apply a Hann window

`hann_window()` applies a Hann window in-place to the first 256 signed 32-bit I2S samples. Use it before FFT processing when the buffer will also be passed to KissFFT.

```python
i2s = array("i", (0 for _ in range(256)))
# Replace i2s with samples from a microphone or I2S input.

processed = fastaudio.hann_window(i2s)
print("Samples processed:", processed)
```

The Hann table is initialized once and reused by the module.

### Detect a tone in 32-bit I2S samples

`detect_tone32()` uses KissFFT and expects at least 256 signed 32-bit I2S words. It preserves the full 32-bit input range and applies a Hann window internally. It returns:

1. the dominant frequency in Hz,
2. the fraction of total FFT power within two bins of the target frequency, and
3. `True` if that target-frequency fraction is greater than `0.5`.

```python
# I2S should contain at least 256 32-bit samples.
i2s = array("i", (0 for _ in range(256)))

# Replace i2s with samples from a microphone or I2S input.
dominant_hz, target_ratio, detected = fastaudio.detect_tone32(
    i2s,
    16000,  # sample rate
    3600,   # target frequency
)

print("Dominant frequency:", dominant_hz, "Hz")
print("Target power ratio:", target_ratio)
print("Tone detected:", detected)
```

To reuse an already computed spectrum, pass the 129-value result as the fourth argument:

```python
magnitudes = fastaudio.fft32(i2s, 16000)

# The I2S buffer can be None because magnitudes are supplied.
dominant_hz, target_ratio, detected = fastaudio.detect_tone32(
    None,
    16000,
    3600,
    magnitudes,
)
```

When the fourth argument is present, `detect_tone32()` does not run KissFFT again. The value must be a tuple or list containing exactly 129 magnitudes and cannot contain negative values.

The target frequency must be positive and below half the sample rate. Only the first 256 samples are analyzed. At a 16 kHz sample rate, the FFT bin spacing is 62.5 Hz.

### Run the 32-bit KissFFT spectrum directly

`fft32()` returns the 129 real-FFT magnitudes for a 256-sample buffer. The tuple index can be converted to Hz with `i * sample_rate / 256`.

```python
i2s = array("i", (0 for _ in range(256)))
# Replace i2s with 32-bit I2S samples.

magnitudes = fastaudio.fft32(i2s, 16000)

# Find the strongest positive-frequency bin.
dominant_bin = max(range(1, len(magnitudes)), key=magnitudes.__getitem__)
dominant_hz = dominant_bin * 16000 / 256
print("Dominant frequency:", dominant_hz, "Hz")
```

The result excludes the negative-frequency half of the FFT. It includes DC at index 0 and Nyquist at index 128. The function applies the cached Hann window internally.

### Analyze signed PCM16 samples

`fft16()` and `detect_tone16()` accept signed 16-bit samples, such as an `array("h")`, and normalize them using the full PCM16 range before applying the same Hann window and KissFFT analysis.

```python
pcm16 = array("h", (0 for _ in range(256)))
# Replace pcm16 with 256 signed 16-bit samples.

magnitudes = fastaudio.fft16(pcm16, 16000)
dominant_hz, target_ratio, detected = fastaudio.detect_tone16(
    pcm16,
    16000,
    3600,
)
```

`detect_tone16()` also accepts the 129 magnitudes from `fft16()` as its fourth argument to reuse an existing spectrum. The unsuffixed `fft()` and `detect_tone()` names remain as aliases for the 32-bit versions.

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
- `rms16` accepts signed 16-bit samples and requires a buffer length divisible by 2 bytes.
- `rms_dbfs` requires 24-bit I2S samples stored in 32-bit words.
- `normalize32` accepts buffers of 32-bit words and returns the original absolute peak.
- `convert_pcm32_to_pcm16` accepts signed 32-bit samples and returns packed signed 16-bit samples as a `bytearray`.
- `hann_window`, `fft32`, and `detect_tone32` use signed 32-bit I2S words; the FFT functions require at least 256 samples (1024 bytes).
- `fft16` and `detect_tone16` use signed 16-bit samples and require at least 256 samples (512 bytes).
- The unsuffixed `fft` and `detect_tone` are aliases for their 32-bit versions.


## Third-party dependencies

FastAudio uses KissFFT for Fast Fourier Transform calculations.

KissFFT:
https://github.com/mborgerding/kissfft

Copyright (c) Mark Borgerding and contributors.

Licensed under BSD-3-Clause.
See kissfft/COPYING and kissfft/LICENSES/BSD-3-Clause.