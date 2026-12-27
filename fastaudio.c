#include "py/runtime.h"
#include "py/obj.h"
#include <math.h>
#include <stdint.h>

#include "py/objarray.h"
#include "kiss_fft.h"
#include "kiss_fftr.h"

// ------------------------------------------------------------
// OR across all 32-bit words in the buffer
//
// Python:
//     result = fastaudio.or32(buf)
// ------------------------------------------------------------

static mp_obj_t fastaudio_or32(mp_obj_t buf_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t result = 0;
    uint32_t i = 0;

    // 4 samples per iteration.
    for (; i + 3 < count; i += 4)
    {
        result |= buf[i];
        result |= buf[i + 1];
        result |= buf[i + 2];
        result |= buf[i + 3];
    }

    // Remaining 0-3 samples.
    for (; i < count; i++)
    {
        result |= buf[i];
    }

    return mp_obj_new_int_from_uint(result);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_or32_obj,
    fastaudio_or32);

// ------------------------------------------------------------
// OR with a mask
//
// Python:
//     result = fastaudio.or_masked(buf, mask)
// ------------------------------------------------------------

static mp_obj_t fastaudio_or_masked(
    mp_obj_t buf_in,
    mp_obj_t mask_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t mask = mp_obj_get_int_truncated(mask_in);

    uint32_t result = 0;
    uint32_t i = 0;

    for (; i + 3 < count; i += 4)
    {
        result |= buf[i] & mask;
        result |= buf[i + 1] & mask;
        result |= buf[i + 2] & mask;
        result |= buf[i + 3] & mask;
    }

    for (; i < count; i++)
    {
        result |= buf[i] & mask;
    }

    return mp_obj_new_int_from_uint(result);
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_or_masked_obj,
    fastaudio_or_masked);

// ------------------------------------------------------------
// Does any bit from the mask occur?
//
// Python:
//     result = fastaudio.any_bits(buf, mask)
//
// Returns True / False.
//
// The function exits immediately after finding a matching bit.
// ------------------------------------------------------------

static mp_obj_t fastaudio_any_bits(
    mp_obj_t buf_in,
    mp_obj_t mask_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t mask = mp_obj_get_int_truncated(mask_in);

    uint32_t i = 0;

    for (; i + 3 < count; i += 4)
    {

        if (buf[i] & mask)
            return mp_const_true;
        if (buf[i + 1] & mask)
            return mp_const_true;
        if (buf[i + 2] & mask)
            return mp_const_true;
        if (buf[i + 3] & mask)
            return mp_const_true;
    }

    for (; i < count; i++)
    {
        if (buf[i] & mask)
        {
            return mp_const_true;
        }
    }

    return mp_const_false;
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_any_bits_obj,
    fastaudio_any_bits);

// ------------------------------------------------------------
// AND across all 32-bit words
//
// Python:
//     result = fastaudio.and32(buf)
// ------------------------------------------------------------

static mp_obj_t fastaudio_and32(mp_obj_t buf_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t result = 0xFFFFFFFF;
    uint32_t i = 0;

    for (; i + 3 < count; i += 4)
    {
        result &= buf[i];
        result &= buf[i + 1];
        result &= buf[i + 2];
        result &= buf[i + 3];
    }

    for (; i < count; i++)
    {
        result &= buf[i];
    }

    return mp_obj_new_int_from_uint(result);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_and32_obj,
    fastaudio_and32);

// ------------------------------------------------------------
// How many samples contain any bit from the mask?
//
// Python:
//     n = fastaudio.count_bits(buf, mask)
// ------------------------------------------------------------

static mp_obj_t fastaudio_count_bits(
    mp_obj_t buf_in,
    mp_obj_t mask_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t mask = mp_obj_get_int_truncated(mask_in);

    uint32_t matches = 0;
    uint32_t i = 0;

    for (; i + 3 < count; i += 4)
    {
        if (buf[i] & mask)
            matches++;
        if (buf[i + 1] & mask)
            matches++;
        if (buf[i + 2] & mask)
            matches++;
        if (buf[i + 3] & mask)
            matches++;
    }

    for (; i < count; i++)
    {
        if (buf[i] & mask)
        {
            matches++;
        }
    }

    return mp_obj_new_int_from_uint(matches);
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_count_bits_obj,
    fastaudio_count_bits);

// ------------------------------------------------------------
// RMS level in dBFS for 24-bit I2S samples stored in 32-bit words
//
// Python:
//     level = fastaudio.rms_dbfs(buf)
//
// Assumes little-endian format: the 24-bit sample is aligned to
// the high bits of the word, with the least-significant byte used
// as padding. The DC component is removed. Silence returns -inf dBFS.
// ------------------------------------------------------------

static mp_obj_t fastaudio_rms_dbfs(mp_obj_t buf_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    uint32_t count = bufinfo.len / sizeof(uint32_t);
    if (count == 0)
    {
        mp_raise_ValueError(MP_ERROR_TEXT("buffer must not be empty"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    int64_t sum = 0;
    uint64_t sum_squares = 0;

    for (uint32_t i = 0; i < count; i++)
    {
        int32_t sample = (int32_t)((buf[i] >> 8) & 0xFFFFFF);
        if (sample & 0x800000)
        {
            sample -= 0x1000000;
        }

        sum += sample;
        sum_squares += (uint64_t)((int64_t)sample * sample);
    }

    double mean = (double)sum / count;
    double mean_square = (double)sum_squares / count;
    double variance = mean_square - mean * mean;

    if (variance <= 0.0)
    {
        return mp_obj_new_float(-INFINITY);
    }

    double rms = sqrt(variance);
    double dbfs = 20.0 * log10(rms / 8388608.0);
    return mp_obj_new_float(dbfs);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_rms_dbfs_obj,
    fastaudio_rms_dbfs);

// ------------------------------------------------------------
// RMS level in dBFS for signed PCM16 samples
//
// Python:
//     level = fastaudio.rms16(buf)
//
// The DC component is removed. A constant buffer returns -inf dBFS.
// ------------------------------------------------------------

static mp_obj_t fastaudio_rms16(mp_obj_t buf_in)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ);

    if ((bufinfo.len & 1) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 2"));
    }

    size_t count = bufinfo.len / sizeof(int16_t);
    if (count == 0)
    {
        mp_raise_ValueError(MP_ERROR_TEXT("buffer must not be empty"));
    }

    const int16_t *buf = (const int16_t *)bufinfo.buf;
    int64_t sum = 0;
    uint64_t sum_squares = 0;

    for (size_t i = 0; i < count; i++)
    {
        int64_t sample = buf[i];
        sum += sample;
        sum_squares += (uint64_t)(sample * sample);
    }

    double mean = (double)sum / count;
    double mean_square = (double)sum_squares / count;
    double variance = mean_square - mean * mean;

    if (variance <= 0.0)
    {
        return mp_obj_new_float(-INFINITY);
    }

    double rms = sqrt(variance);
    double dbfs = 20.0 * log10(rms / 32768.0);
    return mp_obj_new_float(dbfs);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_rms16_obj,
    fastaudio_rms16);

#define FFT_SIZE 256

static uint16_t hann_table[FFT_SIZE];
static int hann_table_ready;
static kiss_fftr_cfg fft_cfg;

static void fastaudio_init_hann_table(void)
{
    if (hann_table_ready)
    {
        return;
    }

    for (int i = 0; i < FFT_SIZE; i++)
    {
        float window = 0.5f * (1.0f - cosf(
                                          2.0f * 3.14159265f * i / (FFT_SIZE - 1)));
        hann_table[i] = (uint16_t)(window * 65535.0f);
    }

    hann_table_ready = 1;
}

static int fastaudio_execute_fft(
    kiss_fft_scalar *samples,
    kiss_fft_cpx *spectrum)
{
    if (fft_cfg == NULL)
    {
        fft_cfg = kiss_fftr_alloc(FFT_SIZE, 0, NULL, NULL);
        if (fft_cfg == NULL)
        {
            return 0;
        }
    }

    kiss_fftr(fft_cfg, samples, spectrum);
    return 1;
}

static int fastaudio_run_fft32(
    const int32_t *input,
    kiss_fft_cpx *spectrum)
{
    fastaudio_init_hann_table();

    kiss_fft_scalar samples[FFT_SIZE];
    for (int i = 0; i < FFT_SIZE; i++)
    {
        float sample = (float)input[i] / 2147483648.0f;
        float window = hann_table[i] / 65535.0f;
        samples[i] = sample * window;
    }

    return fastaudio_execute_fft(samples, spectrum);
}

static int fastaudio_run_fft16(
    const int16_t *input,
    kiss_fft_cpx *spectrum)
{
    fastaudio_init_hann_table();

    kiss_fft_scalar samples[FFT_SIZE];
    for (int i = 0; i < FFT_SIZE; i++)
    {
        float sample = (float)input[i] / 32768.0f;
        float window = hann_table[i] / 65535.0f;
        samples[i] = sample * window;
    }

    return fastaudio_execute_fft(samples, spectrum);
}

// ------------------------------------------------------------
// Normalize a 32-bit signed I2S buffer to full int32 scale
//
// Python:
//     original_peak = fastaudio.normalize32(buf)
//
// The operation is in-place and is useful for distant microphones.
// Returns the largest absolute sample found before normalization.
// A silent buffer is left unchanged and returns 0.
// ------------------------------------------------------------

static mp_obj_t fastaudio_normalize32(mp_obj_t buf_in)
{
    mp_buffer_info_t bufinfo;
    mp_get_buffer_raise(buf_in, &bufinfo, MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    uint32_t count = bufinfo.len / sizeof(uint32_t);
    if (count == 0)
    {
        mp_raise_ValueError(MP_ERROR_TEXT("buffer must not be empty"));
    }

    int32_t *buf = (int32_t *)bufinfo.buf;
    int64_t peak = 0;

    for (uint32_t i = 0; i < count; i++)
    {
        int64_t sample = buf[i];
        int64_t magnitude = sample >= 0 ? sample : -sample;
        if (magnitude > peak)
        {
            peak = magnitude;
        }
    }

    if (peak == 0)
    {
        return mp_obj_new_int_from_uint(0);
    }

    for (uint32_t i = 0; i < count; i++)
    {
        int64_t scaled = (int64_t)buf[i] * 2147483647LL / peak;
        buf[i] = (int32_t)scaled;
    }

    if (peak > UINT32_MAX)
    {
        peak = UINT32_MAX;
    }

    return mp_obj_new_int_from_uint((uint32_t)peak);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_normalize32_obj,
    fastaudio_normalize32);

// ------------------------------------------------------------
// Convert signed PCM32 samples to packed signed PCM16
//
// Python:
//     pcm16 = fastaudio.convert_pcm32_to_pcm16(buf)
//
// Rounds to nearest (ties away from zero) and saturates endpoints.
// ------------------------------------------------------------

static mp_obj_t fastaudio_convert_pcm32_to_pcm16(mp_obj_t buf_in)
{
    mp_buffer_info_t input_info;
    mp_get_buffer_raise(buf_in, &input_info, MP_BUFFER_READ);

    if ((input_info.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    size_t count = input_info.len / sizeof(int32_t);

    mp_obj_t output_obj = mp_obj_new_bytearray(
        count * sizeof(int16_t),
        input_info.buf);

    mp_buffer_info_t output_info;
    mp_get_buffer_raise(output_obj, &output_info, MP_BUFFER_WRITE);

    const int32_t *input = (const int32_t *)input_info.buf;
    int16_t *output = (int16_t *)output_info.buf;

    for (size_t i = 0; i < count; i++)
    {
        int64_t sample = input[i];
        int64_t converted;

        if (sample >= 0)
        {
            converted = (sample + 32768) / 65536;
        }
        else
        {
            converted = -((-sample + 32768) / 65536);
        }

        if (converted > INT16_MAX)
        {
            converted = INT16_MAX;
        }
        else if (converted < INT16_MIN)
        {
            converted = INT16_MIN;
        }

        output[i] = (int16_t)converted;
    }

    return output_obj;
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_convert_pcm32_to_pcm16_obj,
    fastaudio_convert_pcm32_to_pcm16);

// ------------------------------------------------------------
// Apply a Hann window to the first FFT_SIZE samples
//
// Python:
//     processed = fastaudio.hann_window(buf)
//
// The operation is in-place and uses 32-bit I2S words.
// ------------------------------------------------------------

static mp_obj_t fastaudio_hann_window(mp_obj_t buf_in)
{
    mp_buffer_info_t bufinfo;
    mp_get_buffer_raise(buf_in, &bufinfo, MP_BUFFER_READ);

    if ((bufinfo.len & 3) != 0)
    {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4"));
    }

    if (bufinfo.len < FFT_SIZE * sizeof(int32_t))
    {
        mp_raise_ValueError(MP_ERROR_TEXT("Buffer too small"));
    }

    fastaudio_init_hann_table();

    int32_t *buf = (int32_t *)bufinfo.buf;
    for (int i = 0; i < FFT_SIZE; i++)
    {
        int64_t scaled = (int64_t)buf[i] * hann_table[i] / 65535LL;
        buf[i] = (int32_t)scaled;
    }

    return mp_obj_new_int_from_uint(FFT_SIZE);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_hann_window_obj,
    fastaudio_hann_window);

// ------------------------------------------------------------
// Detect a tone using KissFFT real FFT
//
// Python:
//     dominant_hz, target_ratio, detected = fastaudio.detect_tone32(buf, sample_rate, target_freq)
//     dominant_hz, target_ratio, detected = fastaudio.detect_tone32(None, sample_rate, target_freq, magnitudes)
//
// The fourth argument is optional. When supplied, the precomputed
// 129-value tuple/list from fft32() is used and KissFFT is not rerun.
// ------------------------------------------------------------

static mp_obj_t fastaudio_detect_tone_with_bits(
    size_t n_args,
    const mp_obj_t *args,
    int sample_bits)
{
    mp_obj_t buffer_obj = args[0];
    mp_obj_t sample_rate_obj = args[1];
    mp_obj_t frequency_obj = args[2];
    mp_obj_t magnitudes_obj = n_args >= 4 ? args[3] : mp_const_none;

    int sample_rate = mp_obj_get_int(sample_rate_obj);
    int target_freq = mp_obj_get_int(frequency_obj);

    if (sample_rate <= 0 || target_freq <= 0 ||
        target_freq >= sample_rate / 2)
    {
        mp_raise_ValueError(MP_ERROR_TEXT("Invalid frequency"));
    }

    float magnitudes[FFT_SIZE / 2 + 1];

    if (magnitudes_obj == mp_const_none)
    {
        mp_buffer_info_t buf;
        mp_get_buffer_raise(buffer_obj, &buf, MP_BUFFER_READ);

        size_t sample_size = sample_bits / 8;
        if (buf.len % sample_size != 0 ||
            buf.len < FFT_SIZE * sample_size)
        {
            mp_raise_ValueError(MP_ERROR_TEXT("Buffer too small"));
        }

        kiss_fft_cpx spectrum[FFT_SIZE / 2 + 1];

        int fft_ok = sample_bits == 16
                         ? fastaudio_run_fft16((const int16_t *)buf.buf, spectrum)
                         : fastaudio_run_fft32((const int32_t *)buf.buf, spectrum);
        if (!fft_ok)
        {
            mp_raise_msg(
                &mp_type_MemoryError,
                MP_ERROR_TEXT("FFT allocation failed"));
        }

        for (int i = 0; i <= FFT_SIZE / 2; i++)
        {
            float re = spectrum[i].r;
            float im = spectrum[i].i;
            magnitudes[i] = sqrtf(re * re + im * im);
        }
    }
    else
    {
        mp_obj_t iter = mp_getiter(magnitudes_obj, NULL);
        size_t count = 0;

        for (;; count++)
        {
            mp_obj_t item = mp_iternext(iter);

            if (item == MP_OBJ_STOP_ITERATION)
            {
                break;
            }

            if (count >= FFT_SIZE / 2 + 1)
            {
                mp_raise_ValueError(MP_ERROR_TEXT(
                    "FFT magnitudes must contain 129 values"));
            }

            magnitudes[count] = mp_obj_get_float(item);
            if (magnitudes[count] < 0.0f)
            {
                mp_raise_ValueError(MP_ERROR_TEXT(
                    "FFT magnitudes must not be negative"));
            }
        }

        if (count != FFT_SIZE / 2 + 1)
        {
            mp_raise_ValueError(MP_ERROR_TEXT(
                "FFT magnitudes must contain 129 values"));
        }
    }

    int target_bin = (int)roundf(
        (float)target_freq * FFT_SIZE / sample_rate);

    float total_power = 0.0f;
    float target_power = 0.0f;
    float max_power = 0.0f;
    int max_bin = 1;

    for (int i = 1; i <= FFT_SIZE / 2; i++)
    {
        float power = magnitudes[i] * magnitudes[i];

        total_power += power;

        if (abs(i - target_bin) <= 2)
        {
            target_power += power;
        }

        if (power > max_power)
        {
            max_power = power;
            max_bin = i;
        }
    }

    float ratio = total_power > 0.0f
                      ? target_power / total_power
                      : 0.0f;

    float dominant_freq =
        (float)max_bin * sample_rate / FFT_SIZE;

    mp_obj_t result[3] = {
        mp_obj_new_float(dominant_freq),
        mp_obj_new_float(ratio),
        mp_obj_new_bool(ratio > 0.5f)};

    return mp_obj_new_tuple(3, result);
}

static mp_obj_t fastaudio_detect_tone32(size_t n_args, const mp_obj_t *args)
{
    return fastaudio_detect_tone_with_bits(n_args, args, 32);
}

static mp_obj_t fastaudio_detect_tone16(size_t n_args, const mp_obj_t *args)
{
    return fastaudio_detect_tone_with_bits(n_args, args, 16);
}

static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(
    fastaudio_detect_tone32_obj,
    3,
    4,
    fastaudio_detect_tone32);

static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(
    fastaudio_detect_tone16_obj,
    3,
    4,
    fastaudio_detect_tone16);

// ------------------------------------------------------------
// Run the 256-point KissFFT real FFT
//
// Python:
//     magnitudes = fastaudio.fft32(buf, sample_rate)
//
// Returns a tuple of FFT_SIZE/2+1 magnitudes. Frequency for
// each tuple index i is i * sample_rate / FFT_SIZE.
// ------------------------------------------------------------

static mp_obj_t fastaudio_fft_with_bits(
    mp_obj_t buffer_obj,
    mp_obj_t sample_rate_obj,
    int sample_bits)
{
    mp_buffer_info_t buf;
    mp_get_buffer_raise(buffer_obj, &buf, MP_BUFFER_READ);

    int sample_rate = mp_obj_get_int(sample_rate_obj);
    if (sample_rate <= 0)
    {
        mp_raise_ValueError(MP_ERROR_TEXT("Invalid sample rate"));
    }

    size_t sample_size = sample_bits / 8;
    if (buf.len % sample_size != 0 ||
        buf.len < FFT_SIZE * sample_size)
    {
        mp_raise_ValueError(MP_ERROR_TEXT("Buffer too small"));
    }

    kiss_fft_cpx spectrum[FFT_SIZE / 2 + 1];

    int fft_ok = sample_bits == 16
                     ? fastaudio_run_fft16((const int16_t *)buf.buf, spectrum)
                     : fastaudio_run_fft32((const int32_t *)buf.buf, spectrum);
    if (!fft_ok)
    {
        mp_raise_msg(
            &mp_type_MemoryError,
            MP_ERROR_TEXT("FFT allocation failed"));
    }

    mp_obj_t result[FFT_SIZE / 2 + 1];

    for (int i = 0; i <= FFT_SIZE / 2; i++)
    {
        float re = spectrum[i].r;
        float im = spectrum[i].i;
        float magnitude = sqrtf(re * re + im * im);
        result[i] = mp_obj_new_float(magnitude);
    }

    return mp_obj_new_tuple(FFT_SIZE / 2 + 1, result);
}

static mp_obj_t fastaudio_fft32(mp_obj_t buffer_obj, mp_obj_t sample_rate_obj)
{
    return fastaudio_fft_with_bits(buffer_obj, sample_rate_obj, 32);
}

static mp_obj_t fastaudio_fft16(mp_obj_t buffer_obj, mp_obj_t sample_rate_obj)
{
    return fastaudio_fft_with_bits(buffer_obj, sample_rate_obj, 16);
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_fft32_obj,
    fastaudio_fft32);

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_fft16_obj,
    fastaudio_fft16);

// ------------------------------------------------------------
// MicroPython module
// ------------------------------------------------------------

static const mp_rom_map_elem_t fastaudio_module_globals_table[] = {

    {MP_ROM_QSTR(MP_QSTR___name__),
     MP_ROM_QSTR(MP_QSTR_fastaudio)},

    {MP_ROM_QSTR(MP_QSTR_or32),
     MP_ROM_PTR(&fastaudio_or32_obj)},

    {MP_ROM_QSTR(MP_QSTR_or_masked),
     MP_ROM_PTR(&fastaudio_or_masked_obj)},

    {MP_ROM_QSTR(MP_QSTR_any_bits),
     MP_ROM_PTR(&fastaudio_any_bits_obj)},

    {MP_ROM_QSTR(MP_QSTR_and32),
     MP_ROM_PTR(&fastaudio_and32_obj)},

    {MP_ROM_QSTR(MP_QSTR_count_bits),
     MP_ROM_PTR(&fastaudio_count_bits_obj)},

    {MP_ROM_QSTR(MP_QSTR_rms_dbfs),
     MP_ROM_PTR(&fastaudio_rms_dbfs_obj)},

    {MP_ROM_QSTR(MP_QSTR_rms16),
     MP_ROM_PTR(&fastaudio_rms16_obj)},

    {MP_ROM_QSTR(MP_QSTR_normalize32),
     MP_ROM_PTR(&fastaudio_normalize32_obj)},

    {MP_ROM_QSTR(MP_QSTR_convert_pcm32_to_pcm16),
     MP_ROM_PTR(&fastaudio_convert_pcm32_to_pcm16_obj)},

    {MP_ROM_QSTR(MP_QSTR_hann_window),
     MP_ROM_PTR(&fastaudio_hann_window_obj)},

    {MP_ROM_QSTR(MP_QSTR_fft32),
     MP_ROM_PTR(&fastaudio_fft32_obj)},

    {MP_ROM_QSTR(MP_QSTR_fft16),
     MP_ROM_PTR(&fastaudio_fft16_obj)},

    {MP_ROM_QSTR(MP_QSTR_fft),
     MP_ROM_PTR(&fastaudio_fft32_obj)},

    {MP_ROM_QSTR(MP_QSTR_detect_tone32),
     MP_ROM_PTR(&fastaudio_detect_tone32_obj)},

    {MP_ROM_QSTR(MP_QSTR_detect_tone16),
     MP_ROM_PTR(&fastaudio_detect_tone16_obj)},

    {MP_ROM_QSTR(MP_QSTR_detect_tone),
     MP_ROM_PTR(&fastaudio_detect_tone32_obj)}};

static MP_DEFINE_CONST_DICT(
    fastaudio_module_globals,
    fastaudio_module_globals_table);

const mp_obj_module_t fastaudio_user_cmodule = {
    .base = {
        &mp_type_module},

    .globals = (mp_obj_dict_t *)&fastaudio_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_fastaudio, fastaudio_user_cmodule);
