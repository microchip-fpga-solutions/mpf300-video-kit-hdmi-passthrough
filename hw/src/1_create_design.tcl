file copy -force "./src/softconsole/miv-rv32i-hdmi.hex" "./$Prjname/miv-rv32i-hdmi.hex"
build_design_hierarchy

source ./src/components/COREAHBTOAPB3_C0.tcl
source ./src/components/CoreAPB3_C0.tcl
source ./src/components/COREAXI4INTERCONNECT_C0.tcl
source ./src/components/COREAXITOAHBL_C0.tcl
source ./src/components/COREFIFO_C0.tcl
source ./src/components/COREFIFO_C1.tcl
source ./src/components/CoreGPIO_C0.tcl
source ./src/components/COREI2C_C0.tcl
source ./src/components/COREJTAGDEBUG_C0.tcl
source ./src/components/CORERESET_PF_C0.tcl
source ./src/components/CORERESET_PF_C1.tcl
source ./src/components/CORERESET_PF_C2.tcl
source ./src/components/CORERESET_PF_C3.tcl
source ./src/components/CoreUARTapb_C0.tcl
source ./src/components/HDMI_RX_C0.tcl
source ./src/components/HDMI_TX_C0.tcl
source ./src/components/MIV_RV32_C0.tcl
source ./src/components/PF_CCC_C1.tcl
source ./src/components/PF_CCC_C2.tcl
source ./src/components/PF_CCC_C2_rx.tcl
source ./src/components/PF_DRI_C0.tcl
source ./src/components/PF_INIT_MONITOR_C0.tcl
source ./src/components/PF_TX_PLL_C0.tcl
source ./src/components/PF_XCVR_REF_CLK_C0_rx.tcl
source ./src/components/PF_XCVR_REF_CLK_C1_rx.tcl
source ./src/components/PF_XCVR_ERM_C0.tcl
source ./src/components/PF_SRAM_AHBL_AXI_C1.tcl
 build_design_hierarchy
source ./src/components/Clocks_and_Resets.tcl
 build_design_hierarchy
source ./src/components/HDMI_TOP.tcl
 build_design_hierarchy
source ./src/components/PROC_SUB_SYSTEM.tcl
 build_design_hierarchy
source ./src/components/top.tcl
 build_design_hierarchy
set_root -module {top::work} 
save_project
puts "Design generated successfully
"
