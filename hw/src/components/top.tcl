# Creating SmartDesign "top"
set sd_name {top}
create_smartdesign -sd_name ${sd_name}

# Disable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 0

# Create top level Scalar Ports
sd_create_scalar_port -sd_name ${sd_name} -port_name {HPD_I_TX} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HPD_RX_5V_N} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_RXD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_RXD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_N_CABLE_CLK} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_P_CABLE_CLK} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RESET_SW} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SCL_RX_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TCK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TDI} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TMS} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TRSTB} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {UART_RX_I} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RX_HPD_N_O} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE0_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE1_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE2_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_TXD_N} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {LANE3_TXD_P} -port_direction {OUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TDO} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {UART_TX_O} -port_direction {OUT}

sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_SCL} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_SDA} -port_direction {INOUT} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {SDA_RX_O} -port_direction {INOUT} -port_is_pad {1}

# Create top level Bus Ports
sd_create_bus_port -sd_name ${sd_name} -port_name {LED} -port_direction {OUT} -port_range {[3:0]}


# Add AND2_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND2} -instance_name {AND2_0}



# Add Clocks_and_Resets_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {Clocks_and_Resets} -instance_name {Clocks_and_Resets_0}



# Add HDMI_TOP_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {HDMI_TOP} -instance_name {HDMI_TOP_0}



# Add INV_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {INV} -instance_name {INV_0}



# Add INV_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {INV} -instance_name {INV_1}



# Add PROC_SUB_SYSTEM_0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PROC_SUB_SYSTEM} -instance_name {PROC_SUB_SYSTEM_0}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {PROC_SUB_SYSTEM_0:UART_INT} -value {GND}



# Add scalar net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:A" "Clocks_and_Resets_0:HDMI_TX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:B" "PROC_SUB_SYSTEM_0:HDMI_TX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:Y" "HDMI_TOP_0:HDMI_TX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:CLK_150MHz" "HDMI_TOP_0:REF_150M_CLK_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:CLK_50MHz" "HDMI_TOP_0:PCLK" "PROC_SUB_SYSTEM_0:PCLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:HDMI_RX_CABLE_CLK" "HDMI_TOP_0:HDMI_CABLE_CLK_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:HDMI_RX_LANE0_RX_CLK" "HDMI_TOP_0:LANE0_RX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:HDMI_RX_RESET" "HDMI_TOP_0:HDMI_RX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:HDMI_RX_RST" "HDMI_TOP_0:HDMI_RESET_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:HDMI_TX_LANE0_TX_CLK" "HDMI_TOP_0:LANE0_TX_CLK_R" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:HDMI_TX_RESET_I" "HDMI_TOP_0:HDMI_TX_RESET_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:PF_TX_PLL_REF_CLK" "HDMI_TOP_0:REF_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:REF_CLK_PAD_N" "REF_CLK_PAD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:REF_CLK_PAD_N_CABLE_CLK" "REF_CLK_PAD_N_CABLE_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:REF_CLK_PAD_P" "REF_CLK_PAD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:REF_CLK_PAD_P_CABLE_CLK" "REF_CLK_PAD_P_CABLE_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:RESET_150MHz" "HDMI_TOP_0:RESETN_150M_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:RESET_50MHz" "HDMI_TOP_0:PRESETN" "PROC_SUB_SYSTEM_0:RESETN" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:RX_VIDEO_CLK" "HDMI_TOP_0:RX_VIDEO_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:TX_PLL_LOCK" "HDMI_TOP_0:TX_PLL_LOCK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:TX_SYS_CLK" "HDMI_TOP_0:TX_SYS_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:XCVR_LANE0_RX_READY" "HDMI_TOP_0:LANE0_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:XCVR_READY" "HDMI_TOP_0:XCVR_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:XCVR_RESET" "HDMI_TOP_0:xcvr_reset" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:XCVR_STABLE" "HDMI_TOP_0:XCVR_TX_STABLE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_HPD_N_O" "INV_0:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:DATA_RATE_INT_O" "PROC_SUB_SYSTEM_0:EXT_IRQ" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:HPD_I_TX" "HPD_I_TX" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:HPD_RX_I" "INV_1:Y" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:HPD_RX_O" "INV_0:A" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE0_RXD_N" "LANE0_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE0_RXD_P" "LANE0_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE0_TXD_N" "LANE0_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE0_TXD_P" "LANE0_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE1_RXD_N" "LANE1_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE1_RXD_P" "LANE1_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE1_TXD_N" "LANE1_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE1_TXD_P" "LANE1_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE2_RXD_N" "LANE2_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE2_RXD_P" "LANE2_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE2_TXD_N" "LANE2_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE2_TXD_P" "LANE2_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE3_RXD_N" "LANE3_RXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE3_RXD_P" "LANE3_RXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE3_TXD_N" "LANE3_TXD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:LANE3_TXD_P" "LANE3_TXD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:POL_CHANGE" "PROC_SUB_SYSTEM_0:GPIO_OUT_POL" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:RESET_SW" "RESET_SW" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:SCL_RX_I" "SCL_RX_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:SDA_RX" "SDA_RX_O" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_SCL" "PROC_SUB_SYSTEM_0:HDMI_SCL" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TX_SDA" "PROC_SUB_SYSTEM_0:HDMI_SDA" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HPD_RX_5V_N" "INV_1:A" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:TCK" "TCK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:TDI" "TDI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:TDO" "TDO" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:TMS" "TMS" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:TRSTB" "TRSTB" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:UART_RX_I" "UART_RX_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PROC_SUB_SYSTEM_0:UART_TX_O" "UART_TX_O" }

# Add bus net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"LED" "PROC_SUB_SYSTEM_0:LED" }

# Add bus interface net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:PLL0_DRI_RX_VIDEO_CLK" "HDMI_TOP_0:PLL1_NE_DRI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"Clocks_and_Resets_0:PLL0_DRI_TX_SYS_CLK" "HDMI_TOP_0:PLL0_NE_DRI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:APBS" "PROC_SUB_SYSTEM_0:APB_INITIATOR" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:AXI4Lite_Target_IF" "PROC_SUB_SYSTEM_0:AXI4mslave0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_TOP_0:AXI4Lite_Target_IF_HDMI_RX" "PROC_SUB_SYSTEM_0:AXI4mslave2" }

# Re-enable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 1
# Save the SmartDesign 
save_smartdesign -sd_name ${sd_name}
# Generate SmartDesign "top"
generate_component -component_name ${sd_name}
