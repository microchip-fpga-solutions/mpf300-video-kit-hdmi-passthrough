# Microchip Technology Inc.
# Date: 2026-Jun-22 11:52:53
# This file was generated based on the following SDC source files:
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/PF_CCC_C2_rx/PF_CCC_C2_rx_0/PF_CCC_C2_rx_PF_CCC_C2_rx_0_PF_CCC.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/PF_CCC_C1/PF_CCC_C1_0/PF_CCC_C1_PF_CCC_C1_0_PF_CCC.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/PF_CCC_C2/PF_CCC_C2_0/PF_CCC_C2_PF_CCC_C2_0_PF_CCC.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/COREFIFO_C0/COREFIFO_C0_0/COREFIFO_C0_COREFIFO_C0_0_COREFIFO.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/COREFIFO_C1/COREFIFO_C1_0/COREFIFO_C1_COREFIFO_C1_0_COREFIFO.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/PF_TX_PLL_C0/PF_TX_PLL_C0_0/PF_TX_PLL_C0_PF_TX_PLL_C0_0_PF_TX_PLL.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/PF_XCVR_ERM_C0/I_XCVR/PF_XCVR_ERM_C0_I_XCVR_PF_XCVR.sdc
#   C:/Microchip_files/Eight_bit_testing/Scripts/To_release/working_aux_420_infoframes/Design_files/mpf_an4768_v2025p1_df/component/work/COREAXI4INTERCONNECT_C0/COREAXI4INTERCONNECT_C0_0/COREAXI4INTERCONNECT_C0.sdc
# *** Any modifications to this file will be lost if derived constraints is re-run. ***
#

create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE0/TX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE0/TX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE0/RX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE0/RX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE1/TX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE1/TX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE1/RX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE1/RX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE2/TX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE2/TX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE2/RX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE2/RX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE3/TX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE3/TX_CLK_R } ]
create_clock -name {HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE3/RX_CLK_R} -period 6.73401 [ get_pins { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE3/RX_CLK_R } ]
create_generated_clock -name {Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/OUT0} -multiply_by 646464699 -divide_by 640000000 -source [ get_pins { Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/REF_CLK_0 } ] -phase 0 [ get_pins { Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/OUT0 } ]
create_generated_clock -name {Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/OUT1} -multiply_by 215488233 -divide_by 640000000 -source [ get_pins { Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/REF_CLK_0 } ] -phase 0 [ get_pins { Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/OUT1 } ]
create_generated_clock -name {Clocks_and_Resets_0/RX_DYNAMIC_VIDEO_CLK/PF_CCC_C1_0/pll_inst_0/OUT0} -divide_by 1 -source [ get_pins { Clocks_and_Resets_0/RX_DYNAMIC_VIDEO_CLK/PF_CCC_C1_0/pll_inst_0/REF_CLK_0 } ] -phase 0 [ get_pins { Clocks_and_Resets_0/RX_DYNAMIC_VIDEO_CLK/PF_CCC_C1_0/pll_inst_0/OUT0 } ]
create_generated_clock -name {Clocks_and_Resets_0/TX_DYNAMIC_VIDEO_CLK/PF_CCC_C2_0/pll_inst_0/OUT0} -divide_by 1 -source [ get_pins { Clocks_and_Resets_0/TX_DYNAMIC_VIDEO_CLK/PF_CCC_C2_0/pll_inst_0/REF_CLK_0 } ] -phase 0 [ get_pins { Clocks_and_Resets_0/TX_DYNAMIC_VIDEO_CLK/PF_CCC_C2_0/pll_inst_0/OUT0 } ]
set_false_path -to [ get_cells { HDMI_TOP_0/COREFIFO_C0_Video/COREFIFO_C0_0/genblk*.U_corefifo_async/*/shift_reg* } ]
set_false_path -to [ get_cells { HDMI_TOP_0/COREFIFO_C1_Audio/COREFIFO_C1_0/genblk*.U_corefifo_async/*/shift_reg* } ]
set_false_path -through [ get_nets { PROC_SUB_SYSTEM_0/COREAXI4INTERCONNECT_C0_0/ARESETN* } ]
