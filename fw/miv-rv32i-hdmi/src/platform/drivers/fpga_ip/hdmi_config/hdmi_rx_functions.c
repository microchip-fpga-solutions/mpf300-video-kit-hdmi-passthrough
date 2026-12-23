/*=================================================================================================
 * File Name       : hdmi_rx_functions.c
 * Description     : HDMI RX support functions: EDID handling (built-in tables, monitor EDID
 *                   copy / sanitise / patch, EDID menu, HPD toggle), InfoFrame read and decode,
 *                   debug register decode, and the AUX packet FIFO API.
 * Targeted device : Microchip PolarFire FPGA, Mi-V RV32 soft processor
 * Author          : India Solutions Team
 *=================================================================================================
 * COPYRIGHT 2026 BY MICROCHIP
 * THE INFORMATION CONTAINED IN THIS DOCUMENT IS SUBJECT TO LICENSING RESTRICTIONS
 * FROM MICROCHIP CORP.  IF YOU ARE NOT IN POSSESSION OF WRITTEN AUTHORIZATION FROM
 * MICROCHIP FOR USE OF THIS FILE, THEN THE FILE SHOULD BE IMMEDIATELY DESTROYED AND
 * NO BACK-UP OF THE FILE SHOULD BE MADE.
 *===============================================================================================*/
#include <stdio.h>
#include "drivers/CoreAXI4-Lite/AXI4-Lite.h"
#include "drivers/fpga_ip/CoreUARTapb/core_uart_apb.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_log.h"
#include "drivers/fpga_ip/hdmi_config/HDMI_GLOBALS.h"
#include "hdmi_types.h"

/* UART used for the console menu (defined in main.c). */
extern UART_instance_t g_uart;

/* Request a full HDMI reconfigure (re-sample DATA_RATE/SCRAM_STATUS, reprogram the
 * transceiver). Same flag the PLL/lock paths use; the main super-loop re-runs
 * hdmi_configuration() when it is set. Needed after an EDID change so the x40/x10
 * datarate multiplier is recomputed once the source has switched mode. */
extern uint8_t g_ext_irq;

/* Monitor (sink) EDID reader over the TX DDC (addr 0x50), defined in hdmi_tx.c.
 * No header declares it, so declare it here for reuse. Fills 256 bytes. */
extern void i2c_write_read_hdmi_tx_edid_0(uint8_t wr_len, uint8_t rd_len, uint8_t *edid);

/* TX DDC/I2C init (hdmi_tx.c). Idempotent I2C_init; needed before reading the sink
 * EDID at boot, since the scrambler path (which normally inits it) runs later. */
extern void HDMI_I2C_INIT(void);

/*-----------------------------------------------------------------------------
 * Built-in EDID tables (const). edid_default = menu option 2 (built-in default):
 * "MicrochipHDMI", base block + 1 CTA extension, both checksums valid (updated 2026-12-03).
 *---------------------------------------------------------------------------*/
static const uint8_t edid_default[256] = {
        0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x34, 0x70, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x39, 0x20, 0x78, 0x02, 0xee, 0x95, 0xa3, 0x54, 0x4c, 0x99, 0x26,
        0x0f, 0x50, 0x54, 0x23, 0x08, 0x00, 0xd1, 0xc0, 0x81, 0xc0, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x3a, 0x80, 0x18, 0x71, 0x38, 0x2d, 0x40, 0x58, 0x2c,
        0x45, 0x00, 0x40, 0x44, 0x21, 0x00, 0x00, 0x1e, 0x01, 0x1d, 0x00, 0x72, 0x51, 0xd0, 0x1e, 0x20,
        0x6e, 0x28, 0x55, 0x00, 0x80, 0xd8, 0x10, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0xfd, 0x00, 0x18,
        0x3c, 0x0f, 0x87, 0x3b, 0x00, 0x0a, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x00, 0x00, 0xfc,
        0x00, 0x4d, 0x69, 0x63, 0x72, 0x6f, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4d, 0x49, 0x01, 0x24,
        0x02, 0x03, 0x6f, 0xf0, 0x23, 0x0f, 0x7f, 0x07, 0x6e, 0x03, 0x0c, 0x00, 0x00, 0x00, 0x78, 0x3c,
        0x20, 0xc0, 0x04, 0x01, 0x4d, 0x00, 0x00, 0x67, 0xd8, 0x5d, 0xc4, 0x01, 0x78, 0x80, 0x07, 0xf8,
        0x0d, 0x3e, 0x13, 0x04, 0x21, 0x22, 0x1f, 0x10, 0x5d, 0x5e, 0x5f, 0x60, 0x61, 0x66, 0x16, 0x65,
        0x64, 0x63, 0x62, 0x20, 0x15, 0x06, 0x05, 0x14, 0x56, 0x5e, 0x5d, 0x5f, 0x60, 0x61, 0x04, 0x13,
        0x3e, 0x21, 0x22, 0x1f, 0x10, 0x66, 0x65, 0x64, 0x63, 0x62, 0x20, 0x19, 0x0a, 0x05, 0x14, 0xe6,
        0x06, 0x0f, 0x01, 0x60, 0x60, 0x12, 0xe3, 0x05, 0xc0, 0x00, 0xf1, 0x0f, 0x18, 0x30, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe2, 0x00, 0xca, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6a

#if 0
        0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x34, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x39, 0x20, 0x78, 0x02, 0xee, 0x95, 0xa3, 0x54, 0x4c, 0x99, 0x26,
        0x0f, 0x50, 0x54, 0x23, 0x08, 0x00, 0xd1, 0xc0, 0x81, 0xc0, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x3a, 0x80, 0x18, 0x71, 0x38, 0x2d, 0x40, 0x58, 0x2c,
        0x45, 0x00, 0x40, 0x44, 0x21, 0x00, 0x00, 0x1e, 0x01, 0x1d, 0x00, 0xe4, 0x57, 0xd0, 0x1e, 0x20,
        0xff, 0x28, 0x55, 0xc0, 0x40, 0x44, 0x21, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0xfd, 0x00, 0x18,
        0x3c, 0x0f, 0x87, 0x3b, 0x00, 0x0a, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x00, 0x00, 0xfc,
        0x00, 0x4d, 0x69, 0x63, 0x72, 0x6f, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4d, 0x49, 0x01, 0x20,
        0x02, 0x03, 0x6f, 0xf0, 0x23, 0x0f, 0x7f, 0x07, 0x6e, 0x03, 0x0c, 0x00, 0x00, 0x00, 0x78, 0x3c,
        0x20, 0xc0, 0x04, 0x00, 0x01, 0x00, 0x00, 0x67, 0xd8, 0x5d, 0xc4, 0x01, 0x78, 0x80, 0x07, 0xf8,
        0x0d, 0x3e, 0x13, 0x04, 0x21, 0x22, 0x1f, 0x10, 0x5d, 0x5e, 0x5f, 0x60, 0x61, 0x66, 0x16, 0x65,
        0x64, 0x63, 0x62, 0x20, 0x15, 0x06, 0x05, 0x14, 0x56, 0x5e, 0x5d, 0x5f, 0x60, 0x61, 0x04, 0x13,
        0x3e, 0x21, 0x22, 0x1f, 0x10, 0x66, 0x65, 0x64, 0x63, 0x62, 0x20, 0x19, 0x0a, 0x05, 0x14, 0xe6,
        0x06, 0x0f, 0x01, 0x60, 0x60, 0x12, 0xe3, 0x05, 0xc0, 0x00, 0xf1, 0x0f, 0x18, 0x30, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe2, 0x00, 0xea, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x97
#endif
        #if 0
                0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x37, 0x18, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
                0x04, 0x19, 0x01, 0x03, 0x80, 0x73, 0x41, 0x78, 0x0A, 0xCF, 0x74, 0xA3, 0x57, 0x4C, 0xB0, 0x23,
                0x09, 0x48, 0x4C, 0x21, 0x08, 0x00, 0x81, 0x80, 0x45, 0x40, 0x61, 0x40, 0x95, 0x00, 0x01, 0x01,
                0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x08, 0xE8, 0x00, 0x30, 0xF2, 0x70, 0x5A, 0x80, 0xB0, 0x58,
                0x8A, 0x00, 0x50, 0x1D, 0x74, 0x00, 0x00, 0x1E, 0x02, 0x3A, 0x80, 0x18, 0x71, 0x38, 0x2D, 0x40,
                0x58, 0x2C, 0x45, 0x00, 0x50, 0x1D, 0x74, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x4D,
                0x58, 0x58, 0x2D, 0x4D, 0x2D, 0x33, 0x2D, 0x48, 0x0A, 0x20, 0x20, 0x20, 0x00, 0x00, 0x00, 0xFD,
                0x00, 0x18, 0x4B, 0x0F, 0x87, 0x3C, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x01, 0xAA,
                0x02, 0x03, 0x40, 0xF2, 0x51, 0x61, 0x60, 0x65, 0x66, 0x01, 0x03, 0x04, 0x05, 0x07, 0x10, 0x12,
                0x13, 0x14, 0x16, 0x1F, 0x20, 0x22, 0x23, 0x09, 0x07, 0x07, 0x83, 0x01, 0x00, 0x00, 0xE3, 0x05,
                0xC0, 0x00, 0x6E, 0x03, 0x0C, 0x00, 0x10, 0x00, 0x38, 0x3C, 0x20, 0x80, 0x80, 0x01, 0x02, 0x03,
                0x04, 0xE2, 0x0F, 0x0F, 0x67, 0xD8, 0x5D, 0xC4, 0x01, 0x78, 0x80, 0x03, 0xE3, 0x06, 0x05, 0x01,
                0x8C, 0x0A, 0xD0, 0x8A, 0x20, 0xE0, 0x2D, 0x10, 0x10, 0x3E, 0x96, 0x00, 0xC4, 0x8E, 0x21, 0x00,
                0x00, 0x18, 0x8C, 0x0A, 0xD0, 0x90, 0x20, 0x40, 0x31, 0x20, 0x0C, 0x40, 0x55, 0x00, 0xC4, 0x8E,
                0x21, 0x00, 0x00, 0x18, 0x01, 0x1D, 0x00, 0xBC, 0x52, 0xD0, 0x1E, 0x20, 0xB8, 0x28, 0x55, 0x40,
                0xC4, 0x8E, 0x21, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x8D
#endif
                #if 0
        0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x34, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x3e, 0x22, 0x78, 0x07, 0xee, 0x95, 0xa3, 0x54, 0x4c, 0x99, 0x26,
        0x0f, 0x50, 0x54, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x3a, 0x80, 0x18, 0x71, 0x38, 0x2d, 0x40, 0x58, 0x2c,
        0x45, 0x00, 0x40, 0x44, 0x21, 0x00, 0x00, 0x1e, 0x01, 0x1d, 0x00, 0x72, 0x51, 0xd0, 0x1e, 0x20,
        0x6e, 0x28, 0x55, 0x00, 0x80, 0xd8, 0x10, 0x00, 0x00, 0x1e, 0x01, 0x1d, 0x00, 0xbc, 0x52, 0xd0,
        0x1e, 0x20, 0xb8, 0x28, 0x55, 0x40, 0x80, 0xd8, 0x10, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0xfc,
        0x00, 0x4d, 0x69, 0x63, 0x72, 0x6f, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4d, 0x49, 0x01, 0xca,
        0x02, 0x03, 0x6b, 0x70, 0x23, 0x0f, 0x7f, 0x07, 0x67, 0x03, 0x0c, 0x00, 0x00, 0x00, 0x70, 0x77,
        0x67, 0xd8, 0x5d, 0xc4, 0x01, 0x78, 0x80, 0x07, 0xf8, 0x0d, 0x3e, 0x13, 0x04, 0x21, 0x22, 0x1f,
        0x10, 0x5d, 0x5e, 0x5f, 0x60, 0x61, 0x66, 0x16, 0x65, 0x64, 0x63, 0x62, 0x20, 0x15, 0x06, 0x05,
        0x27, 0x56, 0x5e, 0x5d, 0x5f, 0x60, 0x61, 0x04, 0x13, 0x3e, 0x21, 0x22, 0x1f, 0x10, 0x66, 0x65,
        0x64, 0x63, 0x62, 0x20, 0x19, 0x0a, 0x05, 0x14, 0xe6, 0x06, 0x0f, 0x01, 0x60, 0x60, 0x12, 0xe3,
        0x05, 0xc0, 0x00, 0xe5, 0x0e, 0x60, 0x61, 0x65, 0x66, 0xf1, 0x0f, 0x18, 0x30, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0e
#endif
};

/* 4K60 EDID (256 bytes, base + 1 CTA extension). Full feature set kept (incl. HF-VSDB
 * for 4K60 RGB / SCDC). Product name = "MicrochipHDMI"; both block checksums valid. */
static const uint8_t edid_4k60[256] = {
        0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x34, 0x70, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x73, 0x41, 0x78, 0x0A, 0xCF, 0x74, 0xA3, 0x57, 0x4C, 0xB0, 0x23,
        0x09, 0x48, 0x4C, 0x21, 0x08, 0x00, 0x81, 0x80, 0x45, 0x40, 0x61, 0x40, 0x95, 0x00, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x08, 0xE8, 0x00, 0x30, 0xF2, 0x70, 0x5A, 0x80, 0xB0, 0x58,
        0x8A, 0x00, 0x50, 0x1D, 0x74, 0x00, 0x00, 0x1E, 0x02, 0x3A, 0x80, 0x18, 0x71, 0x38, 0x2D, 0x40,
        0x58, 0x2C, 0x45, 0x00, 0x50, 0x1D, 0x74, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x4D,
        0x69, 0x63, 0x72, 0x6F, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4D, 0x49, 0x00, 0x00, 0x00, 0xFD,
        0x00, 0x18, 0x4B, 0x0F, 0x87, 0x3C, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x01, 0x43,
        0x02, 0x03, 0x40, 0xF2, 0x51, 0x61, 0x60, 0x65, 0x66, 0x01, 0x03, 0x04, 0x05, 0x07, 0x10, 0x12,
        0x13, 0x14, 0x16, 0x1F, 0x20, 0x22, 0x23, 0x09, 0x07, 0x07, 0x83, 0x01, 0x00, 0x00, 0xE3, 0x05,
        0xC0, 0x00, 0x6E, 0x03, 0x0C, 0x00, 0x10, 0x00, 0x38, 0x3C, 0x20, 0x80, 0x80, 0x01, 0x02, 0x03,
        0x04, 0xE2, 0x0F, 0x0F, 0x67, 0xD8, 0x5D, 0xC4, 0x01, 0x78, 0x80, 0x03, 0xE3, 0x06, 0x05, 0x01,
        0x8C, 0x0A, 0xD0, 0x8A, 0x20, 0xE0, 0x2D, 0x10, 0x10, 0x3E, 0x96, 0x00, 0xC4, 0x8E, 0x21, 0x00,
        0x00, 0x18, 0x8C, 0x0A, 0xD0, 0x90, 0x20, 0x40, 0x31, 0x20, 0x0C, 0x40, 0x55, 0x00, 0xC4, 0x8E,
        0x21, 0x00, 0x00, 0x18, 0x01, 0x1D, 0x00, 0xBC, 0x52, 0xD0, 0x1E, 0x20, 0xB8, 0x28, 0x55, 0x40,
        0xC4, 0x8E, 0x21, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x8D
};

/* Built-in 4K30 and FHD60 EDIDs (menu options 4 and 5). An all-zero table is treated as
 * not configured and is not applied by the menu. */
static const uint8_t edid_4k30[256]  = {
        0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x34, 0x70, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x73, 0x41, 0x78, 0x0A, 0xCF, 0x74, 0xA3, 0x57, 0x4C, 0xB0, 0x23,
        0x09, 0x48, 0x4C, 0x21, 0x08, 0x00, 0x81, 0x80, 0x45, 0x40, 0x61, 0x40, 0x95, 0x00, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x04, 0x74, 0x00, 0x30, 0xF2, 0x70, 0x5A, 0x80, 0xB0, 0x58,
        0x8A, 0x00, 0x50, 0x1D, 0x74, 0x00, 0x00, 0x1E, 0x02, 0x3A, 0x80, 0x18, 0x71, 0x38, 0x2D, 0x40,
        0x58, 0x2C, 0x45, 0x00, 0x50, 0x1D, 0x74, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x4D,
        0x69, 0x63, 0x72, 0x6F, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4D, 0x49, 0x00, 0x00, 0x00, 0xFD,
        0x00, 0x16, 0x3E, 0x0E, 0x50, 0x1E, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x01, 0x20,
        0x02, 0x03, 0x23, 0xF2, 0x4B, 0x01, 0x03, 0x04, 0x05, 0x10, 0x12, 0x13, 0x14, 0x1F, 0x20, 0x22,
        0x23, 0x09, 0x07, 0x07, 0x6E, 0x03, 0x0C, 0x00, 0x10, 0x00, 0x08, 0x3C, 0x20, 0x80, 0x80, 0x01,
        0x02, 0x03, 0x04, 0x8C, 0x0A, 0xD0, 0x8A, 0x20, 0xE0, 0x2D, 0x10, 0x10, 0x3E, 0x96, 0x00, 0xC4,
        0x8E, 0x21, 0x00, 0x00, 0x18, 0x8C, 0x0A, 0xD0, 0x90, 0x20, 0x40, 0x31, 0x20, 0x0C, 0x40, 0x55,
        0x00, 0xC4, 0x8E, 0x21, 0x00, 0x00, 0x18, 0x01, 0x1D, 0x00, 0xBC, 0x52, 0xD0, 0x1E, 0x20, 0xB8,
        0x28, 0x55, 0x40, 0xC4, 0x8E, 0x21, 0x00, 0x00, 0x1E, 0x01, 0x1D, 0x80, 0xD0, 0x72, 0x1C, 0x16,
        0x20, 0x10, 0x2C, 0x25, 0x80, 0xC4, 0x8E, 0x21, 0x00, 0x00, 0x9E, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xDC
};
static const uint8_t edid_fhd60[256] = {
        0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x34, 0x70, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x73, 0x41, 0x78, 0x0A, 0xCF, 0x74, 0xA3, 0x57, 0x4C, 0xB0, 0x23,
        0x09, 0x48, 0x4C, 0x21, 0x08, 0x00, 0x81, 0x80, 0x95, 0x00, 0x90, 0x40, 0x81, 0x00, 0xB3, 0x00,
        0xA9, 0x40, 0xD1, 0x00, 0x81, 0x40, 0x02, 0x3A, 0x80, 0x18, 0x71, 0x38, 0x2D, 0x40, 0x58, 0x2C,
        0x45, 0x00, 0x10, 0x09, 0x00, 0x00, 0x00, 0x1E, 0x01, 0x1D, 0x80, 0x18, 0x71, 0x1C, 0x16, 0x20,
        0x58, 0x2C, 0x25, 0x00, 0xC4, 0x8E, 0x21, 0x00, 0x00, 0x9E, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x4D,
        0x69, 0x63, 0x72, 0x6F, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4D, 0x49, 0x00, 0x00, 0x00, 0xFD,
        0x00, 0x16, 0x3E, 0x0E, 0x50, 0x10, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x01, 0xE7,
        0x02, 0x03, 0x17, 0x72, 0x48, 0x02, 0x04, 0x85, 0x90, 0x11, 0x13, 0x14, 0x1F, 0x23, 0x09, 0x07,
        0x07, 0x65, 0x03, 0x0C, 0x00, 0x10, 0x00, 0x8C, 0x0A, 0xD0, 0x8A, 0x20, 0xE0, 0x2D, 0x10, 0x10,
        0x3E, 0x96, 0x00, 0x13, 0x8E, 0x21, 0x00, 0x00, 0x18, 0x8C, 0x0A, 0xD0, 0x90, 0x20, 0x40, 0x31,
        0x20, 0x0C, 0x40, 0x55, 0x00, 0x13, 0x8E, 0x21, 0x00, 0x00, 0x18, 0x01, 0x1D, 0x80, 0x18, 0x71,
        0x1C, 0x16, 0x20, 0x58, 0x2C, 0x25, 0x00, 0xC4, 0x8E, 0x21, 0x00, 0x00, 0x9E, 0x01, 0x1D, 0x00,
        0x72, 0x51, 0xD0, 0x1E, 0x20, 0x6E, 0x28, 0x55, 0x00, 0xC4, 0x8E, 0x21, 0x00, 0x00, 0x1E, 0x01,
        0x1D, 0x80, 0xD0, 0x72, 0x1C, 0x16, 0x20, 0x10, 0x2C, 0x25, 0x80, 0xC4, 0x8E, 0x21, 0x00, 0x00,
        0x9E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2B
};

/* 4K60 + YCbCr 4:2:0 EDID = menu option 7 (the EDID of the HDMI TX 5.9 test set-up).
 * "MicrochipHDMI", base block + 1 CTA extension, both checksums valid. The CTA block has a
 * YCbCr 4:2:0 Video Data Block (VIC 96/97/101/102 = 2160p50/60, 4:2:0 only) and a 4:2:0
 * Capability Map, for testing the TX 4:2:0 path. */
static const uint8_t edid_y420[256] = {
        0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x34, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x01, 0x24, 0x01, 0x03, 0x80, 0x3e, 0x22, 0x78, 0x07, 0xee, 0x95, 0xa3, 0x54, 0x4c, 0x99, 0x26,
        0x0f, 0x50, 0x54, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x3a, 0x80, 0x18, 0x71, 0x38, 0x2d, 0x40, 0x58, 0x2c,
        0x45, 0x00, 0x40, 0x44, 0x21, 0x00, 0x00, 0x1e, 0x01, 0x1d, 0x00, 0x72, 0x51, 0xd0, 0x1e, 0x20,
        0x6e, 0x28, 0x55, 0x00, 0x80, 0xd8, 0x10, 0x00, 0x00, 0x1e, 0x01, 0x1d, 0x00, 0xbc, 0x52, 0xd0,
        0x1e, 0x20, 0xb8, 0x28, 0x55, 0x40, 0x80, 0xd8, 0x10, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0xfc,
        0x00, 0x4d, 0x69, 0x63, 0x72, 0x6f, 0x63, 0x68, 0x69, 0x70, 0x48, 0x44, 0x4d, 0x49, 0x01, 0xca,
        0x02, 0x03, 0x73, 0x70, 0x23, 0x0f, 0x7f, 0x07, 0x67, 0x03, 0x0c, 0x00, 0x00, 0x00, 0x78, 0x77,
        0x67, 0xd8, 0x5d, 0xc4, 0x01, 0x78, 0x80, 0x07, 0xfc, 0x0d, 0x3e, 0x13, 0x04, 0x21, 0x22, 0x1f,
        0x10, 0x5d, 0x5e, 0x5f, 0x60, 0x61, 0x66, 0x16, 0x65, 0x64, 0x63, 0x62, 0x20, 0x15, 0x06, 0x05,
        0x14, 0x3c, 0x24, 0x26, 0x3d, 0x5a, 0x5e, 0x5d, 0x5f, 0x60, 0x61, 0x04, 0x13, 0x3e, 0x21, 0x22,
        0x1f, 0x10, 0x66, 0x65, 0x64, 0x63, 0x62, 0x20, 0x19, 0x0a, 0x05, 0x14, 0x3c, 0x24, 0x26, 0x3d,
        0xe6, 0x06, 0x0f, 0x01, 0x60, 0x60, 0x12, 0xe3, 0x05, 0xc0, 0x00, 0xe5, 0x0e, 0x60, 0x61, 0x65,
        0x66, 0xf1, 0x0f, 0x18, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x83
};

/* Shared scratch buffer for the option-1 monitor read (single 256 B, file scope). */
static uint8_t edid_scratch[256];

/* 1 = the RX is currently presenting the connected monitor's own EDID (loaded at boot or
 * on connect). Lets hpd_detection() skip a redundant reload, which would toggle HPD and
 * force the source to drop and relink. */
uint8_t g_edid_from_monitor = 0;

/*-----------------------------------------------------------------------------
 * BOOT_EDID_OPTION : EDID presented to the source at power-up (build-time setting).
 *   1 = connected monitor's EDID, patched for this RX (patch_edid_for_rx()) - default
 *   2 = built-in default EDID   (same table as console option 2)
 *   3 = built-in 4K60 EDID      (console option 3)
 *   4 = built-in 4K30 EDID      (console option 4)
 *   5 = built-in FHD60 EDID     (console option 5)
 *   6 = connected monitor's EDID, raw / unmodified (console option 6)
 * For 1 and 6 the built-in 4K60 EDID is presented when no monitor EDID can be read.
 * The console menu (keys 1-7) still changes the EDID at run time until the next power-up.
 *---------------------------------------------------------------------------*/
#ifndef BOOT_EDID_OPTION
#define BOOT_EDID_OPTION  1
#endif
#if (BOOT_EDID_OPTION < 1) || (BOOT_EDID_OPTION > 6)
#error "BOOT_EDID_OPTION must be 1..6"
#endif
/* Boot line of the console EDID menu (print_edid_menu()) */
#if   (BOOT_EDID_OPTION == 1)
#define BOOT_EDID_MENU_TEXT "  Boot EDID (BOOT_EDID_OPTION 1): monitor's EDID, patched for this RX\r\n"
#elif (BOOT_EDID_OPTION == 2)
#define BOOT_EDID_MENU_TEXT "  Boot EDID (BOOT_EDID_OPTION 2): built-in default EDID\r\n"
#elif (BOOT_EDID_OPTION == 3)
#define BOOT_EDID_MENU_TEXT "  Boot EDID (BOOT_EDID_OPTION 3): built-in 4K60 EDID\r\n"
#elif (BOOT_EDID_OPTION == 4)
#define BOOT_EDID_MENU_TEXT "  Boot EDID (BOOT_EDID_OPTION 4): built-in 4K30 EDID\r\n"
#elif (BOOT_EDID_OPTION == 5)
#define BOOT_EDID_MENU_TEXT "  Boot EDID (BOOT_EDID_OPTION 5): built-in FHD60 EDID\r\n"
#else
#define BOOT_EDID_MENU_TEXT "  Boot EDID (BOOT_EDID_OPTION 6): monitor's EDID, raw / unmodified\r\n"
#endif

/*-----------------------------------------------------------------------------
 * write_edid : present the given 256-byte EDID to the source.
 *   HPD low -> per-byte (ADDR, DATA, WEN pulse) write of all 256 bytes -> HPD high.
 * The HPD toggle makes the source re-read the new EDID.
 *---------------------------------------------------------------------------*/
/* Busy-wait ~200 ms @ 50 MHz PCLK. The counter is volatile so the compiler cannot
 * optimise the empty loop away. HDMI sources need HPD held low >=100 ms to treat it
 * as a hot-plug and re-read the EDID; we use ~200 ms for margin. One-shot per menu
 * press, so the coarse busy-wait is acceptable (no systick timebase is configured). */
static void edid_hpd_low_delay(void)
{
    volatile uint32_t n;
    /* ~200 ms: 50 MHz * 0.2 s = 10,000,000 cycles; assume ~4 cycles/iteration. */
    for (n = 0; n < 2500000u; ++n) { /* spin */ }
}

/**
 * Writes a 256-byte EDID to the RX EDID RAM: HPD low and SCDC reset, hold, write, HPD high,
 * SCDC reset released, then RX reset and a reconfiguration request.
 * The SCDC reset is held for the whole HPD-low time and released only after HPD is high
 * again: an SCDC write the source still makes for its old link while HPD is low (e.g.
 * TMDS_Config = scrambled) is discarded. A source writes SCDC for the new link only after it
 * has re-read the EDID, i.e. well after HPD high.
 */
void write_edid(const uint8_t *table)
{
    axi4litewrite(HPD_CONTROL, 0x00);                 // HPD low (de-assert to source)
    axi4litewrite(SCDC_RST_REG, 0x01);                // SCDC registers held in reset
    edid_hpd_low_delay();
    for (uint32_t i = 0; i < 256; ++i) {
        axi4litewrite(EDID_ADDR, i);                  // byte address
        axi4litewrite(EDID_DATA, table[i]);           // byte data
        axi4litewrite(EDID_WEN, 0x01);                // write-enable pulse
        axi4litewrite(EDID_WEN, 0x00);
    }                           // hold HPD low >=100 ms so the source re-reads
    axi4litewrite(HPD_CONTROL, 0x01);                 // HPD high (assert -> source re-reads)
    axi4litewrite(SCDC_RST_REG, 0x00);                // SCDC released after HPD high

    axi4litewrite(HDMI_RX_RESET, 0x1);
    /* The source will now re-read the EDID and may switch mode (e.g. 4K60 -> 4K30,
     * which also drops scrambling). Request a reconfigure so hdmi_configuration()
     * re-samples DATA_RATE + SCRAM_STATUS and recomputes the x40/x10 multiplier;
     * otherwise a stale SCRAM_STATUS=1 keeps x40 against the new lower rate. */
    g_ext_irq = 1;
}

/* True only if the block has the EDID header signature 00 FF FF FF FF FF FF 00
 * and a valid base-block checksum (sum of bytes 0..127 == 0 mod 256). */
static int edid_block_valid(const uint8_t *e)
{
    static const uint8_t magic[8] = {0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00};
    uint32_t sum = 0;
    for (int i = 0; i < 8; i++) { if (e[i] != magic[i]) return 0; }
    for (int i = 0; i < 128; i++) { sum += e[i]; }
    return ((sum & 0xFF) == 0);
}

/* True if the table is all-zero (an unfilled placeholder). */
static int edid_is_placeholder(const uint8_t *e)
{
    for (int i = 0; i < 256; i++) { if (e[i] != 0) return 0; }
    return 1;
}

/*=============================================================================
 * EDID sanitizer (menu option 1): copy the monitor's EDID but strip features
 * our RX->TX pipeline does not support, cap resolution at 2160p60, and force
 * the monitor-name descriptor to "MicrochipHDMI". Operates in place on a
 * 256-byte buffer. Returns 1 if the result is good to present, 0 to fall back
 * to the default EDID.
 *
 * What it does:
 *   - validates header + base checksum,
 *   - overwrites the base-block 0xFC (Monitor Name) descriptor to MicrochipHDMI,
 *   - rebuilds the CTA extension keeping only an ALLOWLIST of data blocks
 *     (Audio SAD, HDMI-1.4 VSDB, filtered SVD/VIC, Video Capability) and drops
 *     everything else (HF-VSDB=FRL/VRR, HDR, BT.2020, Y420, format-pref, ...),
 *   - filters the SVD VIC list to a supported set (ceiling = 2160p60); keeps
 *     the native/first VIC if filtering would otherwise empty the list,
 *   - recomputes both 128-byte block checksums.
 * EDID has no ECC/parity; the per-block checksum is the only integrity field.
 *===========================================================================*/

/* CTA VIC allowlist, ceiling 2160p60. Anything not listed (DCI 4096, 8K, etc.)
 * is dropped -> a monitor above 4K60 is truncated to 4K60; an FHD-only monitor
 * keeps only its FHD/HD modes (intersection, never injects modes). */
static const uint8_t g_supported_vics[] = {
    1,                                  /* VGA 640x480 */
    2, 3, 4,                            /* 480p, 720p60 */
    5, 20,                             /* 1080i60/50 */
    16, 17, 18, 19,                    /* 1080p60, 576, 720p50 */
    31, 32, 33, 34,                    /* 1080p50/24/25/30 */
    93, 94, 95,                        /* 2160p24/25/30 */
    96, 97                             /* 2160p50/60  (ceiling) */
};

/**
 * Returns 1 if the VIC is one of the video formats supported by this design.
 */
static int vic_supported(uint8_t v)
{
    for (unsigned i = 0; i < sizeof(g_supported_vics); i++) {
        if (g_supported_vics[i] == v) { return 1; }
    }
    return 0;
}

/* Overwrite the base-block Monitor Name (0xFC) descriptor text to "MicrochipHDMI". */
static void edid_force_name(uint8_t *e)
{
    static const char nm[] = "MicrochipHDMI";   /* 13 chars -> fills the descriptor exactly */
    int d;
    /* Overwrite EVERY 0xFC (Monitor Name) descriptor - some EDIDs carry more than
     * one, and leaving a stale name in a second descriptor is ambiguous to the source. */
    for (d = 0; d < 4; d++) {
        int off = 0x36 + d * 18;
        if (e[off]==0x00 && e[off+1]==0x00 && e[off+2]==0x00 && e[off+3]==0xFC) {
            for (int i = 0; i < 13; i++) {
                e[off + 5 + i] = (uint8_t)(nm[i] ? nm[i] : 0x20);
            }
        }
    }
    /* No 0xFC descriptor present: leave as-is (rare for a real monitor). */
}

/* Overwrite the base-block Vendor/Product ID (bytes 8..17) to a fixed Microchip
 * identity: Manufacturer "MCP", Model 1, Serial 1, week 1 of 2026. */
static void edid_force_id(uint8_t *e)
{
    /* Manufacturer "MCP" = (M<<10)|(C<<5)|P, A=1..Z=26, stored big-endian. */
    e[8]  = 0x34;  e[9]  = 0x70;                    /* "MCP" */
    e[10] = 0x01;  e[11] = 0x00;                    /* product code 1 (LE16) */
    e[12] = 0x01;  e[13] = 0x00; e[14] = 0x00; e[15] = 0x00; /* serial 1 (LE32) */
    e[16] = 0x01;                                   /* week of manufacture = 1 */
    e[17] = (uint8_t)(2026 - 1990);                 /* year = 2026 -> 0x24 */
}

/**
 * Returns the checksum byte (byte 127) for a 128-byte EDID block.
 */
static uint8_t edid_checksum(const uint8_t *block /*127 bytes*/)
{
    uint32_t sum = 0;
    for (int i = 0; i < 127; i++) { sum += block[i]; }
    return (uint8_t)((256u - (sum & 0xFF)) & 0xFF);
}

/**
 * Menu option 1: rewrites a monitor EDID in place (vendor ID and name, supported VICs only, no
 * HDMI Forum VSDB or HDR blocks). Returns 1 if the EDID was valid.
 */
static int sanitize_edid(uint8_t *e)
{
    if (!edid_block_valid(e)) { return 0; }        /* header + base checksum */

    edid_force_id(e);                              /* vendor/product ID -> MCP/1/1/2026 */
    edid_force_name(e);                            /* vendor/monitor name -> MicrochipHDMI */

    /* Only rebuild the CTA extension if there is exactly one and it is CTA (0x02).
     * Compacted IN PLACE in e[128..255] - no scratch buffer. The write cursor di
     * never overtakes the read cursor si (we only drop/shrink blocks), so reads
     * always stay ahead of writes. */
    if (e[126] >= 1 && e[128] == 0x02) {
        uint8_t *x = &e[128];                      /* extension base */
        /* CTA header: x[0]=tag(0x02) x[1]=rev x[2]=DTD offset x[3]=flags.
         * The data-block collection runs [4 .. x[2]). x[3] (flags) is left as-is. */
        uint8_t old_dtd = x[2];                    /* CTA DTD offset (from ext base) */
        int si = 4, di = 4, new_dtd;               /* x[0..3] header kept as-is */

        /* Walk the data-block collection [4 .. old_dtd), compacting in place. */
        while (old_dtd >= 4 && si < old_dtd) {
            uint8_t hdr = x[si];
            uint8_t tag = hdr >> 5;
            uint8_t len = hdr & 0x1F;              /* payload length (excl. header byte) */
            int keep = 0;

            if (si + 1 + len > old_dtd) { break; } /* malformed - stop */

            switch (tag) {
            case 1: keep = 1; break;               /* Audio SAD */
            case 2:                                 /* SVD/VIC: filter to supported set */
                {
                    int kn = 0;                    /* kept VIC count */
                    /* write header placeholder at di, fill VICs after it */
                    for (int i = 0; i < len; i++) {
                        if (vic_supported(x[si+1+i] & 0x7F)) { x[di+1+kn] = x[si+1+i]; kn++; }
                    }
                    if (kn == 0 && len > 0) { x[di+1] = x[si+1]; kn = 1; } /* empty-guard */
                    if (kn > 0) { x[di] = (uint8_t)((2 << 5) | (kn & 0x1F)); di += 1 + kn; }
                    si += 1 + len;
                    continue;                      /* SVD handled */
                }
            case 3:                                 /* Vendor-specific: HDMI-1.4 LLC only */
                if (len >= 3 && x[si+1]==0x03 && x[si+2]==0x0C && x[si+3]==0x00) { keep = 1; }
                break;                              /* drop C4 5D D8 (HF-VSDB = FRL/VRR) */
            case 7:                                 /* Extended: Video Capability only */
                if (len >= 1 && x[si+1]==0x00) { keep = 1; }
                break;                              /* drop ext5/6/13/14/15 (BT2020/HDR/pref/Y420) */
            default: keep = 0; break;
            }

            if (keep) {
                if (di != si) {                    /* shift block down into place */
                    for (int i = 0; i < 1 + len; i++) { x[di+i] = x[si+i]; }
                }
                di += 1 + len;
            }
            si += 1 + len;
        }

        /* Append the extension's own DTDs (old_dtd .. 126) unchanged after the blocks. */
        new_dtd = di;
        if (old_dtd >= 4) {
            for (si = old_dtd; si < 127 && di < 127; si++) { x[di++] = x[si]; }
        }
        while (di < 127) { x[di++] = 0; }          /* zero pad */
        x[2] = (new_dtd >= 4 && old_dtd >= 4) ? (uint8_t)new_dtd : 0; /* new DTD offset (x[3]=flags kept) */

        x[127] = edid_checksum(x);                 /* fresh extension checksum */
    }

    /* Refresh base-block checksum (name edit changed it). */
    e[127] = edid_checksum(&e[0]);
    return 1;
}

/* Monitor EDID -> RX: remove only what this RX cannot handle, keep everything else:
 *  - HF-VSDB (OUI C4-5D-D8): clear LTE_340Mcsc_scramble (byte 6 bit 3) - else the source
 *    scrambles below 340 MHz (SCDC 0x20 = 0x01), which the RX does not detect as scrambled;
 *    clear Max_FRL_Rate (byte 7 bits 7:4) - no HDMI 2.1 FRL.
 *  - EEODB (ext tag 0x78): override count -> 1 (the RX EDID RAM holds 1 extension only).
 * Returns the number of fields changed (0 = nothing to patch). */
static int patch_edid_for_rx(uint8_t *e)
{
    uint8_t *x = &e[128];
    int i = 4, n = 0;
    if (e[126] < 1 || x[0] != 0x02) { return 0; }
    while (i < x[2] && i < 127) {
        uint8_t tag = x[i] >> 5, len = x[i] & 0x1F;
        if (tag == 3 && len >= 7 && x[i+1] == 0xD8 && x[i+2] == 0x5D && x[i+3] == 0xC4) {
            if (x[i+6] & 0x08)      { x[i+6] &= 0xF7; n++; }
            if (x[i+7] & 0xF0)      { x[i+7] &= 0x0F; n++; }
        }
        if (tag == 7 && len >= 2 && x[i+1] == 0x78 && x[i+2] != 1) { x[i+2] = 1; n++; }
        i += 1 + len;
    }
    if (n) { x[127] = edid_checksum(x); }
    return n;
}

/* Boot-time EDID load, selected by BOOT_EDID_OPTION (see top of file).
 * 2-5: the built-in table is presented once; later calls (monitor re-connect from
 *      hpd_detection()) leave the EDID unchanged, so they do not toggle HPD again.
 * 1/6: the connected monitor's EDID is presented (1 = patched for this RX, see
 *      patch_edid_for_rx(); 6 = raw). If no monitor is present or its EDID cannot be read,
 *      the built-in 4K60 EDID is presented, so that the RX always presents a valid EDID. */
void edid_load_functions()
{
    int attempt;
    int got_valid = 0;

    HDMI_I2C_INIT();   /* ensure TX DDC is ready - scrambler path hasn't run yet at boot */

#if (BOOT_EDID_OPTION >= 2) && (BOOT_EDID_OPTION <= 5)
    (void)attempt; (void)got_valid;
    {
        static uint8_t s_boot_table_done = 0;
        const uint8_t *table;
        const char    *name;
        if (s_boot_table_done != 0u) { return; }   /* already presented: keep it */
        s_boot_table_done = 1u;
#if   (BOOT_EDID_OPTION == 2)
        table = edid_default; name = "built-in default";
#elif (BOOT_EDID_OPTION == 3)
        table = edid_4k60;    name = "built-in 4K60";
#elif (BOOT_EDID_OPTION == 4)
        table = edid_4k30;    name = "built-in 4K30";
#else
        table = edid_fhd60;   name = "built-in FHD60";
#endif
        if (edid_is_placeholder(table))
        {
            LOGW("EDID", "Boot EDID option %d (%s) not configured - presenting built-in 4K60 EDID",
                 BOOT_EDID_OPTION, name);
            table = edid_4k60;
        }
        else
        {
            LOGI("EDID", "Boot EDID option %d: %s EDID presented to source", BOOT_EDID_OPTION, name);
        }
        write_edid(table);
        return;
    }
#endif

    /* A freshly-powered / still-booting sink may not answer its DDC EDID ROM at the
     * instant we first read it (HPD not settled, EDID ROM not ready). A single-shot
     * read then wrongly falls back to the built-in default even though a monitor is
     * connected. So: wait for the sink to be present (HPD_TX==0 = connected on the TX
     * side) and retry the read a few times, accepting the first valid EDID. */
    for (attempt = 0; attempt < 8 && !got_valid; attempt++)
    {
        /* HPD_TX: 0 = sink connected (active-low, matches hpd_detection()). If no sink
         * is present yet, wait and retry rather than reading a dead bus. */
        if (axi4literead(HPD_TX) == 0)
        {
            i2c_write_read_hdmi_tx_edid_0(1u, 128u, edid_scratch);
            if (edid_block_valid(edid_scratch))
            {
                got_valid = 1;
                break;
            }
        }
        edid_hpd_low_delay();   /* ~200 ms settle before the next attempt */
    }

    g_edid_from_monitor = (uint8_t)got_valid;

    if (got_valid)
    {
#if (BOOT_EDID_OPTION == 6)
        write_edid(edid_scratch);
        LOGI("EDID", "Monitor EDID presented to source (raw, unmodified - boot EDID option 6)");
#else
        int n = patch_edid_for_rx(edid_scratch);
        write_edid(edid_scratch);
        LOGI("EDID", "Monitor EDID presented to source (%d field(s) patched: <340M scramble/FRL/EEODB)", n);
#endif
    }
    else
    {
        /* No monitor / unreadable EDID: present the built-in 4K60 EDID as the fallback. */
        write_edid(edid_4k60);
        LOGW("EDID", "No valid monitor EDID after retries - presenting built-in 4K60 EDID");
    }
}

/* Print the EDID selection menu on the console. */
void print_edid_menu(void)
{
    UART_polled_tx_string(&g_uart, (const uint8_t *)
        "\r\n==== Select EDID to present to source ====\r\n"
        "  1. Monitor's EDID (sanitized: MCHP name, no FRL/HDR, <=2160p60)\r\n"
        "  2. Built-in default EDID (fallback)\r\n"
        "  3. 4K60 EDID\r\n"
        "  4. 4K30 EDID\r\n"
        "  5. FHD60 EDID\r\n"
        "  6. Monitor's EDID (raw, unmodified)\r\n"
        "  7. 4K60 + YCbCr 4:2:0 EDID\r\n"
        BOOT_EDID_MENU_TEXT
        "------------------------------------------\r\n"
        "  h. Toggle HPD (source re-reads EDID and re-links, EDID unchanged)\r\n"
        "  d. Print monitor's raw EDID (hex, 256 bytes)\r\n"
        "  y. Dump AUX packets    e. Show this menu\r\n"
        "  m. TX AUX packet menu  (a1..a6 select, r re-send, x disable)\r\n"
        "==========================================\r\n");
}

/* Console 'd': read the connected monitor's EDID over the TX DDC and print it raw, 16 bytes
 * per line as plain hex, so it can be copied straight from the terminal. */
void hdmi_print_monitor_edid(void)
{
    /* reuse the file's EDID scratch buffer: RAM is almost full (a new 256-byte buffer
     * overflowed the linker 'ram' region), and it is only used briefly by boot / menu */
    uint8_t *edid = edid_scratch;
    char line[64];
    int  i, p;

    if (axi4literead(HPD_TX) != 0)        /* HPD_TX: 0 = sink connected */
    {
        LOGW("EDID", "No monitor connected on the TX port - nothing to read");
        return;
    }
    HDMI_I2C_INIT();
    i2c_write_read_hdmi_tx_edid_0(1u, 128u, edid);
    LOGI("EDID", "Monitor raw EDID (256 bytes, %s):",
         edid_block_valid(edid) ? "base block valid" : "base block INVALID - check DDC");
    hdmi_log_raw("-----BEGIN EDID-----\r\n");
    for (i = 0; i < 256; i += 16)
    {
        p = 0;
        for (int k = 0; k < 16; k++)
        {
            p += snprintf(line + p, sizeof(line) - (size_t)p, (k < 15) ? "%02X " : "%02X", edid[i + k]);
        }
        snprintf(line + p, sizeof(line) - (size_t)p, "\r\n");
        hdmi_log_raw(line);
    }
    hdmi_log_raw("-----END EDID-----\r\n");
}

/* Console 'h': toggle the RX hot-plug line so the source re-reads the EDID and restarts the
 * link, without changing the EDID. Same sequence as write_edid(): HPD low + SCDC registers
 * reset (HDMI 2.0: the sink clears SCDC while HPD is low), hold ~200 ms (sources need >=100 ms
 * to treat it as an unplug), HPD high, RX reset, then request a reconfiguration. */
void hdmi_rx_hpd_toggle(void)
{
    LOGI("RX", "HPD toggle: HPD low for ~200 ms (EDID unchanged)");
    axi4litewrite(HPD_CONTROL, 0x00);                 // HPD low (de-assert to source)
    axi4litewrite(SCDC_RST_REG, 0x01);                // clear SCDC registers while unplugged
    edid_hpd_low_delay();
    axi4litewrite(HPD_CONTROL, 0x01);                 // HPD high (source re-reads EDID)
    axi4litewrite(SCDC_RST_REG, 0x00);                // SCDC released after HPD high (see write_edid)
    axi4litewrite(HDMI_RX_RESET, 0x1);
    LOGI("RX", "HPD high again - waiting for the source to re-link");
    hdmi_log_request("HPD toggle (console)");         // bring-up is timed from here
    g_ext_irq = 1;
}

/* Apply one of the const tables (options 2-5). Refuses an unfilled placeholder. */
static void apply_edid_table(const uint8_t *table, const char *name)
{
    if (edid_is_placeholder(table)) {
        LOGW("EDID", "%s not configured yet - EDID unchanged", name);
        return;
    }
    write_edid(table);
    LOGI("EDID", "Applied: %s presented to source", name);
}

/* Handle a menu digit '1'..'5'. Returns nothing; prints status to UART. */
void edid_menu_select(uint8_t key)
{
    switch (key) {
    case '1':
        /* Copy the connected monitor's EDID to the RX, sanitized: name forced to
         * MicrochipHDMI, FRL/VRR/HDR/BT2020 blocks stripped, VICs capped at 2160p60,
         * checksums regenerated. Falls back to default if no monitor / read invalid. */
        i2c_write_read_hdmi_tx_edid_0(1u, 128u, edid_scratch);
        if (sanitize_edid(edid_scratch)) {
            write_edid(edid_scratch);
            LOGI("EDID", "Applied: monitor EDID (sanitized) presented to source");
        } else {
            LOGW("EDID", "Monitor EDID read failed / invalid - presenting built-in default EDID");
            write_edid(edid_default);
        }
        break;
    case '2': apply_edid_table(edid_default, "Default");  break;
    case '3': apply_edid_table(edid_4k60,   "4K60");      break;
    case '4': apply_edid_table(edid_4k30,   "4K30");      break;
    case '5': apply_edid_table(edid_fhd60,  "FHD60");     break;
    case '7': apply_edid_table(edid_y420,   "4K60 + YCbCr 4:2:0"); break;
    case '6':
        /* Pass the connected monitor's EDID straight through, UNCHANGED (no name
         * rewrite, no feature stripping, no VIC cap). Only the EDID header + base
         * checksum are validated so we never present outright garbage; on a bad
         * read we fall back to the default. Use this to expose the sink's full
         * native capabilities (incl. FRL/VRR/HDR) when the pipeline can handle them. */
        i2c_write_read_hdmi_tx_edid_0(1u, 128u, edid_scratch);
        if (edid_block_valid(edid_scratch)) {
            write_edid(edid_scratch);
            LOGI("EDID", "Applied: monitor EDID (raw, unmodified) presented to source");
        } else {
            LOGW("EDID", "Monitor EDID read failed / invalid - presenting built-in default EDID");
            write_edid(edid_default);
        }
        break;
    default:  /* not a menu key - ignore */               break;
    }
}

/**
 * Decodes the 13-byte RX AVI InfoFrame payload into its fields.
 */
void hdmirx_avi_decode_payload(const uint8_t p[13], HDMIRX_AVI_InfoFrame *avi)
{
    avi->ColorSpace                = (p[0] >> 5) & 0x3;
    avi->ActiveFormatDataPresent  = (p[0] >> 4) & 0x1;
    avi->BarInfo                  = (p[0] >> 2) & 0x3;
    avi->ScanInfo                 =  p[0]       & 0x3;

    avi->Colorimetry              = (p[1] >> 6) & 0x3;
    avi->PicAspectRatio           = (p[1] >> 4) & 0x3;
    avi->ActiveAspectRatio        =  p[1]       & 0xF;

    avi->Itc                      = (p[2] >> 7) & 0x1;
    avi->ExtendedColorimetry      = (p[2] >> 4) & 0x7;
    avi->QuantizationRange        = (p[2] >> 2) & 0x3;
    avi->NonUniformPictureScaling =  p[2]       & 0x3;

    avi->video_info_code          =  p[3];

    avi->YccQuantizationRange     = (p[4] >> 6) & 0x3;
    avi->ContentType              = (p[4] >> 4) & 0x3;
    avi->PixelRepetition          =  p[4]       & 0xF;

    avi->TopBar    = ((uint16_t)p[5]  << 8) | p[6];
    avi->BottomBar = ((uint16_t)p[7]  << 8) | p[8];
    avi->LeftBar   = ((uint16_t)p[9]  << 8) | p[10];
    avi->RightBar  = ((uint16_t)p[11] << 8) | p[12];
}

/**
 * Decodes the RX General Control Packet payload (colour depth, AV mute, packing phase).
 */
void hdmirx_gcp_decode_payload(const uint8_t p[3], HDMIRX_GeneralControlPacket *gcp)
{
    gcp->Set_AVMUTE        =  p[0] & 0x01;
    gcp->Clear_AVMUTE      = (p[0] >> 4) & 0x01;

    gcp->PixelPackingPhase        = (p[1] >> 4) & 0x0F;
    gcp->ColorDepth =  p[1] & 0x0F;

    //gcp->Default_Phase     = (gcp->PixelPackingPhase == 0) ? 1 : 0;
    gcp->Default_Phase     =  p[2] & 0x01;
}

/**
 * Decodes the RX Dynamic Range and Mastering (HDR) InfoFrame payload into its fields.
 */
void drm_decode_payload(const uint32_t p[7], HDMIRX_DRMInfoFrame *drm)
{
        drm->EOTF  =  p[0]        & 0x3;
        drm->Static_Metadata_Descriptor_ID = (p[0] >> 4) & 0x3;

        for (int i = 0; i < 3; i++) {
            drm->disp_primaries[i].x =  p[1 + i]        & 0xFFFF;
            drm->disp_primaries[i].y = (p[1 + i] >> 16) & 0xFFFF;
        }

        drm->white_point.x =  p[4]        & 0xFFFF;
        drm->white_point.y = (p[4] >> 16) & 0xFFFF;

        drm->Max_Disp_Mastering_Luminance =  p[5]        & 0xFFFF;
        drm->Min_Disp_Mastering_Luminance = (p[5] >> 16) & 0xFFFF;

        drm->Max_Content_Light_Level       =  p[6]        & 0xFFFF;
        drm->Max_Frame_Average_Light_Level = (p[6] >> 16) & 0xFFFF;
}
/**
 * Reads the RX AVI InfoFrame payload (13 bytes) from the AXI registers.
 */
void hdmirx_avi_read_payload(uint8_t payload[13])
{
    uint32_t avi_r1 = axi4literead(AVI_REG1);
    uint32_t avi_r2 = axi4literead(AVI_REG2);
    uint32_t avi_r3 = axi4literead(AVI_REG3);
    uint32_t avi_r4 = axi4literead(AVI_REG4);

    payload[0]  = (uint8_t)( avi_r1        & 0xFF);
    payload[1]  = (uint8_t)((avi_r1 >>  8) & 0xFF);
    payload[2]  = (uint8_t)((avi_r1 >> 16) & 0xFF);
    payload[3]  = (uint8_t)((avi_r1 >> 24) & 0xFF);

    payload[4]  = (uint8_t)( avi_r2        & 0xFF);
    payload[5]  = (uint8_t)((avi_r2 >>  8) & 0xFF);
    payload[6]  = (uint8_t)((avi_r2 >> 16) & 0xFF);
    payload[7]  = (uint8_t)((avi_r2 >> 24) & 0xFF);

    payload[8]  = (uint8_t)( avi_r3        & 0xFF);
    payload[9]  = (uint8_t)((avi_r3 >>  8) & 0xFF);
    payload[10] = (uint8_t)((avi_r3 >> 16) & 0xFF);
    payload[11] = (uint8_t)((avi_r3 >> 24) & 0xFF);

    payload[12] = (uint8_t)( avi_r4        & 0xFF);
}

/**
 * Reads the RX GCP payload (3 bytes) from the AXI registers.
 */
void hdmirx_gcp_read_payload(uint8_t payload_gcp[3])
{
    uint32_t gcp_r1 = axi4literead(GCP_REG1);
    payload_gcp[0]  = (uint8_t)( gcp_r1        & 0xFF);
    payload_gcp[1]  = (uint8_t)((gcp_r1 >>  8) & 0xFF);
    payload_gcp[2]  = (uint8_t)((gcp_r1 >>  16) & 0xFF);
}
/**
 * Reads the RX DRM (HDR) InfoFrame payload from the AXI registers.
 */
void hdmirx_drm_read_payload(uint32_t payload_drm[7])
{
    uint32_t addr = HDR_REG1;

    for (int i = 0; i < 7; i++) {
        payload_drm[i] = axi4literead(addr);
        addr += 4;
    }
}

/**
 * Reads the RX Vendor-Specific InfoFrame payload from the AXI registers.
 */
void hdmirx_vsif_read_payload(uint8_t payload[28])
{
    uint32_t vsif_r1 = axi4literead(HDMI_RX_VSIF_REG1);
    uint32_t vsif_r2 = axi4literead(HDMI_RX_VSIF_REG2);
    uint32_t vsif_r3 = axi4literead(HDMI_RX_VSIF_REG3);
    uint32_t vsif_r4 = axi4literead(HDMI_RX_VSIF_REG4);
    uint32_t vsif_r5 = axi4literead(HDMI_RX_VSIF_REG5);
    uint32_t vsif_r6 = axi4literead(HDMI_RX_VSIF_REG6);
    uint32_t vsif_r7 = axi4literead(HDMI_RX_VSIF_REG7);

    payload[0]  = (uint8_t)( vsif_r1        & 0xFF);
    payload[1]  = (uint8_t)((vsif_r1 >>  8) & 0xFF);
    payload[2]  = (uint8_t)((vsif_r1 >> 16) & 0xFF);
    payload[3]  = (uint8_t)((vsif_r1 >> 24) & 0xFF);

    payload[4]  = (uint8_t)( vsif_r2        & 0xFF);
    payload[5]  = (uint8_t)((vsif_r2 >>  8) & 0xFF);
    payload[6]  = (uint8_t)((vsif_r2 >> 16) & 0xFF);
    payload[7]  = (uint8_t)((vsif_r2 >> 24) & 0xFF);

    payload[8]  = (uint8_t)( vsif_r3        & 0xFF);
    payload[9]  = (uint8_t)((vsif_r3 >>  8) & 0xFF);
    payload[10] = (uint8_t)((vsif_r3 >> 16) & 0xFF);
    payload[11] = (uint8_t)((vsif_r3 >> 24) & 0xFF);

    payload[12] = (uint8_t)( vsif_r4        & 0xFF);
    payload[13] = (uint8_t)((vsif_r4 >>  8) & 0xFF);
    payload[14] = (uint8_t)((vsif_r4 >> 16) & 0xFF);
    payload[15] = (uint8_t)((vsif_r4 >> 24) & 0xFF);

    payload[16] = (uint8_t)( vsif_r5        & 0xFF);
    payload[17] = (uint8_t)((vsif_r5 >>  8) & 0xFF);
    payload[18] = (uint8_t)((vsif_r5 >> 16) & 0xFF);
    payload[19] = (uint8_t)((vsif_r5 >> 24) & 0xFF);

    payload[20] = (uint8_t)( vsif_r6        & 0xFF);
    payload[21] = (uint8_t)((vsif_r6 >>  8) & 0xFF);
    payload[22] = (uint8_t)((vsif_r6 >> 16) & 0xFF);
    payload[23] = (uint8_t)((vsif_r6 >> 24) & 0xFF);

    payload[24] = (uint8_t)( vsif_r7        & 0xFF);
    payload[25] = (uint8_t)((vsif_r7 >>  8) & 0xFF);
    payload[26] = (uint8_t)((vsif_r7 >> 16) & 0xFF);
    payload[27] = (uint8_t)((vsif_r7 >> 24) & 0xFF);
}

/**
 * Reads the RX Audio InfoFrame payload from the AXI registers.
 */
void hdmirx_audio_info_read_payload(uint8_t payload[5])
{
    uint32_t audio_info_r1 = axi4literead(HDMI_RX_AUDIO_INFO_REG1);
    uint32_t audio_info_r2 = axi4literead(HDMI_RX_AUDIO_INFO_REG2);

    payload[0]  = (uint8_t)( audio_info_r1        & 0xFF);
    payload[1]  = (uint8_t)((audio_info_r1 >>  8) & 0xFF);
    payload[2]  = (uint8_t)((audio_info_r1 >> 16) & 0xFF);
    payload[3]  = (uint8_t)((audio_info_r1 >> 24) & 0xFF);

    payload[4]  = (uint8_t)( audio_info_r2        & 0xFF);
}

/**
 * Decodes the RX Audio InfoFrame payload into its fields.
 */
void hdmirx_audio_info_decode_payload(const uint8_t p[5], HDMIRX_Audio_InfoFrame *audio)
{
    /* Data Byte 1: CT[3:0] in bits [7:4], Rsvd in bit [3], CC[2:0] in bits [2:0] */
    audio->CodingType         = (p[0] >> 4) & 0xF;
    audio->ChannelCount       =  p[0]       & 0x7;

    /* Data Byte 2: Rsvd in bits [7:5], SF[2:0] in bits [4:2], SS[1:0] in bits [1:0] */
    audio->SampleFrequency    = (p[1] >> 2) & 0x7;
    audio->SampleSize         =  p[1]       & 0x3;

    /* Data Byte 3: Format (depends on Coding Type CT) */
    audio->Format             =  p[2];

    /* Data Byte 4: CA[7:0] - Channel/Speaker Allocation */
    audio->ChannelAllocation  =  p[3];

    /* Data Byte 5: DM_INH [7], LSV[3:0] [6:3], Rsvd [2], LFEPBL[1:0] [1:0] */
    audio->DownMix_Inhibit    = (p[4] >> 7) & 0x1;
    audio->LevelShiftValue    = (p[4] >> 3) & 0xF;
    audio->LFE_PlaybackLevel  =  p[4]       & 0x3;
}

/**
 * Decodes the RX Vendor-Specific InfoFrame payload into its fields.
 */
void hdmirx_vsif_decode_payload(const uint8_t p[28], HDMIRX_VSIF_InfoFrame *vsif)
{
    /* PB0: Checksum */
    vsif->Checksum         = p[0];

    /* PB1..PB3: IEEE OUI (Third, Second, First Octet) */
    vsif->IEEE_OUI_LSB     = p[1];
    vsif->IEEE_OUI_MID     = p[2];
    vsif->IEEE_OUI_MSB     = p[3];
    vsif->IEEE_OUI         = ((uint32_t)p[3] << 16) |
                             ((uint32_t)p[2] <<  8) |
                             ((uint32_t)p[1]);

    /* ---------------------------------------------------------------
     * HDMI 1.4/2.0 VSIF decoding (IEEE OUI = 0x000C03)
     * PB4 [7:5] = HDMI_Video_Format
     * PB5       = HDMI_VIC (when HDMI_Video_Format = 001)
     * PB5 [7:4] = 3D_Structure (when HDMI_Video_Format = 010)
     * PB6 [7:4] = 3D_Ext_Data (extended 3D modes)
     * --------------------------------------------------------------- */
    vsif->HDMI_Video_Format = (p[4] >> 5) & 0x7;
    vsif->HDMI_VIC          =  p[5];
    vsif->ThreeD_Structure  = (p[5] >> 4) & 0xF;
    vsif->ThreeD_Ext_Data   = (p[6] >> 4) & 0xF;

    /* ---------------------------------------------------------------
     * HDMI Forum VSIF (HF-VSIF) decoding (IEEE OUI = 0xC45DD8)
     * PB4       = Version (=1)
     * PB5 [0]   = 3D_Valid
     * PB6 [7:4] = 3D_F_Structure
     * PB6 [3]   = 3D_Additional_Info_present
     * PB6 [2]   = 3D_Disparity_Data_Present
     * PB6 [1]   = 3D_Meta_present
     * PB7 [7:4] = 3D_F_Ext_Data
     * PB8 [4]   = 3D_DualView
     * PB8 [3:2] = 3D_ViewDependency
     * PB8 [1:0] = 3D_Preferred2DView
     * --------------------------------------------------------------- */
    vsif->Version                           =  p[4];
    vsif->ThreeD_Valid                      =  p[5]        & 0x1;
    vsif->ThreeD_F_Structure                = (p[6] >> 4)  & 0xF;
    vsif->ThreeD_Additional_Info_present    = (p[6] >> 3)  & 0x1;
    vsif->ThreeD_Disparity_Data_Present     = (p[6] >> 2)  & 0x1;
    vsif->ThreeD_Meta_present               = (p[6] >> 1)  & 0x1;
    vsif->ThreeD_F_Ext_Data                 = (p[7] >> 4)  & 0xF;
    vsif->ThreeD_DualView                   = (p[8] >> 4)  & 0x1;
    vsif->ThreeD_ViewDependency             = (p[8] >> 2)  & 0x3;
    vsif->ThreeD_Preferred2DView            =  p[8]        & 0x3;

    /* ---------------------------------------------------------------
     * 3D Disparity Data (optional, starts at PB9 if present)
     * PB9 [7:4] = 3D_DisparityData_version
     * PB9 [3:0] = 3D_DisparityData_length (J)
     * PB9+1..PB9+J = 3D_DisparityData payload
     * --------------------------------------------------------------- */
    vsif->ThreeD_DisparityData_version = 0;
    vsif->ThreeD_DisparityData_length  = 0;
    for (int i = 0; i < 16; i++) {
        vsif->ThreeD_DisparityData[i] = 0;
    }

    if (vsif->ThreeD_Disparity_Data_Present) {
        vsif->ThreeD_DisparityData_version = (p[9] >> 4) & 0xF;
        vsif->ThreeD_DisparityData_length  =  p[9]       & 0xF;

        uint8_t j = vsif->ThreeD_DisparityData_length;
        if (j > 16) j = 16;  /* clip to buffer size */

        for (uint8_t i = 0; i < j; i++) {
            if ((10 + i) < 28) {
                vsif->ThreeD_DisparityData[i] = p[10 + i];
            }
        }
    }

    /* ---------------------------------------------------------------
     * 3D Metadata (optional, follows Disparity Data if both present)
     * PBm [7:4] = 3D_Metadata_type
     * PBm [3:0] = 3D_Metadata_Length (K)
     * PBm+1..PBm+K = 3D_Metadata payload
     * --------------------------------------------------------------- */
    vsif->ThreeD_Metadata_type   = 0;
    vsif->ThreeD_Metadata_length = 0;
    for (int i = 0; i < 16; i++) {
        vsif->ThreeD_Metadata[i] = 0;
    }

    if (vsif->ThreeD_Meta_present) {
        /* Compute starting position of 3D_Metadata block:
         *   Base = PB9 if no disparity data, else PB9 + 1 + J */
        uint8_t m = 9;
        if (vsif->ThreeD_Disparity_Data_Present) {
            m = 9 + 1 + vsif->ThreeD_DisparityData_length;
        }

        if (m < 28) {
            vsif->ThreeD_Metadata_type   = (p[m] >> 4) & 0xF;
            vsif->ThreeD_Metadata_length =  p[m]       & 0xF;

            uint8_t k = vsif->ThreeD_Metadata_length;
            if (k > 16) k = 16;

            for (uint8_t i = 0; i < k; i++) {
                if ((m + 1 + i) < 28) {
                    vsif->ThreeD_Metadata[i] = p[m + 1 + i];
                }
            }
        }
    }
}

/**
 * Splits the HDMI_RX_DEBUG register into its status bits (lane valid and lock, deskew, FIFO,
 * ready, error).
 */
void hdmi_rx_debug_decode(uint32_t dbg, hdmi_rx_debug_t *d)
{
    d->hpd_i           = (dbg >> 0)  & 0x1;
    d->r_rx_valid      = (dbg >> 1)  & 0x1;
    d->g_rx_valid      = (dbg >> 2)  & 0x1;
    d->b_rx_valid      = (dbg >> 3)  & 0x1;
    d->hdmi_dvi_switch = (dbg >> 4)  & 0x1;

    d->lock_r          = (dbg >> 5)  & 0x1;
    d->lock_g          = (dbg >> 6)  & 0x1;
    d->lock_b          = (dbg >> 7)  & 0x1;
    d->lock_rgb        = (dbg >> 8)  & 0x1;

    d->fifo_rd_en      = (dbg >> 9)  & 0x1;
    d->fifo_afull_d2   = (dbg >> 10) & 0x1;
    d->resetn_fifo     = (dbg >> 11) & 0x1;
    d->hdmi_rx_aux_ready   = (dbg >> 12) & 0x1;
    d->hdmi_rx_ready   = (dbg >> 13) & 0x1;
    d->hdmi_rx_error   = (dbg >> 14) & 0x1;
}

/*****************************************************************************/
/*****************************************************************************/
/*                                                                           */
/*                 AMD/Xilinx-Style AUX Packet FIFO API                      */
/*                                                                           */
/*  Provides a unified interface for reading HDMI auxiliary packets captured */
/*  by the hardware AUX FIFO. Audio samples / ACR / NULL / HBR are filtered  */
/*  out by hardware; only InfoFrames and control packets land in the FIFO.   */
/*                                                                           */
/*****************************************************************************/
/*****************************************************************************/

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_IsAuxFifoEmpty
 *   Returns 1 if the AUX FIFO currently has no packets, 0 otherwise.
 *--------------------------------------------------------------------------*/
uint8_t XV_HdmiRxSs_IsAuxFifoEmpty(void)
{
    uint32_t status = axi4literead(HDMI_RX_AUX_FIFO_STATUS);
    return (status & HDMI_RX_AUX_FIFO_STATUS_EMPTY) ? 1u : 0u;
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_GetAuxFifoCount
 *   Returns the number of complete packets currently queued in the FIFO.
 *--------------------------------------------------------------------------*/
uint8_t XV_HdmiRxSs_GetAuxFifoCount(void)
{
    uint32_t status = axi4literead(HDMI_RX_AUX_FIFO_STATUS);
    return (uint8_t)((status & HDMI_RX_AUX_FIFO_STATUS_COUNT_MASK)
                     >> HDMI_RX_AUX_FIFO_STATUS_COUNT_SHIFT);
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_IsAuxFifoOverflow
 *   Returns non-zero if a packet was dropped due to write-side FIFO full
 *   (indicates SW is not draining fast enough).
 *--------------------------------------------------------------------------*/
uint8_t XV_HdmiRxSs_IsAuxFifoOverflow(void)
{
    uint32_t status = axi4literead(HDMI_RX_AUX_FIFO_STATUS);
    return (status & HDMI_RX_AUX_FIFO_STATUS_WFULL) ? 1u : 0u;
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_ResetAuxFifo
 *   SOFT flush : aborts any in-progress packet capture.
 *   Note : This does NOT clear packets already queued in the FIFO.
 *   Use XV_HdmiRxSs_HardResetAuxFifo() for a complete FIFO reset.
 *--------------------------------------------------------------------------*/
void XV_HdmiRxSs_ResetAuxFifo(void)
{
    axi4litewrite(HDMI_RX_AUX_FIFO_CTRL, HDMI_RX_AUX_FIFO_CTRL_FLUSH);
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_HardResetAuxFifo
 *   HARD reset : completely clears the AUX FIFO :
 *     - Resets both FIFO write and read pointers (drops all queued packets)
 *     - Aborts any in-progress packet capture
 *   After this call the FIFO is guaranteed empty, ready to capture fresh
 *   packets from the current HDMI aux stream.
 *--------------------------------------------------------------------------*/
void XV_HdmiRxSs_HardResetAuxFifo(void)
{
    axi4litewrite(HDMI_RX_AUX_FIFO_CTRL, HDMI_RX_AUX_FIFO_CTRL_RESET);
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_StopAuxCapture
 *   PAUSES aux packet capture : hardware keeps decoding packets but they are
 *   NOT written into the FIFO. Use this before draining the FIFO so that new
 *   packets don't refill it while software is reading.
 *   Captured-but-not-stored packets during pause are simply dropped.
 *--------------------------------------------------------------------------*/
void XV_HdmiRxSs_StopAuxCapture(void)
{
    axi4litewrite(HDMI_RX_AUX_FIFO_CTRL, HDMI_RX_AUX_FIFO_CTRL_STOP_FILL_SET);
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_ResumeAuxCapture
 *   RESUMES aux packet capture : next fresh packet from the HDMI stream is
 *   written into the FIFO as usual. Call this after draining is complete.
 *--------------------------------------------------------------------------*/
void XV_HdmiRxSs_ResumeAuxCapture(void)
{
    axi4litewrite(HDMI_RX_AUX_FIFO_CTRL, HDMI_RX_AUX_FIFO_CTRL_STOP_FILL_CLEAR);
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_IsAuxCapturePaused
 *   Returns non-zero if the capture engine is currently paused (FIFO filling
 *   is disabled).
 *--------------------------------------------------------------------------*/
uint8_t XV_HdmiRxSs_IsAuxCapturePaused(void)
{
    uint32_t status = axi4literead(HDMI_RX_AUX_FIFO_STATUS);
    return (status & HDMI_RX_AUX_FIFO_STATUS_STOP_FILL) ? 1u : 0u;
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_PopAux
 *   Advances the FIFO to the next packet (single-cycle pop pulse).
 *   Normally called automatically inside XV_HdmiRxSs_GetAuxiliary().
 *--------------------------------------------------------------------------*/
void XV_HdmiRxSs_PopAux(void)
{
    axi4litewrite(HDMI_RX_AUX_FIFO_CTRL, HDMI_RX_AUX_FIFO_CTRL_POP);
}

/*----------------------------------------------------------------------------
 * XV_HdmiRxSs_GetAuxiliary
 *   Reads the next AUX packet from the FIFO into the provided XHdmiC_Aux
 *   structure and pops the FIFO so the next packet becomes the head.
 *
 *   Returns 1 on success, 0 if FIFO was empty (aux untouched).
 *--------------------------------------------------------------------------*/
uint8_t XV_HdmiRxSs_GetAuxiliary(XHdmiC_Aux *aux)
{
    if (aux == NULL) {
        return 0u;
    }

    if (XV_HdmiRxSs_IsAuxFifoEmpty()) {
        return 0u;
    }

    /* Header (word 0) */
    aux->Header.Data = axi4literead(HDMI_RX_AUX_FIFO_WORD0);

    /* 32 bytes of data across 8 words (WORD1..WORD8) */
    aux->Data.Data[0] = axi4literead(HDMI_RX_AUX_FIFO_WORD1);
    aux->Data.Data[1] = axi4literead(HDMI_RX_AUX_FIFO_WORD2);
    aux->Data.Data[2] = axi4literead(HDMI_RX_AUX_FIFO_WORD3);
    aux->Data.Data[3] = axi4literead(HDMI_RX_AUX_FIFO_WORD4);
    aux->Data.Data[4] = axi4literead(HDMI_RX_AUX_FIFO_WORD5);
    aux->Data.Data[5] = axi4literead(HDMI_RX_AUX_FIFO_WORD6);
    aux->Data.Data[6] = axi4literead(HDMI_RX_AUX_FIFO_WORD7);
    aux->Data.Data[7] = axi4literead(HDMI_RX_AUX_FIFO_WORD8);

    /* Advance to next packet */
    XV_HdmiRxSs_PopAux();

    return 1u;
}


