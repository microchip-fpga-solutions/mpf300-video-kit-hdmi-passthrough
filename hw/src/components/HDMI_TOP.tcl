# Creating SmartDesign "HDMI_TOP"
set sd_name {HDMI_TOP}
create_smartdesign -sd_name ${sd_name}

# Disable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 0

# Create top level Scalar Ports
sd_create_scalar_port -sd_name ${sd_name} -port_name {APBS_PENABLE} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {APBS_PSEL} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {APBS_PWRITE} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_arvalid} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_awvalid} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_bready} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_rready} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_wvalid} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_arvalid} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_awvalid} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_bready} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_rready} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_wvalid} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_CABLE_CLK_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RX_RESET} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_RESET} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HPD_I_TX} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HPD_RX_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PCLK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_NE_DRI_INTERRUPT} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL1_NE_DRI_INTERRUPT} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {POL_CHANGE} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PRESETN} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_150M_CLK_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RESETN_150M_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RESET_SW} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RX_VIDEO_CLK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SCL_RX_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TX_SYS_CLK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {xcvr_reset} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {APBS_PREADY} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {APBS_PSLVERR} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_arready} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_awready} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_bvalid} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_rvalid} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_wready} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_arready} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_awready} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_bvalid} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_rvalid} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_wready} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {DATA_RATE_INT_O} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RESET_O} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_RESET_O} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HPD_RX_O} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_RX_CLK_R} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_RX_READY} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_TX_CLK_R} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_SW_DRI_DRI_ARST_N} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_SW_DRI_DRI_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TX_PLL_LOCK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {XCVR_RX_READY} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {XCVR_TX_STABLE} -port_direction {OUT}

sd_create_scalar_port -sd_name ${sd_name} -port_name {SDA_RX} -port_direction {INOUT} -port_is_pad {1}

# Create top level Bus Ports
sd_create_bus_port -sd_name ${sd_name} -port_name {APBS_PADDR} -port_direction {IN} -port_range {[28:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {APBS_PWDATA} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_araddr} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_awaddr} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_wdata} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_araddr} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_awaddr} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_wdata} -port_direction {IN} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_NE_DRI_RDATA} -port_direction {IN} -port_range {[32:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL1_NE_DRI_RDATA} -port_direction {IN} -port_range {[32:0]}

sd_create_bus_port -sd_name ${sd_name} -port_name {APBS_PRDATA} -port_direction {OUT} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_bresp} -port_direction {OUT} -port_range {[1:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_rdata} -port_direction {OUT} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX_rresp} -port_direction {OUT} -port_range {[1:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_bresp} -port_direction {OUT} -port_range {[1:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_rdata} -port_direction {OUT} -port_range {[31:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_rresp} -port_direction {OUT} -port_range {[1:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_NE_DRI_CTRL} -port_direction {OUT} -port_range {[10:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_SW_DRI_DRI_WDATA} -port_direction {OUT} -port_range {[32:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL1_NE_DRI_CTRL} -port_direction {OUT} -port_range {[10:0]}


# Create top level Bus interface Ports
sd_create_bif_port -sd_name ${sd_name} -port_name {PLL0_NE_DRI} -port_bif_vlnv {Actel:busdef.dri:PF_DRI:1.0} -port_bif_role {mirroredSlave} -port_bif_mapping {\
"DRI_CLK:PLL0_SW_DRI_DRI_CLK" \
"DRI_ARST_N:PLL0_SW_DRI_DRI_ARST_N" \
"DRI_CTRL:PLL0_NE_DRI_CTRL" \
"DRI_RDATA:PLL0_NE_DRI_RDATA" \
"DRI_WDATA:PLL0_SW_DRI_DRI_WDATA" \
"DRI_INTERRUPT:PLL0_NE_DRI_INTERRUPT" } 

sd_create_bif_port -sd_name ${sd_name} -port_name {PLL1_NE_DRI} -port_bif_vlnv {Actel:busdef.dri:PF_DRI:1.0} -port_bif_role {mirroredSlave} -port_bif_mapping {\
"DRI_CLK:PLL0_SW_DRI_DRI_CLK" \
"DRI_ARST_N:PLL0_SW_DRI_DRI_ARST_N" \
"DRI_CTRL:PLL1_NE_DRI_CTRL" \
"DRI_RDATA:PLL1_NE_DRI_RDATA" \
"DRI_WDATA:PLL0_SW_DRI_DRI_WDATA" \
"DRI_INTERRUPT:PLL1_NE_DRI_INTERRUPT" } 

sd_create_bif_port -sd_name ${sd_name} -port_name {APBS} -port_bif_vlnv {AMBA:AMBA2:APB:r0p0} -port_bif_role {mirroredMaster} -port_bif_mapping {\
"PADDR:APBS_PADDR" \
"PSELx:APBS_PSEL" \
"PENABLE:APBS_PENABLE" \
"PWRITE:APBS_PWRITE" \
"PRDATA:APBS_PRDATA" \
"PWDATA:APBS_PWDATA" \
"PREADY:APBS_PREADY" \
"PSLVERR:APBS_PSLVERR" } 

sd_create_bif_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF} -port_bif_vlnv {AMBA:AMBA4:AXI4:r0p0_0} -port_bif_role {slave} -port_bif_mapping {\
"AWADDR:AXI4Lite_Target_IF_awaddr" \
"AWVALID:AXI4Lite_Target_IF_awvalid" \
"AWREADY:AXI4Lite_Target_IF_awready" \
"WDATA:AXI4Lite_Target_IF_wdata" \
"WVALID:AXI4Lite_Target_IF_wvalid" \
"WREADY:AXI4Lite_Target_IF_wready" \
"BRESP:AXI4Lite_Target_IF_bresp" \
"BVALID:AXI4Lite_Target_IF_bvalid" \
"BREADY:AXI4Lite_Target_IF_bready" \
"ARADDR:AXI4Lite_Target_IF_araddr" \
"ARVALID:AXI4Lite_Target_IF_arvalid" \
"ARREADY:AXI4Lite_Target_IF_arready" \
"RDATA:AXI4Lite_Target_IF_rdata" \
"RRESP:AXI4Lite_Target_IF_rresp" \
"RVALID:AXI4Lite_Target_IF_rvalid" \
"RREADY:AXI4Lite_Target_IF_rready" } 

sd_create_bif_port -sd_name ${sd_name} -port_name {AXI4Lite_Target_IF_HDMI_RX} -port_bif_vlnv {AMBA:AMBA4:AXI4:r0p0_0} -port_bif_role {slave} -port_bif_mapping {\
"AWADDR:AXI4Lite_Target_IF_HDMI_RX_awaddr" \
"AWVALID:AXI4Lite_Target_IF_HDMI_RX_awvalid" \
"AWREADY:AXI4Lite_Target_IF_HDMI_RX_awready" \
"WDATA:AXI4Lite_Target_IF_HDMI_RX_wdata" \
"WVALID:AXI4Lite_Target_IF_HDMI_RX_wvalid" \
"WREADY:AXI4Lite_Target_IF_HDMI_RX_wready" \
"BRESP:AXI4Lite_Target_IF_HDMI_RX_bresp" \
"BVALID:AXI4Lite_Target_IF_HDMI_RX_bvalid" \
"BREADY:AXI4Lite_Target_IF_HDMI_RX_bready" \
"ARADDR:AXI4Lite_Target_IF_HDMI_RX_araddr" \
"ARVALID:AXI4Lite_Target_IF_HDMI_RX_arvalid" \
"ARREADY:AXI4Lite_Target_IF_HDMI_RX_arready" \
"RDATA:AXI4Lite_Target_IF_HDMI_RX_rdata" \
"RRESP:AXI4Lite_Target_IF_HDMI_RX_rresp" \
"RVALID:AXI4Lite_Target_IF_HDMI_RX_rvalid" \
"RREADY:AXI4Lite_Target_IF_HDMI_RX_rready" } 

# Add AND2_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND2} -instance_name {AND2_0}



# Add AND2_2 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND2} -instance_name {AND2_2}



# Add AND3_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND3} -instance_name {AND3_0}



# Add AND3_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND3} -instance_name {AND3_1}



# Add BIBUF_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {BIBUF} -instance_name {BIBUF_0}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {BIBUF_0:D} -value {GND}



# Add COREFIFO_C0_Video instance
sd_instantiate_component -sd_name ${sd_name} -component_name {COREFIFO_C0} -instance_name {COREFIFO_C0_Video}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:DATA} -pin_slices {[191:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:DATA} -pin_slices {[195:192]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:DATA} -pin_slices {[199:196]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:DATA} -pin_slices {[203:200]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[191:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[192:192]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[193:193]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[194:194]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[195:195]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[196:196]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[197:197]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[198:198]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[199:199]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[200:200]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[201:201]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[202:202]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C0_Video:Q} -pin_slices {[203:203]}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {COREFIFO_C0_Video:FULL}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {COREFIFO_C0_Video:EMPTY}



# Add COREFIFO_C1_Audio instance
sd_instantiate_component -sd_name ${sd_name} -component_name {COREFIFO_C1} -instance_name {COREFIFO_C1_Audio}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C1_Audio:DATA} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C1_Audio:DATA} -pin_slices {[28:5]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C1_Audio:DATA} -pin_slices {[4:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C1_Audio:Q} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C1_Audio:Q} -pin_slices {[28:5]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {COREFIFO_C1_Audio:Q} -pin_slices {[4:1]}



# Add HDMI_RX_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {HDMI_RX_C0} -instance_name {HDMI_RX_0}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:V_SYNC_STROBE_O} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:V_SYNC_STROBE_O} -pin_slices {[1:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:V_SYNC_STROBE_O} -pin_slices {[2:2]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:V_SYNC_STROBE_O} -pin_slices {[3:3]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:H_SYNC_STROBE_O} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:H_SYNC_STROBE_O} -pin_slices {[1:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:H_SYNC_STROBE_O} -pin_slices {[2:2]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:H_SYNC_STROBE_O} -pin_slices {[3:3]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:VIDEO_VALID_STROBE_O} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:VIDEO_VALID_STROBE_O} -pin_slices {[1:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:VIDEO_VALID_STROBE_O} -pin_slices {[2:2]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_RX_0:VIDEO_VALID_STROBE_O} -pin_slices {[3:3]}
sd_show_bif_pins -sd_name ${sd_name} -bif_pin_name {HDMI_RX_0:AXI4Stream_Initiator_IF_Audio} -pin_names {HDMI_RX_0:AUDIO_TVALID_O}
sd_show_bif_pins -sd_name ${sd_name} -bif_pin_name {HDMI_RX_0:AXI4Stream_Initiator_IF_Audio} -pin_names {HDMI_RX_0:AUDIO_TDATA_O}
sd_show_bif_pins -sd_name ${sd_name} -bif_pin_name {HDMI_RX_0:AXI4Stream_Initiator_IF_Audio} -pin_names {HDMI_RX_0:AUDIO_TID_O}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {HDMI_RX_0:V_SYNC_O}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {HDMI_RX_0:H_SYNC_O}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {HDMI_RX_0:VIDEO_DATA_VALID_O}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {HDMI_RX_0:AUDIO_TREADY_I} -value {GND}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {HDMI_RX_0:DATA_RATE_O}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {HDMI_RX_0:DEBUG_BUS_O}



# Add HDMI_TX_C0_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {HDMI_TX_C0} -instance_name {HDMI_TX_C0_0}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I} -pin_slices {[1:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I} -pin_slices {[2:2]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I} -pin_slices {[3:3]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:V_SYNC_STROBE_I} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:V_SYNC_STROBE_I} -pin_slices {[1:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:V_SYNC_STROBE_I} -pin_slices {[2:2]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:V_SYNC_STROBE_I} -pin_slices {[3:3]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:H_SYNC_STROBE_I} -pin_slices {[0:0]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:H_SYNC_STROBE_I} -pin_slices {[1:1]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:H_SYNC_STROBE_I} -pin_slices {[2:2]}
sd_create_pin_slices -sd_name ${sd_name} -pin_name {HDMI_TX_C0_0:H_SYNC_STROBE_I} -pin_slices {[3:3]}
sd_show_bif_pins -sd_name ${sd_name} -bif_pin_name {HDMI_TX_C0_0:AXI4Stream_Target_IF_AUDIO} -pin_names {HDMI_TX_C0_0:AUDIO_TVALID_I}
sd_show_bif_pins -sd_name ${sd_name} -bif_pin_name {HDMI_TX_C0_0:AXI4Stream_Target_IF_AUDIO} -pin_names {HDMI_TX_C0_0:AUDIO_TDATA_I}
sd_show_bif_pins -sd_name ${sd_name} -bif_pin_name {HDMI_TX_C0_0:AXI4Stream_Target_IF_AUDIO} -pin_names {HDMI_TX_C0_0:AUDIO_TID}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {HDMI_TX_C0_0:AUDIO_RATE} -value {001}



# Add OR4_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {OR4} -instance_name {OR4_0}



# Add OR4_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {OR4} -instance_name {OR4_1}



# Add OR4_2 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {OR4} -instance_name {OR4_2}



# Add PF_DRI_C0_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_DRI_C0} -instance_name {PF_DRI_C0_0}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_DRI_C0_0:PINTERRUPT}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_DRI_C0_0:PTIMEOUT}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_DRI_C0_0:BUSERROR}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {PF_DRI_C0_0:PSTRB} -value {VCC}



# Add PF_TX_PLL_C0_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_TX_PLL_C0} -instance_name {PF_TX_PLL_C0_0}



# Add PF_XCVR_ERM_C0_rx instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_XCVR_ERM_C0} -instance_name {PF_XCVR_ERM_C0_rx}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE0_RX_IDLE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE0_RX_BYPASS_DATA}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE1_JA_CLK}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE1_RX_IDLE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE1_RX_BYPASS_DATA}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE2_JA_CLK}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE2_RX_IDLE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE2_RX_BYPASS_DATA}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_TX_CLK_R}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_CLK_R}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_JA_CLK}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_SLIP} -value {GND}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_IDLE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_READY}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_VAL}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_TX_CLK_STABLE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_BYPASS_DATA}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_XCVR_ERM_C0_rx:LANE3_RX_DATA}



# Add XOR2_HSYNC_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_HSYNC_0}



# Add XOR2_HSYNC_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_HSYNC_1}



# Add XOR2_HSYNC_2 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_HSYNC_2}



# Add XOR2_HSYNC_3 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_HSYNC_3}



# Add XOR2_VSYNC_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_VSYNC_0}



# Add XOR2_VSYNC_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_VSYNC_1}



# Add XOR2_VSYNC_2 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_VSYNC_2}



# Add XOR2_VSYNC_3 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {XOR2} -instance_name {XOR2_VSYNC_3}



# Add scalar net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:A" "HDMI_RX_0:HDMI_RX_READY_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:B" "AND3_0:Y" "XCVR_TX_STABLE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:Y" "COREFIFO_C0_Video:RE" "COREFIFO_C0_Video:WE" "COREFIFO_C1_Audio:RE" "COREFIFO_C1_Audio:WE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_2:A" "HDMI_TX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_2:B" "RESET_SW" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_2:Y" "HDMI_TX_C0_0:RESET_N_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_0:A" "HDMI_TX_C0_0:B_CLK_LOCK" "PF_XCVR_ERM_C0_rx:LANE0_TX_CLK_STABLE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_0:B" "HDMI_TX_C0_0:G_CLK_LOCK" "PF_XCVR_ERM_C0_rx:LANE1_TX_CLK_STABLE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_0:C" "HDMI_TX_C0_0:R_CLK_LOCK" "PF_XCVR_ERM_C0_rx:LANE2_TX_CLK_STABLE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_1:A" "LANE0_RX_READY" "PF_XCVR_ERM_C0_rx:LANE0_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_1:B" "PF_XCVR_ERM_C0_rx:LANE1_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_1:C" "PF_XCVR_ERM_C0_rx:LANE2_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND3_1:Y" "XCVR_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:E" "HDMI_RX_0:SDA_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:PAD" "SDA_RX" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"BIBUF_0:Y" "HDMI_RX_0:SDA_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[192:192]" "HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I[0:0]" "OR4_0:D" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[193:193]" "HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I[1:1]" "OR4_0:C" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[194:194]" "HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I[2:2]" "OR4_0:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[195:195]" "HDMI_TX_C0_0:VIDEO_DATA_VALID_STROBE_I[3:3]" "OR4_0:A" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[196:196]" "XOR2_HSYNC_0:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[197:197]" "XOR2_HSYNC_1:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[198:198]" "XOR2_HSYNC_2:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[199:199]" "XOR2_HSYNC_3:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[200:200]" "XOR2_VSYNC_0:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[201:201]" "XOR2_VSYNC_1:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[202:202]" "XOR2_VSYNC_2:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[203:203]" "XOR2_VSYNC_3:B" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:RCLOCK" "HDMI_TX_C0_0:SYS_CLK_I" "TX_SYS_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:RRESET_N" "COREFIFO_C0_Video:WRESET_N" "COREFIFO_C1_Audio:RRESET_N" "COREFIFO_C1_Audio:WRESET_N" "HDMI_TX_C0_0:HDMI_TX_RESET_O" "HDMI_TX_RESET_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:WCLOCK" "HDMI_RX_0:VIDEO_SYS_CLK_I" "RX_VIDEO_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:DATA[0:0]" "HDMI_RX_0:AUDIO_TVALID_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:Q[0:0]" "HDMI_TX_C0_0:AUDIO_TVALID_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:RCLOCK" "HDMI_TX_C0_0:AUD_CLK_I" "HDMI_TX_C0_0:B_CLK_I" "LANE0_TX_CLK_R" "PF_XCVR_ERM_C0_rx:LANE0_TX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:WCLOCK" "HDMI_RX_0:B_RX_CLK_I" "LANE0_RX_CLK_R" "PF_XCVR_ERM_C0_rx:LANE0_RX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"DATA_RATE_INT_O" "HDMI_RX_0:DATA_RATE_INT_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_CABLE_CLK_I" "HDMI_RX_0:HDMI_CABLE_CLK_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RESET_O" "HDMI_RX_0:HDMI_RESET_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:ACLK_I" "HDMI_TX_C0_0:ACLK_I" "PCLK" "PF_DRI_C0_0:PCLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:ACR_VALID_O" "HDMI_TX_C0_0:ACR_VALID_IN" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:ARESETN_I" "HDMI_TX_C0_0:ARESETN_I" "PF_DRI_C0_0:PRESETN" "PRESETN" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:BIT_SLIP_B_O" "PF_XCVR_ERM_C0_rx:LANE0_RX_SLIP" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:BIT_SLIP_G_O" "PF_XCVR_ERM_C0_rx:LANE1_RX_SLIP" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:BIT_SLIP_R_O" "PF_XCVR_ERM_C0_rx:LANE2_RX_SLIP" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:B_RX_VALID_I" "PF_XCVR_ERM_C0_rx:LANE0_RX_VAL" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:G_RX_CLK_I" "PF_XCVR_ERM_C0_rx:LANE1_RX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:G_RX_VALID_I" "PF_XCVR_ERM_C0_rx:LANE1_RX_VAL" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:HBR_EN_O" "HDMI_TX_C0_0:HBR_EN_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:HPD_I" "HPD_RX_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:HPD_O" "HPD_RX_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:REF_150M_CLK_I" "REF_150M_CLK_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:RESETN_150M_I" "RESETN_150M_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:RESET_N_I" "HDMI_RX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:R_RX_CLK_I" "PF_XCVR_ERM_C0_rx:LANE2_RX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:R_RX_VALID_I" "PF_XCVR_ERM_C0_rx:LANE2_RX_VAL" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:SCL_I" "SCL_RX_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:G_CLK_I" "PF_XCVR_ERM_C0_rx:LANE1_TX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:HPD_I" "HPD_I_TX" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:H_SYNC_I" "OR4_1:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:H_SYNC_STROBE_I[0:0]" "OR4_1:D" "XOR2_HSYNC_0:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:H_SYNC_STROBE_I[1:1]" "OR4_1:C" "XOR2_HSYNC_1:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:H_SYNC_STROBE_I[2:2]" "OR4_1:B" "XOR2_HSYNC_2:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:H_SYNC_STROBE_I[3:3]" "OR4_1:A" "XOR2_HSYNC_3:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:R_CLK_I" "PF_XCVR_ERM_C0_rx:LANE2_TX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:VIDEO_DATA_VALID_I" "OR4_0:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:V_SYNC_I" "OR4_2:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:V_SYNC_STROBE_I[0:0]" "OR4_2:D" "XOR2_VSYNC_0:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:V_SYNC_STROBE_I[1:1]" "OR4_2:C" "XOR2_VSYNC_1:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:V_SYNC_STROBE_I[2:2]" "OR4_2:B" "XOR2_VSYNC_2:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:V_SYNC_STROBE_I[3:3]" "OR4_2:A" "XOR2_VSYNC_3:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE0_RXD_N" "PF_XCVR_ERM_C0_rx:LANE0_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE0_RXD_P" "PF_XCVR_ERM_C0_rx:LANE0_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE0_TXD_N" "PF_XCVR_ERM_C0_rx:LANE0_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE0_TXD_P" "PF_XCVR_ERM_C0_rx:LANE0_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE1_RXD_N" "PF_XCVR_ERM_C0_rx:LANE1_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE1_RXD_P" "PF_XCVR_ERM_C0_rx:LANE1_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE1_TXD_N" "PF_XCVR_ERM_C0_rx:LANE1_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE1_TXD_P" "PF_XCVR_ERM_C0_rx:LANE1_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE2_RXD_N" "PF_XCVR_ERM_C0_rx:LANE2_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE2_RXD_P" "PF_XCVR_ERM_C0_rx:LANE2_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE2_TXD_N" "PF_XCVR_ERM_C0_rx:LANE2_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE2_TXD_P" "PF_XCVR_ERM_C0_rx:LANE2_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE3_RXD_N" "PF_XCVR_ERM_C0_rx:LANE3_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE3_RXD_P" "PF_XCVR_ERM_C0_rx:LANE3_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE3_TXD_N" "PF_XCVR_ERM_C0_rx:LANE3_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"LANE3_TXD_P" "PF_XCVR_ERM_C0_rx:LANE3_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_TX_PLL_C0_0:JA_REF_CLK" "PF_XCVR_ERM_C0_rx:LANE0_JA_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_TX_PLL_C0_0:PLL_LOCK" "TX_PLL_LOCK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_TX_PLL_C0_0:REF_CLK" "PF_XCVR_ERM_C0_rx:LANE0_CDR_REF_CLK_0" "PF_XCVR_ERM_C0_rx:LANE1_CDR_REF_CLK_0" "PF_XCVR_ERM_C0_rx:LANE2_CDR_REF_CLK_0" "PF_XCVR_ERM_C0_rx:LANE3_CDR_REF_CLK_0" "REF_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_XCVR_ERM_C0_rx:LANE0_PCS_ARST_N" "PF_XCVR_ERM_C0_rx:LANE0_PMA_ARST_N" "PF_XCVR_ERM_C0_rx:LANE1_PCS_ARST_N" "PF_XCVR_ERM_C0_rx:LANE1_PMA_ARST_N" "PF_XCVR_ERM_C0_rx:LANE2_PCS_ARST_N" "PF_XCVR_ERM_C0_rx:LANE2_PMA_ARST_N" "PF_XCVR_ERM_C0_rx:LANE3_PCS_ARST_N" "PF_XCVR_ERM_C0_rx:LANE3_PMA_ARST_N" "xcvr_reset" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"POL_CHANGE" "XOR2_HSYNC_0:A" "XOR2_HSYNC_1:A" "XOR2_HSYNC_2:A" "XOR2_HSYNC_3:A" "XOR2_VSYNC_0:A" "XOR2_VSYNC_1:A" "XOR2_VSYNC_2:A" "XOR2_VSYNC_3:A" }

# Add bus net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:DATA[191:0]" "HDMI_RX_0:PIXEL_DATA_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:DATA[195:192]" "HDMI_RX_0:VIDEO_VALID_STROBE_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:DATA[199:196]" "HDMI_RX_0:H_SYNC_STROBE_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:DATA[203:200]" "HDMI_RX_0:V_SYNC_STROBE_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C0_Video:Q[191:0]" "HDMI_TX_C0_0:PIXEL_DATA_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:DATA[28:5]" "HDMI_RX_0:AUDIO_TDATA_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:DATA[4:1]" "HDMI_RX_0:AUDIO_TID_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:Q[28:5]" "HDMI_TX_C0_0:AUDIO_TDATA_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"COREFIFO_C1_Audio:Q[4:1]" "HDMI_TX_C0_0:AUDIO_TID" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:ACR_CTS_O" "HDMI_TX_C0_0:ACR_CTS" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:ACR_N_O" "HDMI_TX_C0_0:ACR_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:COLOR_FORMAT_O" "HDMI_TX_C0_0:COLOR_FORMAT_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:DATA_B_I" "PF_XCVR_ERM_C0_rx:LANE0_RX_DATA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:DATA_G_I" "PF_XCVR_ERM_C0_rx:LANE1_RX_DATA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:DATA_R_I" "PF_XCVR_ERM_C0_rx:LANE2_RX_DATA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_0:VIC_O" "HDMI_TX_C0_0:VIC_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:TMDS_B_O" "PF_XCVR_ERM_C0_rx:LANE0_TX_DATA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:TMDS_G_O" "PF_XCVR_ERM_C0_rx:LANE1_TX_DATA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:TMDS_R_O" "PF_XCVR_ERM_C0_rx:LANE2_TX_DATA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_C0_0:XCVR_LANE_0_DATA_O" "PF_XCVR_ERM_C0_rx:LANE3_TX_DATA" }

# Add bus interface net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"APBS" "PF_DRI_C0_0:APBS" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AXI4Lite_Target_IF" "HDMI_TX_C0_0:AXI4Lite_Target_IF" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AXI4Lite_Target_IF_HDMI_RX" "HDMI_RX_0:AXI4Lite_Target_IF_HDMI_RX" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:PLL0_NE_DRI" "PLL0_NE_DRI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:PLL1_NE_DRI" "PLL1_NE_DRI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:Q2_LANE0_DRI" "PF_XCVR_ERM_C0_rx:LANE0_DRI_SLAVE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:Q2_LANE1_DRI" "PF_XCVR_ERM_C0_rx:LANE1_DRI_SLAVE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:Q2_LANE2_DRI" "PF_XCVR_ERM_C0_rx:LANE2_DRI_SLAVE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:Q2_LANE3_DRI" "PF_XCVR_ERM_C0_rx:LANE3_DRI_SLAVE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_DRI_C0_0:Q2_TXPLL_SSC_DRI" "PF_TX_PLL_C0_0:TxPLL_DRI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_TX_PLL_C0_0:CLKS_TO_XCVR" "PF_XCVR_ERM_C0_rx:CLKS_FROM_TXPLL_0" }

# Re-enable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 1
# Save the SmartDesign 
save_smartdesign -sd_name ${sd_name}
# Generate SmartDesign "HDMI_TOP"
generate_component -component_name ${sd_name}
