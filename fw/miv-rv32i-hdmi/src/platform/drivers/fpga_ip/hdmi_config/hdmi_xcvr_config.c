/*=================================================================================================
 * File Name       : hdmi_xcvr_config.c
 * Description     : HDMI bring-up and monitoring: data-rate and scrambling detection, RX/TX
 *                   transceiver and pixel-clock (CCC) configuration, lock / alignment / video
 *                   wait functions, TX SCDC set-up, and the periodic monitor tasks (InfoFrame
 *                   bridging, source, hot-plug and lane-lock detection).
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
#include "hal/hal.h"
#include "miv_rv32_hal/miv_rv32_hal.h"
#include "drivers/fpga_ip/CoreGPIO/core_gpio.h"
#include "../boards/polarfire-video-kit/miv-rv32-design/fpga_design_config/fpga_design_config.h"
#include "drivers/CoreAXI4-Lite/AXI4-Lite.h"
#include "drivers/fpga_ip/CoreUARTapb/core_uart_apb.h"
#include "drivers/fpga_ip/hdmi_config/HDMI_GLOBALS.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_types.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_log.h"

gpio_instance_t g_gpio_out;
UART_instance_t g_uart;

#define LED1 GPIO_2
#define LED2 GPIO_3
#define LED3 GPIO_4
#define LED4 GPIO_5

uint32_t data_rate=0;
uint32_t scram_status=0;
uint8_t color_depth=0;
int32_t prev_hpd_tx_detect;   /* global variable */
extern int32_t g_tx_scr_state; /* hdmi_tx_scrambler_fun.c: SCDC state last programmed (-1 unknown) */

/* 1 = no HDMI source connected (DATA_RATE reads 0). While set: "no source" is reported only
 * once, lane-lock loss does not trigger reconfiguration, and the first non-zero data rate
 * starts one bring-up ("HDMI source connected"). */
static uint8_t s_no_source = 0;
/* SCRAM_STATUS used by the last bring-up (0xFF = none yet). If the source changes its SCDC
 * scrambling setting afterwards (late SCDC write, mode change), error_detection() reconfigures. */
static uint32_t s_cfg_scram = 0xFFu;
/* 1 = a colour-depth change re-programmed the pixel clock and the TX reset release is
 * pending: it is done at the END of the monitor tick, after all InfoFrames were updated. */
static uint8_t s_tx_release_pending = 0;
/* Stale-SCDC recovery. At an ambiguous TMDS clock (148.5 / 111.375 / 92.8 MHz) the x40 /
 * scrambled decision rests only on SCDC 0x20. A source that once enabled scrambling and then
 * switched to an unscrambled mode for an EDID without SCDC never clears 0x20, so the RX keeps
 * configuring x40 with the descrambler on and never aligns. s_cfg_ambiguous: the last
 * bring-up used such a clock. s_stale_scdc_step: 0 = normal; 1 = SCDC cleared once after an
 * alignment failure (retry unscrambled); a second failure then toggles HPD so that a source
 * that really sends a scrambled link re-writes SCDC. Reset to 0 after a successful bring-up. */
static uint8_t s_cfg_ambiguous   = 0;
static uint8_t s_stale_scdc_step = 0;
/* 1 = the last wait_for_rx_pll_lock() / wait_for_hdmi_rx_aux_ready() ended on its time-out.
 * 0 = it succeeded or was cut short by a new RX event (g_ext_irq, e.g. a late SCDC write):
 * such an early exit is not a failure of the configuration and must not start the
 * stale-SCDC recovery - the pending reconfiguration simply runs next. */
static uint8_t s_wait_timed_out  = 0;
/* 1 = the stale-SCDC recovery has already run for the connected source. It runs at most once
 * per source connection (reset at power-up and when the source disconnects), so it can cause
 * at most one extra HPD toggle: every HPD toggle makes the source (e.g. a laptop) drop and
 * re-detect the display, which blinks its screen. */
static uint8_t s_stale_scdc_used = 0;
void hdmi_rx_hpd_toggle(void);     /* hdmi_rx_functions.c */
/* Second step of the stale-SCDC recovery: called after ANY failed bring-up. If the previous
 * bring-up cleared SCDC and retried unscrambled (step 1) and that also failed (RX PLL or
 * alignment), the source really sends a scrambled link: toggle HPD so it re-links and writes
 * SCDC again, which brings the next bring-up back to x40 scrambled. */
static void stale_scdc_escalate(void)
{
    if (s_stale_scdc_step == 1u && s_wait_timed_out != 0u)
    {
        LOGW("RX", "Unscrambled retry after the SCDC clear failed - toggling HPD so the source re-links");
        s_stale_scdc_step = 0u;
        hdmi_rx_hpd_toggle();          /* SCDC reset + HPD low/high, requests a bring-up */
    }
}
/**
 * Returns 1 while an HDMI source is connected (DATA_RATE not zero), otherwise 0.
 */
uint8_t hdmi_rx_source_present(void)
{
    return (s_no_source == 0u) ? 1u : 0u;
}

/* Forward declarations */
void edid_load_functions(void);   /* (re)load RX EDID: monitor raw, else 4K60 fallback */
extern uint8_t g_edid_from_monitor;     /* 1 = RX already presents the monitor EDID */
void hdmi2p0tx_i2c_fun(void);
void hdmi2p0_scambler_disable(void);
void hdmi2p0_scambler_en(void);
void bridge_avi_rx_to_tx_custom(void);
uint8_t bridge_gcp_rx_to_tx(void);
void bridge_drm_rx_to_tx(void);
void hdmi_rx_debug_decode(uint32_t dbg, hdmi_rx_debug_t *d);
void bridge_avi_monitor(void);
void bridge_drm_monitor(void);
void bridge_vsif_monitor(void);
void bridge_audio_info_monitor(void);
void bridge_vsif_rx_to_tx(void);
void bridge_audio_info_rx_to_tx(void);
void timer_call_function_test(void);
uint8_t bridge_gcp_monitor(uint8_t *color_depth);
uint32_t timer_call_function(void);
/* Wait-loop timeouts, in loop iterations. Every wait_for_*() function keeps its own counter,
 * reset on entry. WAIT_TIMEOUT_AUX_LOOPS must cover a normal phase-alignment lock (about two
 * frames); see wait_for_hdmi_rx_aux_ready(). */
#define WAIT_TIMEOUT_LOOPS      300000u
#define WAIT_TIMEOUT_AUX_LOOPS  150000u
uint8_t wait_for_rx_pll_lock(void);
uint8_t wait_for_hdmi_rx_aux_ready(final_data_rate);
uint8_t wait_for_hdmi_rx_video_ready(void);
uint8_t wait_for_ccc_pll_lock(void);
uint32_t wait_for_pll_lock(void);
void bridge_aux_tx_custom(void);         /* hdmi_rx_tx_bridge.c: load the selected TX AUX packet */

/**
 * Programs the RX/TX transceiver lanes and PLLs for the given TMDS data rate (Mbps per lane).
 */
void update_hdmi_xcvr_speed(double datarate)
{
    GPIO_set_output(&g_gpio_out,GPIO_1,0);//sync polarity normal
    double buffer = 20.0;
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110104C)=0x33;//DES_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101078)=0x3; //SER_RSTPD

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110204C)=0x33;//DES_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102078)=0x3; //SER_RSTPD

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110404C)=0x33;//DES_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104078)=0x3; //SER_RSTPD

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110804C)=0x33;//DES_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108078)=0x3; //SER_RSTPD

#if 0
    if (datarate >= (5940 - buffer) && datarate <= (5940 + buffer))
        {
            //ccc for cdr ref clk - PLL_SW_0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8400008 ) = 0x00000100;//PLL_REF_FB
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x840000C ) = 0x00000000;//PLL_FRACN
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8400010 ) = 0x01000800;//PLL_DIV_0_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8400024 ) = 0x00000001;//SSCG_REG_0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x840002C ) = 0x00000020;//SSCG_REG_2
            //pma lane 0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x0000002A;//DES_CDR_CTRL_2//
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004024F;//DES_CDR_CTRL_3//
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x0000002A;//DES_DFEEM_CTRL_1//
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000002;//DES_DFE_CTRL_2//
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000002;//DES_EM_CTRL_2//
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00000228;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

            //pma lane 3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x0000002A;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004024F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000002;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000002;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00000228;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x0000002A;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004024F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000002;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000002;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00000228;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x0000002A;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004024F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000002;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000002;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00000228;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //Tx pll
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x0028000F;//TXPLL_DIV_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x01000000;//TXPLL_DIV_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00F8005d;//TXPLL_JA_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x000402ee;//TXPLL_JA_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09b40019;//TXPLL_JA_4
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x45CC899F;//TXPLL_JA_5
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x00010709;//TXPLL_JA_6
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x0710F22E;//TXPLL_JA_7
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180028;//TXPLL_JA_9
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003c ) = 0x00000000;//TXPLL_JA_10
            //
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00000000;//SPARE
        }

        else if(datarate >= (2970 - buffer) && datarate <= (2970 + buffer))
        {
            //ccc for cdr ref clk - PLL_SW_0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8400008 ) = 0x00000100;//PLL_REF_FB
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x840000C ) = 0x00000000;//PLL_FRACN
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8400010 ) = 0x01000800;//PLL_DIV_0_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8400024 ) = 0x00000001;//SSCG_REG_0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x840002C ) = 0x00000020;//SSCG_REG_2
            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000073;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

            //pma lane 0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000073;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //pma lane 3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000073;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //pma lane 2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000073;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //Tx pll
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x0028000F;//TXPLL_DIV_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x01000000;//TXPLL_DIV_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x01000030;//TXPLL_JA_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00000855;//TXPLL_JA_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09AD0019;//TXPLL_JA_4
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x45C7899B;//TXPLL_JA_5
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x00010709;//TXPLL_JA_6
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x071177E7;//TXPLL_JA_7
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180028;//TXPLL_JA_9
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003c ) = 0x00000000;//TXPLL_JA_10
            //
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
            //
        }
#endif
#if 1


    if (datarate >= (5940 - buffer) && datarate <= (5940 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x0000002A;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004024F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000002;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000002;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00000228;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x0000002A;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004024F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000002;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000002;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00000228;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x0000002A;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004024F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000002;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000002;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00000228;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x0000002A;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004024F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x0000002A;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000002;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000002;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00000228;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //Tx pll

        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00140008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x01000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0064;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00040320;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x08CF0019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x11CA899E;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01000608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07111B85;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180014;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00000000;//SPARE
    }
    else if(datarate >= (2970 - buffer) && datarate <= (2970 + buffer))
        {
            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

            //pma lane 0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //pma lane 3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //pma lane 2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x15;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400c ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x15;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x1;//DES_EM_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00002214;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000071;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
            //Tx pll
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00140008;//TXPLL_DIV_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x01000000;//TXPLL_DIV_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0032;//TXPLL_JA_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x08CF0019;//TXPLL_JA_4
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x11CA899E;//TXPLL_JA_5
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01000608;//TXPLL_JA_6
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07111B85;//TXPLL_JA_7
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180014;//TXPLL_JA_9
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003c ) = 0x00000000;//TXPLL_JA_10
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
            //
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
            //

        }
#if 1
    else if(datarate >= (4455 - buffer) && datarate <= (4455 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000021E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000021E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000021E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000021E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001E0008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x02000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0064;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00040320;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x099B0019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0xD197CD3B;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x1E01060A;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07111101;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001E;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE

    }

    else if(datarate >= (3712 - buffer) && datarate <= (3712 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00000219;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00000219;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00000219;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00000219;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000070;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00190008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x02000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0064;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00040320;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09820019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x2BFDABC5;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x00000608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07110C93;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180019;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE

    }
    else if(datarate >= (2227 - buffer) && datarate <= (2227 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000241E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000241E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000241E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000241E;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1
        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001E0008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x02000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0032;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x099B0019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0xD197CD3B;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x1E01060A;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07111101;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001E;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE

    }
    else if(datarate >= (1856 - buffer) && datarate <= (1856 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00002832;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00002832;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00002832;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //pma lane 2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00002832;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000071;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101491D;//DES_DFE_CAL_CTRL_1

        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00190008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x02000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0032;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x000007D0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09820019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x2BFDABC5;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x00000608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07110C93;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180019;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
    }
    else if(datarate >= (1113 - buffer) && datarate <= (1113 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000481e;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000481e;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000481e;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000481e;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001E0008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x02000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0019;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00000FA0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x099B0019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0xD197CD3B;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x1E01060A;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07111101;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001E;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
    }
    else if(datarate >= (1485 - buffer) && datarate <= (1485 + buffer))
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00004414;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00004414;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00004414;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1
        //pma lane 2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00004414;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1
        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00140008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x01000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0019;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00000FA0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x08CF0019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x11CA899E;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01000608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07111B85;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180014;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE

    }
    else if(datarate >= (928 - buffer) && datarate <= (928 + buffer))//not tested
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00004819;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00004819;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00004819;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1
        //pma lane 2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00004819;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000073;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1
        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00190008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x02000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x00FA0019;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00000FA0;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09820019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x2BFDABC5;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x00000608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x07110C93;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180019;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
    }
    else if(datarate >= (742 - buffer) && datarate <= (742 + buffer))//not tested
    {
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x00006814;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x00006814;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x00006814;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1
        //pma lane 2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x00006814;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1
        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x00140008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x01000000;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x0104000D;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00001F40;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x08CF0019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x1163899B;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01010608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x0711BDC6;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x00000000;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x00180014;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE

    }
    else if(datarate >= (1080 - buffer) && datarate <= (1080 + buffer))//not tested
        {
            GPIO_set_output(&g_gpio_out,GPIO_1,1);//sync polarity invert
            //pma lane 0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000EB28;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000EB28;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000EB28;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000EB28;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //Tx pll
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001D0008;//TXPLL_DIV_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x021745D1;//TXPLL_DIV_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x0104000D;//TXPLL_JA_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00001F40;//TXPLL_JA_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09960019;//TXPLL_JA_4
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x198FC7E1;//TXPLL_JA_5
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01010608;//TXPLL_JA_6
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x0711CD9A;//TXPLL_JA_7
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x001745D1;//TXPLL_JA_8
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001D;//TXPLL_JA_9
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
            //
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
        }
    else if(datarate >= (594 - buffer) && datarate <= (594 + buffer))//not tested
        {
            //pma lane 0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000EB16;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000EB16;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000EB16;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000EB16;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //Tx pll
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001D0008;//TXPLL_DIV_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x021745D1;//TXPLL_DIV_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x0104000D;//TXPLL_JA_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00001F40;//TXPLL_JA_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09960019;//TXPLL_JA_4
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x198FC7E1;//TXPLL_JA_5
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01010608;//TXPLL_JA_6
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x0711CD9A;//TXPLL_JA_7
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x001745D1;//TXPLL_JA_8
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001D;//TXPLL_JA_9
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
            //
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
        }
    else if(datarate >= (540 - buffer) && datarate <= (540 + buffer))//not tested
    {

        GPIO_set_output(&g_gpio_out,GPIO_1,1);//sync polarity invert
        //pma lane 0
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
        //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000E810;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000EB14;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
        //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000E810;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000EB14;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
        //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000E810;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000EB14;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //pma lane 2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
        //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000E810;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000EB14;//DES_RXPLL_DIV
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000075;//SER_CLK_CTRL
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

        //Tx pll
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001D0008;//TXPLL_DIV_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x021745D1;//TXPLL_DIV_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x0104000D;//TXPLL_JA_1
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00001F40;//TXPLL_JA_2
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09960019;//TXPLL_JA_4
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x198FC7E1;//TXPLL_JA_5
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01010608;//TXPLL_JA_6
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x0711CD9A;//TXPLL_JA_7
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x001745D1;//TXPLL_JA_8
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001D;//TXPLL_JA_9
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
        //
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
    }
    else if(datarate >= (270 - buffer) && datarate <= (270 + buffer))//not tested
        {

            GPIO_set_output(&g_gpio_out,GPIO_1,1);//sync polarity invert
            //pma lane 0
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110100C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110102C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101040 ) = 0x0000EB0a;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11010D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110800C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110802C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108040 ) = 0x0000EB0a;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11080D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110200C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110202C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102040 ) = 0x0000EB0a;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11020D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //pma lane 2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104008 ) = 0x00000015;//DES_CDR_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110400C ) = 0x0004014F;//DES_CDR_CTRL_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104010 ) = 0x00000015;//DES_DFEEM_CTRL_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104024 ) = 0x04000001;//DES_DFE_CTRL_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110402C ) = 0x00000001;//DES_EM_CTRL_2
            //*(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000E810;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104040 ) = 0x0000EB0a;//DES_RXPLL_DIV
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104074 ) = 0x00000075;//SER_CLK_CTRL
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x11040D4 ) = 0x0101481D;//DES_DFE_CAL_CTRL_1

            //Tx pll
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x1;//TXPLL_JA_RST
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110010 ) = 0x001D0008;//TXPLL_DIV_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110014 ) = 0x021745D1;//TXPLL_DIV_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110018 ) = 0x0104000D;//TXPLL_JA_1
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111001c ) = 0x00001F40;//TXPLL_JA_2
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110020 ) = 0x00020190;//TXPLL_JA_3
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110024 ) = 0x09960019;//TXPLL_JA_4
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110028 ) = 0x198FC7E1;//TXPLL_JA_5
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111002c ) = 0x01010608;//TXPLL_JA_6
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110030 ) = 0x0711CD9A;//TXPLL_JA_7
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110034 ) = 0x001745D1;//TXPLL_JA_8
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110038 ) = 0x0018001D;//TXPLL_JA_9
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x111003C ) = 0x00000000;//TXPLL_JA_10
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1110040 ) = 0x0;//TXPLL_JA_RST
            //
            *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x2110190 ) = 0x00F00000;//SPARE
        }
#endif
#endif

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1101078)=0x1;//SER_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110104C)=0x30;//DES_RSTPD

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1102078)=0x1;//SER_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110204C)=0x30;//DES_RSTPD

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1104078)=0x1;//SER_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110404C)=0x30;//DES_RSTPD

    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x1108078)=0x1;//SER_RSTPD
    *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110804C)=0x30;//DES_RSTPD

}
/**
 * Sets the RX and TX pixel-clock (CCC) PLL dividers for the given GCP colour depth.
 */
void update_ccc_rx_tx(uint8_t color_depth)
{
    if (color_depth == HDMI_COLOR_DEPTH_10BIT)
    {
        /* 10-bit color depth */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8040010) = 0x01000A00; /* CCC TX PLL_DIV_0_1 */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8080010) = 0x01000A00; /* CCC RX PLL_DIV_0_1 */
    }
    else if (color_depth == HDMI_COLOR_DEPTH_12BIT)
    {
        /* 12-bit color depth */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8040010) = 0x01000C00; /* CCC TX PLL_DIV_0_1 */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8080010) = 0x01000C00; /* CCC RX PLL_DIV_0_1 */
    }
    else if (color_depth == HDMI_COLOR_DEPTH_16BIT)
    {
        /* 16-bit color depth */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8040010) = 0x01001000; /* CCC TX PLL_DIV_0_1 */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8080010) = 0x01001000; /* CCC RX PLL_DIV_0_1 */
    }
    else
    {
        /* 8-bit color depth (default) */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8040010) = 0x01000800; /* CCC TX PLL_DIV_0_1 */
        *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8080010) = 0x01000800; /* CCC RX PLL_DIV_0_1 */
    }
}
/**
 * Coarse busy-wait loop (about 1.6 s at 50 MHz with the -O0 debug build).
 */
void delay()
{
    for(uint32_t i=0; i<50; i++)
    {
        for(uint32_t j=0; j<50000; j++);
    }
}
/* 1/50 of delay(): same loop body, so it scales with delay() whatever the build options.
 * Used to replace the fixed delay() waits by "poll, stop as soon as the condition holds". */
static void delay_slice(void)
{
    for(uint32_t j=0; j<50000; j++);
}
#define DELAY_SLICES_FULL    50u   /* 50 slices = one delay(): upper bound of every poll below */

/* RX PLL / CDR lock of the 3 TMDS lanes (same bits as wait_for_rx_pll_lock) */
static int rx_pll_locked(void)
{
    uint32_t lane0 = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110103C);
    uint32_t lane1 = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110203C);
    uint32_t lane2 = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110403C);
    return ((lane0 >> 22) & 0x1u) && ((lane1 >> 22) & 0x1u) && ((lane2 >> 22) & 0x1u);
}
/**
 * Configures the transceiver for the given data rate, waits (bounded) for the RX PLL lock and
 * releases the RX reset.
 */
void hdmi_xcvr_config(double datarate)
{
    //axi4litewrite(HDMI_RESET, 0x1);
    //delay();
    update_hdmi_xcvr_speed(datarate);
    /* Wait until the RX PLL locks (plus one slice to settle), at most one delay() period.
     * wait_for_rx_pll_lock() checks the lock again afterwards. */
    for (uint32_t s = 0; s < DELAY_SLICES_FULL; s++)
    {
        if (rx_pll_locked())
        {
            delay_slice();
            break;
        }
        delay_slice();
    }
    axi4litewrite(HDMI_RX_RESET, 0x1);
    axi4litewrite(HDMI_RX_RESET, 0x1);
    //delay();
    //axi4litewrite(HPD_CONTROL, 0x01);
}
/**
 * Monitor task: on a colour-depth change, re-programs the pixel clock, waits for the CCC PLL
 * and RX video, and schedules the TX reset release for the end of the monitor tick.
 */
void GCP_Monitor()
{
    uint8_t color_depth;
   if (bridge_gcp_monitor(&color_depth))
   {
       //UART_polled_tx_string(&g_uart,
                                  //(const uint8_t *)"\r\nColor Depth is changed\r\n");
       const char *depth_str;

           switch (color_depth)
           {
               case HDMI_COLOR_DEPTH_8BIT:
                   depth_str = "8-bit";
                   break;
               case 4:  /* Also 8-bit per HDMI spec */
                   depth_str = "8-bit";
                   break;
               case HDMI_COLOR_DEPTH_10BIT:
                   depth_str = "10-bit";
                   break;
               case HDMI_COLOR_DEPTH_12BIT:
                   depth_str = "12-bit";
                   break;
               case HDMI_COLOR_DEPTH_16BIT:
                   depth_str = "16-bit";
                   break;
               default:
                   depth_str = "Unknown";
                   break;
           }

       LOGI("INFO", "Colour depth changed to %s - updating pixel clock (CCC)", depth_str);
       update_ccc_rx_tx(color_depth);
       if (!wait_for_ccc_pll_lock())
       {
        return;
       }
       if (!wait_for_hdmi_rx_video_ready())
       {
           return;
       }
       s_tx_release_pending = 1;   /* released at the end of hdmi_monitor_tasks() */
       //delay();
   }
}
/* Data rates (Mbps) handled by update_hdmi_xcvr_speed(), same +/-20 tolerance.
 * Scrambled (x40, TMDS_Bit_Clock_Ratio 1/40): 5940, 4455, 3712.
 * Not scrambled (x10): 2970, 2227, 1856, 1485, 1113, 1080, 928, 742, 594, 540, 270.
 * A rate outside this list (e.g. 4320 = 108 MHz x 40, read while the source restarts its
 * TMDS clock) cannot be configured: the RX PLL would not lock. */
static int is_supported_datarate(double rate, uint32_t scrambled)
{
    static const double scr_rates[]   = { 5940, 4455, 3712 };
    static const double noscr_rates[] = { 2970, 2227, 1856, 1485, 1113, 1080, 928, 742, 594, 540, 270 };
    const double *list = (scrambled == 1U) ? scr_rates : noscr_rates;
    uint32_t n = (scrambled == 1U) ? (uint32_t)(sizeof(scr_rates) / sizeof(scr_rates[0]))
                                   : (uint32_t)(sizeof(noscr_rates) / sizeof(noscr_rates[0]));
    for (uint32_t i = 0; i < n; i++)
    {
        if (rate >= (list[i] - 20.0) && rate <= (list[i] + 20.0))
        {
            return 1;
        }
    }
    return 0;
}

#define DATARATE_RETRIES  12u   /* re-measure attempts for an unsupported / transient rate */
#define REMEASURE_WAIT_MS 120u   /* wait between re-measures (> 50 ms DATA_RATE update)   */
#define SCRAM_WAIT_MS     1600u  /* max wait for SCDC scrambling at an ambiguous clock;    */
                                 /* covers sources that write SCDC after starting the clock */

/**
 * Complete HDMI bring-up: measures the data rate and scrambling, configures the transceiver,
 * waits for RX PLL lock, alignment and video, programs the pixel clock, InfoFrames and TX
 * SCDC, then releases the TX reset.
 */
void hdmi_configuration()
{
    s_tx_release_pending = 0;                /* the bring-up releases the TX itself */
    GPIO_set_output(&g_gpio_out, GPIO_0, 0); //HDMI_RESET
    uint32_t rate_try = 0;
remeasure:
    data_rate = (uint32_t)axi4literead(DATA_RATE);//data rate read from the hardware double data_rate_r;
    double data_rate_r = (double)data_rate / 10000.0; // keeps decimals with this create a function
    if(data_rate_r==0)// False data rate on power cycle
    {
       if (s_no_source == 0u)
       {
           LOGW("RX", "No HDMI source connected - waiting for a source");
       }
       s_no_source = 1u;
       s_stale_scdc_used = 0u;   /* source gone: next source may use the recovery once */
       s_stale_scdc_step = 0u;
       hdmi_log_bringup_cancel("no HDMI source connected");
       return;
    }
    if (s_no_source != 0u)
    {
        LOGI("RX", "HDMI source detected");
        s_no_source = 0u;
    }
    /* SCRAM_STATUS (the source's SCDC Scrambling_Enable) is not always in step with the TMDS
     * clock: some sources start the 4K60 clock before they write SCDC 0x20, others clear
     * scrambling only some time after a mode change.
     * Both multipliers are possible only for an ambiguous clock (148.5 / 111.375 / 92.8 MHz,
     * where x10 and x40 both give a supported rate): there SCRAM_STATUS is polled until it
     * reads 1 or SCRAM_WAIT_MS has passed. For any other clock only one multiplier is valid:
     * SCRAM_STATUS is read once, and a stale value is caught by is_supported_datarate()
     * below. A later change of SCRAM_STATUS is detected by error_detection(), which then
     * requests a reconfiguration. */
    scram_status = (uint32_t)axi4literead(SCRAM_STATUS);
    s_cfg_ambiguous = 0;
    if (is_supported_datarate(data_rate_r * 40.0, 1U) && is_supported_datarate(data_rate_r * 10.0, 0U))
    {
        uint32_t t0 = hdmi_time_ms(), waited;
        s_cfg_ambiguous = 1;
        while (scram_status != 1U && (hdmi_time_ms() - t0) < SCRAM_WAIT_MS)
        {
            scram_status = (uint32_t)axi4literead(SCRAM_STATUS);
        }
        waited = hdmi_time_ms() - t0;
        if (scram_status == 1U && waited > 5u)
        {
            LOGI("RX", "Source set SCDC scrambling %lu ms after its clock (waited)", (unsigned long)waited);
        }
    }
    s_cfg_scram  = scram_status;
    double final_data_rate;
    uint32_t final_rate_print;
    if (scram_status == 1U)
    {
        final_data_rate = data_rate_r * 40.0;
        final_rate_print = (uint32_t)(data_rate_r * 40);
        GPIO_set_output(&g_gpio_out, LED1, 1);
    }
    else
    {
        final_data_rate = data_rate_r * 10.0;
        final_rate_print = (uint32_t)(data_rate_r * 10);
        GPIO_set_output(&g_gpio_out, LED1, 0);
    }
    LOGI("RX", "TMDS data rate %lu Mbps/lane, scrambling %s (TMDS clock %lu.%02lu MHz)",
         (unsigned long)final_rate_print, (scram_status == 1U) ? "ON (HDMI 2.0, 1/40)" : "OFF",
         (unsigned long)(data_rate / 10000u), (unsigned long)((data_rate % 10000u) / 100u));
    /* reject a data rate update_hdmi_xcvr_speed() cannot configure (transient reading while
     * the source restarts its clock); the RTL refreshes DATA_RATE every 50 ms, so re-measure */
    if (!is_supported_datarate(final_data_rate, scram_status))
    {
        if (++rate_try < DATARATE_RETRIES)
        {
            LOGW("RX", "Data rate %lu Mbps not supported / not stable - re-measuring (%lu/%u)",
                 (unsigned long)final_rate_print, (unsigned long)rate_try, DATARATE_RETRIES - 1u);
            hdmi_wait_ms(REMEASURE_WAIT_MS);   /* > 50 ms RTL DATA_RATE update period */
            goto remeasure;
        }
        LOGE("RX", "Data rate %lu Mbps not supported - configuration skipped", (unsigned long)final_rate_print);
        hdmi_log_bringup_end(0, "unsupported data rate");
        return;
    }
    hdmi_log_stage(STG_DATA_RATE);
    hdmi_xcvr_config(final_data_rate);
#if 1
    if (!wait_for_rx_pll_lock())
    {
        //goto repeat;
        LOGE("XCVR", "RX PLL not locked");
        hdmi_log_bringup_end(0, "RX PLL not locked");
        stale_scdc_escalate();   /* the unscrambled retry after an SCDC clear did not work */
        return;
    }
#endif
    hdmi_log_stage(STG_RX_PLL);
#if 1
    if (!wait_for_hdmi_rx_aux_ready(final_data_rate))
    {
        //goto repeat;
        LOGE("RX", "RX not aligned / aux data not ready");
        hdmi_log_bringup_end(0, "RX alignment (aux ready) timeout");
        /* Stale-SCDC recovery (see s_stale_scdc_step). Only for an ambiguous clock that was
         * configured scrambled AND with no lane locked: the phase aligners lock only on the
         * SSCP of a real scrambled stream, so any locked lane (e.g. R/G/B = 1/0/1) proves the
         * scrambled configuration is right and only a normal retry is needed. */
        if (s_wait_timed_out == 0u)
        {
            /* cut short by a new RX event: not a failure, the pending reconfigure runs next */
        }
        else if (s_stale_scdc_step == 0u && s_stale_scdc_used == 0u &&
                 s_cfg_ambiguous != 0u && scram_status == 1U)
        {
            hdmi_rx_debug_t dbg;
            hdmi_rx_debug_decode(axi4literead(HDMI_RX_DEBUG), &dbg);
            if (dbg.lock_r == 0u && dbg.lock_g == 0u && dbg.lock_b == 0u)
            {
                LOGW("RX", "No lane locked at %lu Mbps scrambled - SCDC scrambling flag may be stale: "
                     "clearing SCDC and retrying unscrambled", (unsigned long)final_rate_print);
                axi4litewrite(SCDC_RST_REG, 0x01);
                hdmi_wait_ms(2u);
                axi4litewrite(SCDC_RST_REG, 0x00);
                s_cfg_scram       = 0xFFu;      /* no SCRAM-change reconfigure for our own clear */
                s_stale_scdc_step = 1u;
                s_stale_scdc_used = 1u;         /* once per source connection */
                hdmi_log_request("stale SCDC scrambling flag cleared");
                g_ext_irq = 1;
            }
        }
        else
        {
            stale_scdc_escalate();
        }
        return ;
    }
    s_stale_scdc_step = 0u;          /* aligned: recovery state back to normal */
#endif
    hdmi_log_stage(STG_RX_AUX);
    color_depth = 0;
    color_depth=bridge_gcp_rx_to_tx();
    const char *depth_str;

    switch (color_depth)
    {
        case HDMI_COLOR_DEPTH_8BIT:
            depth_str = "8-bit";
            break;
        case 4:  /* Also 8-bit per HDMI spec */
            depth_str = "8-bit";
            break;
        case HDMI_COLOR_DEPTH_10BIT:
            depth_str = "10-bit";
            break;
        case HDMI_COLOR_DEPTH_12BIT:
            depth_str = "12-bit";
            break;
        case HDMI_COLOR_DEPTH_16BIT:
            depth_str = "16-bit";
            break;
        default:
            depth_str = "Unknown";
            break;
    }

    LOGI("RX", "Colour depth %s (GCP)", depth_str);
    g_last_color_depth = color_depth;
    update_ccc_rx_tx(color_depth);
    bridge_avi_rx_to_tx_custom();
    bridge_gcp_rx_to_tx();
    bridge_drm_rx_to_tx();
    bridge_vsif_rx_to_tx();
    bridge_aux_tx_custom();
    bridge_audio_info_rx_to_tx();
    if (!wait_for_ccc_pll_lock())
    {
        //goto repeat;
        LOGE("XCVR", "Pixel clock (CCC) PLL not locked");
        hdmi_log_bringup_end(0, "CCC PLL not locked");
        return;
    }
    hdmi_log_stage(STG_CCC_PLL);
#if 1
    if (!wait_for_hdmi_rx_video_ready())
    {
        //goto repeat;
        LOGE("RX", "RX video not ready");
        hdmi_log_bringup_end(0, "RX video not ready");
        return;
    }
#endif
    hdmi_log_stage(STG_RX_VIDEO);
    if (!wait_for_pll_lock())
    {
        //goto repeat;
        LOGE("XCVR", "TX PLL not locked");
        hdmi_log_bringup_end(0, "TX PLL not locked");
        return;
    }
    hdmi_log_stage(STG_TX_PLL);

    MRV_enable_local_irq(MRV32_MSYS_EIE1_IRQn);
    scram_status    = (uint32_t)axi4literead(SCRAM_STATUS);//data rate read from the hardware

    /* HDMI 2.0 bring-up ordering: while the TMDS output is still held in reset,
     * select the TX scrambler data path and program the sink's SCDC 0x20
     * (Scrambling_Enable + TMDS_Bit_Clock_Ratio=1/40 for >340MHz). The sink
     * must be told to expect scrambled high-rate signalling BEFORE the clock
     * appears, otherwise it locks the wrong bit-clock ratio and never recovers
     * (SCDC 0x40 stuck at 0x01, no channel lock). DDC is independent of the
     * TMDS clock, so these transactions work with TX still in reset. */
    if (scram_status == 1U)
    {
        hdmi2p0_scambler_en();
    }
    else
    {
        hdmi2p0_scambler_disable();
    }

    axi4litewrite(HDMI_TX_RESET, 0x1);
    hdmi_log_stage(STG_TX_RESET);
    LOGI("TX", "TX reset released - video output enabled");
    GPIO_set_output(&g_gpio_out, GPIO_0, 1); //HDMI RESET RELEASED
    GPIO_set_output(&g_gpio_out, LED4, 1);
    {
        char what[48];
        snprintf(what, sizeof(what), "%lu Mbps %s, %s", (unsigned long)final_rate_print,
                 (scram_status == 1U) ? "scrambled" : "unscrambled", depth_str);
        hdmi_log_bringup_end(1, what);
    }
    LOGI("SYS", "Console: 'y' = dump AUX packets, 'e' = EDID menu, 'h' = toggle HPD, 'd' = print monitor EDID, 'm' = TX AUX packet menu");

}
/**
 * Waits for the TX transceiver PLL lock on all lanes. Returns 1 when locked, 0 on time-out or
 * when a new RX event is pending.
 */
uint32_t wait_for_pll_lock()
{
    uint32_t tmo = 0;   /* own timeout counter: starts at 0 on every call */
    uint32_t pll_lock_lane_0 = 0;
    uint32_t pll_lock_lane_1 = 0;
    uint32_t pll_lock_lane_2 = 0;
    uint32_t pll_lock_lane_3 = 0;
    uint32_t reg_val_0  = 0;
    uint32_t reg_val_1  = 0;
    uint32_t reg_val_2  = 0;
    uint32_t reg_val_3  = 0;
    while (1)
        {
        reg_val_0 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x00101088); // PMA_CTRL_R0 lane0
        pll_lock_lane_0 = (reg_val_0 & (1u << 28)) != 0u;
        reg_val_1 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x00102088); // lane1
        pll_lock_lane_1 = (reg_val_1 & (1u << 28)) != 0u;
        reg_val_2 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x00104088); // lane2
        pll_lock_lane_2 = (reg_val_2 & (1u << 28)) != 0u;
        reg_val_3 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x00108088); // lane3
        pll_lock_lane_3 = (reg_val_3 & (1u << 28)) != 0u;
#if 0

          reg_val_0 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x101088); // PMA_CTRL_R0
          pll_lock_lane_0 = reg_val_0 && 0x100000000;
          reg_val_1 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x101088); // PMA_CTRL_R0
          pll_lock_lane_1 = reg_val_1 && 0x100000000;
          reg_val_2 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x101088); // PMA_CTRL_R0
          pll_lock_lane_2 = reg_val_2 && 0x100000000;
          //reg_val_3 = *(volatile uint32_t *)(HDMI_XCVR_BASE + 0x108088 ); // PMA_CTRL_R0
          //pll_lock_lane_3 = reg_val_3 && 0x100000000;
#endif
        if (pll_lock_lane_0 && pll_lock_lane_1 && pll_lock_lane_2 && pll_lock_lane_3)
        {
            LOGI("XCVR", "TX PLL locked");
            return 1;
        }
        if ((++tmo >= WAIT_TIMEOUT_LOOPS))
        {
            LOGE("XCVR", "TX PLL lock timeout");
            g_ext_irq=1;
            return 0;
        }
        if(g_ext_irq==1)
        {
            return 0;
        }
        }
}
/**
 * Periodic TX SCDC refresh (about every 1.5 million calls): re-writes the sink SCDC
 * configuration while scrambling is active.
 */
void hdmi_tx_i2c_function()
{
    static uint32_t tick_counter = 0;

    tick_counter++;
    if (tick_counter >= 1500000) // 5 sec at 50 MHz
    {
        tick_counter = 0;
        uint32_t scrambler_status       = (uint32_t)axi4literead(SCRAM_STATUS);//data rate read from the hardware
       if(scrambler_status==1u)
          {
           hdmi2p0tx_i2c_fun();
          }
    }
}
/**
 * Monitor tick: returns 1 once every 300000 calls (main-loop iterations), otherwise 0.
 */
uint32_t timer_call_function(void)
{
    static uint32_t tick_timer_counter = 0;

    if (++tick_timer_counter >= 300000)
    {
        tick_timer_counter = 0;
        return 1;
    }
    return 0;
}
/**
 * Tick counter (600000 calls). Not used.
 */
uint32_t timer_call_function_aux(void)
{
    static uint32_t tick_timer_counter = 0;

    if (++tick_timer_counter >= 600000)
    {
        tick_timer_counter = 0;
        return 1;
    }
    return 0;
}
#if 1
/**
 * Test tick counter. Not used.
 */
void timer_call_function_test(void)
{
    static uint32_t tick_timer_counter = 0;

    if (++tick_timer_counter >= 300000)
    {
        tick_timer_counter = 0;

    }

}
#endif
/**
 * Waits for the RX PLL / CDR lock of the three TMDS lanes. Returns 1 when locked, 0 on time-
 * out or when a new RX event is pending.
 */
uint8_t wait_for_rx_pll_lock(void)
{
    uint32_t tmo = 0;   /* own timeout counter: starts at 0 on every call */
    s_wait_timed_out = 0u;
    while (1)
    {
        uint32_t lane0 = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110103C);
        uint32_t lane1 = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110203C);
        uint32_t lane2 = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x110403C);

        uint32_t lock0 = (lane0 >> 22) & 0x1;
        uint32_t lock1 = (lane1 >> 22) & 0x1;
        uint32_t lock2 = (lane2 >> 22) & 0x1;

        //delay();
        //uint32_t dummy=0;
        //dummy = timer_call_function();
        //timer_call_function_test();
        if (lock0 && lock1 && lock2)
        {
            LOGI("XCVR", "RX transceiver configured, RX PLL locked");
            GPIO_set_output(&g_gpio_out, LED2, 1);
            return 1;
#if 1
            if ((++tmo >= WAIT_TIMEOUT_LOOPS))
            {
                LOGE("XCVR", "RX PLL lock timeout");
                GPIO_set_output(&g_gpio_out, LED2, 0);
                g_ext_irq=1;
                return 0;
            }
#endif
        }

#if 1
        if ((++tmo >= WAIT_TIMEOUT_LOOPS))
        {
            LOGE("XCVR", "RX PLL lock timeout");
            s_wait_timed_out = 1u;
            g_ext_irq=1;
            GPIO_set_output(&g_gpio_out, LED2, 0);
            return 0;
        }
#endif
        if(g_ext_irq==1)
        {
            GPIO_set_output(&g_gpio_out, LED2, 0);
            return 0;
        }
    }
}
/**
 * Waits for the TX and RX pixel-clock (CCC) PLL lock. Returns 1 when locked, 0 on time-out or
 * when a new RX event is pending.
 */
uint8_t wait_for_ccc_pll_lock(void)
{
    uint32_t tmo = 0;   /* own timeout counter: starts at 0 on every call */
    while (1)
    {
        uint32_t CCC_TX = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8040004);
        uint32_t CCC_RX = *(volatile unsigned int *)(HDMI_XCVR_BASE + 0x8080004);

        uint32_t ccc_tx_pll_lock = (CCC_TX >> 0) & 0x1;
        uint32_t ccc_rx_pll_lock = (CCC_RX >> 0) & 0x1;

        //delay();

        if (ccc_tx_pll_lock && ccc_rx_pll_lock)
        {
            LOGI("XCVR", "Pixel clock (CCC TX/RX) PLL locked");
            return 1;
        }

        if ((++tmo >= WAIT_TIMEOUT_LOOPS))
        {
            LOGE("XCVR", "Pixel clock (CCC) PLL lock timeout");
            g_ext_irq=1;
            return 0;
        }
        if(g_ext_irq==1)
        {
            return 0;
        }
    }
}
#define AUX_WAIT_EXTENSIONS  3u   /* extra timeout periods while the RX is still aligning */
/**
 * Waits until the RX lanes are aligned and deskewed and aux data is ready (or a DVI source is
 * detected). While all lanes are locked the wait is extended up to AUX_WAIT_EXTENSIONS times.
 * Returns 1 when ready, 0 on time-out or when a new RX event is pending.
 */
uint8_t wait_for_hdmi_rx_aux_ready(double final_data_rate)
{
    uint32_t tmo = 0;   /* own timeout counter: starts at 0 on every call */
    uint32_t aux_ext = 0;
    hdmi_rx_debug_t dbg;
    s_wait_timed_out = 0u;

    while (1)
    {
        uint32_t dbg_raw = axi4literead(HDMI_RX_DEBUG);
        hdmi_rx_debug_decode(dbg_raw, &dbg);
        if (dbg.hdmi_rx_aux_ready == 1)
        {
            LOGI("RX", "RX lanes aligned and deskewed, aux data ready");
            GPIO_set_output(&g_gpio_out, LED3, 1);
            return 1;
        }
        if(dbg.hdmi_dvi_switch == 0 && final_data_rate <= 1500)
        {
            LOGI("RX", "DVI source detected (no data islands)");
            return 1;
        }

        if ((++tmo >= WAIT_TIMEOUT_AUX_LOOPS))
        {
            /* Which RX stage is still missing:
             * lock r/g/b = phase aligners, rd_en = deskew done (SSCP seen on all lanes),
             * then 4 frames are counted before aux ready (bit 12). */
            LOGW("RX", "Alignment pending: dbg=0x%04lX lane lock R/G/B=%u/%u/%u all=%u deskew=%u fifo_rstn=%u rx_pll=%u",
                 (unsigned long)(dbg_raw & 0xFFFFu),
                 (unsigned)dbg.lock_r, (unsigned)dbg.lock_g, (unsigned)dbg.lock_b,
                 (unsigned)dbg.lock_rgb, (unsigned)dbg.fifo_rd_en,
                 (unsigned)dbg.resetn_fifo, (unsigned)rx_pll_locked());

            /* Keep waiting only when all 3 phase aligners are locked (lock_rgb=1): then
             * only the deskew / 4-frame count is left and a reconfigure would throw that
             * progress away. If a lane is still unlocked at the timeout, give up at once:
             * a lane that stays unlocked does not recover by waiting, but does after the
             * RX reset of a reconfiguration. */
            if (aux_ext < AUX_WAIT_EXTENSIONS && rx_pll_locked() && dbg.lock_rgb)
            {
                aux_ext++;
                tmo = 0;
                continue;
            }
            LOGE("RX", "RX alignment / aux data timeout");
            s_wait_timed_out = 1u;
            GPIO_set_output(&g_gpio_out, LED3, 0);
            g_ext_irq=1;
            return 0;
        }

        if(g_ext_irq==1)
        {
            GPIO_set_output(&g_gpio_out, LED3, 0);
            return 0;
        }
    }
}
/**
 * Waits for RX video ready (HDMI_RX_READY). Returns 1 when ready, 0 on time-out or when a new
 * RX event is pending.
 */
uint8_t wait_for_hdmi_rx_video_ready(void)
{
    uint32_t tmo = 0;   /* own timeout counter: starts at 0 on every call */
    hdmi_rx_debug_t dbg;

    while (1)
    {
        uint32_t dbg_raw = axi4literead(HDMI_RX_DEBUG);
        hdmi_rx_debug_decode(dbg_raw, &dbg);
        if ((++tmo >= WAIT_TIMEOUT_LOOPS))
        {
            LOGE("RX", "RX video ready timeout");
            g_ext_irq=1;
            return 0;
        }
        if (dbg.hdmi_rx_ready == 1)
        {
            LOGI("RX", "RX video ready");
            return 1;

        }

        //delay();
#if 0
        if ((++tmo >= WAIT_TIMEOUT_LOOPS))
        {
            LOGE("RX", "RX video ready timeout");
            g_ext_irq=1;
            return 0;
        }
#endif
        if(g_ext_irq==1)
        {
            return 0;
        }
    }
}
/**
 * Monitor task: source connect / disconnect handling, detection of a change of the SCDC
 * scrambling setting, and RX decode-error report.
 */
void error_detection(void)
{
    hdmi_rx_debug_t dbg;
    uint32_t dbg_raw = axi4literead(HDMI_RX_DEBUG);
    hdmi_rx_debug_decode(dbg_raw, &dbg);

    if(g_ext_irq==1)
    {
        return;
    }
    data_rate = (uint32_t)axi4literead(DATA_RATE);//data rate read from the hardware double data_rate_r;
    double data_rate_r = (double)data_rate / 10000.0; // keeps decimals with this create a function
    if(data_rate_r==0)// False data rate on power cycle
    {
       /* source gone (or never connected): report once, then wait quietly */
       if (s_no_source == 0u)
       {
           LOGW("RX", "HDMI source disconnected - waiting for a source");
           s_no_source = 1u;
           /* all status LEDs off while no source is connected */
           GPIO_set_output(&g_gpio_out, LED1, 0);
           GPIO_set_output(&g_gpio_out, LED2, 0);
           GPIO_set_output(&g_gpio_out, LED3, 0);
           GPIO_set_output(&g_gpio_out, LED4, 0);
       }
       return;
    }
    if (s_no_source != 0u)
    {
        /* a source has appeared: one bring-up, timed from this moment */
        hdmi_log_request("HDMI source connected");
        g_ext_irq = 1;
        return;
    }
    /* the source changed its SCDC scrambling setting after the bring-up (late SCDC write,
     * or a mode change without an RX interrupt): reconfigure once with the new setting */
    if (s_cfg_scram != 0xFFu && (uint32_t)axi4literead(SCRAM_STATUS) != s_cfg_scram)
    {
        LOGW("RX", "Source changed SCDC scrambling (now %s) - reconfiguring",
             (axi4literead(SCRAM_STATUS) == 1u) ? "ON" : "OFF");
        s_cfg_scram = 0xFFu;                 /* one request per change */
        hdmi_log_request("SCDC scrambling changed");
        g_ext_irq = 1;
        return;
    }
    if (dbg.hdmi_rx_error == 1 && data_rate_r >= 1485)
    {
        LOGW("RX", "RX decode error flagged (HDMI_RX_DEBUG error bit)");
        return;
    }
}
/**
 * Monitor task: TX hot-plug detection. Loads the monitor EDID on a real connect and programs
 * the sink SCDC when required.
 */
void hpd_detection(void)
{
    uint32_t hpd_tx_detect;
    uint32_t scram_status;
    /* Tracks whether we've already (re)loaded the EDID for the CURRENT connection.
     * reset_hpd_state() forces prev_hpd_tx_detect to a mismatch on every reconfigure,
     * which re-fires the "connected" branch below each cycle; without this latch the
     * EDID reload (which sets g_ext_irq) would retrigger reconfigure endlessly. We load
     * once per genuine disconnect->connect transition and clear it on a real disconnect. */
    static uint8_t edid_loaded_for_sink = 0;

    hpd_tx_detect = (uint32_t)axi4literead(HPD_TX);
    scram_status = (uint32_t)axi4literead(SCRAM_STATUS);

    /* Check if HPD status changed */
    if (hpd_tx_detect != prev_hpd_tx_detect)
    {
        prev_hpd_tx_detect = hpd_tx_detect;

        if (hpd_tx_detect == 0)
        {
            LOGI("TX", "Sink (monitor) connected");
            /* Re-load the RX EDID from the sink ONCE per real connect, so a monitor that
             * was slow/absent at boot (and fell back to 4K60) now presents its own EDID.
             * Guarded by edid_loaded_for_sink so the artificial re-detects caused by
             * reset_hpd_state() do not retrigger it (which would loop via g_ext_irq). */
            /* Skip the reload if the RX already presents this monitor's EDID (e.g. it was
             * read successfully at boot): rewriting it toggles HPD and forces a needless
             * source relink (extra interrupt + reconfigure + EDID dump on the console). */
            if (edid_loaded_for_sink == 0)
            {
                if (g_edid_from_monitor == 0)
                {
                    edid_load_functions();
                }
                edid_loaded_for_sink = 1;
            }
            /* Program the sink SCDC only if it is not already in the required state: after a
             * reconfiguration, reset_hpd_state() re-runs this branch although
             * hdmi_configuration() has already programmed the SCDC, and writing it again
             * with the TX running can make the sink re-lock. A real disconnect (below) or a
             * failed SCDC handshake sets g_tx_scr_state to -1, so the SCDC is programmed again. */
            if ((int32_t)scram_status != g_tx_scr_state)
            {
                if (scram_status == 1U)
                {
                    hdmi2p0_scambler_en();
                }
                else
                {
                    hdmi2p0_scambler_disable();
                }
            }
        }
        else
        {
            g_tx_scr_state = -1;         /* real disconnect: sink loses its SCDC settings */
            LOGW("TX", "Sink (monitor) not connected");
            edid_loaded_for_sink = 0;   /* real disconnect: re-arm for the next connect */
            g_edid_from_monitor  = 0;   /* a different monitor may be plugged in next */
        }
    }
}
/**
 * Monitor task: requests a reconfiguration when the RX lane lock stays lost for
 * LOCK_LOSS_TICKS monitor ticks.
 */
void lock_detection(void)
{
       hdmi_rx_debug_t dbg;
       uint32_t dbg_raw = axi4literead(HDMI_RX_DEBUG);
       hdmi_rx_debug_decode(dbg_raw, &dbg);

       /* Debounce: a single sample with lock_rgb == 0 (a brief glitch) does not trigger a
        * reconfiguration; the lock must stay lost for LOCK_LOSS_TICKS consecutive monitor
        * ticks. */
       #define LOCK_LOSS_TICKS 3u
       static uint8_t lock_lost_ticks = 0;

       if (s_no_source != 0u)
       {
           /* no source: lanes cannot lock, nothing to reconfigure (error_detection()
            * starts the bring-up when a source appears) */
           lock_lost_ticks = 0;
           return;
       }
       if(dbg.lock_rgb == 0 )
       {
           if (++lock_lost_ticks >= LOCK_LOSS_TICKS)
           {
               lock_lost_ticks = 0;
               LOGW("RX", "Lane lock lost (RGB) - reconfiguring");
               hdmi_log_request("lane lock lost");
               g_ext_irq=1;
           }
           return;
       }
       lock_lost_ticks = 0;   /* lock is good: reset the debounce count */

}
/* Read the HBR_EN status register (0x7200007C, bit 0) and print the audio type on the
 * UART only when it changes. -1 = not yet reported, so the first read always prints once.
 * The TX HBR_EN register (0x71000090) follows the RX on every call, so it is also restored
 * after a TX reset. */
void hbr_audio_monitor(void)
{
    static int32_t last_hbr = -1;
    uint32_t hbr = (uint32_t)axi4literead(HDMI_RX_HBR_EN) & 0x1u;

    axi4litewrite(HDMITX_HBR_EN_REG, hbr);   /* TX: 1 = HBR audio, 0 = LPCM */

    if ((int32_t)hbr != last_hbr)
    {
        last_hbr = (int32_t)hbr;
        if (hbr == 1u)
        {
            LOGI("AUX", "Audio stream: HBR (high bit-rate)");
        }
        else
        {
            LOGI("AUX", "Audio stream: LPCM");
        }
    }
}

/**
 * Periodic monitor tasks, called from the main loop: InfoFrame bridging, error, hot-plug and
 * lock detection, HBR audio status, and the pending TX reset release.
 */
void hdmi_monitor_tasks(void)
{
    if(timer_call_function())
    {

        GCP_Monitor();
        bridge_avi_monitor();
        bridge_drm_monitor();
        bridge_vsif_monitor();
        bridge_audio_info_monitor();
        error_detection();
        hpd_detection();
        lock_detection();
        hbr_audio_monitor();
        //aux_fifo_test_print();

        /* colour-depth change: release the TX last, after GCP/AVI/DRM/VSIF/Audio InfoFrames
         * were updated; skipped if a reconfiguration is pending (the bring-up releases it) */
        if (s_tx_release_pending)
        {
            s_tx_release_pending = 0;
            if (g_ext_irq == 0)
            {
                axi4litewrite(HDMI_TX_RESET, 0x1);
                LOGI("TX", "TX reset released (colour depth change)");
            }
        }
    }
}

