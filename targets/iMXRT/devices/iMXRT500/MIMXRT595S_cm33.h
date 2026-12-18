/*
** ###################################################################
**     Processors:          MIMXRT595SFAWC_cm33
**                          MIMXRT595SFFOC_cm33
**
**     Compilers:           GNU C Compiler
**                          IAR ANSI C/C++ Compiler for ARM
**                          Keil ARM C/C++ Compiler
**                          MCUXpresso Compiler
**
**     Reference manual:    iMXRT500RM Rev.1, 07/2022
**     Version:             rev. 7.0, 2025-11-13
**     Build:               b260509
**
**     Abstract:
**         CMSIS Peripheral Access Layer for MIMXRT595S_cm33
**
**     Copyright 1997-2016 Freescale Semiconductor, Inc.
**     Copyright 2016-2026 NXP
**     SPDX-License-Identifier: BSD-3-Clause
**
**     http:                 www.nxp.com
**     mail:                 support@nxp.com
**
**     Revisions:
**     - rev. 1.0 (2019-04-19)
**         Initial version.
**     - rev. 2.0 (2019-07-22)
**         Base on rev 0.7 RM.
**     - rev. 3.0 (2020-03-16)
**         Base on Rev.A RM.
**     - rev. 4.0 (2020-05-18)
**         Base on Rev.B RM.
**     - rev. 5.0 (2020-08-27)
**         Base on Rev.C RM.
**     - rev. 6.0 (2024-10-29)
**         Change the device header file from single flat file to multiple files based on peripherals,
**         each peripheral with dedicated header file located in periphN folder.
**     - rev. 7.0 (2025-11-13)
**         Add puf irq and move some trng compatibility macros to common header.
**
** ###################################################################
*/

/*!
 * @file MIMXRT595S_cm33.h
 * @version 7.0
 * @date 2025-11-13
 * @brief CMSIS Peripheral Access Layer for MIMXRT595S_cm33
 *
 * CMSIS Peripheral Access Layer for MIMXRT595S_cm33
 */

#if !defined(MIMXRT595S_cm33_H_)  /* Check if memory map has not been already included */
#define MIMXRT595S_cm33_H_

/* IP Header Files List */
#include "./periph/PERI_PERI_ADC.h"
#include "./periph/PERI_PERI_AHB_SECURE_CTRL.h"
#include "./periph/PERI_PERI_AXI_SWITCH_AMIB.h"
#include "./periph/PERI_PERI_AXI_SWITCH_ASIB.h"
#include "./periph/PERI_PERI_CACHE64_CTRL.h"
#include "./periph/PERI_PERI_CACHE64_POLSEL.h"
#include "./periph/PERI_PERI_CASPER.h"
#include "./periph/PERI_PERI_CLKCTL0.h"
#include "./periph/PERI_PERI_CLKCTL1.h"
#include "./periph/PERI_PERI_CMP.h"
#include "./periph/PERI_PERI_CRC.h"
#include "./periph/PERI_PERI_CTIMER.h"
#include "./periph/PERI_PERI_DEBUGGER_MAILBOX.h"
#include "./periph/PERI_PERI_DMA.h"
#include "./periph/PERI_PERI_DMIC.h"
#include "./periph/PERI_PERI_FLEXCOMM.h"
#include "./periph/PERI_PERI_FLEXIO.h"
#include "./periph/PERI_PERI_FLEXSPI.h"
#include "./periph/PERI_PERI_FREQME.h"
#include "./periph/PERI_PERI_GPIO.h"
#include "./periph/PERI_PERI_HASHCRYPT.h"
#include "./periph/PERI_PERI_I2C.h"
#include "./periph/PERI_PERI_I2S.h"
#include "./periph/PERI_PERI_I3C.h"
#include "./periph/PERI_PERI_INPUTMUX.h"
#include "./periph/PERI_PERI_IOPCTL.h"
#include "./periph/PERI_PERI_LCDIF.h"
#include "./periph/PERI_PERI_MIPI_DSI_HOST.h"
#include "./periph/PERI_PERI_MRT.h"
#include "./periph/PERI_PERI_MU.h"
#include "./periph/PERI_PERI_OCOTP.h"
#include "./periph/PERI_PERI_OSTIMER.h"
#include "./periph/PERI_PERI_OTFAD.h"
#include "./periph/PERI_PERI_PINT.h"
#include "./periph/PERI_PERI_PMC.h"
#include "./periph/PERI_PERI_POWERQUAD.h"
#include "./periph/PERI_PERI_PUF.h"
#include "./periph/PERI_PERI_RSTCTL0.h"
#include "./periph/PERI_PERI_RSTCTL1.h"
#include "./periph/PERI_PERI_RTC.h"
#include "./periph/PERI_PERI_SCT.h"
#include "./periph/PERI_PERI_SEMA42.h"
#include "./periph/PERI_PERI_SPI.h"
#include "./periph/PERI_PERI_SYSCTL0.h"
#include "./periph/PERI_PERI_SYSCTL1.h"
#include "./periph/PERI_PERI_TRNG.h"
#include "./periph/PERI_PERI_USART.h"
#include "./periph/PERI_PERI_USBHSD.h"
#include "./periph/PERI_PERI_USBHSDCD.h"
#include "./periph/PERI_PERI_USBHSH.h"
#include "./periph/PERI_PERI_USBPHY.h"
#include "./periph/PERI_PERI_USDHC.h"
#include "./periph/PERI_PERI_UTICK.h"
#include "./periph/PERI_PERI_WWDT.h"

#endif  /* #if !defined(MIMXRT595S_cm33_H_) */
