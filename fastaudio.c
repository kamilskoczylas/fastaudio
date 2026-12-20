#include "py/runtime.h"
#include "py/obj.h"
#include <math.h>
#include <stdint.h>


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
        MP_BUFFER_READ
    );

    if ((bufinfo.len & 3) != 0) {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4")
        );
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t result = 0;
    uint32_t i = 0;

    // 4 samples per iteration.
    for (; i + 3 < count; i += 4) {
        result |= buf[i];
        result |= buf[i + 1];
        result |= buf[i + 2];
        result |= buf[i + 3];
    }

    // Remaining 0-3 samples.
    for (; i < count; i++) {
        result |= buf[i];
    }

    return mp_obj_new_int_from_uint(result);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_or32_obj,
    fastaudio_or32
);


// ------------------------------------------------------------
// OR with a mask
//
// Python:
//     result = fastaudio.or_masked(buf, mask)
// ------------------------------------------------------------

static mp_obj_t fastaudio_or_masked(
    mp_obj_t buf_in,
    mp_obj_t mask_in
)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ
    );

    if ((bufinfo.len & 3) != 0) {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4")
        );
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t mask = mp_obj_get_int_truncated(mask_in);

    uint32_t result = 0;
    uint32_t i = 0;

    for (; i + 3 < count; i += 4) {
        result |= buf[i]     & mask;
        result |= buf[i + 1] & mask;
        result |= buf[i + 2] & mask;
        result |= buf[i + 3] & mask;
    }

    for (; i < count; i++) {
        result |= buf[i] & mask;
    }

    return mp_obj_new_int_from_uint(result);
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_or_masked_obj,
    fastaudio_or_masked
);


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
    mp_obj_t mask_in
)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ
    );

    if ((bufinfo.len & 3) != 0) {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4")
        );
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t mask = mp_obj_get_int_truncated(mask_in);

    uint32_t i = 0;

    for (; i + 3 < count; i += 4) {

        if (buf[i]     & mask) return mp_const_true;
        if (buf[i + 1] & mask) return mp_const_true;
        if (buf[i + 2] & mask) return mp_const_true;
        if (buf[i + 3] & mask) return mp_const_true;
    }

    for (; i < count; i++) {
        if (buf[i] & mask) {
            return mp_const_true;
        }
    }

    return mp_const_false;
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_any_bits_obj,
    fastaudio_any_bits
);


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
        MP_BUFFER_READ
    );

    if ((bufinfo.len & 3) != 0) {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4")
        );
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t result = 0xFFFFFFFF;
    uint32_t i = 0;

    for (; i + 3 < count; i += 4) {
        result &= buf[i];
        result &= buf[i + 1];
        result &= buf[i + 2];
        result &= buf[i + 3];
    }

    for (; i < count; i++) {
        result &= buf[i];
    }

    return mp_obj_new_int_from_uint(result);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_and32_obj,
    fastaudio_and32
);


// ------------------------------------------------------------
// How many samples contain any bit from the mask?
//
// Python:
//     n = fastaudio.count_bits(buf, mask)
// ------------------------------------------------------------

static mp_obj_t fastaudio_count_bits(
    mp_obj_t buf_in,
    mp_obj_t mask_in
)
{
    mp_buffer_info_t bufinfo;

    mp_get_buffer_raise(
        buf_in,
        &bufinfo,
        MP_BUFFER_READ
    );

    if ((bufinfo.len & 3) != 0) {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4")
        );
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    uint32_t count = bufinfo.len / sizeof(uint32_t);

    uint32_t mask = mp_obj_get_int_truncated(mask_in);

    uint32_t matches = 0;
    uint32_t i = 0;

    for (; i + 3 < count; i += 4) {
        if (buf[i]     & mask) matches++;
        if (buf[i + 1] & mask) matches++;
        if (buf[i + 2] & mask) matches++;
        if (buf[i + 3] & mask) matches++;
    }

    for (; i < count; i++) {
        if (buf[i] & mask) {
            matches++;
        }
    }

    return mp_obj_new_int_from_uint(matches);
}

static MP_DEFINE_CONST_FUN_OBJ_2(
    fastaudio_count_bits_obj,
    fastaudio_count_bits
);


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
        MP_BUFFER_READ
    );

    if ((bufinfo.len & 3) != 0) {
        mp_raise_ValueError(
            MP_ERROR_TEXT("buffer size must be multiple of 4")
        );
    }

    uint32_t count = bufinfo.len / sizeof(uint32_t);
    if (count == 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("buffer must not be empty"));
    }

    const uint32_t *buf = (const uint32_t *)bufinfo.buf;
    int64_t sum = 0;
    uint64_t sum_squares = 0;

    for (uint32_t i = 0; i < count; i++) {
        int32_t sample = (int32_t)((buf[i] >> 8) & 0xFFFFFF);
        if (sample & 0x800000) {
            sample -= 0x1000000;
        }

        sum += sample;
        sum_squares += (uint64_t)((int64_t)sample * sample);
    }

    double mean = (double)sum / count;
    double mean_square = (double)sum_squares / count;
    double variance = mean_square - mean * mean;

    if (variance <= 0.0) {
        return mp_obj_new_float(-INFINITY);
    }

    double rms = sqrt(variance);
    double dbfs = 20.0 * log10(rms / 8388608.0);
    return mp_obj_new_float(dbfs);
}

static MP_DEFINE_CONST_FUN_OBJ_1(
    fastaudio_rms_dbfs_obj,
    fastaudio_rms_dbfs
);


// ------------------------------------------------------------
// MicroPython module
// ------------------------------------------------------------

static const mp_rom_map_elem_t fastaudio_module_globals_table[] = {

    {
        MP_ROM_QSTR(MP_QSTR___name__),
        MP_ROM_QSTR(MP_QSTR_fastaudio)
    },

    {
        MP_ROM_QSTR(MP_QSTR_or32),
        MP_ROM_PTR(&fastaudio_or32_obj)
    },

    {
        MP_ROM_QSTR(MP_QSTR_or_masked),
        MP_ROM_PTR(&fastaudio_or_masked_obj)
    },

    {
        MP_ROM_QSTR(MP_QSTR_any_bits),
        MP_ROM_PTR(&fastaudio_any_bits_obj)
    },

    {
        MP_ROM_QSTR(MP_QSTR_and32),
        MP_ROM_PTR(&fastaudio_and32_obj)
    },

    {
        MP_ROM_QSTR(MP_QSTR_count_bits),
        MP_ROM_PTR(&fastaudio_count_bits_obj)
    },

    {
        MP_ROM_QSTR(MP_QSTR_rms_dbfs),
        MP_ROM_PTR(&fastaudio_rms_dbfs_obj)
    },
};

static MP_DEFINE_CONST_DICT(
    fastaudio_module_globals,
    fastaudio_module_globals_table
);


const mp_obj_module_t fastaudio_user_cmodule = {
    .base = {
        &mp_type_module
    },

    .globals = (mp_obj_dict_t *)&fastaudio_module_globals,
};


MP_REGISTER_MODULE(MP_QSTR_fastaudio, fastaudio_user_cmodule);
