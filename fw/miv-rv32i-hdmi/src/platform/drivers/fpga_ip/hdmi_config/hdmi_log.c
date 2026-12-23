/*=================================================================================================
 * File Name   : hdmi_log.c
 * Description : Time-stamped UART console log (see hdmi_log.h).
 *               Integer arithmetic only (newlib-nano printf has no %f), and 32-bit divisions
 *               only: RV32I has no divide instruction, and 64-bit '/' or '%' would link the
 *               ~3 KB __udivdi3/__umoddi3 routines (firmware RAM is almost full).
 *               Times are kept as raw MTIME ticks (SYS_CLK_FREQ / HDMI_LOG_MTIME_PRESCALER).
 *===============================================================================================*/
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "miv_rv32_hal/miv_rv32_hal.h"
#include "../boards/polarfire-video-kit/miv-rv32-design/fpga_design_config/fpga_design_config.h"
#include "drivers/fpga_ip/CoreUARTapb/core_uart_apb.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_log.h"

extern UART_instance_t g_uart;

/* MTIME tick rate: 50 MHz / 100 = 500 kHz -> 500 ticks per ms, 50 ticks per 0.1 ms */
#define TICKS_PER_S     ((uint32_t)(SYS_CLK_FREQ / HDMI_LOG_MTIME_PRESCALER))
#define TICKS_PER_MS    (TICKS_PER_S / 1000u)
#define TICKS_PER_100US (TICKS_PER_S / 10000u)
/* 2^32 = Q32 * TICKS_PER_S + R32 (compile-time constants) */
#define Q32             ((uint32_t)(0x100000000ull / TICKS_PER_S))
#define R32             ((uint32_t)(0x100000000ull % TICKS_PER_S))

#define T_NONE  0xFFFFFFFFFFFFFFFFull
#define D_NONE  0xFFFFFFFFu

static uint64_t s_bu_t0      = 0;          /* bring-up start (ticks)               */
static uint8_t  s_bu_active  = 0;
static uint32_t s_bu_count   = 0;
static volatile uint64_t s_irq_t = T_NONE; /* pending request time (ticks)         */
static uint32_t s_stage_t[STG_COUNT];      /* stage reached, ticks since s_bu_t0   */

static const char *const s_stage_name[STG_COUNT] =
{
    "rate", "RX PLL", "RX align/aux", "CCC PLL", "RX video", "TX PLL", "TX on"
};

/*------------------------------------------------------------------------------------------------
 * time base
 *----------------------------------------------------------------------------------------------*/
static uint64_t now_ticks(void)
{
    return MRV_read_mtime();
}

/* ticks since s_bu_t0 (a bring-up lasts far less than 2^32 ticks = 2.4 h) */
static uint32_t since_t0(uint64_t now)
{
    return (uint32_t)(now - s_bu_t0);
}

/* ticks -> seconds + milliseconds with 32-bit arithmetic only (valid for 2.5 years uptime) */
static void split_time(uint64_t t, uint32_t *sec, uint32_t *ms)
{
    uint32_t hi = (uint32_t)(t >> 32), lo = (uint32_t)t;
    uint32_t a  = hi * R32;                           /* hi < 9190 -> no overflow           */
    uint32_t s  = hi * Q32 + a / TICKS_PER_S + lo / TICKS_PER_S;
    uint32_t r  = a % TICKS_PER_S + lo % TICKS_PER_S;
    if (r >= TICKS_PER_S) { s++; r -= TICKS_PER_S; }
    *sec = s;
    *ms  = r / TICKS_PER_MS;
}

/**
 * Returns the time since power-up in milliseconds (32 bit, wraps after about 49 days).
 */
uint32_t hdmi_time_ms(void)
{
    uint32_t s, ms;
    split_time(now_ticks(), &s, &ms);
    return s * 1000u + ms;
}

/**
 * Busy-waits for the given number of milliseconds (MTIME based).
 */
void hdmi_wait_ms(uint32_t ms)
{
    uint32_t t0 = hdmi_time_ms();
    while ((hdmi_time_ms() - t0) < ms) { }
}

/**
 * Initialises the logger state. Call once at start-up, before the first log line.
 */
void hdmi_log_init(void)
{
    uint32_t i;
    for (i = 0; i < STG_COUNT; i++) { s_stage_t[i] = D_NONE; }
    s_bu_active = 0;
    s_irq_t     = T_NONE;
}

/*------------------------------------------------------------------------------------------------
 * "[ssss.mmm s | +bbbb.b ms] " prefix
 *----------------------------------------------------------------------------------------------*/
static int fmt_prefix(char *b, size_t n, uint64_t now)
{
    uint32_t s, ms;
    split_time(now, &s, &ms);
    if (s_bu_active)
    {
        uint32_t d = since_t0(now);
        return snprintf(b, n, "[%4lu.%03lu s | +%5lu.%01lu ms] ",
                        (unsigned long)s, (unsigned long)ms,
                        (unsigned long)(d / TICKS_PER_MS), (unsigned long)((d / TICKS_PER_100US) % 10u));
    }
    return snprintf(b, n, "[%4lu.%03lu s |          -   ] ", (unsigned long)s, (unsigned long)ms);
}

/**
 * Prints one log line: time-stamp prefix, level, module name and the printf-style message.
 */
void hdmi_log(hdmi_log_level_t lvl, const char *module, const char *fmt, ...)
{
    static const char *const lvl_s[] = { "INFO ", "WARN ", "ERROR" };
    char    line[192];
    int     p;
    va_list ap;

    p  = fmt_prefix(line, sizeof(line), now_ticks());
    p += snprintf(line + p, sizeof(line) - (size_t)p, "%s %-4s  ",
                  lvl_s[(lvl <= LOG_ERROR) ? lvl : LOG_ERROR], module);
    if (p < (int)sizeof(line) - 3)
    {
        va_start(ap, fmt);
        p += vsnprintf(line + p, sizeof(line) - 3 - (size_t)p, fmt, ap);
        va_end(ap);
    }
    if (p > (int)sizeof(line) - 3) { p = (int)sizeof(line) - 3; }
    line[p++] = '\r';
    line[p++] = '\n';
    line[p]   = '\0';
    UART_polled_tx_string(&g_uart, (const uint8_t *)line);
}

/**
 * Prints a string unchanged (tables, dumps, menus).
 */
void hdmi_log_raw(const char *s)
{
    UART_polled_tx_string(&g_uart, (const uint8_t *)s);
}

/*------------------------------------------------------------------------------------------------
 * bring-up stopwatch
 *----------------------------------------------------------------------------------------------*/
static const char *volatile s_req_reason = 0;   /* reason of the pending request */

/**
 * Marks the start of the next bring-up (time and reason). Only the first request is kept until
 * hdmi_log_bringup_begin() consumes it.
 */
void hdmi_log_request(const char *reason)
{
    if (s_irq_t == T_NONE)          /* keep the first (earliest) request */
    {
        s_irq_t      = now_ticks();
        s_req_reason = reason;
    }
}

/**
 * Records an RX interrupt as the start of the next bring-up. Called from the interrupt
 * handler.
 */
void hdmi_log_irq_event(void)
{
    hdmi_log_request("RX interrupt");
}

/**
 * Starts a bring-up: takes the pending request time as the time base (or the current time),
 * clears the stage times and prints the bring-up header line.
 */
void hdmi_log_bringup_begin(const char *reason)
{
    uint64_t now = now_ticks();
    uint32_t i;

    /* measure from the event that requested this bring-up, if there is one */
    if (s_irq_t != T_NONE && s_irq_t <= now)
    {
        s_bu_t0 = s_irq_t;
        if (s_req_reason) { reason = s_req_reason; }
    }
    else
    {
        s_bu_t0 = now;
    }
    s_irq_t      = T_NONE;
    s_req_reason = 0;
    for (i = 0; i < STG_COUNT; i++) { s_stage_t[i] = D_NONE; }
    s_bu_count++;
    s_bu_active = 1;

    hdmi_log_raw("\r\n");
    LOGI("SYS", "==== HDMI bring-up #%lu : %s ====", (unsigned long)s_bu_count, reason);
}

/**
 * Records the time at which a bring-up stage is reached (first occurrence only).
 */
void hdmi_log_stage(hdmi_log_stage_t stg)
{
    if (s_bu_active && stg < STG_COUNT && s_stage_t[stg] == D_NONE)
    {
        s_stage_t[stg] = since_t0(now_ticks());
    }
}

/**
 * Ends a bring-up that stopped without an error (for example: no HDMI source connected).
 */
void hdmi_log_bringup_cancel(const char *why)
{
    if (!s_bu_active) { return; }
    LOGI("SYS", "==== bring-up #%lu stopped : %s ====", (unsigned long)s_bu_count, why);
    s_bu_active = 0;
}

/* ticks -> "ms.t" */
static void fmt_ms(char *b, size_t n, uint32_t d)
{
    snprintf(b, n, "%lu.%01lu", (unsigned long)(d / TICKS_PER_MS),
             (unsigned long)((d / TICKS_PER_100US) % 10u));
}

/**
 * Ends a bring-up: prints the time of every stage, the RX settle time and the result line.
 */
void hdmi_log_bringup_end(int ok, const char *what)
{
    char     line[192];
    char     v[16];
    int      p = 0;
    uint32_t prev = 0;
    uint32_t i;

    if (!s_bu_active) { return; }

    /* per-stage time (each stage measured from the previous one reached) */
    for (i = 0; i < STG_COUNT; i++)
    {
        if (s_stage_t[i] == D_NONE) { continue; }
        fmt_ms(v, sizeof(v), s_stage_t[i] - prev);
        p += snprintf(line + p, sizeof(line) - (size_t)p, "%s%s %s",
                      (p == 0) ? "" : " | ", s_stage_name[i], v);
        prev = s_stage_t[i];
        if (p >= (int)sizeof(line) - 1) { break; }
    }
    if (p == 0) { snprintf(line, sizeof(line), "no stage reached"); }
    LOGI("SYS", "Stage times (ms, each from the previous stage): %s", line);

    if (ok)
    {
        if (s_stage_t[STG_RX_VIDEO] != D_NONE)
        {
            fmt_ms(v, sizeof(v), s_stage_t[STG_RX_VIDEO]);
            LOGI("SYS", "RX settled (video ready) in %s ms", v);
        }
        fmt_ms(v, sizeof(v), since_t0(now_ticks()));
        LOGI("SYS", "==== bring-up #%lu done : %s, total %s ms ====", (unsigned long)s_bu_count, what, v);
    }
    else
    {
        fmt_ms(v, sizeof(v), since_t0(now_ticks()));
        LOGE("SYS", "==== bring-up #%lu FAILED : %s, after %s ms ====", (unsigned long)s_bu_count, what, v);
    }
    s_bu_active = 0;
}
