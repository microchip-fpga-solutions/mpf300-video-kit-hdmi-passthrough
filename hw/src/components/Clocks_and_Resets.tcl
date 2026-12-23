# Creating SmartDesign "Clocks_and_Resets"
set sd_name {Clocks_and_Resets}
create_smartdesign -sd_name ${sd_name}

# Disable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 0

# Create top level Scalar Ports
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RX_LANE0_RX_CLK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RX_RST} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_LANE0_TX_CLK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_RESET_I} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK_DRI_ARST_N_0} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK_DRI_CLK_0} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK_DRI_ARST_N_0} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK_DRI_CLK_0} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_N_CABLE_CLK} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_N} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_P_CABLE_CLK} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {REF_CLK_PAD_P} -port_direction {IN} -port_is_pad {1}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TX_PLL_LOCK} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {XCVR_LANE0_RX_READY} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {XCVR_READY} -port_direction {IN}
sd_create_scalar_port -sd_name ${sd_name} -port_name {XCVR_STABLE} -port_direction {IN}

sd_create_scalar_port -sd_name ${sd_name} -port_name {CLK_150MHz} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {CLK_50MHz} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RX_CABLE_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_RX_RESET} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {HDMI_TX_RESET} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PF_TX_PLL_REF_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK_DRI_INTERRUPT_0} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK_DRI_INTERRUPT_0} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RESET_150MHz} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RESET_50MHz} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {RX_VIDEO_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {TX_SYS_CLK} -port_direction {OUT}
sd_create_scalar_port -sd_name ${sd_name} -port_name {XCVR_RESET} -port_direction {OUT}


# Create top level Bus Ports
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK_DRI_CTRL_0} -port_direction {IN} -port_range {[10:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK_DRI_WDATA_0} -port_direction {IN} -port_range {[32:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK_DRI_CTRL_0} -port_direction {IN} -port_range {[10:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK_DRI_WDATA_0} -port_direction {IN} -port_range {[32:0]}

sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK_DRI_RDATA_0} -port_direction {OUT} -port_range {[32:0]}
sd_create_bus_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK_DRI_RDATA_0} -port_direction {OUT} -port_range {[32:0]}


# Create top level Bus interface Ports
sd_create_bif_port -sd_name ${sd_name} -port_name {PLL0_DRI_RX_VIDEO_CLK} -port_bif_vlnv {Actel:busdef.dri:PF_DRI:1.0} -port_bif_role {slave} -port_bif_mapping {\
"DRI_CLK:PLL0_DRI_RX_VIDEO_CLK_DRI_CLK_0" \
"DRI_ARST_N:PLL0_DRI_RX_VIDEO_CLK_DRI_ARST_N_0" \
"DRI_CTRL:PLL0_DRI_RX_VIDEO_CLK_DRI_CTRL_0" \
"DRI_RDATA:PLL0_DRI_RX_VIDEO_CLK_DRI_RDATA_0" \
"DRI_WDATA:PLL0_DRI_RX_VIDEO_CLK_DRI_WDATA_0" \
"DRI_INTERRUPT:PLL0_DRI_RX_VIDEO_CLK_DRI_INTERRUPT_0" } 

sd_create_bif_port -sd_name ${sd_name} -port_name {PLL0_DRI_TX_SYS_CLK} -port_bif_vlnv {Actel:busdef.dri:PF_DRI:1.0} -port_bif_role {slave} -port_bif_mapping {\
"DRI_CLK:PLL0_DRI_TX_SYS_CLK_DRI_CLK_0" \
"DRI_ARST_N:PLL0_DRI_TX_SYS_CLK_DRI_ARST_N_0" \
"DRI_CTRL:PLL0_DRI_TX_SYS_CLK_DRI_CTRL_0" \
"DRI_RDATA:PLL0_DRI_TX_SYS_CLK_DRI_RDATA_0" \
"DRI_WDATA:PLL0_DRI_TX_SYS_CLK_DRI_WDATA_0" \
"DRI_INTERRUPT:PLL0_DRI_TX_SYS_CLK_DRI_INTERRUPT_0" } 

# Add AND2_0 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND2} -instance_name {AND2_0}



# Add AND2_1 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND2} -instance_name {AND2_1}



# Add AND2_2 instance
sd_instantiate_macro -sd_name ${sd_name} -macro_name {AND2} -instance_name {AND2_2}



# Add CLK_IN_148P5MHz_OUT_150MHz_50MHz instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_CCC_C2_rx} -instance_name {CLK_IN_148P5MHz_OUT_150MHz_50MHz}



# Add CORERESET_PF_50MHz instance
sd_instantiate_component -sd_name ${sd_name} -component_name {CORERESET_PF_C1} -instance_name {CORERESET_PF_50MHz}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_50MHz:EXT_RST_N} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_50MHz:BANK_x_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_50MHz:BANK_y_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_50MHz:SS_BUSY} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_50MHz:FF_US_RESTORE} -value {GND}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {CORERESET_PF_50MHz:PLL_POWERDOWN_B}



# Add CORERESET_PF_150MHz instance
sd_instantiate_component -sd_name ${sd_name} -component_name {CORERESET_PF_C3} -instance_name {CORERESET_PF_150MHz}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_150MHz:EXT_RST_N} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_150MHz:BANK_x_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_150MHz:BANK_y_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_150MHz:SS_BUSY} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_150MHz:FF_US_RESTORE} -value {GND}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {CORERESET_PF_150MHz:PLL_POWERDOWN_B}



# Add CORERESET_PF_HDMI_RX instance
sd_instantiate_component -sd_name ${sd_name} -component_name {CORERESET_PF_C0} -instance_name {CORERESET_PF_HDMI_RX}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_RX:BANK_x_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_RX:BANK_y_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_RX:SS_BUSY} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_RX:FF_US_RESTORE} -value {GND}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_RX:PLL_POWERDOWN_B}



# Add CORERESET_PF_HDMI_TX instance
sd_instantiate_component -sd_name ${sd_name} -component_name {CORERESET_PF_C2} -instance_name {CORERESET_PF_HDMI_TX}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_TX:BANK_x_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_TX:BANK_y_VDDI_STATUS} -value {VCC}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_TX:SS_BUSY} -value {GND}
sd_connect_pins_to_constant -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_TX:FF_US_RESTORE} -value {GND}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {CORERESET_PF_HDMI_TX:PLL_POWERDOWN_B}



# Add PF_INIT_MONITOR instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_INIT_MONITOR_C0} -instance_name {PF_INIT_MONITOR}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:PCIE_INIT_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:USRAM_INIT_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:SRAM_INIT_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:USRAM_INIT_FROM_SNVM_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:USRAM_INIT_FROM_UPROM_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:USRAM_INIT_FROM_SPI_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:SRAM_INIT_FROM_SNVM_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:SRAM_INIT_FROM_UPROM_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:SRAM_INIT_FROM_SPI_DONE}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {PF_INIT_MONITOR:AUTOCALIB_DONE}



# Add PF_XCVR_REF_CLK_C0 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_XCVR_REF_CLK_C0_rx} -instance_name {PF_XCVR_REF_CLK_C0}



# Add PF_XCVR_REF_CLK_C1 instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_XCVR_REF_CLK_C1_rx} -instance_name {PF_XCVR_REF_CLK_C1}



# Add RX_DYNAMIC_VIDEO_CLK instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_CCC_C1} -instance_name {RX_DYNAMIC_VIDEO_CLK}



# Add TX_DYNAMIC_VIDEO_CLK instance
sd_instantiate_component -sd_name ${sd_name} -component_name {PF_CCC_C2} -instance_name {TX_DYNAMIC_VIDEO_CLK}
sd_mark_pins_unused -sd_name ${sd_name} -pin_names {TX_DYNAMIC_VIDEO_CLK:PLL_LOCK_0}



# Add scalar net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:A" "HDMI_RX_RST" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:B" "XCVR_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_0:Y" "CORERESET_PF_HDMI_RX:EXT_RST_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_1:A" "AND2_2:B" "TX_PLL_LOCK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_1:B" "HDMI_TX_RESET_I" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_1:Y" "CORERESET_PF_HDMI_TX:EXT_RST_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_2:A" "XCVR_STABLE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"AND2_2:Y" "CORERESET_PF_HDMI_TX:PLL_LOCK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK_150MHz" "CLK_IN_148P5MHz_OUT_150MHz_50MHz:OUT0_FABCLK_0" "CORERESET_PF_150MHz:CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK_50MHz" "CLK_IN_148P5MHz_OUT_150MHz_50MHz:OUT1_FABCLK_0" "CORERESET_PF_50MHz:CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK_IN_148P5MHz_OUT_150MHz_50MHz:PLL_LOCK_0" "CORERESET_PF_150MHz:PLL_LOCK" "CORERESET_PF_50MHz:PLL_LOCK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CLK_IN_148P5MHz_OUT_150MHz_50MHz:REF_CLK_0" "PF_XCVR_REF_CLK_C0:FAB_REF_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_150MHz:FABRIC_RESET_N" "RESET_150MHz" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_150MHz:FPGA_POR_N" "CORERESET_PF_50MHz:FPGA_POR_N" "CORERESET_PF_HDMI_RX:FPGA_POR_N" "CORERESET_PF_HDMI_TX:FPGA_POR_N" "PF_INIT_MONITOR:FABRIC_POR_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_150MHz:INIT_DONE" "CORERESET_PF_50MHz:INIT_DONE" "CORERESET_PF_HDMI_RX:INIT_DONE" "CORERESET_PF_HDMI_TX:INIT_DONE" "PF_INIT_MONITOR:DEVICE_INIT_DONE" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_50MHz:FABRIC_RESET_N" "RESET_50MHz" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_HDMI_RX:CLK" "HDMI_RX_LANE0_RX_CLK" "RX_DYNAMIC_VIDEO_CLK:REF_CLK_0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_HDMI_RX:FABRIC_RESET_N" "HDMI_RX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_HDMI_RX:PLL_LOCK" "XCVR_LANE0_RX_READY" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_HDMI_TX:CLK" "HDMI_TX_LANE0_TX_CLK" "TX_DYNAMIC_VIDEO_CLK:REF_CLK_0" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"CORERESET_PF_HDMI_TX:FABRIC_RESET_N" "HDMI_TX_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"HDMI_RX_CABLE_CLK" "PF_XCVR_REF_CLK_C1:FAB_REF_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_INIT_MONITOR:XCVR_INIT_DONE" "XCVR_RESET" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_TX_PLL_REF_CLK" "PF_XCVR_REF_CLK_C0:REF_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_XCVR_REF_CLK_C0:REF_CLK_PAD_N" "REF_CLK_PAD_N" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_XCVR_REF_CLK_C0:REF_CLK_PAD_P" "REF_CLK_PAD_P" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_XCVR_REF_CLK_C1:REF_CLK_PAD_N" "REF_CLK_PAD_N_CABLE_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PF_XCVR_REF_CLK_C1:REF_CLK_PAD_P" "REF_CLK_PAD_P_CABLE_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"RX_DYNAMIC_VIDEO_CLK:OUT0_FABCLK_0" "RX_VIDEO_CLK" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"TX_DYNAMIC_VIDEO_CLK:OUT0_FABCLK_0" "TX_SYS_CLK" }


# Add bus interface net connections
sd_connect_pins -sd_name ${sd_name} -pin_names {"PLL0_DRI_RX_VIDEO_CLK" "RX_DYNAMIC_VIDEO_CLK:PLL0_DRI" }
sd_connect_pins -sd_name ${sd_name} -pin_names {"PLL0_DRI_TX_SYS_CLK" "TX_DYNAMIC_VIDEO_CLK:PLL0_DRI" }

# Re-enable auto promotion of pins of type 'pad'
auto_promote_pad_pins -promote_all 1
# Save the SmartDesign 
save_smartdesign -sd_name ${sd_name}
# Generate SmartDesign "Clocks_and_Resets"
generate_component -component_name ${sd_name}
