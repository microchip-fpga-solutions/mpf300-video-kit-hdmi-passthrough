/*=================================================================================================
 * File Name   : hdmi_log.h
 * Description : Time-stamped UART console log for the HDMI RX -> TX application.
 *
 *   Every line:   [ssss.mmm s | +bbbb.b ms] LEVEL MODULE  message
 *     ssss.mmm s  : time since power-up (Mi-V MTIME, 2 us resolution)
 *     +bbbb.b ms  : time since the current HDMI bring-up started (interrupt / reconfigure
 *                   request); "      -   " when no bring-up is running
 *     LEVEL       : INFO / WARN / ERROR
 *     MODULE      : SYS, RX, TX, XCVR, SCDC, EDID, INFO (InfoFrame/GCP bridge), AUX
 *
 *   A bring-up is opened with hdmi_log_bringup_begin() and closed with
 *   hdmi_log_bringup_end(), which prints one summary line with the time of every stage
 *   recorded by hdmi_log_stage().
 *
 * Time base: Mi-V MIV_RV32 internal MTIME, MTIME_PRESCALER = 100 (Libero MIV_RV32_C0
 * configuration) -> MTIME runs at SYS_CLK_FREQ / 100 = 500 kHz at 50 MHz.
 * If the core configuration changes, update HDMI_LOG_MTIME_PRESCALER.
 *===============================================================================================*/
#ifndef HDMI_LOG_H_
#define HDMI_LOG_H_

#include <stdint.h>

#define HDMI_LOG_MTIME_PRESCALER   100u     /* MIV_RV32_C0 : MTIME_PRESCALER */

typedef enum
{
    LOG_INFO = 0,
    LOG_WARN,
    LOG_ERROR
} hdmi_log_level_t;

/* bring-up stages (order = order in hdmi_configuration()) */
typedef enum
{
    STG_DATA_RATE = 0,   /* data rate + scrambling read            */
    STG_RX_PLL,          /* RX transceiver PLL / CDR locked         */
    STG_RX_AUX,          /* RX phase aligned, deskewed, aux ready   */
    STG_CCC_PLL,         /* pixel clock (CCC) PLL locked            */
    STG_RX_VIDEO,        /* RX video ready                          */
    STG_TX_PLL,          /* TX transceiver PLL locked               */
    STG_TX_RESET,        /* TX reset released (video out)           */
    STG_COUNT
} hdmi_log_stage_t;

void     hdmi_log_init(void);
uint32_t hdmi_time_ms(void);            /* ms since power-up (32 bit, wraps after 49 days) */
void     hdmi_wait_ms(uint32_t ms);     /* busy-wait in real time (MTIME)                   */

/* printf-style line with time stamp, level and module */
void     hdmi_log(hdmi_log_level_t lvl, const char *module, const char *fmt, ...)
         __attribute__((format(printf, 3, 4)));

/* plain text (tables, dumps, menus) - no prefix, passed through unchanged */
void     hdmi_log_raw(const char *s);

/* bring-up stopwatch */
void     hdmi_log_irq_event(void);                 /* call from the interrupt handler     */
void     hdmi_log_request(const char *reason);     /* a bring-up is requested now: the next
                                                      bring-up is timed from here and shows
                                                      this reason                          */
void     hdmi_log_bringup_begin(const char *reason);
void     hdmi_log_stage(hdmi_log_stage_t stg);    /* record "stage reached" time          */
void     hdmi_log_bringup_end(int ok, const char *what);
void     hdmi_log_bringup_cancel(const char *why); /* not an error (e.g. no source)       */

#define LOGI(mod, ...)  hdmi_log(LOG_INFO,  (mod), __VA_ARGS__)
#define LOGW(mod, ...)  hdmi_log(LOG_WARN,  (mod), __VA_ARGS__)
#define LOGE(mod, ...)  hdmi_log(LOG_ERROR, (mod), __VA_ARGS__)

#endif /* HDMI_LOG_H_ */
