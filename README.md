# PSOC&trade; 4 HV: PACSS I-V-T measurement using PACSS Configurator

This code example demonstrates the use of the precision analog channel subsystem (PACSS) ADC in the PSOC&trade; 4 HVPA MCU family to perform simultaneous current, voltage, and temperature measurements, with the PACSS block configured by the PACSS Configurator. It continuously samples current and voltage at 7.8 ksps, while temperature is measured periodically at 15 Hz.

This code example implements the same measurement as [CE241947 – PSOC&trade; 4 HV: PACSS I-V-T measurement](https://github.com/Infineon/mtb-example-ce241947-pacss-triple-adc). The difference is that the whole PACSS configuration - analog channels (ACHAN), digital channels (DCHAN), FIR filters, automatic gain control (AGC), and reference - is created in the PACSS Configurator instead of being written in the application code.

Use this code example to learn how to enable the PACSS Configurator in the Device Configurator, how to launch it, and how the code it generates is initialized by the BSP. See [Configure the PACSS block with the PACSS Configurator](#configure-the-pacss-block-with-the-pacss-configurator).

[View this README on GitHub.](https://github.com/Infineon/mtb-example-ce243784-pacss-configurator-triple-adc)

[Provide feedback on this code example.](https://yourvoice.infineon.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyNDM3ODQiLCJTcGVjIE51bWJlciI6IjAwMi00Mzc4NCIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IDQgSFY6IFBBQ1NTIEktVi1UIG1lYXN1cmVtZW50IHVzaW5nIFBBQ1NTIENvbmZpZ3VyYXRvciIsInJpZCI6InNvcmEuc2F0b0BpbmZpbmVvbi5jb20iLCJEb2MgdmVyc2lvbiI6IjEuMC4wIiwiRG9jIExhbmd1YWdlIjoiRW5nbGlzaCIsIkRvYyBEaXZpc2lvbiI6Ik1DRCIsIkRvYyBCVSI6IkFVVE8iLCJEb2MgRmFtaWx5IjoiQVVUTyBQU09DIn0=)


## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.9 or later (tested with v3.9)
- Board support package (BSP) minimum required version: 3.6.0
- Programming language: C
- Associated parts: [PSOC&trade; 4 HV MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/psoc-4-hv-m0)


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.70.4 (`IAR`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; 4 HVPA-SPM 1.0 Evaluation Kit](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board) (`KIT_PSOC-HVPA-SPM1_LITE`) – Default value of `TARGET`
- [PSOC&trade; 4 HVPA-144K Evaluation Kit](https://www.infineon.com/evaluation-board/KIT-PSOC4-HVPA-144K-LITE) (`KIT_PSOC4-HVPA-144K_LITE`)


## Hardware setup

Replace the jumper to switch the temperature sensor input to a thermistor or potentiometer. Use the jumper J6 for KIT_PSOC4-HVPA-144K_LITE and KIT_PSOC-HVPA-SPM1_LITE kits.

> **Note:** Some of the PSOC&trade; 4 HV kits ship with KitProg2 installed. ModusToolbox&trade; requires KitProg3. Before using this code example, make sure that the board is upgraded to KitProg3. The tool and instructions are available in the [Firmware Loader](https://github.com/Infineon/Firmware-loader) GitHub repository. If you do not upgrade, you will see an error like "unable to find CMSIS-DAP device" or "KitProg firmware is out of date".


## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This code example requires the ModusToolbox&trade; PACSS Configurator 1.0 or later. Install it with the ModusToolbox&trade; Setup program before you build the code example. The PACSS block configuration is stored in the *design.pacss* file and is edited with the PACSS Configurator. The build fails with the "Tool not found: pacss-configurator" error if the PACSS Configurator is not installed.


## Using the code example


### Create the project

The ModusToolbox&trade; tools package provides the Project Creator as both a GUI tool and a command line tool.

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by this code example. See [Supported kits](#supported-kits-make-variable-target)

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>


<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[PACSS I-V-T measurement using PACSS Configurator](https://github.com/Infineon/mtb-example-ce243784-pacss-configurator-triple-adc)" application with the desired name "PACSS_I_V_T_measurement" configured for the *KIT_PSOC-HVPA-SPM1_LITE* BSP into the specified working directory, *C:/mtb_projects*:

   ```
   project-creator-cli --board-id KIT_PSOC-HVPA-SPM1_LITE --app-id mtb-example-ce243784-pacss-configurator-triple-adc --user-app-name PACSS_I_V_T_measurement --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
---------|-------------|-----------
`--board-id` | Defined in the <id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id`   | Defined in the <id> field of the [CE](https://github.com/Infineon?q=ce-manifest&type=&language=&sort=) manifest | Required
`--target-dir`| Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name`| Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf)
</details>


### Open the project

After the project has been created, you can open it in your preferred development environment.


<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>


<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>


<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>


<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>


<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>


## Operation

1. Connect the board to your PC using the provided USB cable through the KitProg3 USB connector

2. Open a terminal program and select the KitProg3 COM port. Set the serial port parameters to 8N1 and 115200 baud

3. Program the board using one of the following:

   <details><summary><b>Using Eclipse IDE</b></summary>

      1. Select the application project in the Project Explorer

      2. In the **Quick Panel**, scroll down, and click **\<Application Name> Program (KitProg3_MiniProg4)**
   </details>


   <details><summary><b>In other IDEs</b></summary>

   Follow the instructions in your preferred IDE

   </details>


   <details><summary><b>Using CLI</b></summary>

     From the terminal, execute the `make program` command to build and program the application using the default toolchain to the default target. The default toolchain is specified in the application's Makefile but you can override this value manually:
      ```
      make program TOOLCHAIN=<toolchain>
      ```

      Example:
      ```
      make program TOOLCHAIN=GCC_ARM
      ```
    </details>

4. After programming, the application starts automatically. Verify that the terminal displays the input voltage and the processed values for current, voltage, and external temperature

   - **KIT_PSOC4-HVPA-144K_LITE:** The voltage sensor monitors the VBAT supply. The displayed voltage should be approximately 5 V when powered through USB, or approximately 12 V when powered by a 12 V adapter

   - **KIT_PSOC-HVPA-SPM1_LITE:** It is connected to the potentiometer and the voltage value would change as the potentiometer is rotated

   **Figure 1. ADC results in terminal output (KIT_PSOC-HVPA-SPM1_LITE)**

   ![](images/terminal_triple_adc_result.png)

5. Confirm that each value changes when rotating the potentiometer. If the temperature sensor input is switched to a thermistor, the temperature value is based on the true external temperature. The combination of the potentiometer and the sensor input is shown in the KIT_PSOC-HVPA-SPM1_LITE picture below 
    
    >**Note:** The potentiometer for voltage sensor is not implemented for KIT_PSOC4-HVPA-144K_LITE since the voltage sensor is connected to the VBAT supply instead of the potentiometer on the board

    **Figure 2. KIT_PSOC-HVPA-SPM1_LITE sensor input and potentiometer**

    ![](images/spm1_kit_image.png)


## Debugging

You can debug the example to step through the code.


<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

</details>


<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>


## Design and implementation

**Figure 3. Software flowchart**

![](images/sw_flowchart_triple_adc.png)


- The PACSS block is configured with the PACSS Configurator. The configuration is saved in the *design.pacss* file, and the configurator generates *cy_dsadc_configuration.c* and *cy_dsadc_configuration.h* in the *GeneratedSource* folder of the BSP. These files contain the configuration structures of every ACHAN, DCHAN, FIR filter, AGC, and the high-precision bandgap reference (HPBGR), and the `pacss_init()` function
<br>

- The `pacss_init()` function enables the sequencer and the HPBGR, then initializes and enables ACHAN0, ACHAN1, DCHAN0, DCHAN1, the temperature sensor, DCHAN2, and the AGC in the order required by the "Startup timing requirements" section of the architecture reference manual. It is called from `init_cycfg_solutions()`, which is part of `cybsp_init()`, so the application code does not call any PACSS initialization function directly
<br>

- The configuration created in the PACSS Configurator is summarized in **Table 1**. The application uses the generated structures, for example `cy_stc_dsadc_dchan0_config_Current_0`, to read the number of FIR taps and to convert the ADC counts to voltage

  **Table 1. PACSS configuration**

   Measurement | Channel | Input | Conversion | Trigger | Filter | Gain
   :---------- | :------ | :---- | :--------- | :------ | :----- | :---
   Current | ACHAN0/DCHAN0 | RSH0 - RSL0 | Continuous, primary | Firmware | Sinc3 and 16-tap FIR (1 kHz cutoff) | AGC, 4x to 256x
   Voltage | ACHAN1/DCHAN1 | KIT_PSOC-HVPA-SPM1_LITE: GPIO2 - VSSA <br> KIT_PSOC4-HVPA-144K_LITE: HVDIV0 - VDIV_RET | Continuous, primary | Firmware | Sinc3 and 16-tap FIR (1 kHz cutoff) | 1x
   Temperature | ACHAN1/DCHAN2 | VTS - VTS_RET | Single shot, secondary | Hardware trigger (TCPWM) | Sinc3 | 1x

  <br>

- For voltage measurement, the VSENSE input voltage is attenuated before being measured by the ADC, and the attenuation method differs between supported kits:
  - **KIT_PSOC4-HVPA-144K_LITE**: The PSOC&trade; 4 HVPA-144K device has a hardware high-voltage divider (VDIVIDER) inside the high-voltage subsystem (HVSS) block. This supports two programmable attenuation scales: 16x (19.2-V full scale) and 24x (28.8-V full scale). The [`Cy_HVSS_Init()`](https://infineon.github.io/mtb-pdl-cat2/pdl_api_reference_manual/html/group__group__hvss__functions.html#ga328f77d70432cede1c6fe7de5c544750) function is called in the *main.c* file to initialize the HVSS block and the [`Cy_DSADC_SetGroundReference()`](https://infineon.github.io/mtb-pdl-cat2/pdl_api_reference_manual/html/group__group__dsadc__ext__common__functions.html#gad6043a283519b84bc65a118da5d718ba) function sets the ground reference for the divider

  - **KIT_PSOC-HVPA-SPM1_LITE**: The PSOC&trade; 4 HVPA-SPM1 device does not have the HVSS VDIVIDER. Instead, an external resistor divider network on the evaluation kit (910 k&ohm; series resistor and 250 k&ohm; potentiometer) attenuates the voltage with a ratio of (910 + 250)/250 = 4.64. The HVSS initialization is skipped for this target via `#if COMPONENT_PSOC4HVPA144K` preprocessor guard
<br>

- After the peripheral initialization, the interrupt service routine is enabled for each DCHAN to trigger interrupt if conversion has been implemented and the data is valid. Also, the gain and the offset correction values are calibrated with the value derived from the calibration data stored in SFlash. In this code example, the calibration is implemented assuming that the on-die temperature is 25 degree Celsius
<br>

- To start conversion, the [`Cy_DSADC_StartConversionAll()`](https://infineon.github.io/mtb-pdl-cat2/pdl_api_reference_manual/html/group__group__dsadc__ext__common__functions.html#gaf008b40afca6500714b1a1560909fb83) function starts the current measurement channel (ACHAN0/DCHAN0) and the voltage measurement channel (ACHAN1/DCHAN1) as a software trigger, and conversion proceeds continually. The external temperature measurement channel (ACHAN1/DCHAN2) is triggered cyclically by the TEMP_MEAS_TRIG PWM each time the PWM counter matches the compare value
<br>

- The PACSS Configurator cannot connect the TCPWM compare-match output to the PACSS DCHAN2 start trigger. Therefore, this connection is made in the `Start_Conversion_All()` function in the *main.c* file by calling [`Cy_TrigMux_Connect(TRIG2_IN_TCPWM_TR_COMPARE_MATCH0, TRIG2_OUT_PACSS_TR_START2)`](https://infineon.github.io/mtb-pdl-cat2/pdl_api_reference_manual/html/group__group__trigmux__functions.html#ga9a10a91df7c51ba3b61fdedbcc2d0cfe)
<br>

- After conversion starts, first several measurement results, as many as a number of FIR taps shall be discarded due to FIR filter settling. In the `Settle_FIR_filter()` function called after starting conversion, local counter variables track the number of valid conversions for DCHAN0 (current) and DCHAN1 (voltage). The function polls the global data-valid flags set by each DCHAN interrupt service routine, increments the corresponding counter each time a flag is set, and discards the result. This loop continues until both counters reach the number of FIR taps configured for their respective channels. After the `Settle_FIR_filter()` function returns, subsequent conversion results in the main loop are treated as valid
<br>

- Every time each conversion has been implemented and the data is valid, the global variables flag set to true in the DCHAN interrupt service routine. In if statement in the *main.c* file, if the flag is set to true, the flag gets false and the conversion result is read and shown in terminal via UART. This flow is adapted to current, voltage, and temperature measurements
<br>

- For external temperature measurement, the ADC voltage is converted to temperature using an 8th-order polynomial approximation derived from the NTC thermistor **NCU15XH103D6SRC** (from Murata Manufacturing Co., Ltd.) characteristics obtained via [SimSurfing](https://go.murata.com/en-simntc-n). The polynomial formula used is:

  $T = 10319.957x^8 - 51560.967x^7 + 107676.62x^6 - 122531.31x^5 + 83019.201x^4 - 34483.628x^3 + 8789.8853x^2 - 1434.7132x + 178.41247$

  Where $x$ is the voltage across the thermistor in volts. This polynomial is specific to the NCU15XH103D6SRC circuit on the evaluation kit. If a different thermistor is used, the polynomial coefficients must be recalculated to match the new thermistor's voltage-temperature characteristics.


  **Figure 4. Conversion sequence**

  ![](images/conversion_sequence.png)

  With the default configuration, each DCHAN converts at 7.8 ksps. The current and voltage measurements run continuously at this rate, while the temperature measurement is a single conversion started 15 times per second by the 15 Hz PWM hardware trigger


### Configure the PACSS block with the PACSS Configurator

The PACSS configuration is split between two configurators. The Device Configurator reserves the PACSS block and its clock, and the PACSS Configurator owns all the PACSS settings.

**Table 2. Configuration files**

 File | Edited with | Contents
 :--- | :---------- | :-------
 *design.modus* | Device Configurator | **PACSS Configurator Solution**, which reserves the PACSS block, its sub-resources, and the DSADC clock. Pins, UART, TCPWM, and HVSS (KIT_PSOC4-HVPA-144K_LITE only) are also configured here
 *design.pacss* | PACSS Configurator | ACHAN, DCHAN, FIR filter, AGC, and HPBGR settings
 *cy_dsadc_configuration.c* / *cy_dsadc_configuration.h* | Generated by the PACSS Configurator; do not edit | PACSS configuration structures and the `pacss_init()` function
 *cycfg_solutions.c* | Generated by the Device Configurator; do not edit | `init_cycfg_solutions()`, which calls `pacss_init()` and then assigns the DSADC clock divider

<br>

All these files are in the *bsps/TARGET_APP_\<kit>/config* folder; the generated files are in its *GeneratedSource* subfolder.

Follow these steps to view or change the PACSS configuration:

1. Open the Device Configurator for the application, for example from the **Quick Panel** in Eclipse IDE or from the ModusToolbox&trade; Assistant in VS Code. For details, see the [Device Configurator user guide](https://www.infineon.com/ModusToolboxDeviceConfig)

2. On the **Solutions** tab, select **PACSS** > **PACSS Configurator**. This code example already enables it. In a new application, enable it here first

3. In the **Parameters** pane, under **External Tools**, click the launch button of **PACSS Configurator**. The Device Configurator starts the PACSS Configurator with the *design.pacss* file of the BSP and sets the *GeneratedSource* folder as the output directory

4. Change the settings in the PACSS Configurator and save. The PACSS Configurator updates *design.pacss* and regenerates *cy_dsadc_configuration.c* and *cy_dsadc_configuration.h*

5. Return to the Device Configurator, resolve any reported issues, and save

6. Rebuild and program the application


### Resources and settings

**Table 3. Application resources**

 Resource |  Alias/object     |    Purpose
 :------- | :------------    | :------------
 UART     | CYBSP_UART | UART object used for monitoring ADC result on terminal
 PACSS    | PACSS | ADC to measure current, voltage, and temperature; configured by the PACSS Configurator
 TCPWM    | TEMP_MEAS_TRIG | PWM as a cyclic HW trigger generator to invoke external temperature measurement
 HVSS     | HVSS | In PSOC&trade; 4 HVPA-144K device, it initializes a high-voltage divider

<br>


## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN230264](https://documentation.infineon.com/psoc4atv/docs/ygz1669348171791) – Getting started with PSOC&trade; HVPA family <br> [AN230370](https://documentation.infineon.com/psoc4atv/docs/ukh1669348716746) – Precision analog channel subsystem in PSOC&trade; 4 HVPA family <br> [AN0034](https://www.infineon.com/row/public/documents/10/42/infineon-an0034-getting-started-with-psoc-4-hv-ms-mcus-in-modustoolbox-applicationnotes-en.pdf) – Getting started with PSOC&trade; 4 HVMS and PSOC&trade; 4 HVPA MCUs in ModusToolbox&trade;
Code examples | [CE241947](https://github.com/Infineon/mtb-example-ce241947-pacss-triple-adc) – PSOC&trade; 4 HV: PACSS I-V-T measurement <br> [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 4 HVPA MCU reference manuals](https://documentation.infineon.com/psoc4atv/docs/vkg1670389100008) <br>[PSOC&trade; 4 HVPA datasheets](https://documentation.infineon.com/psoc4atv/docs/rsd1669346756301)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL)<br> [retarget-io](https://github.com/Infineon/retarget-io) – Utility library to retarget STDIO messages to a UART port
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE243784 – PSOC&trade; 4 HV: PACSS I-V-T measurement using PACSS Configurator*

| Version | Description of change |
| ------- | --------------------- |
| 1.0.0   | New code example      |

<br>


All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

(c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is owned by Infineon Technologies AG or one of its affiliates ("Infineon") and is protected by and subject to worldwide patent protection, worldwide copyright laws, and international treaty provisions. Therefore, you may use this Software only as provided in the license agreement accompanying the software package from which you obtained this Software. If no license agreement applies, then any use, reproduction, modification, translation, or compilation of this Software is prohibited without the express written permission of Infineon.
<br>
Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR MERCHANTABILITY. Infineon reserves the right to make changes to the Software without notice. You are responsible for properly designing, programming, and testing the functionality and safety of your intended application of the Software, as well as complying with any legal requirements related to its use. Infineon does not guarantee that the Software will be free from intrusion, data theft or loss, or other breaches (“Security Breaches”), and Infineon shall have no liability arising out of any Security Breaches. Unless otherwise explicitly approved by Infineon, the Software may not be used in any application where a failure of the Product or any consequences of the use thereof can reasonably be expected to result in personal injury.
