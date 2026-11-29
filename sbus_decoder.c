/* S.Bus receiver decoder. Copyright (c) 2023 AndiArvy. */
#include "sbus_decoder.h"
#include <string.h>

enum { SBUS_START = 0x0f };

sbus_statusTypeDef sbus_signal_status = SBUS_SIGNAL_LOST;
uint16_t sbus_channels[SBUS_NUM_CHANNELS];

static bool valid_footer(uint8_t byte)
{
    return byte == 0U || (byte & 0xcfU) == 0x04U;
}

bool SBUS_Decode(SBUS_Frame *result, const uint8_t *data, size_t length)
{
    if (result == NULL || data == NULL || length != SBUS_FRAME_SIZE ||
        data[0] != SBUS_START || !valid_footer(data[24])) {
        return false;
    }

    const uint8_t *payload = data + 1;
    uint32_t bits = 0;
    unsigned available = 0;
    for (size_t ch = 0; ch < 16U; ++ch) {
        while (available < 11U) {
            bits |= (uint32_t)*payload++ << available;
            available += 8U;
        }
        result->channels[ch] = (uint16_t)(bits & 0x07ffU);
        bits >>= 11;
        available -= 11U;
    }

    uint8_t flags = data[23];
    result->channels[16] = flags & 1U;
    result->channels[17] = (flags >> 1) & 1U;
    result->signal_status = SBUS_SIGNAL_OK;
    if ((flags & 0x08U) != 0U) {
        result->signal_status = SBUS_SIGNAL_FAILSAFE;
    } else if ((flags & 0x04U) != 0U) {
        result->signal_status = SBUS_SIGNAL_LOST;
    }
    return true;
}

void sbus_decode(uint8_t sbus_data[SBUS_FRAME_SIZE])
{
    if (sbus_data == NULL) {
        return;
    }

    SBUS_Frame result;
    if (!SBUS_Decode(&result, sbus_data, SBUS_FRAME_SIZE)) {
        size_t offset = 1;
        while (offset < SBUS_FRAME_SIZE &&
               (sbus_data[offset] != SBUS_START || !valid_footer(sbus_data[offset - 1U]))) {
            ++offset;
        }
        if (offset == SBUS_FRAME_SIZE) {
            return;
        }

        uint8_t aligned[SBUS_FRAME_SIZE];
        memcpy(aligned, sbus_data + offset, SBUS_FRAME_SIZE - offset);
        memcpy(aligned + SBUS_FRAME_SIZE - offset, sbus_data, offset);
        if (!SBUS_Decode(&result, aligned, sizeof(aligned))) {
            return;
        }
    }

    memcpy(sbus_channels, result.channels, sizeof(sbus_channels));
    sbus_signal_status = result.signal_status;
}
