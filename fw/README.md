# Firmware — HDMI Passthrough Design

This folder contains the SoftConsole firmware project that runs on the MIV_RV32 (Mi-V RISC-V®) soft processor inside the PolarFire® FPGA. The firmware performs the control-plane management for the HDMI Passthrough Design on the PolarFire Video Kit.

The firmware is not required for programming the device — the prebuilt `.hex` image is preloaded into the FPGA spi_flash inside the `.job` file distributed on the project's GitHub Releases page. This folder is provided so the firmware can be rebuilt, modified, and re-debugged from source.

For the design architecture, supported video formats, hardware connections, and programming procedure on the [GitHub Releases](https://github.com/microchip-fpga-solutions/mpf100-video-kit-4k_PIP/releases) Page.

## Firmware Responsibilities

The firmware manages the HDMI passthrough path:

- **HDMI interface configuration**: Initializes and configures the HDMI RX and HDMI TX interfaces used by the design.
- **Video-path control**: Applies the control settings required by the FPGA video datapath.
- **Status and diagnostics**: Reports design status and diagnostic information implemented by the project.
- **Host communication**: Handles command and status exchange over a host interface, if enabled in the design.

> **Note:** The HDMI receiver, FPGA video datapath, and HDMI transmitter must be configured consistently. Refer to AN4768 and the hardware project files for the exact interfaces, settings, and supported operating modes.

## Validation Environment

| Tool | Version |
| --- | --- |
| SoftConsole | **2022.2** |
| Mi-V soft processor | MIV_RV32 (see the hardware design configuration) |
| Toolchain | GNU RISC-V Cross (bundled with SoftConsole 2022.2) |

## Directory Structure

```
fw/
 ├── .gitignore                              Excludes build artefacts and workspace metadata
 ├── .metadata                               SoftConsole workspace metadata
 ├── README.md                               This file
 └── miv-rv32i-hdmi-passthrough/             Firmware project
     ├── .project / .cproject / .settings/   Eclipse/SoftConsole project files
     ├── miv32i-Debug/                       Debug build output (.elf, .hex, .map, .lst)
     └── src/
         ├── main.c                          Top-level control loop
         ├── application/
         └── platform/
             ├── drivers/                    IP drivers
             ├── hal/                        Hardware abstraction layer
             └── miv_rv32_hal/               MIV_RV32 HAL
```

## Prerequisites

Before building the firmware, ensure the following are in place:

1. **SoftConsole v2022.2** installed on the host PC. Download from the [SoftConsole webpage](https://www.microchip.com/en-us/products/fpgas-and-plds/fpga-and-soc-design-tools/soc-fpga/softconsole).
2. **Hardware programmed** with the `.job` file (see [Appendix B: Programming with FlashPro Express](#appendix-b-programming-with-flashpro-express) in the top-level README). Debugging the firmware requires the FPGA fabric to be up.
3. **USB cable** connected to the J12 port on the PolarFire Video Kit — this exposes the JTAG interface used by SoftConsole for flashing and debugging.
4. **HDMI source and display** connected to the HDMI RX and HDMI TX ports identified in the board setup instructions.

> **Important:** Debugging the firmware requires the FPGA fabric and its Mi-V debug path to be available. Follow the application note's programming and connection sequence.

## Building the Firmware

The `fw/` folder is a pre-configured SoftConsole workspace. To rebuild the firmware:

1. Launch **SoftConsole 2022.2**.
2. When prompted for a workspace, browse to `fw/` and click **Launch**. The `miv-rv32i-hdmi-passthrough` project appears in the **Project Explorer** automatically.
3. Select the build configuration:
   - Right-click the project > **Build Configurations** > **Set Active** > **miv32i-Debug** (or **miv32i-Release**).
4. Build the project:
   - Right-click the project > **Build Project**.

> **Alternative — fresh workspace:** To use an isolated SoftConsole workspace, launch SoftConsole and point at any empty folder. Then in the **Project Explorer**:
>   - **File** > **Import** > **General** > **Existing Projects into Workspace** > **Next**.
>   - Set the **root directory** to `fw/miv-rv32i-hdmi-passthrough/`.
>   - Select the `miv-rv32i-hdmi-passthrough` project and click **Finish**.

On a successful build, the output artefacts are produced under `miv32i-Debug/` (or `miv32i-Release/`):

| Artefacts | Purpose |
| --- | --- |
| `miv-rv32i-hdmi-passthrough.elf` | Executable used by the SoftConsole debugger |
| `miv-rv32i-hdmi-passthrough.hex` | Intel-hex image loaded into spi_flash by Libero |

## Running / Debugging the Firmware

There are two ways to run the firmware:

### Option 1: Run from spi_flash (production)

The prebuilt `.hex` is already embedded in the `.job` file distributed on the GitHub Releases page. After programming the device with FlashPro Express (see [hw/README.md](../hw/README.md)), the firmware runs automatically from spi_flash at power-on.

### Option 2: Debug from SoftConsole (development)

To run or debug modified firmware from SoftConsole:

1. Program the FPGA fabric with the `.job` file first (see the top-level README).
2. Connect the USB cable to J12 on the PolarFire Video Kit.
3. In SoftConsole, right-click the project and select **Debug As** > **Debug Configurations…**.
4. Under **GDB OpenOCD Debugging**, select the launch configuration provided in the project.
5. Click **Debug**. SoftConsole downloads the ELF over JTAG, halts at `main`, and hands control to the debugger.

### Updating the Firmware in spi_flash

To re-embed a rebuilt `.hex` into the `.job` file for FlashPro Express distribution:

1. In Libero SoC, open the design project (see [hw/README.md](../hw/README.md)).
2. Open **Configure Design Initialization Data and Memories** and point the spi_flash client at the rebuilt `.hex`.
3. Re-run **Generate FPGA Array Data** and **Generate FlashPro Data** to produce a new `.job` file.
4. Program and validate the updated design following [hw/README.md](../hw/README.md).

> **Note:** Do not replace the firmware image in a released programming package without regenerating the associated programming data and verifying the complete design.

## Functional Validation

After programming the board:

1. Connect an HDMI source and display as described in [hw/README.md](../hw/README.md).
2. Apply a supported input format and verify that the display shows the expected passthrough output.
3. Check any board indicators, host-interface output, or debug messages provided by the design.
4. If no video is displayed, verify the source and display connections, the selected input format, the programming image, and the configuration steps in [hw/README.md](../hw/README.md).

Supported resolutions, timing formats, cable requirements, and limitations are defined by the hardware design — do not assume that every HDMI source or display mode is supported.

## Support

For design-specific questions, consult the HDMI Passthrough Design GitHub Releases page and the project documentation. For questions about the firmware or debugging, contact [Microchip Technical Support](https://www.microchip.com/support).
