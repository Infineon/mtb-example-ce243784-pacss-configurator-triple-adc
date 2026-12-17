/******************************************************************************
 * File Name: main.c
 *
 * Description: PACSS ADC measuring current, voltage and temperature.
 *              The current and voltage are continuously sampling at 7.8 [ksps].
 *              The temperature is periodically sampled at 15 Hz.
 *
 * Related Document: See README.md
 *
 ******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

/******************************************************************************
 * Header Files
 *****************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/******************************************************************************
 * Macros
 *****************************************************************************/
/* VREFH is HPBGR = 1.2 [V]                                    */
/* Please measure VREFH by ADC if more precise value is needed */
#define VREFH_VOLTAGE (1.2F)

/* Shunt resistance on the evaluation kit is 4.02 [Ohm] */
#define SHUNT_RESISTANCE (4.02F)

/* Used for converting attenuated voltage back to voltage between pins. */
#if COMPONENT_PSOC4HVPA144K
/* VSENSE voltage is attenuated in VDIVIDER which only PSOC4 HVPA-144k device has
 * as a part of HVSS block.
 * These programmable dividers support two voltage scales.
 * - 16x (19.2-V full scale)
 * - 24x (28.8-V full scale)
 */
#define HVDIV_ATTENUATION_MV (HVSSConfig.rdiv0Scale == CY_HVSS_RDIV_ATTENUATION_24X ? 24u:16u)
#elif COMPONENT_PSOC4HVPASPM10
/* Calculated with the condition in potentiometer is on its highest resistor
 * value point and the highest value is 250 [kohm] for the evaluation kit.
 * VSENSE inputs potential between 910 [kohm] resistor and potentiometer.
 * (910 + 250) / 250 = 4.64
 */
#define HVDIV_ATTENUATION_MV (4.64F)
#endif

/* VTS_REF is (VTS_SUP - VTS_RET)/3 = VDDA/3 = 1.1 [V], divided in PACSS RefSys */
/* Please measure VDDA by ADC if more precise value is needed                   */
#define VTS_REF_VOLTAGE (1.1F)

/* Millivolts to volts */
#define MV_TO_V (1000U)

/* 25 degrees Celsius as room temperature represented in 12.20 fixed point */
#define ROOM_TEMPERATURE (0x01900000)

/* Used to update ADC result on terminal screen */
const char clear_screen_sequence[] = "\x1B[2J\x1B[H";

/* Delay time for printf output */
#define WAIT_200_MS (200u)

/******************************************************************************
 * Global Variables
 *****************************************************************************/
/* ADC data valid flag */
static volatile bool g_currentDataValid = false;
static volatile bool g_voltageDataValid = false;
static volatile bool g_extTempDataValid = false;

/* DCHAN interrupt configuration structure */
cy_stc_sysint_t dchan0IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_0_IRQn,
    .intrPriority = 2U,
};
cy_stc_sysint_t dchan1IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_1_IRQn,
    .intrPriority = 2U,
};
cy_stc_sysint_t dchan2IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_2_IRQn,
    .intrPriority = 2U,
};

/******************************************************************************
 * Function Prototypes
 *****************************************************************************/
static void Dchan0_ISR(void);
static void Dchan1_ISR(void);
static void Dchan2_ISR(void);
static void Init_Dchan_Interrupt_All(void);
static void Calibrate_Gain_Level_All(int32_t onDieTemp);
static void Start_Conversion_All(void);
static void Settle_FIR_filter(void);
static void Get_Current_Result(float *acquiredVoltage, float *current);
static void Get_Voltage_Result(float *acquiredVoltage, float *voltage);
static void Get_Ex_Temp_Result(float *acquiredVoltage, float *extTemp);

/******************************************************************************
 * Function Definitions
 *****************************************************************************/

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *  System entrance point. This function performs
 *  - initial setup of device
 *  - initialize PACSS all blocks
 *  - initialize PACSS interrupt handler
 *  - start ADC conversions
 *  - settle FIR filter
 *  - get ADC results
 *  - process ADC results to current, voltage and temperature value
 *  - print those value each 200 [ms] in terminal
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int
 *
 *****************************************************************************/
int main(void)
{
    cy_rslt_t result;

    float millivoltsAcrossShunt = 0.0F;
    float shuntResistorCurrent = 0.0F;
    float batteryVoltage = 0.0F;
    float highVoltage = 0.0F;
    float millivoltsTempSensor = 0.0F;
    float extTemp = 0.0F;

    /* Enable global interrupts. */
    __enable_irq();

    /* Initialize the device and board peripherals
     * PACSS block initialized in the function with the configuration
     * by following the startup sequence
     */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Init UART for retarget-io to show ADC results on terminal */
    cy_stc_scb_uart_context_t uartContext;
    Cy_SCB_UART_Init(CYBSP_UART_HW, &CYBSP_UART_config, &uartContext);
    Cy_SCB_UART_Enable(CYBSP_UART_HW);
    cy_retarget_io_init(CYBSP_UART_HW);

    /* Only needed for the device which has hv_div pins */
    #if COMPONENT_PSOC4HVPA144K
    /* Set Ground Reference for HV divider */
    Cy_DSADC_SetGroundReference(PACSS_MMIO, CY_DSADC_GROUND_REFERENCE_VSSA0);
    /* Init High Voltage Sub-System for HV divider */
    Cy_HVSS_Init(&HVSSConfig);
    #endif

    /* Initialize DCHAN0, 1, 2 interrupt and handler */
    Init_Dchan_Interrupt_All();

    /* Calibrate every gain level assuming on-die temperature is 25 degrees Celsius */
    Calibrate_Gain_Level_All(ROOM_TEMPERATURE);

    /* Start the conversion process */
    Start_Conversion_All();

    /* Ignore ADC result until Finite Impulse Response (FIR) filters are settled */
    Settle_FIR_filter();

    for (;;)
    {
        printf(clear_screen_sequence);

        if (g_currentDataValid)
        {
            g_currentDataValid = false;

            /* Get the shunt voltage and calculate the current across shunt */
            Get_Current_Result(&millivoltsAcrossShunt, &shuntResistorCurrent);

            printf("\r\nCurrent sensor\r\n");
            printf("Input voltage    : %.2f [mV]\r\n", millivoltsAcrossShunt);
            printf("Current value    : %.2f [mA]\r\n", shuntResistorCurrent);
        }

        if (g_voltageDataValid)
        {
            g_voltageDataValid = false;

            /* Get the battery voltage and calculate high voltage */
            Get_Voltage_Result(&batteryVoltage, &highVoltage);

            printf("\r\nVoltage sensor\r\n");
            printf("Input voltage    : %.4f [V]\r\n", batteryVoltage);
            printf("Voltage value    : %.1f [V]\r\n", highVoltage);
        }

        if (g_extTempDataValid)
        {
            g_extTempDataValid = false;

            /* Get the sensor voltage and calculate external temperature */
            Get_Ex_Temp_Result(&millivoltsTempSensor, &extTemp);

            printf("\r\nTemperature sensor\r\n");
            printf("Input voltage    : %.2f [mV]\r\n", millivoltsTempSensor);
            printf("Temperature value: %.1f [degree]\r\n", extTemp);
        }

        /* printf command delay (200 ms) */
        Cy_SysLib_Delay(WAIT_200_MS);
    }
}

/******************************************************************************
 * Function Name: Dchan0_ISR
 ******************************************************************************
 * Summary:
 *  Update flag to indicate that new data is valid in the current channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan0_ISR(void)
{
    uint32_t intrStatusDchan0 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN0);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan0))
    {
        g_currentDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN0, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Dchan1_ISR
 ******************************************************************************
 * Summary:
 *  Update flag to indicate that new data is valid in the voltage channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan1_ISR(void)
{
    uint32_t intrStatusDchan1 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN1);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan1))
    {
        g_voltageDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN1, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Dchan2_ISR
 ******************************************************************************
 * Summary:
 *  Update flag to indicate that new data is valid in the temperature channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan2_ISR(void)
{
    uint32_t intrStatusDchan2 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN2);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan2))
    {
        g_extTempDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN2, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Init_Dchan_Interrupt_All
 ******************************************************************************
 * Summary:
 *  Arrange DCHAN0, 1 and 2 interrupt to trigger interrupt if conversion has done
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Init_Dchan_Interrupt_All(void)
{
    /* Hook interrupt service routine */
    (void)Cy_SysInt_Init(&dchan0IntrConfig, &Dchan0_ISR);
    (void)Cy_SysInt_Init(&dchan1IntrConfig, &Dchan1_ISR);
    (void)Cy_SysInt_Init(&dchan2IntrConfig, &Dchan2_ISR);

    /* Clearing the PACSS interrupt in NVIC */
    NVIC_ClearPendingIRQ(dchan0IntrConfig.intrSrc);
    NVIC_ClearPendingIRQ(dchan1IntrConfig.intrSrc);
    NVIC_ClearPendingIRQ(dchan2IntrConfig.intrSrc);

    /* enable interrupt for interrupt controller */
    NVIC_EnableIRQ(dchan0IntrConfig.intrSrc);
    NVIC_EnableIRQ(dchan1IntrConfig.intrSrc);
    NVIC_EnableIRQ(dchan2IntrConfig.intrSrc);

    /* set mask to enable interrupts to be triggered if each conversion has done */
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN0, CY_DSADC_DCHAN_INTR_DATA_VAL);
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN1, CY_DSADC_DCHAN_INTR_DATA_VAL);
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN2, CY_DSADC_DCHAN_INTR_DATA_VAL);
}

/******************************************************************************
 * Function Name: Calibrate_Gain_Level_All
 ******************************************************************************
 * Summary:
 *  Calibrate the gain and the offset correction values for every gain level
 *
 * Parameters:
 *  int32_t onDieTemp
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Calibrate_Gain_Level_All(int32_t onDieTemp)
{
    /* Calibrate AGC gain level for current measurement */
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_2X,   0, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_4X,   1, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_8X,   2, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_16X,  3, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_32X,  4, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_64X,  5, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_128X, 6, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_256X, 7, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_512X, 8, onDieTemp);

    /* Calibrate DCHAN1 gain level for voltage measurement */
    Cy_DSADC_CalibrateAchan1_2TempTrim(PACSS_DCHAN1, CY_DSADC_ACHAN1_2TEMP_GAIN_1X, onDieTemp);

    /* Calibrate DCHAN2 gain level for temperature measurement */
    Cy_DSADC_CalibrateAchan1_ExtTempTrim(PACSS_DCHAN2, onDieTemp);
}

/******************************************************************************
 * Function Name: Start_Conversion_All
 ******************************************************************************
 * Summary:
 *  Initializes the PWM as a trigger for diagnostic measurement and starts
 *  ADC conversions for all channels below.
 *  - ACHAN0/DCHAN0 (current)
 *  - ACHAN1/DCHAN1 (voltage)
 *  - ACHAN1/DCHAN2 (temperature triggered by PWM)
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Start_Conversion_All(void)
{
    /* Initialize PWM as a cyclic temperature measurement trigger */
    Cy_TCPWM_PWM_Init(TEMP_MEAS_TRIG_HW, TEMP_MEAS_TRIG_NUM, &TEMP_MEAS_TRIG_config);
    Cy_TCPWM_PWM_Enable(TEMP_MEAS_TRIG_HW, TEMP_MEAS_TRIG_NUM);

    /* Connect the trigger to start temperature measurement by PWM.
     * Because of the constraint of PACSS Configurator, it's not able to
     * connect the TCPWM0 cc_match output to PACSS DCHAN2 tr_start.
     * Instead of that, the trigger connection is configured in this line
     */
    Cy_TrigMux_Connect(TRIG2_IN_TCPWM_TR_COMPARE_MATCH0, TRIG2_OUT_PACSS_TR_START2);

    /* Start the conversion process */
    Cy_DSADC_StartConversionAll(PACSS_MMIO);
    Cy_TCPWM_TriggerStart(TEMP_MEAS_TRIG_HW, TEMP_MEAS_TRIG_MASK);
}

/******************************************************************************
 * Function Name: Settle_FIR_filter
 ******************************************************************************
 * Summary:
 *  Discard first several (number of FIR taps) measurements to settle FIR filter
 *  for DCHAN0 and DCHAN1
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Settle_FIR_filter(void)
{
    uint32_t currentFilterSettle = 0U;
    uint32_t voltageFilterSettle = 0U;

    /* Check if FIR is configured for both DCHAN0 and DCHAN1*/
    if ((NULL != cy_stc_dsadc_dchan0_config_Current_0.fir) && (NULL != cy_stc_dsadc_dchan1_config_Voltage_0.fir))
    {
        /*  ADC result is incorrect the discarded until FIR filters are settled */
        while ((currentFilterSettle < cy_stc_dsadc_dchan0_config_Current_0.fir->numTaps + 1u) ||
               (voltageFilterSettle < cy_stc_dsadc_dchan1_config_Voltage_0.fir->numTaps + 1u))
        {
            if (g_currentDataValid)
            {
                g_currentDataValid = false;
                currentFilterSettle++;
            }

            if (g_voltageDataValid)
            {
                g_voltageDataValid = false;
                voltageFilterSettle++;
            }

            if (g_extTempDataValid)
            {
                g_extTempDataValid = false;
            }
        }
    }
}

/******************************************************************************
 * Function Name: Get_Current_Result
 ******************************************************************************
 * Summary:
 *  Returns acquired voltage value and current value across shunt resistor
 *
 * Parameters:
 *  float *acquiredVoltage
 *  float *current
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Get_Current_Result(float *acquiredVoltage, float *current)
{
    /* Get raw ADC result */
    int32_t currentChannelResult = Cy_DSADC_GetResult(PACSS_DCHAN0);

    /* Convert to millivolts */
    *acquiredVoltage = (float)Cy_DSADC_CountsTo_mVolts(currentChannelResult,
                                                       VREFH_VOLTAGE,
                                                       CY_DSADC_ANALOG_GAIN_DCHAN0,
                                                       &cy_stc_dsadc_dchan0_config_Current_0);

    /* Derivation of current value across shunt resistor */
    *current = (float)((*acquiredVoltage) / SHUNT_RESISTANCE);
}

/******************************************************************************
 * Function Name: Get_Voltage_Result
 ******************************************************************************
 * Summary:
 *  Returns acquired attenuated voltage value and voltage value between high
 *  voltage plus/minus pin
 *
 * Parameters:
 *  float *acquiredVoltage
 *  float *voltage
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Get_Voltage_Result(float *acquiredVoltage, float *voltage)
{
    /* Get raw ADC result */
    int32_t voltageChannelResult = Cy_DSADC_GetResult(PACSS_DCHAN1);

    /* Convert to millivolts */
    *acquiredVoltage = (float)Cy_DSADC_CountsTo_Volts(voltageChannelResult,
                                                      VREFH_VOLTAGE,
                                                      CY_DSADC_ANALOG_GAIN_DCHAN1,
                                                      &cy_stc_dsadc_dchan1_config_Voltage_0);

    /* Derivation of high voltage value of monitoring battery
     * It is pseudo value just for the evaluation unless potentiometer is
     * on its highest resistor value point
     */
    *voltage = (*acquiredVoltage) * HVDIV_ATTENUATION_MV;
}

/******************************************************************************
 * Function Name: Get_Ex_Temp_Result
 ******************************************************************************
 * Summary:
 *  Returns acquired voltage value and external NTC thermistor temperature
 *
 * Parameters:
 *  float *acquiredVoltage
 *  float *extTemp
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Get_Ex_Temp_Result(float *acquiredVoltage, float *extTemp)
{
    /* Get raw ADC result */
    int32_t temperatureChannelResult = Cy_DSADC_GetResult(PACSS_DCHAN2);

    /* Convert to millivolts */
    *acquiredVoltage = (float)Cy_DSADC_CountsTo_mVolts(temperatureChannelResult,
                                                       VTS_REF_VOLTAGE,
                                                       CY_DSADC_ANALOG_GAIN_DCHAN2,
                                                       &cy_stc_dsadc_dchan2_config_Temperature_0);

    /* Convert unit mV to V */
    float voltsTempSensor = *acquiredVoltage / MV_TO_V;

    /* Derivation of external temperature by substituting voltage
     * Use following formula supplied by SimSurfing of Murata Manufacturing Co., Ltd.
     * URL of SimSurfing https://go.murata.com/en-simntc-n
     * It is only for this circuit using NCU15XH103D6SRC.
     * x = voltage
     * 10319.957* x^8 - 51560.967* x^7 + 107676.62* x^6 - 122531.31* x^5 + 83019.201* x^4 - 34483.628* x^3 + 8789.8853* x^2 - 1434.7132* x + 178.41247
     */
    *extTemp =    10319.957 * powf(voltsTempSensor, 8) \
                - 51560.967 * powf(voltsTempSensor, 7) \
                + 107676.62 * powf(voltsTempSensor, 6) \
                - 122531.31 * powf(voltsTempSensor, 5) \
                + 83019.201 * powf(voltsTempSensor, 4) \
                - 34483.628 * powf(voltsTempSensor, 3) \
                + 8789.8853 * powf(voltsTempSensor, 2) \
                - 1434.7132 * powf(voltsTempSensor, 1) \
                + 178.41247;
}

/* [] END OF FILE */
