/*=================================================================================================
 * File Name       : main.c
 * Description     : Application entry point of the HDMI RX -> HDMI TX bridge:
 *                   start-up, interrupt handlers and the main loop (reconfiguration on RX
 *                   events, UART console commands, periodic monitor tasks).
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
#include "drivers/CoreAXI4-Lite/AXI4-Lite.h"
#include "drivers/fpga_ip/CoreI2C/core_i2c.h"
#include "drivers/fpga_ip/CoreI2C/core_i2c.h"
#include "drivers/fpga_ip/CoreUARTapb/core_uart_apb.h"
#include "drivers/fpga_ip/hdmi_config/hdmi_log.h"

#define LED1 GPIO_2
#define LED2 GPIO_3
#define LED3 GPIO_4
#define LED4 GPIO_5

void GPIO_settings();
void edid_load_functions();
void print_edid_menu(void);              /* EDID selection menu (hdmi_rx_functions.c) */
void edid_menu_select(uint8_t key);      /* apply EDID choice 1-7  (hdmi_rx_functions.c) */
void hdmi_rx_hpd_toggle(void);           /* console 'h': HPD low/high (hdmi_rx_functions.c) */
void hdmi_print_monitor_edid(void);      /* console 'd': monitor raw EDID (hdmi_rx_functions.c) */
void hdmi_configuration();
void hdmi_tx_i2c_function();
//void delay();
void hdmi_monitor_tasks();
uint8_t hdmi_rx_source_present(void);   /* hdmi_xcvr_config.c: 0 while no HDMI source */
extern void aux_fifo_test_print(void);
extern void bridge_aux_tx_custom(void);          /* hdmi_rx_tx_bridge.c: re-send TX AUX packet */
extern void bridge_aux_tx_select(uint8_t sel);   /* hdmi_rx_tx_bridge.c: select TX AUX 1..6    */
extern void bridge_aux_print_menu(void);         /* hdmi_rx_tx_bridge.c: TX AUX packet menu    */
extern void bridge_aux_tx_disable(void);         /* hdmi_rx_tx_bridge.c: disable TX AUX packet */

/*******************************************************************************
 * Types, Constants and Greetings messages
 *******************************************************************************/

const uint8_t g_greeting_msg[] =
"\r\n"
"==============================================================================\r\n"
"  Microchip PolarFire HDMI 2.0 RX -> TX bridge\r\n"
"  Log format : [time since power-up | time since bring-up start] LEVEL MODULE  message\r\n"
"==============================================================================\r\n";
/*-----------------------------------------------------------------------------
 * GPIO and UART instance data.
 * ---------------------------------------------------------------------------*/
gpio_instance_t g_gpio_out;
UART_instance_t g_uart;
uint32_t ext_irq=0;
uint32_t g_ext_irq=0;
uint32_t hpd_tx=0;

extern uint32_t prev_hpd_tx_detect;
uint32_t prev_hpd_tx_detect = 0xFFFFFFFF;
/*-----------------------------------------------------------------------------
 * Interrupt handlers.
 * Weakly linked default versions of all the interrupt handlers are defined
 * in miv_rv32_stubs.c.
 */
void External_IRQHandler()
{
    MRV_disable_local_irq(MRV32_MSYS_EIE1_IRQn);
    hdmi_log_irq_event();            /* bring-up time is measured from this interrupt */
    LOGI("SYS", "Interrupt: HDMI RX event - reconfiguration requested");
    ext_irq=1;
    g_ext_irq=1;
}
/**
 * Software interrupt handler: clears the pending software interrupt (not used by the
 * application).
 */
void Software_IRQHandler()
{
    MRV_clear_soft_irq();
}
i2c_instance_t g_i2c_instance_hdmitx;

/**
 * Mi-V subsystem external interrupt 1: services the CoreI2C controller of the HDMI TX DDC.
 */
uint8_t MSYS_EI1_IRQHandler(void)
{
    I2C_isr(&g_i2c_instance_hdmitx);
    return (EXT_IRQ_KEEP_ENABLED);
}
/**
 * System tick handler: CoreI2C time-out tick (SysTick is not enabled in this application).
 */
void SysTick_Handler(void)
{
    I2C_system_tick(&g_i2c_instance_hdmitx, 10);
}

/**
 * Re-arms the TX hot-plug detection: the next hpd_detection() call treats the sink as newly
 * connected (used after a reconfiguration).
 */
void reset_hpd_state(void)
{
    prev_hpd_tx_detect = 0xFFFFFFFF;
    LOGI("SYS", "TX hot-plug state re-armed (sink will be re-detected)");
}


/*-------------------------------------------------------------------------//**
  main() function.
 */
int main(void)
{
    /* Hold the RX hot-plug line low and the SCDC registers in reset from the first
     * instruction until edid_load_functions() presents the real EDID. The RX HPD comes out of
     * FPGA reset HIGH: a source that reads the EDID RAM in that window can start a 4K60
     * scrambled link and write SCDC 0x20 = 0x03. If it then drops to an unscrambled mode for
     * the real EDID (e.g. a 1080p-only monitor, no SCDC), it never clears 0x20, and the stale
     * "scrambled" flag makes every bring-up fail (x40 rate, descrambler on). write_edid()
     * raises HPD and releases the SCDC reset. */
    axi4litewrite(HPD_CONTROL, 0x00);
    axi4litewrite(SCDC_RST_REG, 0x01);

    /* Initialize UART and GPIO instances */
    UART_init( &g_uart, COREUARTAPB0_BASE_ADDR,\
    BAUD_VALUE_115200, (DATA_8_BITS | NO_PARITY) );
    GPIO_settings();
    hdmi_log_init();
    /* Greeting message */
    UART_polled_tx_string(&g_uart, g_greeting_msg);
    LOGI("SYS", "Firmware start, CPU clock %lu MHz", (unsigned long)(SYS_CLK_FREQ / 1000000UL));

    /* This must be done for all Mi-V cores to enable interrupts globally. */

    //MRV_systick_config(SYS_CLK_FREQ);

    MRV_enable_local_irq(MRV32_MSYS_EIE0_IRQn);
    //MRV_enable_local_irq(MRV32_MSYS_EIE1_IRQn);
    MRV_enable_local_irq(MRV32_EXT_IRQn);
    //MRV_enable_local_irq(MRV32_MSYS_EIE1_IRQn);
    HAL_enable_interrupts();
    edid_load_functions();//initialise the edid data
    g_ext_irq=0;
    hdmi_log_bringup_begin("power-up");
    hdmi_configuration();
    /* EDID menu is (re)printed from inside the loop, AFTER the monitor tasks have
     * emitted their boot / reconfigure chatter, so it always lands at the bottom.
     * It re-arms on every reconfigure (which a menu selection triggers), so after
     * picking an option the menu reappears once the new config settles.
     * Press 'e' to reprint on demand, 1-7 to select. */
    {
    static uint8_t  menu_pending = 1;   /* 1 = menu should print once settled */
    static uint32_t menu_delay   = 0;
    static uint8_t  aux_key_pending = 0; /* 1 = 'a' pressed, next key 1-6 selects a TX AUX packet */
do
{
    if(g_ext_irq==1)
    {
        GPIO_set_output(&g_gpio_out, LED1, 0);
        GPIO_set_output(&g_gpio_out, LED2, 0);
        GPIO_set_output(&g_gpio_out, LED3, 0);
        GPIO_set_output(&g_gpio_out, LED4, 0);
        g_ext_irq=0;

        hdmi_log_bringup_begin("reconfiguration after RX event");
        hdmi_configuration();
        MRV_enable_local_irq(MRV32_MSYS_EIE1_IRQn);
        reset_hpd_state();
        reset_prev_values();

        /* A reconfigure just happened (boot, hot-plug, or a menu selection).
         * Re-arm the menu so it reprints after this new config's chatter settles.
         * Not while no source is connected (nothing was configured). */
        if (hdmi_rx_source_present())
        {
            menu_pending = 1;
            menu_delay   = 0;
        }
    }

    /* Non-blocking console poll:
     *   'y'/'Y' -> dump AUX FIFO
     *   'e'/'E' -> (re)print the EDID menu
     *   '1'..'7'-> select which EDID the RX presents to the source
     *   'h'/'H' -> toggle HPD (source re-reads EDID and re-links)
     *   'd'/'D' -> print the monitor's raw EDID (hex)
     *   'm'/'M' -> print the TX AUX packet menu
     *   'a'/'A' then '1'..'6' -> select and send a TX AUX packet
     *             1=SPD 2=MPEG 3=VSIF 4=AVI(RX) 5=Audio IF(RX) 6=DRM/HDR
     *   'r'/'R' -> re-send the selected TX AUX packet
     *   'x'/'X' -> disable the TX AUX packet */
    {
        uint8_t rx_byte = 0;
        if (UART_get_rx(&g_uart, &rx_byte, 1) > 0)
        {
            if (aux_key_pending)
            {
                /* key after 'a': TX AUX packet number, anything else cancels */
                aux_key_pending = 0;
                if (rx_byte >= '1' && rx_byte <= '6')
                {
                    bridge_aux_tx_select((uint8_t)(rx_byte - '0'));
                }
                else
                {
                    LOGW("AUX", "TX AUX selection cancelled (expected 'a' followed by 1-6)");
                }
            }
            else if (rx_byte == 'y' || rx_byte == 'Y')
            {
                aux_fifo_test_print();
            }
#if 1
            else if (rx_byte == 'e' || rx_byte == 'E')
            {
                print_edid_menu();
            }
            else if (rx_byte >= '1' && rx_byte <= '7')
            {
                edid_menu_select(rx_byte);
            }
            else if (rx_byte == 'a' || rx_byte == 'A')
            {
                aux_key_pending = 1;
                UART_polled_tx_string(&g_uart,
                    (const uint8_t *)"\r\nTX AUX packet: press 1-6 (m = list)\r\n");
            }
            else if (rx_byte == 'm' || rx_byte == 'M')
            {
                bridge_aux_print_menu();
            }
            else if (rx_byte == 'r' || rx_byte == 'R')
            {
                bridge_aux_tx_custom();
            }
            else if (rx_byte == 'x' || rx_byte == 'X')
            {
                bridge_aux_tx_disable();
            }
            else if (rx_byte == 'h' || rx_byte == 'H')
            {
                hdmi_rx_hpd_toggle();        /* source re-reads EDID and re-links */
            }
            else if (rx_byte == 'd' || rx_byte == 'D')
            {
                hdmi_print_monitor_edid();   /* raw monitor EDID as hex */
            }
#endif
        }
    }

    hdmi_monitor_tasks();

    /* When a menu print is pending (set at boot and after every reconfigure), wait
     * past one monitor-task timer period (timer_call_function fires at 300000 loops)
     * so the reconfigure chatter has been emitted, then print the menu at the bottom. */
    if (menu_pending == 1)
    {
        if (++menu_delay >= 400000u)
        {
            print_edid_menu();
            menu_pending = 0;
            menu_delay   = 0;
        }
    }
}while(1);
    }
return 0;
}

/**
 * Configures CoreGPIO outputs 0..5 (HDMI reset control and status LEDs).
 */
void GPIO_settings()
{
    GPIO_init(&g_gpio_out, COREGPIO_OUT_BASE_ADDR, GPIO_APB_32_BITS_BUS);
    GPIO_config(&g_gpio_out, GPIO_0, GPIO_OUTPUT_MODE);
    GPIO_config(&g_gpio_out, GPIO_1, GPIO_OUTPUT_MODE);
    GPIO_config(&g_gpio_out, GPIO_2, GPIO_OUTPUT_MODE);
    GPIO_config(&g_gpio_out, GPIO_3, GPIO_OUTPUT_MODE);
    GPIO_config(&g_gpio_out, GPIO_4, GPIO_OUTPUT_MODE);
    GPIO_config(&g_gpio_out, GPIO_5, GPIO_OUTPUT_MODE);

}
/**
 * Returns the TMDS clock frequency measured by the RX (DATA_RATE register) in MHz.
 */
double get_speed(void)
{
    uint32_t data_rate;

    data_rate = (uint32_t)axi4literead(DATA_RATE);   // read from hardware

    return (double)data_rate / 10000.0;              // scaled value
}

