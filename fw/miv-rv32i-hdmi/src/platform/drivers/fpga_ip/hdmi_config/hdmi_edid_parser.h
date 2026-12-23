#ifndef HDMI_EDID_PARSER_H
#define HDMI_EDID_PARSER_H

#include <stdint.h>

/* Parse a 256-byte EDID (base block + first CTA extension) and print a
 * one-screen capability summary over UART. Reports:
 *   - 4K60 support (VIC 97 / VIC 107, or HF-VSDB Max_TMDS >= 594 MHz)
 *   - HDR10 support (CTA extended tag 0x06, EOTF bit 2 = SMPTE ST 2084)
 *   - YUV 4:2:0 support (CTA extended tag 0x0E or 0x0F)
 */
void edid_print_capabilities(const uint8_t *edid_256b);

#endif /* HDMI_EDID_PARSER_H */
