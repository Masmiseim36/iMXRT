/*
** ###################################################################
**     Processors:          MIMXRT798SGAWBR_cm33_core0
**                          MIMXRT798SGFOB_cm33_core0
**                          MIMXRT798SGVKB_cm33_core0
**
**     Compilers:
**                          GNU C Compiler
**                          IAR ANSI C/C++ Compiler for ARM
**                          Keil ARM C/C++ Compiler
**                          MCUXpresso Compiler
**
**     Reference manual:    iMXRT700RM Rev.5, 10/2025
**     Version:             rev. 6.0, 2025-12-29
**     Build:               b260429
**
**     Abstract:
**         CMSIS Peripheral Access Layer for MIMXRT798S_cm33_core0
**
**     Copyright 1997-2016 Freescale Semiconductor, Inc.
**     Copyright 2016-2026 NXP
**     SPDX-License-Identifier: BSD-3-Clause
**
**     http:                 www.nxp.com
**     mail:                 support@nxp.com
**
**     Revisions:
**     - rev. 1.0 (2022-09-15)
**         Initial version.
**     - rev. 2.0 (2024-05-28)
**         Rev2 DraftA.
**     - rev. 3.0 (2024-10-29)
**         Change the device header file from single flat file to multiple files based on peripherals,
**         each peripheral with dedicated header file located in periphN folder.
**     - rev. 4.0 (2025-06-06)
**         B0 initial version
**     - rev. 5.0 (2025-11-13)
**         Add puf/sdadc irq and cache64 compatibility macros to common header.
**     - rev. 5.1 (2025-12-08)
**         Update RM version and add pdm irq for hifi1/hifi4.
**     - rev. 6.0 (2025-12-29)
**         Add new part number.
**
** ###################################################################
*/

/*!
 * @file MIMXRT798S_cm33_core0.h
 * @version 6.0
 * @date 2025-12-29
 * @brief CMSIS Peripheral Access Layer for MIMXRT798S_cm33_core0
 *
 * CMSIS Peripheral Access Layer for MIMXRT798S_cm33_core0
 */

#if !defined(MIMXRT798S_cm33_core0_H_)  /* Check if memory map has not been already included */
#define MIMXRT798S_cm33_core0_H_

/* IP Header Files List */
#include "./periph/PERI_PERI_ADC.h"
#include "./periph/PERI_PERI_AHBSC0.h"
#include "./periph/PERI_PERI_AHBSC3.h"
#include "./periph/PERI_PERI_AHBSC4.h"
#include "./periph/PERI_PERI_CACHE64_CTRL.h"
#include "./periph/PERI_PERI_CACHE64_POLSEL.h"
#include "./periph/PERI_PERI_CDOG.h"
#include "./periph/PERI_PERI_CLKCTL0.h"
#include "./periph/PERI_PERI_CLKCTL2.h"
#include "./periph/PERI_PERI_CLKCTL3.h"
#include "./periph/PERI_PERI_CLKCTL4.h"
#include "./periph/PERI_PERI_CMP.h"
#include "./periph/PERI_PERI_CRC.h"
#include "./periph/PERI_PERI_CTIMER.h"
#include "./periph/PERI_PERI_DEBUG_MAILBOX.h"
#include "./periph/PERI_PERI_DMA.h"
#include "./periph/PERI_PERI_ELS.h"
#include "./periph/PERI_PERI_FLEXIO.h"
#include "./periph/PERI_PERI_FREQME.h"
#include "./periph/PERI_PERI_FRO.h"
#include "./periph/PERI_PERI_GDET.h"
#include "./periph/PERI_PERI_GLIKEY.h"
#include "./periph/PERI_PERI_GPIO.h"
#include "./periph/PERI_PERI_I2S.h"
#include "./periph/PERI_PERI_I3C.h"
#include "./periph/PERI_PERI_INPUTMUX0.h"
#include "./periph/PERI_PERI_IOPCTL0.h"
#include "./periph/PERI_PERI_IOPCTL1.h"
#include "./periph/PERI_PERI_IOPCTL2.h"
#include "./periph/PERI_PERI_ITRC.h"
#include "./periph/PERI_PERI_JPEGDEC.h"
#include "./periph/PERI_PERI_JPGDECWRP.h"
#include "./periph/PERI_PERI_LCDIF.h"
#include "./periph/PERI_PERI_LPI2C.h"
#include "./periph/PERI_PERI_LPSPI.h"
#include "./periph/PERI_PERI_LPUART.h"
#include "./periph/PERI_PERI_LP_FLEXCOMM.h"
#include "./periph/PERI_PERI_MIPI_DSI_HOST.h"
#include "./periph/PERI_PERI_MMU.h"
#include "./periph/PERI_PERI_MRT.h"
#include "./periph/PERI_PERI_MU.h"
#include "./periph/PERI_PERI_NIC.h"
#include "./periph/PERI_PERI_OCOTP.h"
#include "./periph/PERI_PERI_OSC32KNP.h"
#include "./periph/PERI_PERI_OSCCA.h"
#include "./periph/PERI_PERI_OSTIMER.h"
#include "./periph/PERI_PERI_PDM.h"
#include "./periph/PERI_PERI_PINT.h"
#include "./periph/PERI_PERI_PKC.h"
#include "./periph/PERI_PERI_PMC.h"
#include "./periph/PERI_PERI_PNGDEC.h"
#include "./periph/PERI_PERI_PUF.h"
#include "./periph/PERI_PERI_PVTS.h"
#include "./periph/PERI_PERI_RSTCTL0.h"
#include "./periph/PERI_PERI_RSTCTL2.h"
#include "./periph/PERI_PERI_RSTCTL3.h"
#include "./periph/PERI_PERI_RSTCTL4.h"
#include "./periph/PERI_PERI_RTC.h"
#include "./periph/PERI_PERI_SCT.h"
#include "./periph/PERI_PERI_SDADC.h"
#include "./periph/PERI_PERI_SEMA42.h"
#include "./periph/PERI_PERI_SLEEPCON0.h"
#include "./periph/PERI_PERI_SYSCON0.h"
#include "./periph/PERI_PERI_SYSCON2.h"
#include "./periph/PERI_PERI_SYSCON3.h"
#include "./periph/PERI_PERI_SYSCON4.h"
#include "./periph/PERI_PERI_SYSPM.h"
#include "./periph/PERI_PERI_TRNG.h"
#include "./periph/PERI_PERI_USB.h"
#include "./periph/PERI_PERI_USBHSDCD.h"
#include "./periph/PERI_PERI_USBNC.h"
#include "./periph/PERI_PERI_USBPHY.h"
#include "./periph/PERI_PERI_USDHC.h"
#include "./periph/PERI_PERI_UTICK.h"
#include "./periph/PERI_PERI_WWDT.h"
#include "./periph/PERI_PERI_XCACHE.h"
#include "./periph/PERI_PERI_XSPI.h"

#endif  /* #if !defined(MIMXRT798S_cm33_core0_H_) */
