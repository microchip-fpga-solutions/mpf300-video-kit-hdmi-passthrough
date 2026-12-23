#include <stdio.h>
#include <stdint.h>
#include "hdmi_edid_parser.h"
#include "drivers/fpga_ip/CoreUARTapb/core_uart_apb.h"

extern UART_instance_t g_uart;

/* CTA-861 data-block tag codes (top 3 bits of first byte). */
#define CTA_TAG_AUDIO        0x01
#define CTA_TAG_VIDEO        0x02
#define CTA_TAG_VSDB         0x03
#define CTA_TAG_EXTENDED     0x07

/* CTA extended-tag codes (second byte when CTA_TAG_EXTENDED). */
#define CTA_EXT_VSVDB        0x01  /* Vendor-Specific Video Data Block   */
#define CTA_EXT_HDR_STATIC   0x06
#define CTA_EXT_HDR_DYNAMIC  0x07  /* HDR Dynamic Metadata Data Block    */
#define CTA_EXT_Y420_VDB     0x0E
#define CTA_EXT_Y420_CMDB    0x0F

/* HDR Static Metadata block, byte 2: ET_n (Electro-Optical Transfer Func). */
#define HDR_EOTF_SDR_GAMMA_BIT   (1u << 0)  /* Traditional gamma, SDR     */
#define HDR_EOTF_HDR_GAMMA_BIT   (1u << 1)  /* Traditional gamma, HDR     */
#define HDR_EOTF_HDR10_BIT       (1u << 2)  /* SMPTE ST 2084 (HDR10)      */
#define HDR_EOTF_HLG_BIT         (1u << 3)  /* Hybrid Log-Gamma (BT.2100) */

/* HDR Static Metadata block, byte 3: SM_n (Static Metadata Descriptors). */
#define HDR_SMDT_TYPE1_BIT       (1u << 0)  /* Static Metadata Type 1     */

/* HDR Dynamic Metadata Type codes (CTA ext tag 0x07, per-entry byte 3). */
#define HDR_DYN_TYPE_SMPTE2094_10  0x0001
#define HDR_DYN_TYPE_ETSI_103_433  0x0002
#define HDR_DYN_TYPE_SMPTE2094_40  0x0003  /* HDR10+                     */
#define HDR_DYN_TYPE_SMPTE2094_50  0x0004

/* HDMI 2.0 HF-VSDB IEEE OUI = C4-5D-D8 (little-endian in EDID). */
#define HFVSDB_OUI_0   0xD8
#define HFVSDB_OUI_1   0x5D
#define HFVSDB_OUI_2   0xC4

/* HDMI 1.4 VSDB IEEE OUI = 00-0C-03 (little-endian in EDID). */
#define HDMI14_OUI_0   0x03
#define HDMI14_OUI_1   0x0C
#define HDMI14_OUI_2   0x00

/* Dolby Vision VSVDB IEEE OUI = 00-D0-46 (LE bytes: 46-D0-00). */
#define DOLBY_OUI_0    0x46
#define DOLBY_OUI_1    0xD0
#define DOLBY_OUI_2    0x00

/* HDR10+ (Samsung) VSVDB IEEE OUI = 90-84-8B (LE bytes: 8B-84-90). */
#define HDR10P_OUI_0   0x8B
#define HDR10P_OUI_1   0x84
#define HDR10P_OUI_2   0x90

/* CTA VICs that carry 3840x2160 @60 Hz. */
#define VIC_4K60_RGB444  97  /* 3840x2160p @60, 16:9              */
#define VIC_4K60_Y420   107  /* 3840x2160p @60, 4:2:0 only (2.0)  */

static uint8_t checksum_ok(const uint8_t *block_128)
{
    uint32_t sum = 0;
    for (int i = 0; i < 128; i++) {
        sum += block_128[i];
    }
    return (uint8_t)((sum & 0xFFu) == 0u);
}

static void uart_puts(const char *s)
{
    UART_polled_tx_string(&g_uart, (const uint8_t *)s);
}

/* ---------- Full CTA-861 VIC table for Video Data Block printout ---------- */

/* Refresh-rate strings (one decimal of NTSC accuracy). */
static const char * const rate_str[] = {
    "23.976", "24.000", "25.000", "29.970", "30.000",
    "50.000", "59.940", "60.000", "100.000", "119.880",
    "120.000", "200.000", "239.760", "240.000"
};
#define RATE_COUNT ((uint8_t)(sizeof(rate_str) / sizeof(rate_str[0])))

/* Aspect-ratio strings. */
static const char * const aspect_str[] = {
    "4:3", "16:9", "64:27", "256:135", "5:4"
};

/* One entry per VIC. Pixel clock stored in 25 kHz units -> all CTA pixel
 * clocks (25.175, 27.000, 74.250, 148.500, 297.000, 594.000, 185.625 ... ) fit
 * uint16 without loss. Size 8 bytes per entry. */
typedef struct {
    uint16_t h;           /* H active                                 */
    uint16_t v_flags;     /* bit 15 = interlaced, bits 14..0 = V active*/
    uint8_t  aspect;      /* index into aspect_str                    */
    uint8_t  rate;        /* index into rate_str                      */
    uint16_t pclk_25k;    /* pixel clock in 25 kHz units              */
} vic_info_t;

#define I 0x8000u                  /* interlaced bit                   */
#define A43  0                     /* aspect codes                     */
#define A169 1
#define A6427 2
#define A256135 3

/* Rate codes match rate_str order. */
#define R23976  0
#define R24     1
#define R25     2
#define R29970  3
#define R30     4
#define R50     5
#define R59940  6
#define R60     7
#define R100    8
#define R11988  9
#define R120   10
#define R200   11
#define R23976K 12
#define R240   13

/* Pixel clock in 25 kHz units. Shorthand: Pxxxxx = xxxxx/25 kHz. */
#define P25175   1007u   /* 25.175 MHz  */
#define P27000   1080u
#define P54000   2160u
#define P59400   2376u
#define P72000   2880u
#define P74250   2970u
#define P82500   3300u
#define P90000   3600u
#define P99000   3960u
#define P108000  4320u
#define P118800  4752u
#define P148500  5940u
#define P165000  6600u
#define P185625  7425u
#define P198000  7920u
#define P297000 11880u
#define P371250 14850u
#define P495000 19800u
#define P594000 23760u

/* Indexed by VIC number (0..107). VIC 0 and unknown entries have h=0. */
static const vic_info_t vic_table[] = {
    /* 0   */ {0,0,0,0,0},
    /* 1   */ { 640,  480,      A43,   R59940, P25175  },
    /* 2   */ { 720,  480,      A43,   R59940, P27000  },
    /* 3   */ { 720,  480,      A169,  R59940, P27000  },
    /* 4   */ { 1280, 720,      A169,  R60,    P74250  },
    /* 5   */ { 1920, 1080|I,   A169,  R60,    P74250  },
    /* 6   */ { 1440, 480|I,    A43,   R59940, P27000  },
    /* 7   */ { 1440, 480|I,    A169,  R59940, P27000  },
    /* 8   */ { 1440, 240,      A43,   R60,    P27000  },
    /* 9   */ { 1440, 240,      A169,  R60,    P27000  },
    /* 10  */ { 2880, 480|I,    A43,   R59940, P54000  },
    /* 11  */ { 2880, 480|I,    A169,  R59940, P54000  },
    /* 12  */ { 2880, 240,      A43,   R60,    P54000  },
    /* 13  */ { 2880, 240,      A169,  R60,    P54000  },
    /* 14  */ { 1440, 480,      A43,   R59940, P54000  },
    /* 15  */ { 1440, 480,      A169,  R59940, P54000  },
    /* 16  */ { 1920, 1080,     A169,  R60,    P148500 },
    /* 17  */ { 720,  576,      A43,   R50,    P27000  },
    /* 18  */ { 720,  576,      A169,  R50,    P27000  },
    /* 19  */ { 1280, 720,      A169,  R50,    P74250  },
    /* 20  */ { 1920, 1080|I,   A169,  R50,    P74250  },
    /* 21  */ { 1440, 576|I,    A43,   R50,    P27000  },
    /* 22  */ { 1440, 576|I,    A169,  R50,    P27000  },
    /* 23  */ { 1440, 288,      A43,   R50,    P27000  },
    /* 24  */ { 1440, 288,      A169,  R50,    P27000  },
    /* 25  */ { 2880, 576|I,    A43,   R50,    P54000  },
    /* 26  */ { 2880, 576|I,    A169,  R50,    P54000  },
    /* 27  */ { 2880, 288,      A43,   R50,    P54000  },
    /* 28  */ { 2880, 288,      A169,  R50,    P54000  },
    /* 29  */ { 1440, 576,      A43,   R50,    P54000  },
    /* 30  */ { 1440, 576,      A169,  R50,    P54000  },
    /* 31  */ { 1920, 1080,     A169,  R50,    P148500 },
    /* 32  */ { 1920, 1080,     A169,  R24,    P74250  },
    /* 33  */ { 1920, 1080,     A169,  R25,    P74250  },
    /* 34  */ { 1920, 1080,     A169,  R30,    P74250  },
    /* 35  */ { 2880, 480,      A43,   R59940, P108000 },
    /* 36  */ { 2880, 480,      A169,  R59940, P108000 },
    /* 37  */ { 2880, 576,      A43,   R50,    P108000 },
    /* 38  */ { 2880, 576,      A169,  R50,    P108000 },
    /* 39  */ { 1920, 1080|I,   A169,  R50,    P72000  },
    /* 40  */ { 1920, 1080|I,   A169,  R100,   P148500 },
    /* 41  */ { 1280, 720,      A169,  R100,   P148500 },
    /* 42  */ { 720,  576,      A43,   R100,   P54000  },
    /* 43  */ { 720,  576,      A169,  R100,   P54000  },
    /* 44  */ { 1440, 576|I,    A43,   R100,   P54000  },
    /* 45  */ { 1440, 576|I,    A169,  R100,   P54000  },
    /* 46  */ { 1920, 1080|I,   A169,  R120,   P148500 },
    /* 47  */ { 1280, 720,      A169,  R120,   P148500 },
    /* 48  */ { 720,  480,      A43,   R11988, P54000  },
    /* 49  */ { 720,  480,      A169,  R11988, P54000  },
    /* 50  */ { 1440, 480|I,    A43,   R11988, P54000  },
    /* 51  */ { 1440, 480|I,    A169,  R11988, P54000  },
    /* 52  */ { 720,  576,      A43,   R200,   P108000 },
    /* 53  */ { 720,  576,      A169,  R200,   P108000 },
    /* 54  */ { 1440, 576|I,    A43,   R200,   P108000 },
    /* 55  */ { 1440, 576|I,    A169,  R200,   P108000 },
    /* 56  */ { 720,  480,      A43,   R240,   P108000 },
    /* 57  */ { 720,  480,      A169,  R240,   P108000 },
    /* 58  */ { 1440, 480|I,    A43,   R240,   P108000 },
    /* 59  */ { 1440, 480|I,    A169,  R240,   P108000 },
    /* 60  */ { 1280, 720,      A169,  R24,    P59400  },
    /* 61  */ { 1280, 720,      A169,  R25,    P74250  },
    /* 62  */ { 1280, 720,      A169,  R30,    P74250  },
    /* 63  */ { 1920, 1080,     A169,  R120,   P297000 },
    /* 64  */ { 1920, 1080,     A169,  R100,   P297000 },
    /* 65  */ { 1280, 720,      A6427, R24,    P59400  },
    /* 66  */ { 1280, 720,      A6427, R25,    P74250  },
    /* 67  */ { 1280, 720,      A6427, R30,    P74250  },
    /* 68  */ { 1280, 720,      A6427, R50,    P74250  },
    /* 69  */ { 1280, 720,      A6427, R60,    P74250  },
    /* 70  */ { 1280, 720,      A6427, R100,   P148500 },
    /* 71  */ { 1280, 720,      A6427, R120,   P148500 },
    /* 72  */ { 1920, 1080,     A6427, R24,    P74250  },
    /* 73  */ { 1920, 1080,     A6427, R25,    P74250  },
    /* 74  */ { 1920, 1080,     A6427, R30,    P74250  },
    /* 75  */ { 1920, 1080,     A6427, R50,    P148500 },
    /* 76  */ { 1920, 1080,     A6427, R60,    P148500 },
    /* 77  */ { 1920, 1080,     A6427, R100,   P297000 },
    /* 78  */ { 1920, 1080,     A6427, R120,   P297000 },
    /* 79  */ { 1680, 720,      A6427, R24,    P59400  },
    /* 80  */ { 1680, 720,      A6427, R25,    P59400  },
    /* 81  */ { 1680, 720,      A6427, R30,    P59400  },
    /* 82  */ { 1680, 720,      A6427, R50,    P82500  },
    /* 83  */ { 1680, 720,      A6427, R60,    P99000  },
    /* 84  */ { 1680, 720,      A6427, R100,   P165000 },
    /* 85  */ { 1680, 720,      A6427, R120,   P198000 },
    /* 86  */ { 2560, 1080,     A6427, R24,    P99000  },
    /* 87  */ { 2560, 1080,     A6427, R25,    P90000  },
    /* 88  */ { 2560, 1080,     A6427, R30,    P118800 },
    /* 89  */ { 2560, 1080,     A6427, R50,    P185625 },
    /* 90  */ { 2560, 1080,     A6427, R60,    P198000 },
    /* 91  */ { 2560, 1080,     A6427, R100,   P371250 },
    /* 92  */ { 2560, 1080,     A6427, R120,   P495000 },
    /* 93  */ { 3840, 2160,     A169,  R24,    P297000 },
    /* 94  */ { 3840, 2160,     A169,  R25,    P297000 },
    /* 95  */ { 3840, 2160,     A169,  R30,    P297000 },
    /* 96  */ { 3840, 2160,     A169,  R50,    P594000 },
    /* 97  */ { 3840, 2160,     A169,  R60,    P594000 },
    /* 98  */ { 4096, 2160,     A256135, R24,  P297000 },
    /* 99  */ { 4096, 2160,     A256135, R25,  P297000 },
    /* 100 */ { 4096, 2160,     A256135, R30,  P297000 },
    /* 101 */ { 4096, 2160,     A256135, R50,  P594000 },
    /* 102 */ { 4096, 2160,     A256135, R60,  P594000 },
    /* 103 */ { 3840, 2160,     A6427, R24,    P297000 },
    /* 104 */ { 3840, 2160,     A6427, R25,    P297000 },
    /* 105 */ { 3840, 2160,     A6427, R30,    P297000 },
    /* 106 */ { 3840, 2160,     A6427, R50,    P594000 },
    /* 107 */ { 3840, 2160,     A6427, R60,    P594000 }
};
#define VIC_TABLE_MAX 107u

static void print_vdb_table(const uint8_t *vics, uint8_t count)
{
    char line[96];

    uart_puts("  Video Data Block:\r\n");
    if (count == 0u) {
        uart_puts("    (empty)\r\n");
        return;
    }

    for (uint8_t i = 0; i < count; i++) {
        uint8_t vic = (uint8_t)(vics[i] & 0x7Fu);
        if (vic == 0u || vic > VIC_TABLE_MAX || vic_table[vic].h == 0u) {
            snprintf(line, sizeof(line),
                     "    VIC %3u: (not in lookup table)\r\n",
                     (unsigned)vic);
            uart_puts(line);
            continue;
        }

        const vic_info_t *v = &vic_table[vic];
        uint16_t v_act       = (uint16_t)(v->v_flags & 0x7FFFu);
        uint8_t  interlaced  = (uint8_t)((v->v_flags >> 15) & 0x1u);
        uint32_t pclk_khz    = (uint32_t)v->pclk_25k * 25u;

        /* Pixel clock in MMM.nnn MHz format. */
        uint32_t pclk_mhz_i  = pclk_khz / 1000u;
        uint32_t pclk_mhz_f  = pclk_khz - (pclk_mhz_i * 1000u);

        snprintf(line, sizeof(line),
                 "    VIC %3u: %5ux%u%c %s Hz  %-7s  %3lu.%03lu MHz\r\n",
                 (unsigned)vic,
                 (unsigned)v->h,
                 (unsigned)v_act,
                 interlaced ? 'i' : ' ',
                 rate_str[v->rate & 0x0Fu],
                 aspect_str[v->aspect & 0x07u],
                 (unsigned long)pclk_mhz_i,
                 (unsigned long)pclk_mhz_f);
        uart_puts(line);
    }
}

/* Look up resolution for the high-resolution CTA-861 VICs that can exceed
 * typical DTD entries. Returns 1 if the VIC is known and fills the outputs.
 * hz_x10 = refresh rate in units of 0.1 Hz (e.g. 600 = 60.0 Hz). */
static uint8_t vic_to_resolution(uint8_t vic,
                                 uint16_t *h, uint16_t *v, uint16_t *hz_x10)
{
    switch (vic) {
        /* 3840x2160 (UHD-1) - VICs 93..97 */
        case  93: *h = 3840; *v = 2160; *hz_x10 = 240; return 1u; /* 24 Hz */
        case  94: *h = 3840; *v = 2160; *hz_x10 = 250; return 1u; /* 25 Hz */
        case  95: *h = 3840; *v = 2160; *hz_x10 = 300; return 1u; /* 30 Hz */
        case  96: *h = 3840; *v = 2160; *hz_x10 = 500; return 1u; /* 50 Hz */
        case  97: *h = 3840; *v = 2160; *hz_x10 = 600; return 1u; /* 60 Hz */

        /* 4096x2160 (DCI 4K) - VICs 98..102 */
        case  98: *h = 4096; *v = 2160; *hz_x10 = 240; return 1u;
        case  99: *h = 4096; *v = 2160; *hz_x10 = 250; return 1u;
        case 100: *h = 4096; *v = 2160; *hz_x10 = 300; return 1u;
        case 101: *h = 4096; *v = 2160; *hz_x10 = 500; return 1u;
        case 102: *h = 4096; *v = 2160; *hz_x10 = 600; return 1u;

        /* 3840x2160 @ 60 Hz, 4:2:0 only */
        case 107: *h = 3840; *v = 2160; *hz_x10 = 600; return 1u;

        default:  *h = 0;    *v = 0;    *hz_x10 = 0;   return 0u;
    }
}

/* Examine one 18-byte Detailed Timing Descriptor; if it carries a bigger
 * active resolution (H x V) than the current winner, update the winner. */
static void scan_dtd(const uint8_t *p,
                     uint16_t *best_h, uint16_t *best_v,
                     uint32_t *best_hz_x10)
{
    /* Pixel clock in 10 kHz units. 0 = monitor descriptor, not a DTD. */
    uint16_t pixclk = (uint16_t)p[0] | ((uint16_t)p[1] << 8);
    if (pixclk == 0u) return;

    uint16_t h_act = (uint16_t)p[2] | ((uint16_t)(p[4] & 0xF0u) << 4);
    uint16_t v_act = (uint16_t)p[5] | ((uint16_t)(p[7] & 0xF0u) << 4);
    if (h_act == 0u || v_act == 0u) return;

    if ((uint32_t)h_act * (uint32_t)v_act <=
        (uint32_t)*best_h * (uint32_t)*best_v) {
        return;
    }

    *best_h = h_act;
    *best_v = v_act;

    uint16_t h_bl = (uint16_t)p[3] | ((uint16_t)(p[4] & 0x0Fu) << 8);
    uint16_t v_bl = (uint16_t)p[6] | ((uint16_t)(p[7] & 0x0Fu) << 4);
    uint32_t h_total = (uint32_t)h_act + (uint32_t)h_bl;
    uint32_t v_total = (uint32_t)v_act + (uint32_t)v_bl;

    if (h_total == 0u || v_total == 0u) {
        *best_hz_x10 = 0u;
        return;
    }

    /* refresh_Hz * 10 = pixclk_Hz * 10 / (h_total * v_total). */
    uint32_t total    = h_total * v_total;
    uint32_t pixclk_hz = (uint32_t)pixclk * 10000u;
    uint32_t hz_int   = pixclk_hz / total;
    uint32_t rem      = pixclk_hz - (hz_int * total);
    uint32_t hz_frac  = (rem * 10u) / total;
    *best_hz_x10 = (hz_int * 10u) + hz_frac;
}

/* Print a list of VICs in decimal, 8 per line, with a label prefix. */
static void print_vic_list(const char *label,
                           const uint8_t *vics, uint8_t count)
{
    char line[32];
    uart_puts(label);
    if (count == 0u) {
        uart_puts("(none)\r\n");
        return;
    }
    for (uint8_t i = 0; i < count; i++) {
        snprintf(line, sizeof(line), "%u%s",
                 (unsigned)vics[i],
                 (i == (count - 1u)) ? "" : ", ");
        uart_puts(line);
        if (((i + 1u) % 8u) == 0u && (i + 1u) < count) {
            uart_puts("\r\n                         ");
        }
    }
    uart_puts("\r\n");
}

void edid_print_capabilities(const uint8_t *edid)
{
    char line[96];

    uart_puts("\r\n===== EDID Capability Summary =====\r\n");

    if (edid == NULL) {
        uart_puts("[EDID] null pointer\r\n");
        return;
    }

    /* Base block header magic: 00 FF FF FF FF FF FF 00 */
    static const uint8_t magic[8] = {0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00};
    for (int i = 0; i < 8; i++) {
        if (edid[i] != magic[i]) {
            uart_puts("[EDID] base-block header invalid\r\n");
            return;
        }
    }
    if (!checksum_ok(edid)) {
        uart_puts("[EDID] base-block checksum FAIL (continuing)\r\n");
    }

    /* Extension count in base block byte 126. */
    uint8_t ext_count = edid[126];
    //snprintf(line, sizeof(line), "[EDID] extensions=%u\r\n", (unsigned)ext_count);
    //uart_puts(line);

    if (ext_count == 0) {
        uart_puts("[EDID] no CTA extension - cannot determine 4K60 / HDR / YUV420\r\n");
        return;
    }

    const uint8_t *ext = edid + 128;

    if (ext[0] != 0x02) {
        snprintf(line, sizeof(line),
                 "[EDID] first extension tag=0x%02X (not CTA-861)\r\n",
                 ext[0]);
        uart_puts(line);
        return;
    }
    if (!checksum_ok(ext)) {
        uart_puts("[EDID] CTA ext checksum FAIL (continuing)\r\n");
    }

    uint8_t cta_rev  = ext[1];
    uint8_t dtd_off  = ext[2];   /* 0 = no DTDs, 4 = no data blocks */
    uint8_t flags    = ext[3];
    (void)flags;

//snprintf(line, sizeof(line),
//             "[EDID] CTA revision=%u  dtd_offset=%u\r\n",
             //(unsigned)cta_rev, (unsigned)dtd_off);
    //uart_puts(line);

    uint8_t  found_4k60   = 0;
    uint8_t  found_y420   = 0;
    uint16_t max_tmds_mhz = 0;     /* 0 = unknown; >255 is common (4K60 ~= 600) */

    /* HDR-related capability flags. */
    uint8_t hdr_static_present = 0;
    uint8_t eotf_byte          = 0;   /* raw ET_n, 0 if no HDR Static block */
    uint8_t smdt_byte          = 0;   /* raw SM_n                          */

    uint8_t dolby_vision       = 0;
    uint8_t hdr10_plus         = 0;
    uint8_t hdr_dynamic_types  = 0;   /* bitmap of types 1..4 from ext 0x07 */

    /* Deep Color 4:2:0 (HF-VSDB byte 7, HDMI 2.0 §10.3.2). */
    uint8_t dc_420_10 = 0;   /* DC_30bit_420  */
    uint8_t dc_420_12 = 0;   /* DC_36bit_420  */
    uint8_t dc_420_16 = 0;   /* DC_48bit_420  */

    /* Deep Color RGB / YCbCr 4:4:4 (HDMI 1.4 VSDB byte 6). */
    uint8_t dc_rgb_10 = 0;   /* DC_30bit       */
    uint8_t dc_rgb_12 = 0;   /* DC_36bit       */
    uint8_t dc_rgb_16 = 0;   /* DC_48bit       */
    uint8_t dc_y444   = 0;   /* DC_Y444        */

    /* Audio Data Block: up to MAX_SADS Short Audio Descriptors captured. */
    #define MAX_SADS 4
    struct {
        uint8_t format;        /* 1..15, 0 = unused slot                */
        uint8_t max_channels;  /* 1..8                                  */
        uint8_t rates;         /* bitmap bit0=32, 1=44.1, 2=48, 3=88.2,
                                *        4=96, 5=176.4, 6=192 kHz       */
        uint8_t byte2;         /* LPCM: bit0=16b, bit1=20b, bit2=24b
                                * others: format-specific               */
    } sads[MAX_SADS];
    uint8_t sad_count = 0;

    /* VDB VIC list + Y420 VIC lists, collected during the walk. */
    #define Y420_MAX_VICS 64
    uint8_t vdb_vics[Y420_MAX_VICS];
    uint8_t vdb_vic_count = 0;

    uint8_t y420_only_vics[Y420_MAX_VICS];    /* from Y420 VDB (ext 0x0E) */
    uint8_t y420_only_count = 0;

    uint8_t y420_also_vics[Y420_MAX_VICS];    /* from Y420 CMDB (ext 0x0F) */
    uint8_t y420_also_count = 0;
    uint8_t y420_cmdb_all   = 0;              /* 1 if CMDB has no body byte */

    /* Walk CTA data collection between byte 4 and dtd_off. */
    uint8_t idx  = 4;
    uint8_t stop = (dtd_off == 0) ? 127 : dtd_off;

    while (idx < stop) {
        uint8_t hdr = ext[idx];
        uint8_t tag = (uint8_t)((hdr >> 5) & 0x07u);
        uint8_t len = (uint8_t)(hdr & 0x1Fu);

        /* Guard against malformed length running past CTA block. */
        if ((idx + 1u + len) > stop) {
            break;
        }

        switch (tag) {
        case CTA_TAG_AUDIO:
            /* Body is a sequence of 3-byte Short Audio Descriptors (SADs). */
            for (uint8_t i = 0; (i + 3u) <= len; i = (uint8_t)(i + 3u)) {
                if (sad_count >= MAX_SADS) break;
                uint8_t b0 = ext[idx + 1u + i];
                uint8_t b1 = ext[idx + 2u + i];
                uint8_t b2 = ext[idx + 3u + i];
                sads[sad_count].format       = (uint8_t)((b0 >> 3) & 0x0Fu);
                sads[sad_count].max_channels = (uint8_t)((b0 & 0x07u) + 1u);
                sads[sad_count].rates        = (uint8_t)(b1 & 0x7Fu);
                sads[sad_count].byte2        = b2;
                sad_count++;
            }
            break;

        case CTA_TAG_VIDEO:
            /* Video Data Block: list of VICs (Short Video Descriptors). */
            for (uint8_t i = 1; i <= len; i++) {
                uint8_t vic = (uint8_t)(ext[idx + i] & 0x7Fu);
                if (vic == VIC_4K60_RGB444 || vic == VIC_4K60_Y420) {
                    found_4k60 = 1;
                }
                if (vdb_vic_count < Y420_MAX_VICS) {
                    vdb_vics[vdb_vic_count++] = vic;
                }
            }
            break;

        case CTA_TAG_VSDB:
            if (len >= 7u &&
                ext[idx+1] == HFVSDB_OUI_0 &&
                ext[idx+2] == HFVSDB_OUI_1 &&
                ext[idx+3] == HFVSDB_OUI_2) {
                /* HDMI Forum VSDB: byte 5 is Max_TMDS_Character_Rate in 5 MHz
                 * units. Typical 4K60-capable displays advertise 594 or 600 MHz
                 * (rate_code 119 or 120), which overflows uint8_t - keep the
                 * result in uint16_t. */
                uint8_t rate_code = ext[idx + 5];
                if (rate_code != 0u) {
                    max_tmds_mhz = (uint16_t)((uint16_t)rate_code * 5u);
                }

                /* Byte 7: Deep Color 4:2:0 support flags. */
                if (len >= 7u) {
                    uint8_t dc420 = ext[idx + 7];
                    dc_420_10 = (uint8_t)((dc420 >> 0) & 0x1u);
                    dc_420_12 = (uint8_t)((dc420 >> 1) & 0x1u);
                    dc_420_16 = (uint8_t)((dc420 >> 2) & 0x1u);
                }
            }
            else if (len >= 6u &&
                     ext[idx+1] == HDMI14_OUI_0 &&
                     ext[idx+2] == HDMI14_OUI_1 &&
                     ext[idx+3] == HDMI14_OUI_2) {
                /* HDMI 1.4 VSDB byte 6: Deep Color / AI flags for RGB and
                 * YCbCr 4:4:4 encodings. */
                uint8_t feat = ext[idx + 6];
                dc_y444   = (uint8_t)((feat >> 3) & 0x1u);
                dc_rgb_10 = (uint8_t)((feat >> 4) & 0x1u);
                dc_rgb_12 = (uint8_t)((feat >> 5) & 0x1u);
                dc_rgb_16 = (uint8_t)((feat >> 6) & 0x1u);
            }
            /* HDMI 1.4 VSDB has Max_TMDS_Clock at byte 7 (*5 MHz) but caps
             * at 340 MHz = 4K30.  Ignore for 4K60 purposes. */
            break;

        case CTA_TAG_EXTENDED:
            if (len >= 1u) {
                uint8_t ext_tag = ext[idx + 1];

                if (ext_tag == CTA_EXT_HDR_STATIC && len >= 2u) {
                    hdr_static_present = 1;
                    eotf_byte = ext[idx + 2];
                    if (len >= 3u) smdt_byte = ext[idx + 3];
                    /* Optional luminance bytes 4..6 skipped - not printed. */
                }
                else if (ext_tag == CTA_EXT_HDR_DYNAMIC && len >= 3u) {
                    /* Body is a list of per-metadata-type records.
                     * Each record: byte 0 = length-of-remainder,
                     *              bytes 1..2 = Metadata_Type_Code (LE). */
                    uint8_t p = 2;
                    while ((p + 2u) <= len) {
                        uint8_t rec_len = ext[idx + 1 + p];
                        if (rec_len == 0u || (p + 1u + rec_len) > len) break;
                        uint16_t type_code =
                            (uint16_t)ext[idx + 1 + p + 1] |
                            ((uint16_t)ext[idx + 1 + p + 2] << 8);
                        if (type_code >= 1u && type_code <= 4u) {
                            hdr_dynamic_types |= (uint8_t)(1u << (type_code - 1u));
                            if (type_code == HDR_DYN_TYPE_SMPTE2094_40) {
                                hdr10_plus = 1;
                            }
                        }
                        p = (uint8_t)(p + 1u + rec_len);
                    }
                }
                else if (ext_tag == CTA_EXT_VSVDB && len >= 4u) {
                    uint8_t o0 = ext[idx + 2];
                    uint8_t o1 = ext[idx + 3];
                    uint8_t o2 = ext[idx + 4];
                    if (o0 == DOLBY_OUI_0 && o1 == DOLBY_OUI_1 && o2 == DOLBY_OUI_2) {
                        dolby_vision = 1;
                    } else if (o0 == HDR10P_OUI_0 && o1 == HDR10P_OUI_1 && o2 == HDR10P_OUI_2) {
                        hdr10_plus = 1;
                    }
                }
                else if (ext_tag == CTA_EXT_Y420_VDB) {
                    /* Y420 VDB: bytes after the ext-tag byte are VICs that
                     * support ONLY YUV 4:2:0 (no other format). */
                    found_y420 = 1;
                    for (uint8_t k = 2; k <= len; k++) {
                        uint8_t v = (uint8_t)(ext[idx + k] & 0x7Fu);
                        if (y420_only_count < Y420_MAX_VICS) {
                            y420_only_vics[y420_only_count++] = v;
                        }
                    }
                }
                else if (ext_tag == CTA_EXT_Y420_CMDB) {
                    /* Y420 CMDB:
                     *   len == 1 -> no body bytes: ALL VDB VICs also carry Y420.
                     *   len >= 2 -> bitmap: each bit marks a VDB SVD index that
                     *               supports Y420 in addition to its native format.
                     *   bitmap byte 0 bit 0 = VDB SVD #0, bit 7 = #7, etc. */
                    found_y420 = 1;
                    if (len == 1u) {
                        y420_cmdb_all = 1;
                    } else {
                        uint8_t svd_idx = 0;
                        for (uint8_t k = 2; k <= len; k++) {
                            uint8_t bits = ext[idx + k];
                            for (uint8_t b = 0; b < 8u; b++) {
                                if ((bits & (1u << b)) && (svd_idx < vdb_vic_count)) {
                                    if (y420_also_count < Y420_MAX_VICS) {
                                        y420_also_vics[y420_also_count++] =
                                            vdb_vics[svd_idx];
                                    }
                                }
                                svd_idx++;
                            }
                        }
                    }
                }
            }
            break;

        default:
            break;
        }

        idx = (uint8_t)(idx + 1u + len);
    }

    if (max_tmds_mhz > 0u) {
        snprintf(line, sizeof(line),
                 "[EDID] HF-VSDB Max_TMDS = %u MHz\r\n",
                 (unsigned)max_tmds_mhz);
        uart_puts(line);
    }

    /* ---- Scan Detailed Timing Descriptors for the largest resolution ---- */
    uint16_t max_h     = 0;
    uint16_t max_v     = 0;
    uint32_t max_hz_x10 = 0;

    /* Base block has 4 DTDs at 54, 72, 90, 108 (18 bytes each). */
    scan_dtd(&edid[54],  &max_h, &max_v, &max_hz_x10);
    scan_dtd(&edid[72],  &max_h, &max_v, &max_hz_x10);
    scan_dtd(&edid[90],  &max_h, &max_v, &max_hz_x10);
    scan_dtd(&edid[108], &max_h, &max_v, &max_hz_x10);

    /* CTA extension DTDs: from byte[dtd_off] to end of extension (byte 127),
     * each 18 bytes long. Only when dtd_off is non-zero. */
    if (dtd_off >= 4u && dtd_off < 127u) {
        for (uint8_t d = dtd_off; (d + 18u) <= 127u; d = (uint8_t)(d + 18u)) {
            scan_dtd(&ext[d], &max_h, &max_v, &max_hz_x10);
        }
    }

    /* Many monitors advertise their maximum mode only via CTA VICs (e.g. VIC 97
     * for 4K60), with no corresponding DTD. Check the VDB VIC list and the
     * Y420-only VIC list against a small high-res VIC table. */
    for (uint8_t n = 0; n < vdb_vic_count; n++) {
        uint16_t vh = 0, vv = 0, vhz = 0;
        if (vic_to_resolution(vdb_vics[n], &vh, &vv, &vhz)) {
            uint32_t new_pix = (uint32_t)vh * vv;
            uint32_t cur_pix = (uint32_t)max_h * max_v;
            if ((new_pix > cur_pix) ||
                (new_pix == cur_pix && vhz > max_hz_x10)) {
                max_h      = vh;
                max_v      = vv;
                max_hz_x10 = vhz;
            }
        }
    }
    for (uint8_t n = 0; n < y420_only_count; n++) {
        uint16_t vh = 0, vv = 0, vhz = 0;
        if (vic_to_resolution(y420_only_vics[n], &vh, &vv, &vhz)) {
            uint32_t new_pix = (uint32_t)vh * vv;
            uint32_t cur_pix = (uint32_t)max_h * max_v;
            if ((new_pix > cur_pix) ||
                (new_pix == cur_pix && vhz > max_hz_x10)) {
                max_h      = vh;
                max_v      = vv;
                max_hz_x10 = vhz;
            }
        }
    }

    if (max_h != 0u && max_v != 0u) {
        snprintf(line, sizeof(line),
                 "  Max resolution: %ux%u @ %lu.%lu Hz\r\n",
                 (unsigned)max_h, (unsigned)max_v,
                 (unsigned long)(max_hz_x10 / 10u),
                 (unsigned long)(max_hz_x10 % 10u));
        uart_puts(line);
    } else {
        uart_puts("  Max resolution: (no DTD found)\r\n");
    }

    /* Print the monitor's advertised Video Data Block (VDB) as a VIC table. */
    print_vdb_table(vdb_vics, vdb_vic_count);

    snprintf(line, sizeof(line), "  4K60          : %s\r\n",
             found_4k60 ? "YES" : "no");
    uart_puts(line);

    snprintf(line, sizeof(line), "  YUV 4:2:0     : %s\r\n",
             found_y420 ? "YES" : "no");
    uart_puts(line);

    if (found_y420) {
        /* Y420-only VICs come from the Y420 VDB (ext tag 0x0E). */
        print_vic_list("    Y420-only  VICs      : ",
                       y420_only_vics, y420_only_count);

        /* Y420-also VICs come from the Y420 CMDB (ext tag 0x0F). */
        if (y420_cmdb_all) {
            print_vic_list("    Y420-also  VICs (all): ",
                           vdb_vics, vdb_vic_count);
        } else {
            print_vic_list("    Y420-also  VICs      : ",
                           y420_also_vics, y420_also_count);
        }

        /* Deep Color bits for 4:2:0 from HF-VSDB byte 7. */
        snprintf(line, sizeof(line),
                 "    Deep Color 4:2:0 10 bpc  : %s\r\n",
                 dc_420_10 ? "YES" : "no");
        uart_puts(line);
        snprintf(line, sizeof(line),
                 "    Deep Color 4:2:0 12 bpc  : %s\r\n",
                 dc_420_12 ? "YES" : "no");
        uart_puts(line);
        snprintf(line, sizeof(line),
                 "    Deep Color 4:2:0 16 bpc  : %s\r\n",
                 dc_420_16 ? "YES" : "no");
        uart_puts(line);
    }

    /* Deep Color for RGB / YCbCr 4:4:4 from HDMI 1.4 VSDB byte 6. */
    uart_puts("  Deep Color RGB/YCbCr 4:4:4 :\r\n");
    snprintf(line, sizeof(line),
             "    10 bpc (30-bit)          : %s\r\n",
             dc_rgb_10 ? "YES" : "no");
    uart_puts(line);
    snprintf(line, sizeof(line),
             "    12 bpc (36-bit)          : %s\r\n",
             dc_rgb_12 ? "YES" : "no");
    uart_puts(line);
    snprintf(line, sizeof(line),
             "    16 bpc (48-bit)          : %s\r\n",
             dc_rgb_16 ? "YES" : "no");
    uart_puts(line);
    snprintf(line, sizeof(line),
             "    YCbCr 4:4:4 deep color   : %s\r\n",
             dc_y444 ? "YES" : "no");
    uart_puts(line);

    /* ---- HDR Static Metadata Data Block ---- */
    if (!hdr_static_present) {
        uart_puts("  HDR Static Metadata Data Block: (not present)\r\n");
    } else {
        uart_puts("  HDR Static Metadata Data Block:\r\n");
        uart_puts("    Electro optical transfer functions:\r\n");

        snprintf(line, sizeof(line),
                 "      Traditional gamma - SDR luminance range : %s\r\n",
                 (eotf_byte & HDR_EOTF_SDR_GAMMA_BIT) ? "YES" : "no");
        uart_puts(line);

        snprintf(line, sizeof(line),
                 "      Traditional gamma - HDR luminance range : %s\r\n",
                 (eotf_byte & HDR_EOTF_HDR_GAMMA_BIT) ? "YES" : "no");
        uart_puts(line);

        snprintf(line, sizeof(line),
                 "      SMPTE ST2084                            : %s\r\n",
                 (eotf_byte & HDR_EOTF_HDR10_BIT) ? "YES" : "no");
        uart_puts(line);

        snprintf(line, sizeof(line),
                 "      Hybrid Log-Gamma                        : %s\r\n",
                 (eotf_byte & HDR_EOTF_HLG_BIT) ? "YES" : "no");
        uart_puts(line);

        uart_puts("    Supported static metadata descriptors:\r\n");
        snprintf(line, sizeof(line),
                 "      Static metadata type 1                  : %s\r\n",
                 (smdt_byte & HDR_SMDT_TYPE1_BIT) ? "YES" : "no");
        uart_puts(line);
    }

    /* ---- Vendor-specific HDR ---- */
    snprintf(line, sizeof(line),
             "  Dolby Vision : %s\r\n",
             dolby_vision ? "YES" : "no");
    uart_puts(line);

    snprintf(line, sizeof(line),
             "  HDR10+       : %s\r\n",
             hdr10_plus ? "YES" : "no");
    uart_puts(line);

    if (hdr_dynamic_types != 0u) {
        snprintf(line, sizeof(line),
                 "    HDR Dynamic types bitmap  : 0x%02X"
                 " (T1=%u T2=%u T3=%u T4=%u)\r\n",
                 (unsigned)hdr_dynamic_types,
                 (unsigned)((hdr_dynamic_types >> 0) & 1u),
                 (unsigned)((hdr_dynamic_types >> 1) & 1u),
                 (unsigned)((hdr_dynamic_types >> 2) & 1u),
                 (unsigned)((hdr_dynamic_types >> 3) & 1u));
        uart_puts(line);
    }

    /* ---------- Audio Data Block ---------- */
    if (sad_count > 0u) {
        static const char *fmt_name[16] = {
            "Reserved",
            "Linear PCM",
            "AC-3",
            "MPEG-1",
            "MP3",
            "MPEG-2",
            "AAC LC",
            "DTS",
            "ATRAC",
            "One Bit Audio",
            "Enhanced AC-3 (DD+)",
            "DTS-HD",
            "MAT (MLP)",
            "DST",
            "WMA Pro",
            "Extension"
        };

        /* Bit index 0..6 -> kHz strings. */
        static const char *rate_name[7] = {
            "32", "44.1", "48", "88.2", "96", "176.4", "192"
        };

        uart_puts("  Audio Data Block:\r\n");
        for (uint8_t n = 0; n < sad_count; n++) {
            snprintf(line, sizeof(line),
                     "    %s:\r\n",
                     fmt_name[sads[n].format & 0x0Fu]);
            uart_puts(line);

            snprintf(line, sizeof(line),
                     "      Max channels: %u\r\n",
                     (unsigned)sads[n].max_channels);
            uart_puts(line);

            uart_puts("      Supported sample rates (kHz):");
            for (int8_t b = 6; b >= 0; b--) {
                if (sads[n].rates & (1u << b)) {
                    snprintf(line, sizeof(line), " %s", rate_name[b]);
                    uart_puts(line);
                }
            }
            uart_puts("\r\n");

            /* Byte 2 meaning depends on format code. For LPCM it's sample
             * size bits; for others it's a codec-specific value (typically
             * max bit rate / 8 kbit/s). Print sizes only for LPCM. */
            if (sads[n].format == 1u) {
                uart_puts("      Supported sample sizes (bits):");
                if (sads[n].byte2 & 0x04u) uart_puts(" 24");
                if (sads[n].byte2 & 0x02u) uart_puts(" 20");
                if (sads[n].byte2 & 0x01u) uart_puts(" 16");
                uart_puts("\r\n");
            } else {
                /* 8 kbit/s units per CTA-861 for format codes 2..8. */
                snprintf(line, sizeof(line),
                         "      Byte2 (codec-specific) = 0x%02X\r\n",
                         (unsigned)sads[n].byte2);
                uart_puts(line);
            }
        }
    }

    uart_puts("====================================\r\n");
}
