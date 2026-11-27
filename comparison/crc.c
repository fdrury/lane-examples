/* CRC-32 bit by bit (as crc.lane) over 10,000,000 bytes, byte i = i % 251. */
#include <stdio.h>
#include <stdint.h>
static uint32_t crc32_after(uint32_t crc, uint8_t byte) {
    uint32_t v = crc ^ byte;
    for (int i = 0; i < 8; i++) v = (v & 1) ? (v >> 1) ^ 0xedb88320u : v >> 1;
    return v;
}
int main(void) {
    uint32_t crc = 0xffffffffu;
    for (uint32_t i = 0; i < 10000000u; i++) crc = crc32_after(crc, (uint8_t)(i % 251));
    printf("%08X\n", ~crc);
    return 0;
}
