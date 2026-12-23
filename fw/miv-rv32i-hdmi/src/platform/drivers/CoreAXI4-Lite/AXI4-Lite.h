/*
 * AXI4-Lite.h
 *
 *  Created on: Jun 16, 2021
 *      Author: I51028
 */

#ifndef AXI4_LITE_H_
#define AXI4_LITE_H_

//#define SCRAMBLER_IP_EN             0x60080000
#define SCRAMBLER_IP_EN             0x71000000
#define XCVR_DATA_LANE_0_SEL        0x71000004
#define HPD_TX                      0x71000008
#define HDMI_TX_RESET               0x7100000C
#define LINK_PATTERN_EN             0x71000010
#define GAP_CH_EN                   0x71000014
#define FRL_EN                      0x71000018
#define HPD_CONTROL                 0x72000000
#define EDID_WEN                    0x72000004
#define EDID_ADDR                   0x72000008
#define EDID_DATA                   0x7200000C
#define DATA_RATE                   0x72000010
#define VIC                         0x72000014
#define HDMI_RX_RESET               0x72000018
#define SCRAM_STATUS                0x72000020
#define AVI_REG1                    0x72000024
#define AVI_REG2                    0x72000028
#define AVI_REG3                    0x7200002C
#define AVI_REG4                    0x72000030
#define GCP_REG1                    0x72000034
#define HDR_REG1                    0x72000038
#define HDR_REG2                    0x7200003C
#define HDR_REG3                    0x72000040
#define HDR_REG4                    0x72000044
#define HDR_REG5                    0x72000048
#define HDR_REG6                    0x7200004C
#define HDR_REG7                    0x72000050
#define HDMI_RX_DEBUG               0x72000054
#define HDMI_RX_VSIF_REG1           0x72000058
#define HDMI_RX_VSIF_REG2           0x7200005C
#define HDMI_RX_VSIF_REG3           0x72000060
#define HDMI_RX_VSIF_REG4           0x72000064
#define HDMI_RX_VSIF_REG5           0x72000068
#define HDMI_RX_VSIF_REG6           0x7200006C
#define HDMI_RX_VSIF_REG7           0x72000070
#define HDMI_RX_AUDIO_INFO_REG1     0x72000074
#define HDMI_RX_AUDIO_INFO_REG2     0x72000078
#define HDMI_RX_HBR_EN              0x7200007C  /* R: [0]=HBR mode (1=HBR audio, 0=LPCM/normal) */
/*-------------------------------------------------------------------------
 * HDMI RX AUX Packet FIFO (AMD-style unified packet capture)
 * Each packet = 4-byte header + 32-byte data (4 sub-packets x 8 bytes)
 *------------------------------------------------------------------------*/
#define HDMI_RX_AUX_FIFO_CTRL       0x72000080  /* W: [0]=pop, [1]=flush         */
#define HDMI_RX_AUX_FIFO_STATUS     0x72000084  /* R: [0]=empty, [7:1]=count, [8]=wfull, [9]=wafull */
#define HDMI_RX_AUX_FIFO_WORD0      0x72000088  /* R: header  HB0..HB_ECC        */
#define HDMI_RX_AUX_FIFO_WORD1      0x7200008C  /* R: SB0 lo bytes  0..3         */
#define HDMI_RX_AUX_FIFO_WORD2      0x72000090  /* R: SB0 hi bytes  4..7         */
#define HDMI_RX_AUX_FIFO_WORD3      0x72000094  /* R: SB1 lo bytes  8..11        */
#define HDMI_RX_AUX_FIFO_WORD4      0x72000098  /* R: SB1 hi bytes 12..15        */
#define HDMI_RX_AUX_FIFO_WORD5      0x7200009C  /* R: SB2 lo bytes 16..19        */
#define HDMI_RX_AUX_FIFO_WORD6      0x720000A0  /* R: SB2 hi bytes 20..23        */
#define HDMI_RX_AUX_FIFO_WORD7      0x720000A4  /* R: SB3 lo bytes 24..27        */
#define HDMI_RX_AUX_FIFO_WORD8      0x720000A8  /* R: SB3 hi bytes 28..31        */
#define SCDC_RST_REG      0x720000AC  /* R: SB3 hi bytes 28..31        */
/* Control bits - all are 1-cycle pulse writes (self-clearing in HW) */
#define HDMI_RX_AUX_FIFO_CTRL_POP              (1u << 0)   /* Advance to next packet              */
#define HDMI_RX_AUX_FIFO_CTRL_FLUSH            (1u << 1)   /* Abort in-flight capture only        */
#define HDMI_RX_AUX_FIFO_CTRL_RESET            (1u << 2)   /* FULL reset : clears FIFO + capture  */
#define HDMI_RX_AUX_FIFO_CTRL_STOP_FILL_SET    (1u << 3)   /* Pause FIFO filling (SET latch)      */
#define HDMI_RX_AUX_FIFO_CTRL_STOP_FILL_CLEAR  (1u << 4)   /* Resume FIFO filling (CLEAR latch)   */
/* Status bits */
#define HDMI_RX_AUX_FIFO_STATUS_EMPTY        (1u << 0)
#define HDMI_RX_AUX_FIFO_STATUS_COUNT_MASK   0xFEu       /* bits [7:1] */
#define HDMI_RX_AUX_FIFO_STATUS_COUNT_SHIFT  1
#define HDMI_RX_AUX_FIFO_STATUS_WFULL        (1u << 8)
#define HDMI_RX_AUX_FIFO_STATUS_WAFULL       (1u << 9)
#define HDMI_RX_AUX_FIFO_STATUS_STOP_FILL    (1u << 10)   /* 1 = capture currently paused        */

#define HDMITX_GCP_REG1             0x7100001C
#define HDMITX_AVI_REG1             0x71000020
#define HDMITX_AVI_REG2             0x71000024
#define HDMITX_AVI_REG3             0x71000028
#define HDMITX_AVI_REG4             0x7100002C
#define HDMITX_DRM_REG1             0x71000030
#define HDMITX_DRM_REG2             0x71000034
#define HDMITX_DRM_REG3             0x71000038
#define HDMITX_DRM_REG4             0x7100003C
#define HDMITX_DRM_REG5             0x71000040
#define HDMITX_DRM_REG6             0x71000044
#define HDMITX_DRM_REG7             0x71000048
#define HDMITX_VSIF_REG1            0x7100004c
#define HDMITX_VSIF_REG2            0x71000050
#define HDMITX_VSIF_REG3            0x71000054
#define HDMITX_VSIF_REG4            0x71000058
#define HDMITX_VSIF_REG5            0x7100005C
#define HDMITX_VSIF_REG6            0x71000060
#define HDMITX_VSIF_REG7            0x71000064
#define HDMITX_AUDIO_INFO_REG1      0x71000068
#define HDMITX_AUDIO_INFO_REG2      0x7100006C
#define HDMITX_AUX_PKT_REG1         0x71000070
#define HDMITX_AUX_PKT_REG2         0x71000074
#define HDMITX_AUX_PKT_REG3         0x71000078
#define HDMITX_AUX_PKT_REG4         0x7100007C
#define HDMITX_AUX_PKT_REG5         0x71000080
#define HDMITX_AUX_PKT_REG6         0x71000084
#define HDMITX_AUX_PKT_REG7         0x71000088
#define HDMITX_AUX_PKT_REG8         0x7100008C
#define HDMITX_HBR_EN_REG           0x71000090

#include <stdint.h>
//#include "../../hal/cpu_types.h"

uint32_t axi4literead(uint32_t address);
void axi4litewrite (uint32_t address,uint32_t data);

#endif /* DRIVERS_COREAXI4_LITE_AXI4_LITE_H_ */
