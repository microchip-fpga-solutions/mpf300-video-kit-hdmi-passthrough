/*-------------------------------------------------------------------------------------------------
--
-- File Name    : hdmi_types.h
--
-- Description  : Common type definitions for HDMI RX/TX functionality.
--                This header consolidates all HDMI-related structures used across
--                the HDMI driver modules.
--
-- Targeted device : Microchip FPGAs
-- Author          : India Solutions Team
--
-- COPYRIGHT 2023 BY MICROCHIP
-- THE INFORMATION CONTAINED IN THIS DOCUMENT IS SUBJECT TO LICENSING RESTRICTIONS
-- FROM MICROCHIP CORP.  IF YOU ARE NOT IN POSSESSION OF WRITTEN AUTHORIZATION FROM
-- MICROCHIP FOR USE OF THIS FILE, THEN THE FILE SHOULD BE IMMEDIATELY DESTROYED AND
-- NO BACK-UP OF THE FILE SHOULD BE MADE.
--
-------------------------------------------------------------------------------------------------*/

#ifndef HDMI_TYPES_H
#define HDMI_TYPES_H

#include <stdint.h>

/*******************************************************************************
 * AVI InfoFrame Structure
 * Auxiliary Video Information - contains video format details
 ******************************************************************************/
typedef struct {
    uint8_t  Version;
    uint8_t  ColorSpace;              /* 0=RGB, 1=YUV422, 2=YUV444, 3=YUV420 */
    uint8_t  ActiveFormatDataPresent;
    uint8_t  BarInfo;
    uint8_t  ScanInfo;

    uint8_t  Colorimetry;
    uint8_t  PicAspectRatio;
    uint8_t  ActiveAspectRatio;

    uint8_t  Itc;                     /* IT Content flag */
    uint8_t  ExtendedColorimetry;
    uint8_t  QuantizationRange;
    uint8_t  NonUniformPictureScaling;

    uint8_t  video_info_code;         /* VIC - Video Identification Code */
    uint8_t  YccQuantizationRange;
    uint8_t  ContentType;
    uint8_t  PixelRepetition;

    uint16_t TopBar;
    uint16_t BottomBar;
    uint16_t LeftBar;
    uint16_t RightBar;
} HDMI_AVI_InfoFrame;

/*******************************************************************************
 * General Control Packet Structure
 * Contains color depth and AVMUTE control information
 ******************************************************************************/
typedef struct {
    uint8_t Set_AVMUTE;
    uint8_t Clear_AVMUTE;
    uint8_t ColorDepth;               /* 0=8bit, 5=10bit, 6=12bit, 7=16bit */
    uint8_t PixelPackingPhase;
    uint8_t Default_Phase;
} HDMI_GeneralControlPacket;

/*******************************************************************************
 * DRM (Dynamic Range and Mastering) InfoFrame Structure
 * Contains HDR metadata information
 ******************************************************************************/
typedef struct {
    uint8_t EOTF;                     /* Electro-Optical Transfer Function */
    uint8_t Static_Metadata_Descriptor_ID;

    struct {
        uint16_t x;
        uint16_t y;
    } disp_primaries[3];              /* RGB display primaries */

    struct {
        uint16_t x;
        uint16_t y;
    } white_point;

    uint16_t Max_Disp_Mastering_Luminance;
    uint16_t Min_Disp_Mastering_Luminance;
    uint16_t Max_Content_Light_Level;
    uint16_t Max_Frame_Average_Light_Level;
} HDMI_DRMInfoFrame;

/*******************************************************************************
 * VSIF (Vendor Specific InfoFrame) Structure
 * Supports both HDMI 1.4/2.0 VSIF (IEEE OUI = 0x000C03) and
 * HDMI Forum VSIF / HF-VSIF (IEEE OUI = 0xC45DD8)
 * Based on HDMI Spec Table 10-3/10-4
 ******************************************************************************/
typedef struct {
    /* ----- Header / Common Fields ----- */
    uint8_t  Checksum;                        /* PB0: Checksum */
    uint8_t  IEEE_OUI_LSB;                    /* PB1: IEEE OUI Third Octet  (0x03 HDMI / 0xD8 HF-VSIF) */
    uint8_t  IEEE_OUI_MID;                    /* PB2: IEEE OUI Second Octet (0x0C HDMI / 0x5D HF-VSIF) */
    uint8_t  IEEE_OUI_MSB;                    /* PB3: IEEE OUI First Octet  (0x00 HDMI / 0xC4 HF-VSIF) */
    uint32_t IEEE_OUI;                        /* Combined 24-bit IEEE OUI for easy comparison */

    /* ----- HDMI 1.4/2.0 VSIF (IEEE OUI = 0x000C03) ----- */
    uint8_t  HDMI_Video_Format;               /* PB4 [7:5] : 0=none, 1=Extended Res, 2=3D */
    uint8_t  HDMI_VIC;                        /* PB5       : HDMI_VIC (when HDMI_Video_Format = 1) */
    uint8_t  ThreeD_Structure;                /* PB5 [7:4] : 3D_Structure (when HDMI_Video_Format = 2) */
    uint8_t  ThreeD_Ext_Data;                 /* PB6 [7:4] : 3D_Ext_Data (HDMI 1.4 extended 3D modes) */

    /* ----- HDMI Forum VSIF / HF-VSIF (IEEE OUI = 0xC45DD8) ----- */
    uint8_t  Version;                         /* PB4       : Version (=1 for HF-VSIF) */
    uint8_t  ThreeD_Valid;                    /* PB5 [0]   : 3D_Valid */
    uint8_t  ThreeD_F_Structure;              /* PB6 [7:4] : 3D_F_Structure */
    uint8_t  ThreeD_Additional_Info_present;  /* PB6 [3]   : 3D_Additional_Info_present */
    uint8_t  ThreeD_Disparity_Data_Present;   /* PB6 [2]   : 3D_Disparity_Data_Present */
    uint8_t  ThreeD_Meta_present;             /* PB6 [1]   : 3D_Meta_present */
    uint8_t  ThreeD_F_Ext_Data;               /* PB7 [7:4] : 3D_F_Ext_Data */
    uint8_t  ThreeD_DualView;                 /* PB8 [4]   : 3D_DualView */
    uint8_t  ThreeD_ViewDependency;           /* PB8 [3:2] : 3D_ViewDependency */
    uint8_t  ThreeD_Preferred2DView;          /* PB8 [1:0] : 3D_Preferred2DView */

    /* ----- 3D Disparity Data (optional, PB9+) ----- */
    uint8_t  ThreeD_DisparityData_version;    /* PB9 [7:4] : 3D_DisparityData_version */
    uint8_t  ThreeD_DisparityData_length;     /* PB9 [3:0] : 3D_DisparityData_length (J) */
    uint8_t  ThreeD_DisparityData[16];        /* PB9+1..PB9+J : 3D_DisparityData payload */

    /* ----- 3D Metadata (optional) ----- */
    uint8_t  ThreeD_Metadata_type;            /* PBm [7:4] : 3D_Metadata_type */
    uint8_t  ThreeD_Metadata_length;          /* PBm [3:0] : 3D_Metadata_Length (K) */
    uint8_t  ThreeD_Metadata[16];             /* PBm+1..PBm+K : 3D_Metadata payload */
} HDMI_VSIF_InfoFrame;

/*******************************************************************************
 * VSIF IEEE OUI Identifiers
 ******************************************************************************/
#define HDMI_VSIF_OUI_HDMI_14       0x000C03U  /* HDMI 1.4/2.0 VSIF */
#define HDMI_VSIF_OUI_HDMI_FORUM    0xC45DD8U  /* HDMI Forum VSIF (HF-VSIF) */

/*******************************************************************************
 * HDMI_Video_Format values (HDMI 1.4 VSIF, PB4 [7:5])
 ******************************************************************************/
#define HDMI_VSIF_VIDEO_FORMAT_NONE         0  /* No additional HDMI video format */
#define HDMI_VSIF_VIDEO_FORMAT_EXT_RES      1  /* Extended resolution (HDMI_VIC in PB5) */
#define HDMI_VSIF_VIDEO_FORMAT_3D           2  /* 3D Format indication */

/*******************************************************************************
 * Audio InfoFrame Structure
 * Contains audio format details - 5 data bytes
 * Based on HDMI spec Table 8-8 (Audio InfoFrame Packet contents)
 ******************************************************************************/
typedef struct {
    uint8_t  CodingType;              /* Data Byte 1 [7:4] : CT3..CT0  - Audio Coding Type */
    uint8_t  ChannelCount;            /* Data Byte 1 [2:0] : CC2..CC0  - Channel Count */
    uint8_t  SampleFrequency;         /* Data Byte 2 [4:2] : SF2..SF0  - Sample Frequency */
    uint8_t  SampleSize;              /* Data Byte 2 [1:0] : SS1..SS0  - Sample Size */
    uint8_t  Format;                  /* Data Byte 3       : Format (depends on Coding Type) */
    uint8_t  ChannelAllocation;       /* Data Byte 4 [7:0] : CA7..CA0  - Channel/Speaker Allocation */
    uint8_t  DownMix_Inhibit;         /* Data Byte 5 [7]   : DM_INH    - Down-Mix Inhibit */
    uint8_t  LevelShiftValue;         /* Data Byte 5 [6:3] : LSV3..LSV0- Level Shift Value */
    uint8_t  LFE_PlaybackLevel;       /* Data Byte 5 [1:0] : LFEPBL1..0- LFE Playback Level */
} HDMI_Audio_InfoFrame;

/*******************************************************************************
 * HDMI RX Debug Status Structure
 * Contains status bits for debugging HDMI receiver
 ******************************************************************************/
typedef struct {
    uint8_t hpd_i;                    /* Hot Plug Detect input */
    uint8_t r_rx_valid;               /* Red channel RX valid */
    uint8_t g_rx_valid;               /* Green channel RX valid */
    uint8_t b_rx_valid;               /* Blue channel RX valid */
    uint8_t hdmi_dvi_switch;          /* HDMI/DVI mode indicator */
    uint8_t lock_r;                   /* Red channel PLL lock */
    uint8_t lock_g;                   /* Green channel PLL lock */
    uint8_t lock_b;                   /* Blue channel PLL lock */
    uint8_t lock_rgb;                 /* Combined RGB lock status */
    uint8_t fifo_rd_en;               /* FIFO read enable */
    uint8_t fifo_afull_d2;            /* FIFO almost full flag */
    uint8_t resetn_fifo;              /* FIFO reset status */
    uint8_t hdmi_rx_aux_ready;        /* RX auxiliary channel ready */
    uint8_t hdmi_rx_ready;            /* RX video ready */
    uint8_t hdmi_rx_error;            /* RX error flag */
} HDMI_RX_Debug;

/*******************************************************************************
 * Color Space Definitions
 ******************************************************************************/
#define HDMI_COLOR_SPACE_RGB        0
#define HDMI_COLOR_SPACE_YUV422     1
#define HDMI_COLOR_SPACE_YUV444     2
#define HDMI_COLOR_SPACE_YUV420     3

/*******************************************************************************
 * Color Depth Definitions (from GCP ColorDepth field)
 ******************************************************************************/
#define HDMI_COLOR_DEPTH_8BIT       0
#define HDMI_COLOR_DEPTH_10BIT      5
#define HDMI_COLOR_DEPTH_12BIT      6
#define HDMI_COLOR_DEPTH_16BIT      7

/*******************************************************************************
 * EOTF (Electro-Optical Transfer Function) Definitions
 ******************************************************************************/
#define HDMI_EOTF_SDR               0  /* Traditional SDR */
#define HDMI_EOTF_HDR               1  /* Traditional HDR */
#define HDMI_EOTF_SMPTE_ST2084      2  /* SMPTE ST 2084 (PQ) */
#define HDMI_EOTF_HLG               3  /* Hybrid Log-Gamma */

/*******************************************************************************
 * Backward Compatibility Typedefs
 * These maintain compatibility with existing code using old naming
 ******************************************************************************/
typedef HDMI_AVI_InfoFrame          HDMIRX_AVI_InfoFrame;
typedef HDMI_GeneralControlPacket   HDMIRX_GeneralControlPacket;
typedef HDMI_DRMInfoFrame           HDMIRX_DRMInfoFrame;
typedef HDMI_VSIF_InfoFrame         HDMIRX_VSIF_InfoFrame;
typedef HDMI_Audio_InfoFrame        HDMIRX_Audio_InfoFrame;
typedef HDMI_RX_Debug               hdmi_rx_debug_t;

/*******************************************************************************
 * AMD/Xilinx-Style Unified Auxiliary Packet Structure
 *
 * Used with XV_HdmiRxSs_GetAuxiliary() to read packets captured by the
 * hardware AUX FIFO. Each packet is 4-byte header + 32-byte data payload.
 *
 * FIFO entry layout (288 bits) :
 *   word0       : Header.Data            (HB0, HB1, HB2, HB_ECC)
 *   word1..2    : Data.Byte[ 0.. 7]      sub-packet 0 (8 bytes inc. ECC)
 *   word3..4    : Data.Byte[ 8..15]      sub-packet 1
 *   word5..6    : Data.Byte[16..23]      sub-packet 2
 *   word7..8    : Data.Byte[24..31]      sub-packet 3
 ******************************************************************************/
typedef struct {
    union {
        uint32_t Data;        /* full 32-bit header word */
        uint8_t  Byte[4];     /* Byte[0]=HB0, [1]=HB1, [2]=HB2, [3]=HB_ECC */
    } Header;
    union {
        uint32_t Data[8];     /* 8 x 32-bit = 32 bytes */
        uint8_t  Byte[32];    /* 32 bytes of sub-packet data */
    } Data;
} XHdmiC_Aux;

/*******************************************************************************
 * HDMI Aux Packet Types (HB0 values) - useful for dispatch in SW
 ******************************************************************************/
#define XHDMIC_PKT_GCP          0x03    /* General Control Packet */
#define XHDMIC_PKT_ACP          0x04    /* Audio Content Protection */
#define XHDMIC_PKT_ISRC1        0x05
#define XHDMIC_PKT_ISRC2        0x06
#define XHDMIC_PKT_GAMUT        0x0A
/* InfoFrames (HB0 = 0x80 | InfoFrame type) */
#define XHDMIC_PKT_VSIF         0x81    /* Vendor Specific InfoFrame */
#define XHDMIC_PKT_AVI          0x82    /* Auxiliary Video InfoFrame */
#define XHDMIC_PKT_SPD          0x83    /* Source Product Description */
#define XHDMIC_PKT_AUDIO_IF     0x84    /* Audio InfoFrame */
#define XHDMIC_PKT_MPEG         0x85    /* MPEG Source InfoFrame */
#define XHDMIC_PKT_DRM          0x87    /* Dynamic Range and Mastering */

#endif /* HDMI_TYPES_H */
