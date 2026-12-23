/*=================================================================================================
 * File Name       : hdmi_rx_tx_bridge.c
 * Description     : RX -> TX InfoFrame bridge: copies GCP, AVI, DRM (HDR), Vendor-Specific and
 *                   Audio InfoFrames from the HDMI RX to the HDMI TX, change monitors, and the
 *                   AUX packet FIFO dump for the UART console.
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
#include <string.h>
#include "drivers/CoreAXI4-Lite/AXI4-Lite.h"
#include "drivers/fpga_ip/CoreUARTapb/core_uart_apb.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_log.h"
#include "drivers/fpga_ip/hdmi_config/HDMI_GLOBALS.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_types.h"
extern UART_instance_t g_uart;

/* Forward declarations for functions in other modules */
void hdmirx_drm_read_payload(uint32_t payload_drm[7]);
void drm_decode_payload(const uint32_t p[7], HDMIRX_DRMInfoFrame *drm);
void hdmitx_drm_encode_payload(const HDMIRX_DRMInfoFrame *drm, uint32_t p[7]);
void hdmitx_gcp_write_payload(const uint8_t payload[3]);
void hdmitx_drm_write_payload(const uint32_t payload_drm[7]);
void hdmirx_gcp_read_payload(uint8_t payload_gcp[3]);
void hdmirx_gcp_decode_payload(const uint8_t p[3], HDMIRX_GeneralControlPacket *gcp);
void hdmitx_gcp_encode_payload(const HDMIRX_GeneralControlPacket *gcp, uint8_t payload[3]);
void hdmirx_avi_read_payload(uint8_t payload[13]);
void hdmirx_avi_decode_payload(const uint8_t p[13], HDMIRX_AVI_InfoFrame *avi);
void hdmitx_avi_encode_payload(const HDMIRX_AVI_InfoFrame *avi, uint8_t p[13]);
void hdmitx_avi_write_payload(const uint8_t p[13]);
void hdmirx_audio_info_read_payload(uint8_t payload[5]);
void hdmitx_aux_write_packet(const uint8_t hb[3], const uint8_t pb[27]);
void hdmitx_aux_disable(void);

/* Static variables for change detection */
static uint8_t prev_rx_avi[13] = {0};
static uint32_t prev_rx_drm[7] = {0};
static uint8_t prev_rx_gcp[3]  = {0};
static uint8_t prev_rx_vsif[28] = {0};
static uint8_t prev_rx_audio_info[5] = {0};
uint8_t g_last_color_depth = 0;

/**
 * Copies the RX DRM (HDR) InfoFrame to the TX.
 */
void bridge_drm_rx_to_tx(void)
{
    uint32_t rx_payload_drm[7]={0};
    uint32_t tx_payload_drm[7]={0};

    HDMIRX_DRMInfoFrame drm_rx={0};
    HDMIRX_DRMInfoFrame drm_tx={0};

    /* RX side */
    hdmirx_drm_read_payload(rx_payload_drm);
    drm_decode_payload(rx_payload_drm, &drm_rx);
    /* -------- Copy everything by default -------- */
    drm_tx = drm_rx;   // structure copy

    /* -------- Manual overrides (examples) -------- */

    /* TX side */
    hdmitx_drm_encode_payload(&drm_tx, tx_payload_drm);
    hdmitx_drm_write_payload(tx_payload_drm);
}
/**
 * Copies the RX GCP to the TX and returns the colour depth as used for the pixel clock (8-bit
 * unless 10, 12 or 16-bit).
 */
uint8_t  bridge_gcp_rx_to_tx(void)
{
    uint8_t rx_payload_gcp[3]={0};
    uint8_t tx_payload_gcp[3]={0};

    HDMIRX_GeneralControlPacket gcp_rx={0};
    HDMIRX_GeneralControlPacket gcp_tx={0};

    /* RX side */
    hdmirx_gcp_read_payload(rx_payload_gcp);
    hdmirx_gcp_decode_payload(rx_payload_gcp, &gcp_rx);
    /* -------- Copy everything by default -------- */
    gcp_tx = gcp_rx;   // structure copy

    /* -------- Manual overrides (examples) -------- */
    //gcp_tx.ColorDepth = ;
    /* TX side */
    hdmitx_gcp_encode_payload(&gcp_tx, tx_payload_gcp);
    hdmitx_gcp_write_payload(tx_payload_gcp);
    /* Return the colour depth as update_ccc_rx_tx() uses it: 10/12/16-bit (5/6/7) unchanged,
     * any other value (0 = not indicated / no GCP yet, 4 = 24 bpp) as 8-bit, so that 0 and 4
     * are not reported as a colour-depth change. The GCP forwarded to the TX is unchanged. */
    if (gcp_rx.ColorDepth == HDMI_COLOR_DEPTH_10BIT ||
        gcp_rx.ColorDepth == HDMI_COLOR_DEPTH_12BIT ||
        gcp_rx.ColorDepth == HDMI_COLOR_DEPTH_16BIT)
    {
        return gcp_rx.ColorDepth;
    }
    return HDMI_COLOR_DEPTH_8BIT;
}
/**
 * Copies the RX Vendor-Specific InfoFrame to the TX.
 */
void bridge_vsif_rx_to_tx(void)
{
    uint8_t rx_payload_vsif[28]={0};
    uint8_t tx_payload_vsif[28]={0};

    HDMIRX_VSIF_InfoFrame vsif_rx={0};
    HDMIRX_VSIF_InfoFrame vsif_tx={0};

    /* RX side */
    hdmirx_vsif_read_payload(rx_payload_vsif);
    hdmirx_vsif_decode_payload(rx_payload_vsif, &vsif_rx);
    /* -------- Copy everything by default -------- */
    vsif_tx = vsif_rx;   // structure copy

    /* -------- Manual overrides (examples) -------- */
    //vsif_tx.IEEE_OUI              = vsif_rx.IEEE_OUI;
    //vsif_tx.HDMI_Video_Format     = vsif_rx.HDMI_Video_Format;
    //vsif_tx.HDMI_VIC              = vsif_rx.HDMI_VIC;
    //vsif_tx.ThreeD_Structure      = vsif_rx.ThreeD_Structure;
    //vsif_tx.ThreeD_Ext_Data       = vsif_rx.ThreeD_Ext_Data;
    //for HF-VSIF (HDMI Forum)
    //vsif_tx.ThreeD_Valid          = vsif_rx.ThreeD_Valid;
    //vsif_tx.ThreeD_F_Structure    = vsif_rx.ThreeD_F_Structure;

    /* TX side */
    hdmitx_vsif_encode_payload(&vsif_tx, tx_payload_vsif);
    hdmitx_vsif_write_payload(rx_payload_vsif);
}

/**
 * Copies the RX Audio InfoFrame to the TX.
 */
void bridge_audio_info_rx_to_tx(void)
{
    uint8_t rx_payload_audio[5]={0};
    uint8_t tx_payload_audio[5]={0};

    HDMIRX_Audio_InfoFrame audio_rx={0};
    HDMIRX_Audio_InfoFrame audio_tx={0};

    /* RX side */
    hdmirx_audio_info_read_payload(rx_payload_audio);
    hdmirx_audio_info_decode_payload(rx_payload_audio, &audio_rx);
    /* -------- Copy everything by default -------- */
    audio_tx = audio_rx;   // structure copy

    /* -------- Manual overrides (examples) -------- */
    //audio_tx.CodingType          = audio_rx.CodingType;
    //audio_tx.ChannelCount        = audio_rx.ChannelCount;
    //audio_tx.SampleFrequency     = audio_rx.SampleFrequency;
    //audio_tx.SampleSize          = audio_rx.SampleSize;
    //audio_tx.ChannelAllocation   = audio_rx.ChannelAllocation;
    //audio_tx.DownMix_Inhibit     = audio_rx.DownMix_Inhibit;
    //audio_tx.LevelShiftValue     = audio_rx.LevelShiftValue;
    //audio_tx.LFE_PlaybackLevel   = audio_rx.LFE_PlaybackLevel;

    /* TX side */
    hdmitx_audio_info_encode_payload(&audio_tx, tx_payload_audio);
    hdmitx_audio_info_write_payload(tx_payload_audio);
}

/*----------------------------------------------------------------------------
 * Custom TX AUX packet (one packet active at a time, sent once per frame)
 *
 *   hb[0] = HB0 packet type (InfoFrames only, 0x81..0x87)
 *           0x81/0x82/0x84/0x87 replace the internal VSIF/AVI/Audio IF/HDR
 *   hb[1] = HB1 version, hb[2] = HB2 length
 *   pb[0..26] = PB1..PB27. Do NOT add a checksum - HW generates PB0 and ECC.
 *
 *   UART keys (see main.c):
 *     'a' then '1'..'6' : select and send a packet
 *                         1 SPD  2 MPEG Source  3 HDMI VSIF  4 AVI (from RX)
 *                         5 Audio IF (from RX)  6 DRM / HDR (static, PQ)
 *     'r' re-send selected packet    'x' disable    'm' menu
 *--------------------------------------------------------------------------*/
#define AUX_SEL_SPD         1u
#define AUX_SEL_MPEG        2u
#define AUX_SEL_VSIF        3u
#define AUX_SEL_AVI         4u
#define AUX_SEL_AUDIO_IF    5u
#define AUX_SEL_DRM         6u

static uint8_t g_aux_sel = AUX_SEL_SPD;    /* packet loaded at start-up */

/**
 * Stores a 16-bit value LSB first at PBn (n = 1..27).
 */
static void aux_put16(uint8_t pb[27], int pb_num, uint16_t val)
{
    pb[pb_num - 1] = (uint8_t)(val & 0xFF);
    pb[pb_num]     = (uint8_t)(val >> 8);
}

/**
 * Builds the header and payload of the selected AUX packet and returns its name.
 */
static const char *aux_build_packet(uint8_t sel, uint8_t hb[3], uint8_t pb[27])
{
    memset(pb, 0, 27);

    switch (sel)
    {
    case AUX_SEL_MPEG:          /* MPEG Source InfoFrame : ver 1, len 10 */
        hb[0] = 0x85; hb[1] = 0x01; hb[2] = 10;
        /* PB1..PB4 MPEG bit rate in Hz, LSB first : 20,000,000 = 0x01312D00 */
        pb[0] = 0x00; pb[1] = 0x2D; pb[2] = 0x31; pb[3] = 0x01;
        pb[4] = 0x01;           /* PB5 [1:0] MF = 1 (I picture), [4] FR = 0 */
        return "MPEG Source";

    case AUX_SEL_VSIF:          /* HDMI 1.4 VSIF : ver 1, len 5 */
        hb[0] = 0x81; hb[1] = 0x01; hb[2] = 5;
        pb[0] = 0x03; pb[1] = 0x0C; pb[2] = 0x00;  /* PB1..PB3 IEEE OUI 0x000C03 */
        pb[3] = (0x0 << 5);     /* PB4 HDMI_Video_Format = 0 (no extra format) */
        pb[4] = 0x00;           /* PB5 HDMI_VIC (used only when format = 1) */
        /* For 4K extended VIC use : pb[3] = (0x1 << 5); pb[4] = HDMI_VIC (1..4) */
        return "HDMI VSIF";

    case AUX_SEL_AVI:           /* AVI InfoFrame : ver 2, len 13 */
    {
        uint8_t rx_avi[13] = {0};
        hb[0] = 0x82; hb[1] = 0x02; hb[2] = 13;
        /* Copy RX AVI so colour format / VIC match the real video */
        hdmirx_avi_read_payload(rx_avi);
        memcpy(&pb[0], rx_avi, 13);             /* PB1..PB13 */
        return "AVI (from RX)";
    }

    case AUX_SEL_AUDIO_IF:      /* Audio InfoFrame : ver 1, len 10 */
    {
        uint8_t rx_audio[5] = {0};
        hb[0] = 0x84; hb[1] = 0x01; hb[2] = 10;
        /* Copy RX Audio IF so channel count / allocation match the real audio */
        hdmirx_audio_info_read_payload(rx_audio);
        memcpy(&pb[0], rx_audio, 5);            /* PB1..PB5, PB6..PB10 = 0 */
        return "Audio InfoFrame (from RX)";
    }

    case AUX_SEL_DRM:           /* DRM (HDR static metadata) : ver 1, len 26 */
        hb[0] = 0x87; hb[1] = 0x01; hb[2] = 26;
        pb[0] = 0x02;           /* PB1 EOTF = SMPTE ST 2084 (PQ)       */
        pb[1] = 0x00;           /* PB2 Static Metadata Descriptor = 0  */
        /* BT.2020 primaries / D65 white point in 0.00002 units */
        aux_put16(pb,  3,  8500);   /* display_primaries_x[0] G 0.170 */
        aux_put16(pb,  5, 39850);   /* display_primaries_y[0] G 0.797 */
        aux_put16(pb,  7,  6550);   /* display_primaries_x[1] B 0.131 */
        aux_put16(pb,  9,  2300);   /* display_primaries_y[1] B 0.046 */
        aux_put16(pb, 11, 35400);   /* display_primaries_x[2] R 0.708 */
        aux_put16(pb, 13, 14600);   /* display_primaries_y[2] R 0.292 */
        aux_put16(pb, 15, 15635);   /* white_point_x 0.3127 */
        aux_put16(pb, 17, 16450);   /* white_point_y 0.3290 */
        aux_put16(pb, 19,  1000);   /* max display mastering luminance, 1 cd/m2   */
        aux_put16(pb, 21,    50);   /* min display mastering luminance, 0.0001 cd/m2 */
        aux_put16(pb, 23,  1000);   /* MaxCLL  (cd/m2) */
        aux_put16(pb, 25,   400);   /* MaxFALL (cd/m2) */
        return "DRM / HDR (PQ)";

    case AUX_SEL_SPD:
    default:                    /* SPD InfoFrame : ver 1, len 25 */
        hb[0] = 0x83; hb[1] = 0x01; hb[2] = 25;
        memcpy(&pb[0], "MCHP    ", 8);              /* PB1..PB8   vendor name  */
        memcpy(&pb[8], "PolarFire HDMI  ", 16);     /* PB9..PB24  product desc */
        pb[24] = 0x01;                              /* PB25 source info = Digital STB */
        return "SPD";
    }
}

/**
 * Prints the TX AUX packet menu on the console.
 */
void bridge_aux_print_menu(void)
{
    UART_polled_tx_string(&g_uart, (const uint8_t *)
        "\r\n------------- TX AUX packet menu -------------\r\n"
        "  a1 : SPD InfoFrame              (HB0 0x83)\r\n"
        "  a2 : MPEG Source InfoFrame      (HB0 0x85)\r\n"
        "  a3 : HDMI VSIF                  (HB0 0x81, replaces VSIF)\r\n"
        "  a4 : AVI from RX                (HB0 0x82, replaces AVI)\r\n"
        "  a5 : Audio InfoFrame from RX    (HB0 0x84, replaces Audio IF)\r\n"
        "  a6 : DRM / HDR PQ               (HB0 0x87, replaces HDR)\r\n"
        "  r  : re-send selected packet\r\n"
        "  x  : disable AUX packet\r\n"
        "  m  : show this menu\r\n"
        "----------------------------------------------\r\n");
}

/**
 * Loads the currently selected AUX packet (called at HDMI configuration and on 'r').
 */
void bridge_aux_tx_custom(void)
{
    uint8_t     hb[3]  = {0};
    uint8_t     pb[27] = {0};
    const char *name;

    name = aux_build_packet(g_aux_sel, hb, pb);
    hdmitx_aux_write_packet(hb, pb);

    LOGI("AUX", "TX AUX packet loaded: %s  HB0=0x%02X HB1=0x%02X HB2=0x%02X",
         name, hb[0], hb[1], hb[2]);
}

/**
 * Selects an AUX packet (1..6) and loads it.
 */
void bridge_aux_tx_select(uint8_t sel)
{
    if (sel < AUX_SEL_SPD || sel > AUX_SEL_DRM)
        return;

    g_aux_sel = sel;
    bridge_aux_tx_custom();
}

/**
 * Disables the custom TX AUX packet.
 */
void bridge_aux_tx_disable(void)
{
    hdmitx_aux_disable();
    LOGI("AUX", "TX AUX packet disabled");
}

/**
 * Copies the RX AVI InfoFrame to the TX (selected fields) and prints the VIC and colour space.
 */
void bridge_avi_rx_to_tx_custom(void)
{
    uint8_t rx_payload_avi[13]={0};
    uint8_t tx_payload_avi[13]={0};

    HDMIRX_AVI_InfoFrame avi_rx={0};
    HDMIRX_AVI_InfoFrame avi_tx={0};

    /* -------- RX side -------- */
    hdmirx_avi_read_payload(rx_payload_avi);
    hdmirx_avi_decode_payload(rx_payload_avi, &avi_rx);

    /* -------- Copy everything by default -------- */
    //avi_tx = avi_rx;   // structure copy

    /* -------- Manual overrides (examples) -------- */
     avi_tx.video_info_code = avi_rx.video_info_code;
     avi_tx.ColorSpace      = avi_rx.ColorSpace;

     //for HDR Content
     avi_tx.Colorimetry        = avi_rx.Colorimetry;
     avi_tx.Itc                = avi_rx.Itc;
     avi_tx.ExtendedColorimetry= avi_rx.ExtendedColorimetry;
     //Pixel repetition
     avi_tx.PixelRepetition    = avi_rx.PixelRepetition;

     /* Debug print */
     char msg[64];
     const char *color_str;

     switch (avi_tx.ColorSpace)
     {
         case HDMI_COLOR_SPACE_RGB:
             color_str = "RGB";
             break;
         case HDMI_COLOR_SPACE_YUV422:
             color_str = "YUV422";
             break;
         case HDMI_COLOR_SPACE_YUV444:
             color_str = "YUV444";
             break;
         case HDMI_COLOR_SPACE_YUV420:
             color_str = "YUV420";
             break;
         default:
             color_str = "Unknown";
             break;
     }

     (void)msg;
     LOGI("INFO", "AVI: VIC %d, colour space %s", avi_tx.video_info_code, color_str);
    /* -------- TX side -------- */
    hdmitx_avi_encode_payload(&avi_tx, tx_payload_avi);
    hdmitx_avi_write_payload(tx_payload_avi);
}

/**
 * Returns 1 and stores the new payload if it differs from the stored one (byte payloads),
 * otherwise 0.
 */
static int payload_changed(uint8_t *new_data, uint8_t *old_data, int size)
{
    if (memcmp(new_data, old_data, size) != 0)
    {
        memcpy(old_data, new_data, size);
        return 1; // changed
    }
    return 0; // no change
}
/**
 * Same as payload_changed() for 32-bit word payloads (DRM InfoFrame).
 */
static int payload_changed_drm(uint32_t *new_data, uint32_t *old_data, int size)
{
    if (memcmp(new_data, old_data, size) != 0)
    {
        memcpy(old_data, new_data, size);
        return 1; // changed
    }
    return 0; // no change
}
/**
 * Monitor task: copies the RX AVI InfoFrame to the TX when it changes.
 */
void bridge_avi_monitor(void)
{
    uint8_t rx_payload_avi[13] = {0};

    hdmirx_avi_read_payload(rx_payload_avi);

    if (payload_changed(rx_payload_avi, prev_rx_avi, 13))
    {
        LOGI("INFO", "AVI InfoFrame updated");
        bridge_avi_rx_to_tx_custom();
    }
}
/**
 * Monitor task: copies the RX DRM (HDR) InfoFrame to the TX when it changes.
 */
void bridge_drm_monitor(void)
{
    uint32_t rx_payload_drm[7] = {0};

    hdmirx_drm_read_payload(rx_payload_drm);

    if (payload_changed_drm(rx_payload_drm, prev_rx_drm, 7))
    {
        LOGI("INFO", "DRM (HDR) InfoFrame updated");
        bridge_drm_rx_to_tx();
    }
}
/**
 * Monitor task: copies the RX Vendor-Specific InfoFrame to the TX when it changes.
 */
void bridge_vsif_monitor(void)
{
    uint8_t rx_payload_vsif[28] = {0};

    hdmirx_vsif_read_payload(rx_payload_vsif);

    if (payload_changed(rx_payload_vsif, prev_rx_vsif, 28))
    {
        LOGI("INFO", "Vendor-specific InfoFrame updated");
        bridge_vsif_rx_to_tx();
    }
}
/**
 * Monitor task: copies the RX Audio InfoFrame to the TX when it changes.
 */
void bridge_audio_info_monitor(void)
{
    uint8_t rx_payload_audio[5] = {0};

    hdmirx_audio_info_read_payload(rx_payload_audio);

    if (payload_changed(rx_payload_audio, prev_rx_audio_info, 5))
    {
        LOGI("INFO", "Audio InfoFrame updated");
        bridge_audio_info_rx_to_tx();
    }
}
#if 0
/**
 * Monitor task: returns 1 and the new colour depth when the GCP colour depth changes,
 * otherwise 0.
 */
uint8_t bridge_gcp_monitor(uint8_t *color_depth)
{
    uint8_t rx_payload_gcp[3] = {0};

    hdmirx_gcp_read_payload(rx_payload_gcp);

    if (payload_changed(rx_payload_gcp, prev_rx_gcp, 3))
    {
        *color_depth = bridge_gcp_rx_to_tx();
        LOGI("INFO", "GCP updated");
        return 1;   // change detected
    }

    return 0;       // no change
}
#endif
/**
 * Monitor task: returns 1 and the new colour depth when the GCP colour depth changes,
 * otherwise 0.
 */
uint8_t bridge_gcp_monitor(uint8_t *color_depth)
{
    uint8_t rx_payload_gcp[3] = {0};

    hdmirx_gcp_read_payload(rx_payload_gcp);

    if (payload_changed(rx_payload_gcp, prev_rx_gcp, 3))
    {
        uint8_t new_depth = bridge_gcp_rx_to_tx();

        if (new_depth != g_last_color_depth)
        {
            g_last_color_depth = new_depth;
            *color_depth = new_depth;

            LOGI("INFO", "GCP updated");

            return 1;   // real change
        }
    }
    return 0;       // no change
}
/**
 * Clears the stored InfoFrame payloads, so the next monitor tick copies all InfoFrames to the
 * TX again.
 */
void reset_prev_values(void)

    {
        memset(prev_rx_avi, 0, sizeof(prev_rx_avi));
        memset(prev_rx_drm, 0, sizeof(prev_rx_drm));
        memset(prev_rx_gcp, 0, sizeof(prev_rx_gcp));
        memset(prev_rx_vsif, 0, sizeof(prev_rx_vsif));
        memset(prev_rx_audio_info, 0, sizeof(prev_rx_audio_info));
        /* g_last_color_depth is not cleared: hdmi_configuration() has just set it to the
         * current colour depth, so GCP_Monitor() reacts only to a real change. */
    }
/* Forward declarations for AUX FIFO API (defined in hdmi_rx_functions.c) */
uint8_t XV_HdmiRxSs_IsAuxFifoEmpty(void);
uint8_t XV_HdmiRxSs_GetAuxFifoCount(void);
uint8_t XV_HdmiRxSs_IsAuxFifoOverflow(void);
void    XV_HdmiRxSs_ResetAuxFifo(void);
void    XV_HdmiRxSs_HardResetAuxFifo(void);
void    XV_HdmiRxSs_StopAuxCapture(void);
void    XV_HdmiRxSs_ResumeAuxCapture(void);
uint8_t XV_HdmiRxSs_IsAuxCapturePaused(void);
uint8_t XV_HdmiRxSs_GetAuxiliary(XHdmiC_Aux *aux);

/*----------------------------------------------------------------------------
 * aux_fifo_test_print
 *   Drains ALL packets currently queued in the AUX FIFO and dumps each one
 *   to UART (hex). Call this periodically from main loop - fresh aux
 *   packets arrive every video frame so you will always see live data.
 *--------------------------------------------------------------------------*/
void aux_fifo_test_print(void)
{
    XHdmiC_Aux pkt;
    char       msg[128];
    int        i;
    uint32_t   pkt_idx = 0;

    /* 1) Hard reset - wipe any stale packets from a previous session. */
    XV_HdmiRxSs_HardResetAuxFifo();

    /* 2) Make sure capture is running (previous run may have left it paused). */
    XV_HdmiRxSs_ResumeAuxCapture();

    /* 3) Wait until the FIFO is full so we print a full snapshot from a
     *    steady stream. Bounded polling loop - if the HDMI source isn't
     *    producing packets we give up after ~a few seconds. */
    LOGI("AUX", "Capturing AUX packets (filling FIFO) ...");

    const uint32_t FILL_WAIT_MAX = 20000000u;   /* coarse upper bound */
    uint32_t       wait_iters    = 0;
    while (!XV_HdmiRxSs_IsAuxFifoOverflow() && wait_iters < FILL_WAIT_MAX) {
        wait_iters++;
    }

    if (!XV_HdmiRxSs_IsAuxFifoOverflow()) {
        LOGW("AUX", "Timeout waiting for a full FIFO (count=%u)",
             (unsigned)XV_HdmiRxSs_GetAuxFifoCount());
    }

    /* 4) Pause writes so the FIFO doesn't refill while we drain. */
    XV_HdmiRxSs_StopAuxCapture();

    /* 5) Nothing to drain if the FIFO is somehow empty now. */
    if (XV_HdmiRxSs_IsAuxFifoEmpty()) {
        XV_HdmiRxSs_ResumeAuxCapture();
        return;
    }

    /* 6) Snapshot state ONCE at start. */
    uint8_t count_start    = XV_HdmiRxSs_GetAuxFifoCount();
    uint8_t overflow_start = XV_HdmiRxSs_IsAuxFifoOverflow();

    snprintf(msg, sizeof(msg),
             "\r\n====== AUX FIFO drain : count=%u overflow=%u ======\r\n",
             (unsigned)count_start, (unsigned)overflow_start);
    UART_polled_tx_string(&g_uart, (const uint8_t *)msg);

    /* 4) Drain every packet currently in the FIFO. */
    while (XV_HdmiRxSs_GetAuxiliary(&pkt)) {
        snprintf(msg, sizeof(msg),
                 "\r\n[pkt %lu] HB0=0x%02X HB1=0x%02X HB2=0x%02X ECC=0x%02X\r\n",
                 (unsigned long)pkt_idx,
                 pkt.Header.Byte[0], pkt.Header.Byte[1],
                 pkt.Header.Byte[2], pkt.Header.Byte[3]);
        UART_polled_tx_string(&g_uart, (const uint8_t *)msg);

        /* 32 data bytes, 16 per line */
        UART_polled_tx_string(&g_uart, (const uint8_t *)"  DATA:");
        for (i = 0; i < 32; i++) {
            if ((i & 0x0F) == 0) {
                snprintf(msg, sizeof(msg), "\r\n   [%02d] ", i);
                UART_polled_tx_string(&g_uart, (const uint8_t *)msg);
            }
            snprintf(msg, sizeof(msg), "%02X ", pkt.Data.Byte[i]);
            UART_polled_tx_string(&g_uart, (const uint8_t *)msg);
        }
        UART_polled_tx_string(&g_uart, (const uint8_t *)"\r\n");

        /* Identify all known aux packet types */
        switch (pkt.Header.Byte[0]) {
            /* Control / Data Island packets */
            case 0x03u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> GCP (General Control Packet)\r\n");
                break;
            case 0x04u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> ACP (Audio Content Protection)\r\n");
                break;
            case 0x05u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> ISRC1\r\n");
                break;
            case 0x06u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> ISRC2\r\n");
                break;
            case 0x0Au:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> Gamut Metadata\r\n");
                break;

            /* InfoFrames (HB0 = 0x80 | type) */
            case 0x81u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> VSIF (Vendor Specific InfoFrame)\r\n");
                break;
            case 0x82u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> AVI InfoFrame\r\n");
                break;
            case 0x83u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> SPD (Source Product Descriptor)\r\n");
                break;
            case 0x84u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> Audio InfoFrame\r\n");
                break;
            case 0x85u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> MPEG Source InfoFrame\r\n");
                break;
            case 0x87u:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> DRM / HDR InfoFrame\r\n");
                break;

            /* Audio-related (filtered by HW - should NOT appear) */
            case 0x00u: case 0x01u: case 0x02u: case 0x07u:
            case 0x08u: case 0x09u: case 0x0Bu: case 0x0Cu:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> audio/null (unexpected - should be filtered)\r\n");
                break;

            default:
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"   --> unknown / reserved\r\n");
                break;
        }

        pkt_idx++;
         count_start    = XV_HdmiRxSs_GetAuxFifoCount();
             overflow_start = XV_HdmiRxSs_IsAuxFifoOverflow();

            snprintf(msg, sizeof(msg),
                     "\r\n====== AUX FIFO drain : count=%u overflow=%u ======\r\n",
                     (unsigned)count_start, (unsigned)overflow_start);
            UART_polled_tx_string(&g_uart, (const uint8_t *)msg);
    }

    /* 5) Summary once at end */
    hdmi_log_raw("\r\n");
    LOGI("AUX", "Dump complete: %lu packet(s)", (unsigned long)pkt_idx);

    /* 6) Resume capture for next time */
    XV_HdmiRxSs_ResumeAuxCapture();
}

