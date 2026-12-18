/*
** ###################################################################
**     Processors:          MIMXRT2663AHP8A
**                          MIMXRT2663CHPAA
**                          MIMXRT2663CVVAA
**                          MIMXRT2663DHPAA
**                          MIMXRT2663DVVAA
**                          MIMXRT2663XHP8A
**                          MIMXRT2663XVV8A
**
**     Compilers:
**                          GNU C Compiler
**                          IAR ANSI C/C++ Compiler for ARM
**                          Keil ARM C/C++ Compiler
**                          MCUXpresso Compiler
**
**     Reference manual:    iMXRT2660RM Rev.2 DraftA, 05/2024
**     Version:             rev. 1.0, 2024-11-05
**     Build:               b260603
**
**     Abstract:
**         CMSIS Peripheral Access Layer for MIMXRT2663
**
**     Copyright 1997-2016 Freescale Semiconductor, Inc.
**     Copyright 2016-2026 NXP
**     SPDX-License-Identifier: BSD-3-Clause
**
**     http:                 www.nxp.com
**     mail:                 support@nxp.com
**
**     Revisions:
**     - rev. 1.0 (2024-11-05)
**         Initial version.
**
** ###################################################################
*/

/*!
 * @file MIMXRT2663.h
 * @version 1.0
 * @date 2024-11-05
 * @brief CMSIS Peripheral Access Layer for MIMXRT2663
 *
 * CMSIS Peripheral Access Layer for MIMXRT2663
 */

#if !defined(MIMXRT2663_H_)  /* Check if memory map has not been already included */
#define MIMXRT2663_H_

/* IP Header Files List */
#include "./periph/PERI_PERI_ADC.h"
#include "./periph/PERI_PERI_AHB_SRAMC.h"
#include "./periph/PERI_PERI_ASRC.h"
#include "./periph/PERI_PERI_AUDIO_XCVR.h"
#include "./periph/PERI_PERI_AXBS.h"
#include "./periph/PERI_PERI_CAN.h"
#include "./periph/PERI_PERI_CCM.h"
#include "./periph/PERI_PERI_CGUANA.h"
#include "./periph/PERI_PERI_CMP.h"
#include "./periph/PERI_PERI_CRC.h"
#include "./periph/PERI_PERI_CSI.h"
#include "./periph/PERI_PERI_DCIF.h"
#include "./periph/PERI_PERI_DEBUGMAILBOX.h"
#include "./periph/PERI_PERI_DIGTMP.h"
#include "./periph/PERI_PERI_DMA.h"
#include "./periph/PERI_PERI_DMA5.h"
#include "./periph/PERI_PERI_DSI2_HOST.h"
#include "./periph/PERI_PERI_DSI2_HOST_APB_PKT_IF.h"
#include "./periph/PERI_PERI_DSI2_HOST_DBI_IF.h"
#include "./periph/PERI_PERI_DSI2_HOST_VID_IF.h"
#include "./periph/PERI_PERI_DSI2_TX_PHY.h"
#include "./periph/PERI_PERI_ENET.h"
#include "./periph/PERI_PERI_ENET_QOS.h"
#include "./periph/PERI_PERI_EQDC.h"
#include "./periph/PERI_PERI_EVTG.h"
#include "./periph/PERI_PERI_EWM.h"
#include "./periph/PERI_PERI_FLEXIO.h"
#include "./periph/PERI_PERI_FLEXSPI_SLV.h"
#include "./periph/PERI_PERI_FREQME.h"
#include "./periph/PERI_PERI_FSB.h"
#include "./periph/PERI_PERI_GPIO.h"
#include "./periph/PERI_PERI_I2S.h"
#include "./periph/PERI_PERI_I3C.h"
#include "./periph/PERI_PERI_INPUTMUX.h"
#include "./periph/PERI_PERI_IOMUXC.h"
#include "./periph/PERI_PERI_ISI.h"
#include "./periph/PERI_PERI_JPEGDEC.h"
#include "./periph/PERI_PERI_JPGDECWRP.h"
#include "./periph/PERI_PERI_LLC.h"
#include "./periph/PERI_PERI_LPDAC.h"
#include "./periph/PERI_PERI_LPI2C.h"
#include "./periph/PERI_PERI_LPIT.h"
#include "./periph/PERI_PERI_LPSPI.h"
#include "./periph/PERI_PERI_LPTMR.h"
#include "./periph/PERI_PERI_LPUART.h"
#include "./periph/PERI_PERI_MCM.h"
#include "./periph/PERI_PERI_MEMCON_GLOBAL.h"
#include "./periph/PERI_PERI_MEMCON_SLICE.h"
#include "./periph/PERI_PERI_MIPI_CSI2RX.h"
#include "./periph/PERI_PERI_MMU.h"
#include "./periph/PERI_PERI_MODCON.h"
#include "./periph/PERI_PERI_NIC.h"
#include "./periph/PERI_PERI_NPU.h"
#include "./periph/PERI_PERI_PDCON.h"
#include "./periph/PERI_PERI_PDM.h"
#include "./periph/PERI_PERI_PMU.h"
#include "./periph/PERI_PERI_POWERCON_CMC_CTRL.h"
#include "./periph/PERI_PERI_POWERCON_GLOBAL.h"
#include "./periph/PERI_PERI_POWERCON_SOC_CTRL.h"
#include "./periph/PERI_PERI_POWERCON_SYS_SLEEP_CTRL.h"
#include "./periph/PERI_PERI_PWM.h"
#include "./periph/PERI_PERI_REFORMATTER.h"
#include "./periph/PERI_PERI_RESETCON.h"
#include "./periph/PERI_PERI_ROMCP.h"
#include "./periph/PERI_PERI_RTC.h"
#include "./periph/PERI_PERI_S3MU.h"
#include "./periph/PERI_PERI_SINC.h"
#include "./periph/PERI_PERI_SRAM.h"
#include "./periph/PERI_PERI_SRAMCTL.h"
#include "./periph/PERI_PERI_STM.h"
#include "./periph/PERI_PERI_SWT.h"
#include "./periph/PERI_PERI_TENBASET_PHY.h"
#include "./periph/PERI_PERI_TINGPU.h"
#include "./periph/PERI_PERI_TMR.h"
#include "./periph/PERI_PERI_TPM.h"
#include "./periph/PERI_PERI_TRDC.h"
#include "./periph/PERI_PERI_TRDC_CMPT.h"
#include "./periph/PERI_PERI_TRGSYNC.h"
#include "./periph/PERI_PERI_USB.h"
#include "./periph/PERI_PERI_USBHS.h"
#include "./periph/PERI_PERI_USBHSDCD.h"
#include "./periph/PERI_PERI_USBNC.h"
#include "./periph/PERI_PERI_USBPHY.h"
#include "./periph/PERI_PERI_USDHC.h"
#include "./periph/PERI_PERI_VBATCON.h"
#include "./periph/PERI_PERI_XBAR0.h"
#include "./periph/PERI_PERI_XBAR1.h"
#include "./periph/PERI_PERI_XBAR2.h"
#include "./periph/PERI_PERI_XBAR3.h"
#include "./periph/PERI_PERI_XBAR4.h"
#include "./periph/PERI_PERI_XSPI.h"

#endif  /* #if !defined(MIMXRT2663_H_) */
