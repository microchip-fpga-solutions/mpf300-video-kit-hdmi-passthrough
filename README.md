# Microchip PolarFire® FPGA HDMI Passthrough Design

## Introduction

This repository contains the PolarFire Video Kit HDMI pass-through reference design. The demo design features a fully-integrated solution developed using Microchip's Libero® System-on-Chip (SoC) software that enables you to evaluate PolarFire FPGA in smart embedded vision applications and to build prototypes, quickly. The design is capable of dynamically supporting video resolutions from 480i59.94 fps to 4K@60 fps, color depths of 8, 10, 12, and 16 bits and color formats of RGB, YUV444, YUV422, and YUV420. The demo design captures the video and audio from a source using the HDMI 2.0 RX port and decodes the HDMI data as a video and audio data. The decoded data is then written to the FIFOs before looping back to an external HDMI-compliant source or a monitor using the HDMI 2.0 TX port.  

## Table of Contents

- [Introduction](#introduction)
- [Table of Contents](#table-of-contents) 
- [Features](#features)
- [Design Architecture](#design-architecture)
   - [Supported Video Resolutions](#supported-video-resolutions)
- [Demo Requirements](#demo-requirements)
- [Demo Prerequisites](#demo-prerequisites)
- [Setting Up the Demo](#setting-up-the-demo)
   - [Setting up the Hardware demo](#setting-up-the-hardware-demo-involves-the-following-steps)
- [Runnung the Demo](#running-the-demo)   
- [Functional Description](#functional-description)
   - [IP Configurations](ip-configurations)
   - [I/O Ports](#io-ports)
   - [Clocking Structure](#clocking-structure)
   - [Reset Structure](#reset-structure)
- [Resource Utilization](#resource-utilization)   
- [Appendix A: Running the Tcl Script](#appendix-a-running-the-tcl-script)
- [Appendix B: Programming with FlashPro Express](#appendix-b-programming-with-flashpro-express)
- [Appendix C: Troubleshooting Guide](#appendix-c-troubleshooting-guide)   
- [Documentation and Support](#documentation-and-support)
- [Glossary](#glossary)


## Features

- HDMI RX-to-TX passthrough with dynamically supported resolutions from 480i59.94 to 4K at 60 fps.
- Dynamic switching between RGB, YUV422, YUV444, and YUV420 formats, where supported.
- Support for 8-, 10-, 12-, and 16-bit color depths, where supported.
- Two-channel, 48 kHz audio support.
- HDR support and automatic resolution detection.

## Design Architecture

The video input is received through an HDMI compliant video source through the HDMI RX port.
The serial HDMI data is converted to parallel data by Transceiver (XCVR). XCVR is configured for four
lanes for HDMI video reception and transmission. The XCVR Lane 3 is a clock lane and remaining
three lanes 0, 1, and 2 are used as data channels. XCVR is configured with 40 bits parallel data width
to serialize four pixels per clock.
The 40 bits (4 pixels) data received at HDMI RX IP is decoded as either a video data or an auxiliary
data, and the respective valid signals and frame control signals are generated. The decoded video
data and audio data are packed and written into a FIFO. The FIFO output data is unpacked to video
and audio data, which are given as inputs to the HDMI TX IP. The HDMI TX IP encodes the data
using TMDS encoding. The encoded data is serialized by XCVR and sent to HDMI TX port. The display
connected to the HDMI TX port receives the encoded data from the HDMI TX IP, which is the same
video and audio as the HDMI RX input.

<div align="center">
<img src="Images/HDMI_Block_Diagram.png" alt="High-level HDMI passthrough block diagram" width="700">

**Figure 1. High-Level HDMI Passthrough Block Diagram**
</div>

### Supported Video Resolutions

The table summarizes the supported formats described in the application note. Formats vary by resolution and frame rate.


<div align="center">
<p><b>Table 1. Supported Video Resolutions and Formats</b></p>

| Resolution / frame rate | Supported formats and bit depths |
|-------------------------|----------------------------------|
| 2880 × 480i59.94 | 8-bit; RGB, YUV422, YUV444 |
| 2880 × 576i50 | 8-bit; RGB, YUV422, YUV444 |
| 2880 × 480p59.94 | 8-bit; RGB, YUV422, YUV444 |
| 2880 × 576p50 | 8-bit; RGB, YUV422, YUV444 |
| 720p23.98, 720p24, 720p29.97, 720p30, 720p50, 720p59.94, 720p60 | 8-bit; RGB, YUV422, YUV444 |
| 1080i50, 1080i59.94, 1080i60 | 8-, 10-, 12-, 16-bit; RGB, YUV422, YUV444 |
| 1080p23.98, 1080p24, 1080p25 | 8-bit; RGB, YUV422, YUV444 |
| 1080p29.97, 1080p30, 1080p50, 1080p59.94, 1080p60 | 8-, 10-, 12-, 16-bit; RGB, YUV422, YUV444 |
| 2160p23.98, 2160p24 | 8-bit; RGB, YUV422, YUV444 |
| 2160p25, 2160p29.97, 2160p30 | 8-, 10-, 12-, 16-bit; RGB, YUV422, YUV444 |
| 2160p50, 2160p59.94, 2160p60 | 8-bit; RGB, YUV422, YUV444; also 8-, 10-, 12-, 16-bit YUV420 |

</div>

## Demo Requirements

<div align="center">
<p><b>Table 2. Demo Requirements</b></p>

| Category | Requirement | Description |
|----------|-------------|-------------|
| Hardware | PolarFire FPGA Video Kit | [MPF300-VIDEO-KIT-NS](https://www.microchip.com/en-us/development-tool/MPF300-VIDEO-KIT-NS)  : PolarFire Video and Imaging board with MPF300T-1FCG1152E device |
| Hardware | USB Cable | USB 2.0 A male to mini-B cable used for FPGA programming and GUI connection |
| Hardware | HDMI Monitor (Full HD) | 1920 × 1080 resolution at 60 Hz, for the HDMI 1.4 TX port |
| Hardware | HDMI display | Supports 4096 × 2160 resolution at 60 Hz. |
| Hardware | Two HDMI cables | HDMI A male-to-male cables. |
| Hardware | Power adapter | 12 V, 5 A. |
| Software | Libero® SoC Design Suite | [Libero® SoC Design Suite](https://www.microchip.com/en-us/products/fpgas-and-plds/fpga-and-soc-design-tools/fpga/libero-software-later-versions) used to open, modify, and rebuild the design. |

</div>

## Demo Prerequisites

Before you start the demo, ensure that the following components are installed:

1. Download the packaged archive `mpf300-video-kit-hdmi-passthrough-vxxxx.x_job.zip` for this release from the release assets of this repo. Extract it to obtain the programming .job file (`mpf300-video-kit-hdmi-passthrough.job`) used with FlashPro Express. See [Appendix B: Programming with FlashPro Express](#appendix-b-programming-with-flashpro-express)
2. To rebuild the design from source, use the Tcl scripts provided in the [hw/README](hw/README) folder in each design. See [Appendix A: Running the Tcl Script](#appendix-a-running-the-tcl-script)
3. Download and install FlashPro Express to program the device from the [Lab Programming and Debug Tools](https://www.microchip.com/en-us/products/fpgas-and-plds/fpga-and-soc-design-tools/programming-and-debug/lab) webpage.
4. Download and install the Libero® SoC Design Suite from [Libero® SoC Software Downloads](https://www.microchip.com/en-us/products/fpgas-and-plds/fpga-and-soc-design-tools/fpga/libero-software-later-versions).

Important: The Libero® SoC version and complete IP-core version list validated for each release are documented in the release notes on the [GitHub Releases page].

## Setting Up the Demo
Setting up the demo involves the following steps:

   1. Setting up the Hardware
   2. Programming the FPGA Device - see [Appendix B: Programming with FlashPro Express](#appendix-b-programming-with-flashpro-express) 

### Setting up the Hardware demo involves the following steps:

1. Connect the host PC to the video kit at **J12** using the USB mini cable.
2. Connect the 4096 × 2160 HDMI display to **J1**, the HDMI 2.0 TX port.
3. Connect the HDMI video source to **J35**, the HDMI 2.0 RX port.
4. Connect the 12 V power supply to **J20**.
5. Turn on the HDMI monitor.
6. Power on the board using the **SW4** slide switch.
7. Verify additional jumper settings as detailed in the "Jumper Settings" section of the [UG0856: PolarFire FPGA Video Kit User Guide](https://ww1.microchip.com/downloads/aemDocuments/documents/FPGA/ProductDocuments/UserGuides/PolarFire_FPGA_Video_Kit_UG0856_V2.pdf)
8. Programming the FPGA Device - see [Appendix B: Programming with FlashPro Express](#appendix-b-programming-with-flashpro-express)

<div align="center">
<img src="Images/PolarFire_Video_Kit.png" alt="PolarFire Video" width="700">

**Figure 2. Hardware Setup**
</div>

## Running the Demo

When programming is done, the video sent by the source is displayed on the sink (monitor). This concludes the demo.

## Functional Description

The design consists of the following principal IP blocks:

- **XCVR** — receives and transmits serial HDMI data.
- **HDMI RX IP** — decodes TMDS data into video and audio.
- **FIFO** — buffers decoded data between the RX and TX IP.
- **HDMI TX IP** — encodes video and audio for HDMI transmission.
- **Processor subsystem** — supports system control and configuration.

The XCVR operates in full-duplex mode. Lane 3 is used as the clock lane, while lanes 0, 1, and 2 carry the video data channels. The XCVR serializes or deserializes 40-bit data containing four pixels; the most significant 10 bits represent the latest pixel.

<div align="center">
<img src="Images/Hardware-Implement.png" alt="Top-level HDMI passthrough design view" width="700">

**Figure 3. Top-Level HDMI Passthrough Design View**
</div>

### IP Configurations

<div align="center">
<img src="Images/xcvr-configuration.png" alt="XCVR configuration" width="700">

**Figure 4. XCVR Configuration**
</div>

<div align="center">
<img src="Images/HDMI_RX-IP.png" alt="HDMI RX IP configuration" width="700">

**Figure 5. HDMI RX IP Configuration**
</div>

<div align="center">
<img src="Images/HDMI_TX-IP.png" alt="HDMI TX IP configuration" width="700">

**Figure 6. HDMI TX IP Configuration**
</div>

The HDMI RX IP decodes TMDS data into video and audio. It can operate with one pixel per clock or four pixels per clock, using the Native or AXI4 interface. The FIFO passes the decoded signals to the HDMI TX IP, which is configured to encode audio along with video.

### I/O Ports

<div align="center">
<p><b>Table 3. Important I/O Ports</b></p>


| I/O port | Direction | Description |
|---|---|---|
| LANE0_RXD_N / LANE0_RXD_P | Input | Lane 0 RX channel N/P. |
| LANE1_RXD_N / LANE1_RXD_P | Input | Lane 1 RX channel N/P. |
| LANE2_RXD_N / LANE2_RXD_P | Input | Lane 2 RX channel N/P. |
| LANE3_RXD_N / LANE3_RXD_P | Input | Lane 3 RX channel N/P. |
| REF_CLK_PAD_N / REF_CLK_PAD_P | Input | Reference clock differential pair. |
| REF_CLK_27_MHz | Input | 27 MHz reference clock. |
| REF_CLK_PAD_N_CABLE_CLK / REF_CLK_PAD_P_CABLE_CLK | Input | Cable reference-clock differential pair. |
| SDA_RX_O | Output | Serial data. |
| SCL_RX_I | Input | Serial clock. |
| HPD_TX_I | Input | Hot-plug detect input for TX. |
| HPD_RX_5V_N | Input | Hot-plug detect input for RX. |
| HDMI_TX_SDA | Output | HDMI TX serial data. |
| HDMI_TX_SCL | Output | HDMI TX serial clock. |
| LANE0_TXD_N / LANE0_TXD_P | Output | Lane 0 TX channel N/P. |
| LANE1_TXD_N / LANE1_TXD_P | Output | Lane 1 TX channel N/P. |
| LANE2_TXD_N / LANE2_TXD_P | Output | Lane 2 TX channel N/P. |
| LANE3_TXD_N / LANE3_TXD_P | Output | Lane 3 TX channel N/P. |
| HDMI_RX_HPD_N_O | Output | Hot-plug detect output. |

</div>

### Clocking Structure

The design uses these clock sources and derived clocks:

- The **27 MHz fabric clock** is provided to `CLOCK_INIT`, which supplies a 27 MHz clock to `PF_CCC_C0`.
- `PF_CCC_C0` generates a **50 MHz** clock used as the AXI4-Lite clock for HDMI RX and HDMI TX configuration.
- The **148.5 MHz oscillator** provides a reference clock to the CCC, which generates the CDR reference clock for the XCVR.
- The 148.5 MHz clock is also used for the TX PLL and `PF_CCC_C2` reference clocks.
- The setup generates a **150 MHz EDID clock** (`REF_150M_CLK`) for HDMI RX.

<div align="center">
<img src="Images/clocking_structure.png" alt="Clocking structure" width="700">

**Figure 7. Clocking Structure**
</div>

### Reset Structure

`PF_INIT_MONITOR` generates `DEVICE_INIT_DONE`. When this signal is deasserted, it triggers a reset condition. HDMI TX, HDMI RX, and the processor subsystem receive reset signals from their respective core-reset blocks. The reset logic also uses clock-lock, transceiver-ready, and other initialization signals.

<div align="center">
<img src="Images/reset_structure.png" alt="Reset structure" width="700">

**Figure 8. Reset Structure**
</div>

## Resource Utilization

   The following table shows the resource utilization of the complete design:


<div align="center">
<p><b>Table 4. Resource Utilization</b></p>

| Elements | Usage in Numbers |
|---|---:|
| Fabric 4LUTs | 38,008 |
| Fabric DFFs | 30,533 |
| Interface LUTs | 10,668 |
| Interface DFFs | 10,668 |
| Single-Ended I/Os | 14 |
| uSRAMs | 580 |
| LSRAMs | 103 |

</div>

## Appendix A: Running the Tcl Script
Tcl scripts are provided in the [hw/](hw/) folder to regenerate the Libero project for the SDI/HDMI Bidirectional Converter Design with Dynamic Rate Support.

To run the Tcl flow, perform the following steps:

Launch the Libero® SoC software.
Click Project > Execute Script.
Browse to the [hw/](hw/) folder in this repository and select script.tcl.
Click Run.
After successful execution, the Libero project is created inside the [hw/](hw/) directory.

The full Tcl folder structure, per-file description, validated Libero version, and IP-core version list are documented in [hw/README.md](hw/README.md). For Tcl command syntax, see the [Libero SoC Tcl Command Reference Guide](https://coredocs.s3.amazonaws.com/Libero/2025_1/Tool/libero_soc_tcl_cmd_ref_ug.pdf). For any queries about running the Tcl script, contact [Microchip Technical Support](https://www.microchip.com/en-us/support).

## Appendix B: Programming with FlashPro Express

1. Extract the programming .job file, `mpf300-video-kit-hdmi-passthrough.job`, from the packaged archive `mpf300-video-kit-hdmi-passthrough-vxxxx.x_job.zip` downloaded from the [GitHub Releases](https://github.com/microchip-fpga-solutions/mpf300-video-kit-hdmi-passthrough/releases) page.
2. Connect the USB cable from J12 on the PolarFire Video Kit board to the host PC.
3. Connect the power adapter to J20 on the board and switch on the board using the SW4 power switch. Verify that the host PC detects the USB UART device through Device Manager.
4. From the Windows Start menu, launch FlashPro Express.
5. In the Task Bar, click New or Project, and then select New Job Project.
6. In the Create New Job Project dialog box, configure the following:
   - Under Import FlashPro Express job file, click Browse and select the extracted `mpf300-video-kit-hdmi-passthrough.job` file.
   - Under FlashPro Express job project location, click Browse and select the desired location for saving the project.
7. Click OK. The required programming file will be loaded and selected for device programming. In the FlashPro Express window, verify that a programmer number is displayed in the Programmer field. If no programmer is detected, check the board connections and click Refresh/Rescan Programmers.
8. Click Run to start programming the device. After successful programming, the status Run PASSED is displayed.
9. Close FlashPro Express, or select Exit from the Project tab. The PolarFire device is now successfully programmed.

## Appendix C: Troubleshooting Guide

The Mi-V RV32 processor detects the incoming data rate, scrambling, color depth, and resolution, and configures the pipeline. Status is shown on four LEDs (see [LEDs](#leds)) and on the UART console (see [UART Console and EDID](#uart-console-and-edid)).

### Video Issues

<div align="center">
<p><b>Table 5. Video Issues</b></p>

| Symptom | Likely cause | Fix |
|---|---|---|
| No picture, all LEDs OFF | Console shows **No HDMI source connected - waiting for a source**. | Check that the source is on and connected to J35 (HDMI RX), and the display to J1 (HDMI TX). |
| One or two bring-ups **stopped : no HDMI source connected** at power-up | Normal; the source is still starting. | None. The next bring-up succeeds. |
| LED2 OFF, console shows **RX PLL lock timeout** | The RX transceiver cannot lock to the input signal. | Check the cable and that the source rate is supported (see [Supported Rates](#supported-rates)). |
| LED3 OFF, console shows **RX alignment / aux data timeout** | A lane failed to lock. **Alignment pending ... lane lock R/G/B** shows which (1 = locked). A single failed lane usually locks on retry. | If it keeps failing, replace the cable. |
| After a power cycle, repeated failures at **5939 Mbps, scrambling ON**, lane lock 0/0/0, while the source sends 1080p | Stale SCDC scrambling flag in the source. The firmware recovers automatically by clearing SCDC and, if needed, toggling HPD once. | If it does not recover, press **h** or replug the source cable. |
| LED2 and LED3 ON, LED4 OFF | **bring-up #n FAILED : &lt;stage&gt;** names the failed stage (CCC PLL, RX video, or TX PLL), or **Sink scrambling not active** (4K60 sink handshake). | Failures are retried automatically. Otherwise, try another sink or cable. |
| Source screen blinks | Each HPD toggle (power-up EDID write, keys **1**–**6** or **h**, SCDC recovery) makes the source re-detect the display. | One blink at power-up is normal. If it blinks continuously, capture the console log. |
| Picture drops and returns | **Lane lock lost (RGB) - reconfiguring** or **Source changed SCDC scrambling**. A short blank on a mode change is normal. | If lock is lost repeatedly, replace or shorten the cable. |
| Pink, magenta, or wrong colors | Likely a YCbCr or unsupported deep-color format. Check **AVI: VIC n, colour space ...** and **Colour depth n-bit (GCP)**. | Select EDID **3** (4K60) or **5** (FHD60), or set the source to RGB. |
| LED3 OFF but picture OK, console shows **DVI source detected (no data islands)** | DVI source. | None. DVI sources carry no InfoFrames or audio. |
| Video works at one resolution but not another | Mode, color format, or bit depth not supported. | Compare with [Table 1](#supported-video-resolutions). Start at 1080p60, RGB, 8-bit and change one setting at a time. |

</div>

### LEDs

All LEDs turn OFF at the start of each bring-up and when the source disconnects, then turn ON stage by stage.

<div align="center">
<p><b>Table 6. LED Status Indicators</b></p>

| LED | Pin | Meaning when ON |
|:---:|:---:|---|
| LED1 | G17 | Scrambled HDMI 2.0 source (4K60). OFF is normal for other modes. |
| LED2 | K23 | RX PLL locked. |
| LED3 | L23 | RX lanes aligned and aux data ready. OFF is normal for DVI. |
| LED4 | B25 | TX enabled; pipeline running. |

</div>

Expected states: 4K60 source, all ON; 1080p or 4K30 source, LED1 OFF; no source, all OFF.

### UART Console and EDID

Connect a terminal at **115200 baud, 8N1, no flow control** (FPGA pins: TX AL23, RX AL24). A successful boot prints **Microchip PolarFire HDMI 2.0 RX -> TX bridge**. Log lines use the format `[time since power-up | time since bring-up start] LEVEL MODULE message`.

<div align="center">
<p><b>Table 7. UART Console Keys</b></p>

| Key | Function |
|:---:|---|
| **e** | Show the EDID menu |
| **1**–**6** | Select the EDID (see the table below) |
| **h** | Toggle HPD (the source re-links; EDID unchanged) |
| **d** | Print the monitor's raw EDID |
| **y** | Dump AUX packets |

</div>

#### Selecting an EDID

The EDID tells the source which resolutions, color formats, and audio formats it can send. The RX presents one EDID at a time.

<div align="center">
<p><b>Table 8. EDID Options</b></p>

| Key | EDID | Use |
|:---:|---|---|
| **1** | Monitor, sanitized | Connected monitor's EDID with unsupported features removed (HDMI 2.1 FRL, HDR, VRR, modes above 2160p60). Recommended. |
| **2** | Default | Built-in table; also the slot for a custom EDID. |
| **3** | 4K60 | Up to 3840 × 2160p60 (HDMI 2.0, scrambled). |
| **4** | 4K30 | Up to 3840 × 2160p30 (unscrambled). |
| **5** | FHD60 | Up to 1920 × 1080p60. |
| **6** | Monitor, raw | Monitor's EDID unchanged; the source may pick an unsupported format. |

</div>

Press **e**, then **1**–**6**. The console prints **Applied: ... presented to source**, the source re-detects the display (its screen blinks once), and **bring-up #n done** confirms the new link. Options **1** and **6** need a monitor on HDMI TX; without one, the default EDID (**2**) is used.

**EDID at power-up:** Key selections are not kept after a power cycle. The power-up EDID is set by `BOOT_EDID_OPTION` (1–6, default 1) in `hdmi_rx_functions.c`. For options 1 and 6, the 4K60 EDID is used if the monitor EDID cannot be read.

**Custom EDID:**

1. Get the EDID bytes: press **d** with the monitor on HDMI TX, or export them as hex from an EDID editor.
2. Replace the 256 bytes of `edid_default[256]` in `hdmi_rx_functions.c` (`src\platform\drivers\fpga_ip\hdmi_config`). Tables `edid_4k60`, `edid_4k30`, and `edid_fhd60` (options 3–5) can be replaced the same way.
3. Check the EDID:
   - Exactly 256 bytes (base block plus one CTA extension). For a 128-byte EDID, fill bytes 128–255 with `0x00` and set byte 126 to `0x00`.
   - Bytes 0–7 are `00 FF FF FF FF FF FF 00`.
   - Each 128-byte block sums to `0x00` (mod 256); recalculate checksum bytes 127 and 255 after any edit.
   - Advertise only supported formats. For 4K60, include the HDMI Forum VSDB with SCDC support.
4. Optionally, set `BOOT_EDID_OPTION` to 2.
5. Rebuild the firmware in SoftConsole and reprogram the device, including the SPI flash image (see [Appendix B](#appendix-b-programming-with-flashpro-express)).
6. Press **2** and check for **Applied: Default presented to source**.

An all-zero table is rejected with **... not configured yet - EDID unchanged**.

### UART Issues

<div align="center">
<p><b>Table 9. UART Issues</b></p>

| Symptom | Fix |
|---|---|
| No COM port | Check the USB cable, board power, and driver. |
| Nothing printed | Check the COM port selection, then reset or reprogram the board. |
| Garbled text | Set the terminal to exactly 115200 baud, 8N1. |

</div>

### Hardware and Programming Issues

<div align="center">
<p><b>Table 10. Hardware and Programming Issues</b></p>

| Symptom | Fix |
|---|---|
| Board unresponsive (no LEDs, no banner) | Check board power and the 148.5 MHz oscillator. Reprogram the device, including the SPI flash firmware image. |
| No video after programming | Check that FlashPro Express reports **RUN PASSED**, the correct `.job` file was used, and J12 is connected. Reprogram, then power-cycle with SW4. |
| Stuck state | Press **h**, or press the reset button (RESET_SW, pin AL27). |
| Error at the Program Design stage in Libero | Open **Configure Design Initialization Data and Memories > Fabric RAMs**, check the `EDID.hex` path of the HDMI RX instance, and update the same path in `src/cfg/UPROM.cfg`. |
| Fault not resolved | Try another source, display, and cable. Contact [Microchip Technical Support](https://www.microchip.com/en-us/support) with the console log, source mode, and design files. |

</div>

### Supported Rates

Data rate per lane (Mbps):

- Scrambled (HDMI 2.0): 5940, 4455, 3712
- Unscrambled: 2970, 2227, 1856, 1485, 1113, 1080, 928, 742, 594, 540, 270

Other rates print **Data rate n Mbps not supported - configuration skipped**. DVI sources are supported (LED3 stays OFF). HDMI 2.1 FRL and HDCP are not supported.

### Key Console Messages

<div align="center">
<p><b>Table 11. Key Console Messages</b></p>

| Message | Meaning |
|---|---|
| **==== HDMI bring-up #n : &lt;reason&gt; ====** | Bring-up started |
| **==== bring-up #n done : ... ====** | Bring-up succeeded |
| **==== bring-up #n FAILED : &lt;stage&gt; ... ====** | Bring-up failed; retried automatically |
| **TMDS data rate n Mbps/lane, scrambling ...** | Measured input rate |
| **RX transceiver configured, RX PLL locked** | LED2 ON |
| **RX lanes aligned and deskewed, aux ready** | LED3 ON |
| **TX reset released - video output enabled** | LED4 ON |
| **Alignment pending: ... R/G/B=r/g/b ...** | Lane lock status (1 = locked) |
| **Interrupt: HDMI RX event ...** | Source changed; new bring-up |
| **Lane lock lost (RGB) - reconfiguring** | Link lost at run time |
| **AVI: VIC n, colour space ...** | Input video mode |
| **Colour depth n-bit (GCP)** | Input color depth |

</div>


## Documentation and Support

- **Microchip FPGA Support:** Contact the Technical Support Center at www.microchip.com/support. Mention the FPGA Device Part number, select an appropriate case category, and upload design files while creating a technical support case.

- **Customer Service:** (non-technical product support): From North America, call 800.262.1060. From the rest of the world, call 650.318.4460. Fax, from anywhere in the world, 650.318.8044.

- **Referenced documents:**

   - [HDMI RX IP User guide](https://ww1.microchip.com/downloads/aemDocuments/documents/FPGA/ProductDocuments/UserGuides/ip_cores/directcores/Microchip_UG0863_HDMI_RX_IP_User_Guide.pdf)
   - [HDMI TX IP User guide](https://ww1.microchip.com/downloads/aemDocuments/documents/FPGA/ProductDocuments/UserGuides/ip_cores/directcores/HDMI_TX_IP_UG.pdf)
   - [Libero SoC Tcl Command Reference Guide](https://www.microchip.com/en-us/products/fpgas-and-plds/fpga-and-soc-design-tools/fpga/libero-software-later-versions)


## Glossary


<div align="center">
<p><b>Table 12. Glossary</b></p>

| Term | Definition |
|---|---|
| **HDMI passthrough** | A design that receives HDMI video and audio, processes and buffers the data, then sends it to an HDMI display or sink. |
| **HDMI RX** | The HDMI receiver interface and IP that accept incoming HDMI signals and decode them into video, audio, and auxiliary data. |
| **HDMI TX** | The HDMI transmitter interface and IP that encode video and audio data for output over HDMI. |
| **XCVR (Transceiver)** | The FPGA transceiver block that converts serial HDMI data to parallel data on reception and parallel data back to serial data on transmission. |
| **TMDS** | Transition-Minimized Differential Signaling, the signaling method used to transmit HDMI data. |
| **FIFO** | First-In, First-Out buffer. In this design, it stores decoded video and audio data before passing it from the HDMI RX path to the HDMI TX path. |
| **Data lane** | A transceiver channel carrying HDMI data. The design uses lanes 0, 1, and 2 for data; lane 3 carries the clock. |
| **Clock lane** | The transceiver lane used to carry the HDMI clock signal. In this design, lane 3 is the clock lane. |
| **AXI4 / AXI4-Lite** | FPGA interconnect interfaces used by IP blocks. AXI4-Lite is used for HDMI RX/TX configuration. |
| **DRI (Dynamic Reconfiguration Interface)** | An interface used to reconfigure the transceiver for different data rates. |
| **EDID** | Extended Display Identification Data: information about a display’s capabilities, used by a video source to determine supported display modes. |
| **PLL (Phase-Locked Loop)** | A clock-generation or clock-conditioning block. PLL lock status indicates that a generated clock is stable. |
| **CCC (Clock Conditioning Circuit)** | A device clocking block used to generate or condition clocks for the design. |
| **Reset structure** | Logic that controls when design blocks are held in or released from reset. |
| **RGB** | A color representation using red, green, and blue channels. |
| **YUV 4:4:4 / YUV 4:2:2 / YUV 4:2:0** | Video color formats that represent brightness and color information using different chroma-sampling rates. |
| **Color depth** | The number of bits used to represent pixel color information. |
| **HDR (High Dynamic Range)** | A video capability intended to represent a wider range of brightness and color than standard dynamic range. |
| **Frame control signals** | Signals used to indicate and control video-frame boundaries and timing. |
| **Video source** | The HDMI device supplying video and, optionally, audio to the design’s HDMI RX port. |
| **Sink / display** | The HDMI display or receiving device connected to the design’s HDMI TX port. |


</div>
