#
set_clock_groups -name {clk_grp_xcvr_tx_l0} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE0/TX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_rx_l0} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE0/RX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_tx_l1} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE1/TX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_rx_l1} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE1/RX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_tx_l2} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE2/TX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_rx_l2} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE2/RX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_tx_l3} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE3/TX_CLK_R } ]
set_clock_groups -name {clk_grp_xcvr_rx_l3} -asynchronous -group [ get_clocks { HDMI_TOP_0/PF_XCVR_ERM_C0_rx/I_XCVR/LANE3/RX_CLK_R } ]
#
set_clock_groups -name {clk_grp_pf_ccc_2} -asynchronous -group [ get_clocks { Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/OUT0 } ]
set_clock_groups -name {clk_grp_pf_ccc_2} -asynchronous -group [ get_clocks { Clocks_and_Resets_0/CLK_IN_148P5MHz_OUT_150MHz_50MHz/PF_CCC_C2_rx_0/pll_inst_0/OUT1 } ]
#
set_clock_groups -name {clk_grp_pf_ccc_3} -asynchronous -group [ get_clocks {Clocks_and_Resets_0/RX_DYNAMIC_VIDEO_CLK/PF_CCC_C1_0/pll_inst_0/OUT0 } ]
set_clock_groups -name {clk_grp_pf_ccc_4} -asynchronous -group [ get_clocks { Clocks_and_Resets_0/TX_DYNAMIC_VIDEO_CLK/PF_CCC_C2_0/pll_inst_0/OUT0 } ]
#set_clock_groups -name {clk_grp_pf_ccc_5} -asynchronous -group [ get_clocks {Clocks_and_Resets_0/XCVR_CDR_REF_CLK_148P5MHz/PF_CCC_C3_0/pll_inst_0/OUT0 } ]