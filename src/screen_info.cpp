#include <Arduino.h>
#include <string.h>
#include "screen_info.h"

static uint8_t receive_state = 0;
static uint8_t receive_index = 0;
static uint8_t receive_buf[SCREEN_INFO_WIRE_SIZE];   // raw payload off the wire
static uint16_t receive_crc = 0;
static uint8_t receive_crc_index = 0;
static HardwareSerial *serial = nullptr;

const uint8_t *screen_info_last_frame() { return receive_buf; }

// --- link diagnostics -------------------------------------------------------
static uint32_t g_bytes = 0;   // total bytes pulled off the data UART
static uint32_t g_ok    = 0;   // CRC-valid frames
static uint32_t g_fail  = 0;   // frames whose CRC did not match
void screen_info_stats(uint32_t *bytes, uint32_t *ok, uint32_t *fail) {
    if (bytes) *bytes = g_bytes;
    if (ok)    *ok    = g_ok;
    if (fail)  *fail  = g_fail;
}

static uint16_t crc16(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFF;

    while (length--)
    {
        crc ^= (*data++) << 8;

        for (int i = 0; i < 8; i++)
        {
            if (crc & 0x8000)
                crc = (crc << 1) ^ 0x1021;
            else
                crc <<= 1;
        }
    }

    return crc;
}

static void receive_reset()
{
    receive_state = 0;
    receive_index = 0;
    receive_crc = 0;
    receive_crc_index = 0;
}

void screen_info_init(HardwareSerial &s)
{
    serial = &s;
}

void screen_info_send(const ScreenInfo *packet)
{
    const uint8_t header[2] = {0xAA, 0x55};

    uint16_t crc = crc16(
        (const uint8_t *)packet,
        sizeof(ScreenInfo));

    serial->write(header, sizeof(header));
    serial->write((const uint8_t *)packet, sizeof(ScreenInfo));
    serial->write((const uint8_t *)&crc, sizeof(crc));
}

bool screen_info_receive(ScreenInfo *out) 
{
    while (serial->available() > 0)
    {
        uint8_t b = serial->read();
        g_bytes++;

        switch (receive_state) {
            case 0: // wait for 0xAA
                if (b == 0xAA)
                    receive_state = 1;
                break;

            case 1: // wait for 0x55
                if (b == 0x55)
                    receive_state = 2;
                else
                    receive_state = 0;
                break;

            case 2: // reading payload (boat's fixed wire size, not sizeof struct)
                receive_buf[receive_index++] = b;

                if (receive_index >= SCREEN_INFO_WIRE_SIZE) {
                    receive_state = 3;
                    receive_crc_index = 0;
                    receive_crc = 0;
                }
                break;

            case 3: // reading CRC
                ((uint8_t *)&receive_crc)[receive_crc_index++] = b;

                if (receive_crc_index >= sizeof(uint16_t)) {
                    uint16_t calc = crc16(receive_buf, SCREEN_INFO_WIRE_SIZE);

                    if (calc == receive_crc) {
                        // Copy the bytes we share with the boat into the struct.
                        // (Our struct is 32B; the boat sends 35B. The leading
                        //  fields line up; trailing boat-only bytes are ignored.)
                        *out = ScreenInfo{};               // start from defaults
                        size_t n = sizeof(ScreenInfo);
                        if (n > SCREEN_INFO_WIRE_SIZE) n = SCREEN_INFO_WIRE_SIZE;
                        memcpy((void *)out, receive_buf, n);
                        g_ok++;
                        receive_reset();
                        return true;
                    }

                    // CRC fail → reset
                    g_fail++;
                    receive_reset();
                }
                break;
        }
    }

    return false;
}
