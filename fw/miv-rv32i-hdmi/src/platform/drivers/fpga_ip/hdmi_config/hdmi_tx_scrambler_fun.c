/*=================================================================================================
 * File Name       : hdmi_tx_scrambler_fun.c
 * Description     : HDMI TX scrambling control: TX scrambler data-path selection and the sink
 *                   SCDC set-up over the TX DDC (TMDS_Config, Scrambling_Status, status flags).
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
#include "hdmi_edid_parser.h"
#include "drivers/fpga_ip/hdmi_config/HDMI_GLOBALS.h"
UART_instance_t g_uart;

extern void reset_hpd_state(void);
/* TX scrambler / SCDC state last programmed into the sink: 1 = enabled (SCDC 0x21 confirmed),
 * 0 = disabled, -1 = unknown (not programmed, failed, or sink disconnected). hpd_detection()
 * uses it to skip a second identical SCDC setup after every reconfigure. */
int32_t g_tx_scr_state = -1;
/* Print the sink EDID only when its contents change, so repeated bring-ups / reconnects
 * of the same monitor do not flood the console with identical 256-byte dumps. Uses a
 * 32-bit signature (byte sum + position-weighted sum) instead of a 256-byte copy. */
static void print_edid_if_changed(const uint8_t *edid)
{
    static uint32_t last_sig = 0xFFFFFFFFu;
    uint32_t sum = 0, wsum = 0, sig;
    char buf[8];
    for (int i = 0; i < 256; i++) { sum += edid[i]; wsum += (uint32_t)edid[i] * (uint32_t)(i + 1); }
    sig = (sum << 20) ^ wsum;
    if (sig == last_sig) { return; }
    last_sig = sig;
    UART_polled_tx_string(&g_uart, (const uint8_t *)"\r\n\r\nEDID:\r\n\r");
    for (int i = 0; i < 256; i++)
    {
        snprintf(buf, sizeof(buf), "%02X ", edid[i]);
        UART_send(&g_uart, (const uint8_t *)buf, strlen(buf));
        if (((i + 1) % 16) == 0) { UART_send(&g_uart, (const uint8_t *)"\r\n", 2); }
    }
}

/**
 * Enables TX scrambling: selects the scrambler data path, reads the sink EDID and SCDC
 * versions, writes SCDC TMDS_Config (scrambling, 1/40 clock ratio) and waits for the sink
 * Scrambling_Status.
 */
void hdmi2p0_scambler_en()
{
       uint32_t scrambler_en = 0x01;
       uint32_t xcvr_data_lane0  = 0x02;
       axi4litewrite(SCRAMBLER_IP_EN,scrambler_en);
       axi4litewrite(XCVR_DATA_LANE_0_SEL,xcvr_data_lane0);
    //HDMI FUNCTIONS
    //I2C INITIALIZATION
    HDMI_I2C_INIT();
    uint8_t edid[256]= {0};
    //EDID READING
    i2c_write_read_hdmi_tx_edid_0(1u,128u,edid);
    //edid printing
#if 1
    print_edid_if_changed(edid);   /* dump only when the sink EDID changes */
#endif
    /* Decode CTA-861 extension and print 4K60 / HDR / YUV420 support. */
    //edid_print_capabilities(edid);
    //sink version
    i2c_write_read_hdmi_tx_sink_version(1u,1);
    //source version
    i2c_write_read_hdmi_tx_source_version(2u,1);
    //scrambler_enable
    i2c_write_read_hdmi_tx_scdc(2,1);
    // READING SCRAMBLER STATUS
    {
        uint8_t scdc_scr = 0, scdc_clk = 0;
        i2c_write_read_hdmi_tx_scdc_scr(1u, 1, &scdc_scr);
        LOGI("SCDC", "Sink Scrambling_Status (SCDC 0x21) = 0x%02X - scrambling %s",
             scdc_scr, (scdc_scr & 0x1) ? "active" : "not active yet");

        /* Scrambler handshake has settled (status read). Clear any pending reconfigure
         * request so a stray g_ext_irq cannot retrigger the bring-up in a loop. If the
         * sink reports enabled=1 immediately (common at 4K60) the retry block below is
         * skipped, so clear here to cover that case too. */
        if ((scdc_scr & 0x1) == 0x1u) {
            g_ext_irq = 0;
        }

         /* If scrambler not yet enabled at sink, poll SCDC 0x21 until bit0=1
         * or max retries exhausted. */
        if ((scdc_scr & 0x1) == 0u) {
            const uint32_t SCR_MAX_RETRIES = 200u;
            uint32_t retry = 0u;
            LOGI("SCDC", "Waiting for sink Scrambling_Status (SCDC 0x21) = 1 ...");
            while ((scdc_scr & 0x1) == 0u && retry < SCR_MAX_RETRIES) {
                /* Re-issue the SCDC 0x20 write on every retry, so that a single
                 * lost (NACKed or timed-out) DDC write does not stall the
                 * handshake. */
                i2c_write_read_hdmi_tx_scdc(2, 1);
                i2c_write_read_hdmi_tx_scdc_scr(1u, 1, &scdc_scr);
                retry++;
            }
            if ((scdc_scr & 0x1) == 0x1) {
                LOGI("SCDC", "Sink scrambling active after %lu retries", (unsigned long)retry);
                g_ext_irq=0;
                //axi4litewrite(HDMI_TX_RESET, 0x1);
            } else {
                LOGE("SCDC", "Sink scrambling not active: SCDC 0x21 = 0x%02X after %lu retries - retrying via hot-plug",
                     scdc_scr, (unsigned long)retry);
                g_tx_scr_state = -1;   /* failed: let the hpd_detection() retry run */
                reset_hpd_state();
                return;
            }
        }

        // READING CLOCL LOCK BIT
        i2c_write_read_hdmi_tx_scdc_clk(1u, 1, &scdc_clk);
#if 0
        snprintf(print_buf, sizeof(print_buf),
                 "[TX SCDC 0x40 Status Flags]    = 0x%02X (ClkLock=%u Ch0=%u Ch1=%u Ch2=%u)\r\n",
                 scdc_clk,
                 (unsigned)((scdc_clk >> 0) & 0x1),
                 (unsigned)((scdc_clk >> 1) & 0x1),
                 (unsigned)((scdc_clk >> 2) & 0x1),
                 (unsigned)((scdc_clk >> 3) & 0x1));
        UART_polled_tx_string(&g_uart, (const uint8_t *)print_buf);
#endif
    }
    g_tx_scr_state = 1;        /* sink scrambling enabled and confirmed */
}
/**
 * Periodic SCDC refresh while scrambling: re-writes SCDC TMDS_Config and prints the sink
 * status flags (SCDC 0x40).
 */
void hdmi2p0tx_i2c_fun()
{
       uint32_t scrambler_en = 0x01;
       uint32_t xcvr_data_lane0  = 0x02;
       axi4litewrite(SCRAMBLER_IP_EN,scrambler_en);
       axi4litewrite(XCVR_DATA_LANE_0_SEL,xcvr_data_lane0);
    //HDMI FUNCTIONS
    //I2C INITIALIZATION
    HDMI_I2C_INIT();
    //sink version
    //i2c_write_read_hdmi_tx_sink_version(1u,1);
    //source version
    //i2c_write_read_hdmi_tx_source_version(2u,1);
    //scrambler_enable
    i2c_write_read_hdmi_tx_scdc(2,1);
    // READING SCRAMBLER STATUS
    //i2c_write_read_hdmi_tx_scdc_scr(1u,1,NULL);
    // READING CLOCL LOCK BIT
    {
        uint8_t scdc_clk = 0;
        i2c_write_read_hdmi_tx_scdc_clk(1u, 1, &scdc_clk);
        LOGI("SCDC", "Sink status flags (SCDC 0x40) = 0x%02X: clock %s, lane lock ch0/1/2 = %u/%u/%u",
             scdc_clk, (scdc_clk & 0x1) ? "detected" : "NOT detected",
             (unsigned)((scdc_clk >> 1) & 0x1),
             (unsigned)((scdc_clk >> 2) & 0x1),
             (unsigned)((scdc_clk >> 3) & 0x1));
    }
}
/**
 * Disables TX scrambling: selects the non-scrambled data path, reads the sink EDID and SCDC
 * versions and clears SCDC TMDS_Config.
 */
void hdmi2p0_scambler_disable()
{
       uint32_t scrambler_en = 0x00;
       uint32_t xcvr_data_lane0  = 0x01;
       axi4litewrite(SCRAMBLER_IP_EN,scrambler_en);
       axi4litewrite(XCVR_DATA_LANE_0_SEL,xcvr_data_lane0);
    //HDMI FUNCTIONS
    //I2C INITIALIZATION
    HDMI_I2C_INIT();
    uint8_t edid[256]= {0};
    //EDID READING
    i2c_write_read_hdmi_tx_edid_0(1u,128u,edid);
    //edid printing
#if 1
    print_edid_if_changed(edid);   /* dump only when the sink EDID changes */
#endif
#if 0
    uint8_t edid_dec;
       uint8_t array1[256] = {0};
       for (int i = 0; i < 256; i++)
       {
           edid_dec= edid[i] ;
           UInt8ToChar(edid_dec,array1);
           UART_send(&g_uart,array1,sizeof(array1));
       }
#endif
       //edid_print_capabilities(edid);
    //sink version
    i2c_write_read_hdmi_tx_sink_version(1u,1);
    //source version
    i2c_write_read_hdmi_tx_source_version(2u,1);
    //scrambler_enable
    i2c_write_read_hdmi_tx_scdc_disable(2,1);
    g_ext_irq = 0;
    g_tx_scr_state = 0;        /* sink scrambling disabled */
#if 0
    // READING SCRAMBLER STATUS
    {
        uint8_t scdc_scr = 0, scdc_clk = 0;
        char print_buf[64];
        i2c_write_read_hdmi_tx_scdc_scr(1u, 1, &scdc_scr);
        snprintf(print_buf, sizeof(print_buf),
                 "\r\n[TX SCDC 0x21 Scrambler Status] = 0x%02X (enabled=%u)\r\n",
                 scdc_scr, (unsigned)(scdc_scr & 0x1));
        UART_polled_tx_string(&g_uart, (const uint8_t *)print_buf);

        // READING CLOCL LOCK BIT
        i2c_write_read_hdmi_tx_scdc_clk(1u, 1, &scdc_clk);
        snprintf(print_buf, sizeof(print_buf),
                 "[TX SCDC 0x40 Status Flags]    = 0x%02X (ClkLock=%u Ch0=%u Ch1=%u Ch2=%u)\r\n",
                 scdc_clk,
                 (unsigned)((scdc_clk >> 0) & 0x1),
                 (unsigned)((scdc_clk >> 1) & 0x1),
                 (unsigned)((scdc_clk >> 2) & 0x1),
                 (unsigned)((scdc_clk >> 3) & 0x1));
        UART_polled_tx_string(&g_uart, (const uint8_t *)print_buf);
    }
#endif
}
