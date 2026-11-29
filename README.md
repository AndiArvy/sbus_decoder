# S.Bus UART Receiver Decoder

[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE) ![UART](https://img.shields.io/badge/STM32-UART-1769aa) [![Sponsor AndiArvy](https://img.shields.io/badge/GitHub%20Sponsors-AndiArvy-ea4aaa?logo=githubsponsors)](https://github.com/sponsors/AndiArvy)

Decode 16 analog channels, two digital channels, and the frame-lost and failsafe flags from a 25-byte S.Bus frame. The decoder is pure C and can run on a host or in STM32 firmware.

## Wiring and configuration

1. Compile `sbus_decoder.c` and add this directory to the include path.
2. Configure the receiver for S.Bus output. Connect its output to MCU RX with a shared ground and compatible signal levels.
3. Set the UART for 100000 baud, 8 data bits, even parity, and two stop bits. On STM32 HAL variants where parity occupies the highest bit of the configured word, use 9-bit word length to receive eight payload bits plus parity.
4. Standard S.Bus uses inverted logic. Enable RX inversion on an STM32 that supports it or use an external inverter. Some receivers provide a separate non-inverted signal. [Bolder Flight S.Bus implementation](https://github.com/bolderflight/sbus)
5. Align the UART stream to the `0x0F` header and collect all 25 bytes. If receiving arbitrary DMA chunks, retain incomplete packet bytes until a complete frame is available.

## Decode a complete frame

```c
#include "sbus_decoder.h"

static SBUS_Frame receiver;

bool SBUS_OnFrame(const uint8_t *bytes, size_t length)
{
    if (!SBUS_Decode(&receiver, bytes, length)) {
        return false;
    }
    return receiver.signal_status == SBUS_SIGNAL_OK;
}
```

| Result | Meaning |
| --- | --- |
| `channels[0..15]` | Raw analog values from 0 through 2047 |
| `channels[16..17]` | Digital values of 0 or 1 |
| `SBUS_SIGNAL_OK` | Neither status flag was set |
| `SBUS_SIGNAL_LOST` | The frame-lost flag was set |
| `SBUS_SIGNAL_FAILSAFE` | The failsafe flag was set and takes precedence |

`SBUS_Decode()` accepts a `0x00` footer and S.Bus2 footer values `0x04`, `0x14`, `0x24`, and `0x34`. It returns `true` for a structurally valid frame even when the flags indicate signal trouble. A wrong size, header, or footer leaves the result unchanged. Track elapsed time since the last valid frame to detect a silent receiver.

`sbus_decode()` updates `sbus_channels` and `sbus_signal_status`. It retains support for a complete frame with rotated buffer ordering. Pass an aligned frame to `SBUS_Decode()` when you can, because the same header and footer bit patterns can appear within packed channel data. Use `sbus_channels` in place of `CH` or enable the `SBUS_LEGACY_CH=1` macro for source compatibility.

If an interrupt writes the result while another context reads it, synchronize access or transfer ownership of the complete frame.

## Sponsorship and license

Support maintenance through [GitHub Sponsors](https://github.com/sponsors/AndiArvy). The source is available under the [MIT license](LICENSE).
