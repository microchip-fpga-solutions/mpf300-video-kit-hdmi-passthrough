#include <stdio.h>
#include "drivers/CoreAXI4-Lite/AXI4-Lite.h"
#include "hdmi_types.h"

void hdmitx_gcp_encode_payload(const HDMIRX_GeneralControlPacket *gcp,
                               uint8_t payload[3])
{
    payload[0] = 0;
    payload[1] = 0;
    payload[2] = 0;

    /* Byte 0 */
    payload[0] |= (gcp->Set_AVMUTE   & 0x01);
    payload[0] |= (gcp->Clear_AVMUTE & 0x01) << 4;

    /* Byte 1 */
    payload[1] |= (gcp->ColorDepth        & 0x0F) ;
    payload[1] |= (gcp->PixelPackingPhase & 0x0F) << 4;

    /* Byte 2 */
    payload[2] |= (gcp->Default_Phase & 0x01);
}
void hdmitx_gcp_write_payload(const uint8_t payload[3])
{
    uint32_t reg = 0;

    reg |= payload[0];
    reg |= ((uint32_t)payload[1] << 8);
    reg |= ((uint32_t)payload[2] << 16);
    axi4litewrite(HDMITX_GCP_REG1, reg);
}
void hdmitx_avi_encode_payload(const HDMIRX_AVI_InfoFrame *avi, uint8_t p[13])
{
    /* Byte 0 */
    p[0] = 0;
    p[0] |= (avi->ColorSpace               & 0x3) << 5;
    p[0] |= (avi->ActiveFormatDataPresent  & 0x1) << 4;
    p[0] |= (avi->BarInfo                  & 0x3) << 2;
    p[0] |= (avi->ScanInfo                 & 0x3);

    /* Byte 1 */
    p[1] = 0;
    p[1] |= (avi->Colorimetry     & 0x3) << 6;
    p[1] |= (avi->PicAspectRatio  & 0x3) << 4;
    p[1] |= (avi->ActiveAspectRatio & 0xF);

    /* Byte 2 */
    p[2] = 0;
    p[2] |= (avi->Itc                 & 0x1) << 7;
    p[2] |= (avi->ExtendedColorimetry & 0x7) << 4;
    p[2] |= (avi->QuantizationRange   & 0x3) << 2;
    p[2] |= (avi->NonUniformPictureScaling & 0x3);

    /* Byte 3 */
    p[3] = avi->video_info_code;

    /* Byte 4 */
    p[4] = 0;
    p[4] |= (avi->YccQuantizationRange & 0x3) << 6;
    p[4] |= (avi->ContentType          & 0x3) << 4;
    p[4] |= (avi->PixelRepetition      & 0xF);

    /* Bars */
    p[5]  = (uint8_t)(avi->TopBar    >> 8);
    p[6]  = (uint8_t)(avi->TopBar);
    p[7]  = (uint8_t)(avi->BottomBar >> 8);
    p[8]  = (uint8_t)(avi->BottomBar);
    p[9]  = (uint8_t)(avi->LeftBar   >> 8);
    p[10] = (uint8_t)(avi->LeftBar);
    p[11] = (uint8_t)(avi->RightBar  >> 8);
    p[12] = (uint8_t)(avi->RightBar);
}
void hdmitx_avi_write_payload(const uint8_t p[13])
{
    uint32_t r1, r2, r3, r4;

    r1 =  ((uint32_t)p[0])
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);

    r2 =  ((uint32_t)p[4])
        | ((uint32_t)p[5] << 8)
        | ((uint32_t)p[6] << 16)
        | ((uint32_t)p[7] << 24);

    r3 =  ((uint32_t)p[8])
        | ((uint32_t)p[9] << 8)
        | ((uint32_t)p[10] << 16)
        | ((uint32_t)p[11] << 24);

    r4 =  ((uint32_t)p[12]);

    axi4litewrite(HDMITX_AVI_REG1, r1);
    axi4litewrite(HDMITX_AVI_REG2, r2);
    axi4litewrite(HDMITX_AVI_REG3, r3);
    axi4litewrite(HDMITX_AVI_REG4, r4);
}
void hdmitx_drm_encode_payload(const HDMIRX_DRMInfoFrame *drm, uint32_t p[7])
{
    /* Word 0 : EOTF + Static Metadata ID */
    p[0] = 0;
    p[0] |= (drm->EOTF & 0x3);
    p[0] |= (drm->Static_Metadata_Descriptor_ID & 0x3) << 4;

    /* Display primaries */
    for (int i = 0; i < 3; i++) {
        p[1 + i] =
              ((uint32_t)drm->disp_primaries[i].x & 0xFFFF)
            | ((uint32_t)drm->disp_primaries[i].y << 16);
    }

    /* White point */
    p[4] =
          ((uint32_t)drm->white_point.x & 0xFFFF)
        | ((uint32_t)drm->white_point.y << 16);

    /* Mastering luminance */
    p[5] =
          ((uint32_t)drm->Max_Disp_Mastering_Luminance & 0xFFFF)
        | ((uint32_t)drm->Min_Disp_Mastering_Luminance << 16);

    /* Content light levels */
    p[6] =
          ((uint32_t)drm->Max_Content_Light_Level & 0xFFFF)
        | ((uint32_t)drm->Max_Frame_Average_Light_Level << 16);
}
void hdmitx_drm_write_payload(const uint32_t payload_drm[7])
{
    uint32_t addr = HDMITX_DRM_REG1;   // TX base register

    for (int i = 0; i < 7; i++) {
        axi4litewrite(addr, payload_drm[i]);
        addr += 4;
    }
}

/*******************************************************************************
 * VSIF (Vendor Specific InfoFrame) TX encode/write
 *
 * Encodes based on IEEE_OUI:
 *   - 0x000C03 : HDMI 1.4/2.0 VSIF layout (HDMI_Video_Format, HDMI_VIC, 3D_Structure)
 *   - 0xC45DD8 : HDMI Forum VSIF (HF-VSIF) layout (Version, 3D_Valid, 3D_F_Structure, ...)
 * For any other OUI, the header bytes are still written but PB4+ are left as zero.
 ******************************************************************************/
void hdmitx_vsif_encode_payload(const HDMIRX_VSIF_InfoFrame *vsif, uint8_t p[28])
{
    /* Clear payload */
    for (int i = 0; i < 28; i++) {
        p[i] = 0;
    }

    /* PB0 : Checksum */
    p[0] = vsif->Checksum;

    /* PB1..PB3 : IEEE OUI (Third, Second, First Octet) */
    p[1] = vsif->IEEE_OUI_LSB;
    p[2] = vsif->IEEE_OUI_MID;
    p[3] = vsif->IEEE_OUI_MSB;

    if (vsif->IEEE_OUI == HDMI_VSIF_OUI_HDMI_14) {
        /* ---------- HDMI 1.4/2.0 VSIF ---------- */
        /* PB4 : [7:5] HDMI_Video_Format, [4:0] Reserved */
        p[4] = (uint8_t)((vsif->HDMI_Video_Format & 0x7) << 5);

        /* PB5 : depends on HDMI_Video_Format */
        if (vsif->HDMI_Video_Format == HDMI_VSIF_VIDEO_FORMAT_EXT_RES) {
            p[5] = vsif->HDMI_VIC;
        } else if (vsif->HDMI_Video_Format == HDMI_VSIF_VIDEO_FORMAT_3D) {
            p[5] = (uint8_t)((vsif->ThreeD_Structure & 0xF) << 4);
        }

        /* PB6 : [7:4] 3D_Ext_Data, [3:0] Reserved */
        p[6] = (uint8_t)((vsif->ThreeD_Ext_Data & 0xF) << 4);
    }
    //else if (vsif->IEEE_OUI == HDMI_VSIF_OUI_HDMI_FORUM) {
        /* ---------- HDMI Forum VSIF (HF-VSIF) ---------- */
        /* PB4 : Version */
        p[4] = vsif->Version;

        /* PB5 : [7:1] Rsvd, [0] 3D_Valid */
        p[5] = (uint8_t)(vsif->ThreeD_Valid & 0x1);

        /* PB6 : [7:4] 3D_F_Structure, [3] Add_Info, [2] Disparity, [1] Meta, [0] Rsvd */
        p[6]  = (uint8_t)((vsif->ThreeD_F_Structure             & 0xF) << 4);
        p[6] |= (uint8_t)((vsif->ThreeD_Additional_Info_present & 0x1) << 3);
        p[6] |= (uint8_t)((vsif->ThreeD_Disparity_Data_Present  & 0x1) << 2);
        p[6] |= (uint8_t)((vsif->ThreeD_Meta_present            & 0x1) << 1);

        /* PB7 : [7:4] 3D_F_Ext_Data, [3:0] Rsvd */
        p[7] = (uint8_t)((vsif->ThreeD_F_Ext_Data & 0xF) << 4);

        /* PB8 : [7:5] Rsvd, [4] 3D_DualView, [3:2] 3D_ViewDependency, [1:0] 3D_Preferred2DView */
        p[8]  = (uint8_t)((vsif->ThreeD_DualView        & 0x1) << 4);
        p[8] |= (uint8_t)((vsif->ThreeD_ViewDependency  & 0x3) << 2);
        p[8] |= (uint8_t)( vsif->ThreeD_Preferred2DView & 0x3);

        /* Optional 3D Disparity Data (starts at PB9 if Disparity_Data_Present = 1) */
        uint8_t next_idx = 9;
        //if (vsif->ThreeD_Disparity_Data_Present) {
            p[9]  = (uint8_t)((vsif->ThreeD_DisparityData_version & 0xF) << 4);
            p[9] |= (uint8_t)( vsif->ThreeD_DisparityData_length  & 0xF);

            uint8_t j = vsif->ThreeD_DisparityData_length;
            if (j > 16) j = 16;
            for (uint8_t i = 0; i < j; i++) {
                if ((10 + i) < 28) {
                    p[10 + i] = vsif->ThreeD_DisparityData[i];
                }
            }
            next_idx = (uint8_t)(10 + j);
        //}

        /* Optional 3D Metadata (after Disparity block) */
        //if (vsif->ThreeD_Meta_present && (next_idx < 28)) {
            p[next_idx]  = (uint8_t)((vsif->ThreeD_Metadata_type   & 0xF) << 4);
            p[next_idx] |= (uint8_t)( vsif->ThreeD_Metadata_length & 0xF);

            uint8_t k = vsif->ThreeD_Metadata_length;
            if (k > 16) k = 16;
            for (uint8_t i = 0; i < k; i++) {
                if ((next_idx + 1 + i) < 28) {
                    p[next_idx + 1 + i] = vsif->ThreeD_Metadata[i];
                //}
            //}
        }
    }
    /* else: unknown OUI, only header is populated */
}

void hdmitx_vsif_write_payload(const uint8_t p[28])
{
    uint32_t r1, r2, r3, r4, r5, r6, r7;

    r1 =  ((uint32_t)p[0])
        | ((uint32_t)p[1]  << 8)
        | ((uint32_t)p[2]  << 16)
        | ((uint32_t)p[3]  << 24);

    r2 =  ((uint32_t)p[4])
        | ((uint32_t)p[5]  << 8)
        | ((uint32_t)p[6]  << 16)
        | ((uint32_t)p[7]  << 24);

    r3 =  ((uint32_t)p[8])
        | ((uint32_t)p[9]  << 8)
        | ((uint32_t)p[10] << 16)
        | ((uint32_t)p[11] << 24);

    r4 =  ((uint32_t)p[12])
        | ((uint32_t)p[13] << 8)
        | ((uint32_t)p[14] << 16)
        | ((uint32_t)p[15] << 24);

    r5 =  ((uint32_t)p[16])
        | ((uint32_t)p[17] << 8)
        | ((uint32_t)p[18] << 16)
        | ((uint32_t)p[19] << 24);

    r6 =  ((uint32_t)p[20])
        | ((uint32_t)p[21] << 8)
        | ((uint32_t)p[22] << 16)
        | ((uint32_t)p[23] << 24);

    r7 =  ((uint32_t)p[24])
        | ((uint32_t)p[25] << 8)
        | ((uint32_t)p[26] << 16)
        | ((uint32_t)p[27] << 24);

    axi4litewrite(HDMITX_VSIF_REG1, r1);
    axi4litewrite(HDMITX_VSIF_REG2, r2);
    axi4litewrite(HDMITX_VSIF_REG3, r3);
    axi4litewrite(HDMITX_VSIF_REG4, r4);
    axi4litewrite(HDMITX_VSIF_REG5, r5);
    axi4litewrite(HDMITX_VSIF_REG6, r6);
    axi4litewrite(HDMITX_VSIF_REG7, r7);
}

/*******************************************************************************
 * Audio InfoFrame TX encode/write
 * 5 data bytes (Data Byte 1..5) packed into 2 x 32-bit registers
 ******************************************************************************/
void hdmitx_audio_info_encode_payload(const HDMIRX_Audio_InfoFrame *audio,
                                      uint8_t p[5])
{
    /* Data Byte 1 : [7:4] CT3..CT0, [3] Rsvd, [2:0] CC2..CC0 */
    p[0] = 0;
    p[0] |= (uint8_t)((audio->CodingType   & 0xF) << 4);
    p[0] |= (uint8_t)( audio->ChannelCount & 0x7);

    /* Data Byte 2 : [7:5] Rsvd, [4:2] SF2..SF0, [1:0] SS1..SS0 */
    p[1] = 0;
    p[1] |= (uint8_t)((audio->SampleFrequency & 0x7) << 2);
    p[1] |= (uint8_t)( audio->SampleSize      & 0x3);

    /* Data Byte 3 : Format (depends on Coding Type) */
    p[2] = audio->Format;

    /* Data Byte 4 : CA7..CA0 */
    p[3] = audio->ChannelAllocation;

    /* Data Byte 5 : [7] DM_INH, [6:3] LSV3..LSV0, [2] Rsvd, [1:0] LFEPBL1..0 */
    p[4] = 0;
    p[4] |= (uint8_t)((audio->DownMix_Inhibit    & 0x1) << 7);
    p[4] |= (uint8_t)((audio->LevelShiftValue    & 0xF) << 3);
    p[4] |= (uint8_t)( audio->LFE_PlaybackLevel  & 0x3);
}

void hdmitx_audio_info_write_payload(const uint8_t p[5])
{
    uint32_t r1, r2;

    r1 =  ((uint32_t)p[0])
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);

    r2 =  ((uint32_t)p[4]);

    axi4litewrite(HDMITX_AUDIO_INFO_REG1, r1);
    axi4litewrite(HDMITX_AUDIO_INFO_REG2, r2);
}

/**
 * Writes a custom TX AUX packet. hb[0..2] = HB0..HB2, pb[0..26] = PB1..PB27 (checksum is
 * generated in HW).
 */
void hdmitx_aux_write_packet(const uint8_t hb[3], const uint8_t pb[27])
{
    uint8_t  buf[28] = {0};
    uint32_t addr = HDMITX_AUX_PKT_REG2;
    int      i;

    for (i = 0; i < 27; i++)
        buf[i] = pb[i];

    /* Payload first ... */
    for (i = 0; i < 7; i++)
    {
        uint32_t r = ((uint32_t)buf[4*i])            |
                     ((uint32_t)buf[4*i + 1] << 8)   |
                     ((uint32_t)buf[4*i + 2] << 16)  |
                     ((uint32_t)buf[4*i + 3] << 24);
        axi4litewrite(addr, r);
        addr += 4;
    }
    /* ... header last, so HB0 only becomes valid once the payload is in place */
    axi4litewrite(HDMITX_AUX_PKT_REG1,
                  ((uint32_t)hb[2] << 24) | ((uint32_t)hb[1] << 16) | ((uint32_t)hb[0] << 8));
}

/**
 * Disables the custom TX AUX packet (HB0 = 0x00: Null packet, no replacement).
 */
void hdmitx_aux_disable(void)
{
    axi4litewrite(HDMITX_AUX_PKT_REG1, 0);
}
