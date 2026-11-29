/* S.Bus receiver decoder. Copyright (c) 2023 AndiArvy. */
#ifndef INC_SBUS_DECODER_H_
#define INC_SBUS_DECODER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SBUS_FRAME_SIZE 25U
#define SBUS_NUM_CHANNELS 18U

typedef enum {
    SBUS_SIGNAL_OK,
    SBUS_SIGNAL_LOST,
    SBUS_SIGNAL_FAILSAFE
} sbus_statusTypeDef;

typedef struct {
    uint16_t channels[SBUS_NUM_CHANNELS]; /* Last two channels are digital. */
    sbus_statusTypeDef signal_status;
} SBUS_Frame;

/* Decode an aligned frame. The result stays unchanged if the frame is rejected. */
bool SBUS_Decode(SBUS_Frame *result, const uint8_t *data, size_t length);

/* Single-receiver compatibility API, including rotated 25-byte snapshots. */
extern sbus_statusTypeDef sbus_signal_status;
extern uint16_t sbus_channels[SBUS_NUM_CHANNELS];
void sbus_decode(uint8_t sbus_data[SBUS_FRAME_SIZE]);

#if defined(SBUS_LEGACY_CH)
#ifdef CH
#error "Enable only one legacy CH alias"
#endif
#define CH sbus_channels
#endif

#ifdef __cplusplus
}
#endif
#endif
