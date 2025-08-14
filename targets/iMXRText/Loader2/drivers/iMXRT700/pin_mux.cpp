/** Loader for iMXRT-Family
Copyright (C) 2019-2026 Markus Klein
https://github.com/Masmiseim36/iMXRT

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

THIS SOFTWARE IS PROVIDED BY THE AUTHOR "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE. */
#include "fsl_common.h"
#include "fsl_iopctl.h"
#include "fsl_gpio.h"
#include "pin_mux.h"
#include <array>


#define IOPCTL_PIO_ANAMUX_DI        0x00u /*!< \brief Analog mux is disabled */
#define IOPCTL_PIO_DRIVE_100OHM     0x00u /*!< \brief Selects transmitter current drive 100ohm */
#define IOPCTL_PIO_FULLDRIVE_DI     0x00u /*!< \brief Normal drive */
#define IOPCTL_PIO_FUNC1            0x01u /*!< \brief Selects pin function 1 */
#define IOPCTL_PIO_FULLDRIVE_EN   0x0100u /*!< \brief Full drive enable */
#define IOPCTL_PIO_FUNC0            0x00u /*!< \brief Selects pin function 0 */
#define IOPCTL_PIO_FUNC5            0x05u /*!< \brief Selects pin function 5 */
#define IOPCTL_PIO_FUNC6            0x06u /*!< \brief Selects pin function 6 */
#define IOPCTL_PIO_INBUF_DI         0x00u /*!< \brief Disable input buffer function */
#define IOPCTL_PIO_INBUF_EN         0x40u /*!< \brief Enables input buffer function */
#define IOPCTL_PIO_INV_DI           0x00u /*!< \brief Input function is not inverted */
#define IOPCTL_PIO_PSEDRAIN_DI      0x00u /*!< \brief Pseudo Output Drain is disabled */
#define IOPCTL_PIO_PULLDOWN_EN      0x00u /*!< \brief Enable pull-down function */
#define IOPCTL_PIO_PUPD_DI          0x00u /*!< \brief Disable pull-up / pull-down function */
#define IOPCTL_PIO_SLEW_RATE_NORMAL 0x00u /*!< \brief Normal mode */


static constexpr uint32_t UartTx_PinConfig
{
	IOPCTL_PIO_FUNC1       | // Pin is configured as LP_FLEXCOMM0_P1
	IOPCTL_PIO_PUPD_DI     | // Disable pull-up / pull-down function
	IOPCTL_PIO_PULLDOWN_EN | // Enable pull-down function
	IOPCTL_PIO_INBUF_DI    | // Disable input buffer function
	IOPCTL_PIO_PSEDRAIN_DI | // Pseudo Output Drain is disabled
	IOPCTL_PIO_INV_DI      | // Input function is not inverted
	IOPCTL_PIO_DRIVE_100OHM  // Selects transmitter current drive 100ohm
};
static constexpr uint32_t UartRx_PinConfig
{
	IOPCTL_PIO_FUNC1       | // Pin is configured as LP_FLEXCOMM0_P0
	IOPCTL_PIO_PUPD_DI     | // Disable pull-up / pull-down function
	IOPCTL_PIO_PULLDOWN_EN | // Enable pull-down function
	IOPCTL_PIO_INBUF_EN    | // Enables input buffer function
	IOPCTL_PIO_PSEDRAIN_DI | // Pseudo Output Drain is disabled
	IOPCTL_PIO_INV_DI      | // Input function is not inverted
	IOPCTL_PIO_DRIVE_100OHM  // Selects transmitter current drive 100ohm
};

void BOARD_InitUARTPins (void)
{
	RESET_ClearPeripheralReset (kIOPCTL0_RST_SHIFT_RSTn);
	IOPCTL_PinMuxSet (1U, 0U, UartTx_PinConfig);
	IOPCTL_PinMuxSet (0U, 31U, UartRx_PinConfig);
}


static constexpr uint32_t FlexSPI_PinConfig
{
	IOPCTL_PIO_FUNC1       | // Pin is configured as XSPI0_SCK_A_N
	IOPCTL_PIO_PUPD_DI     | // Disable pull-up / pull-down function
	IOPCTL_PIO_PULLDOWN_EN | // Enable pull-down function
	IOPCTL_PIO_INBUF_EN    | // Enables input buffer function
	IOPCTL_PIO_PSEDRAIN_DI | // Pseudo Output Drain is disabled
	IOPCTL_PIO_INV_DI      | // Input function is not inverted
	IOPCTL_PIO_DRIVE_100OHM  // Selects transmitter current drive 100ohm
};

namespace
{
	struct XSPiPinConfig
	{
		std::array<uint8_t, 2> clock;
		std::array<uint8_t, 2> chipSelect;
		uint8_t dqs;
		std::array<uint8_t, 8> data;

		// For JEDEC Reset we need the GPIO configuration of chipselect, clock and data 0
		GPIO_Type *port;
		uint8_t portIndex;
	};

	const std::array<XSPiPinConfig, 3> XSpi_PinConfig
	{
		XSPiPinConfig //  XSPI0
		{
			{
				1U, 0U // XSPI0_SCK_A, XSPI0_SCK_A_N
			},
			{
				2U, 12U // XSPI0_PCS_A_0, XSPI0_PCS_A_1 - Used on evaluation Board
			},
			7U, // XSPI0_DQS_A_0
			{
				3U, 4U,  5U,  6U, // XSPI0_DATA_A0, XSPI0_DATA_A1, XSPI0_DATA_A2, XSPI0_DATA_A3
				8U, 9U, 10U, 11U  // XSPI0_DATA_A4, XSPI0_DATA_A5, XSPI0_DATA_A6, XSPI0_DATA_A7
			},
			GPIO6,
			6U
		},
		XSPiPinConfig //  XSPI1
		{
			{
				10U, 11U // XSPI1_SCLK0, XSPI1_SCLK0_N
			},
			{
				0U, 255 // XSPI1_SS0_N - not available
			},
			5U, // XSPI1_DQS0 - XSPI1_DQS1==> 16
			{
				 1U,  2U,   3U,  4U, // XSPI1_DATA0,  XSPI1_DATA1,  XSPI1_DATA2,  XSPI1_DATA3
				 6U,  7U,   8U,  9U  // XSPI1_DATA4,  XSPI1_DATA5,  XSPI1_DATA6,  XSPI1_DATA7
//				12U, 13U,  14U, 15U  // XSPI1_DATA8,  XSPI1_DATA9,  XSPI1_DATA10, XSPI1_DATA11
//				17U, 18U,  19U, 20U  // XSPI1_DATA12, XSPI1_DATA13, XSPI1_DATA14, XSPI1_DATA15
			},
			GPIO5,
			5U
		},
		XSPiPinConfig //  XSPI2
		{
			{
				10U, 11U // XSPI2_SCLK0, XSPI2_SCLK0_N
			},
			{
				0U, 255 // XSPI2_SS0_N - not available
			},
			5U, // XSPI2_DQS0 - XSPI2_DQS1==> 16
			{
				 1U,  2U,   3U,  4U, // XSPI2_DATA0,  XSPI2_DATA1,  XSPI2_DATA2,  XSPI2_DATA3
				 6U,  7U,   8U,  9U  // XSPI2_DATA4,  XSPI2_DATA5,  XSPI2_DATA6,  XSPI2_DATA7
//				12U, 13U,  14U, 15U  // XSPI2_DATA8,  XSPI2_DATA9,  XSPI2_DATA10, XSPI2_DATA11
//				17U, 18U,  19U, 20U  // XSPI2_DATA12, XSPI2_DATA13, XSPI2_DATA14, XSPI2_DATA15
			},
			GPIO4,
			4U
		}
	};

	void InitQuadSpi (const XSPiPinConfig &config)
	{
		RESET_ClearPeripheralReset (kIOPCTL0_RST_SHIFT_RSTn);
		IOPCTL_PinMuxSet (config.portIndex, config.clock[0],      FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.clock[1],      FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.chipSelect[0], FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.chipSelect[1], FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[0],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[1],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[2],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[3],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.dqs,           FlexSPI_PinConfig);
	}


	void InitOctaSpi (const XSPiPinConfig &config)
	{
		InitQuadSpi (config);

		IOPCTL_PinMuxSet (config.portIndex, config.data[4],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[5],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[6],       FlexSPI_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[7],       FlexSPI_PinConfig);
	}


	static constexpr uint32_t  Gpio_PinConfig
	{
		IOPCTL_PIO_FUNC0       | /* Pin is configured as PIO0_17 */
		IOPCTL_PIO_PUPD_DI     | /* Disable pull-up / pull-down function */
		IOPCTL_PIO_PULLDOWN_EN | /* Enable pull-down function */
		IOPCTL_PIO_INBUF_DI    | /* Disable input buffer function */
		IOPCTL_PIO_PSEDRAIN_DI | /* Pseudo Output Drain is disabled */
		IOPCTL_PIO_INV_DI      | /* Input function is not inverted */
		IOPCTL_PIO_DRIVE_100OHM  /* Selects transmitter current drive 100ohm */
	};

	/*! \brief Perform a JEDEC compatible reset sequence FlexSPI1 Port A */ 
	void PerformJEDECReset (const XSPiPinConfig &config)
	{
		gpio_pin_config_t jreset_pin_config {kGPIO_DigitalOutput, 1};

		// Configure the 3 pins used in JEDEC reset as GPIOs
		IOPCTL_PinMuxSet (config.portIndex, config.clock[0],      Gpio_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.chipSelect[0], Gpio_PinConfig);
		IOPCTL_PinMuxSet (config.portIndex, config.data[0],       Gpio_PinConfig);

		// Set the direction of 3 pins used in JEDEC reset to output
		GPIO_PinInit (config.port, config.chipSelect[0], &jreset_pin_config); // CS
		GPIO_PinInit (config.port, config.data[0],       &jreset_pin_config); // SI/IO0
		GPIO_PinInit (config.port, config.clock[0],      &jreset_pin_config); // SCK


		// Perform a reset sequence:
		// CS goes low 4 times with alternating values of SOUT
		// SCK is drive low or high and must stay in one state
		GPIO_PinWrite (config.port, config.clock[0], 0); // set SCK low
		for (uint32_t i = 0; i < 4; i++)
		{
			// drive CS low
			GPIO_PinWrite (config.port, config.chipSelect[0], 0);
			SDK_DelayAtLeastUs (1, SystemCoreClock);
			// drive SI low or high: alternate its state every iteration
			GPIO_PinWrite (config.port, config.data[0], (i & 1U));
			// drive CS high; SI state will be captured on the CS rising edge
			GPIO_PinWrite (config.port, config.chipSelect[0], 1);
			SDK_DelayAtLeastUs (1, SystemCoreClock);
		}

		SDK_DelayAtLeastUs (110, SystemCoreClock);
	}
}



void BOARD_InitQuadSPI0Pins (void)
{
	InitQuadSpi (XSpi_PinConfig[0]);
}

void BOARD_InitOctaSPI0Pins (void)
{
	InitOctaSpi (XSpi_PinConfig[0]);
}

void BOARD_PerformJEDECReset_xSPI0 (void)
{
	PerformJEDECReset (XSpi_PinConfig[0]);
}


void BOARD_InitQuadSPI1Pins (void)
{
	InitQuadSpi (XSpi_PinConfig[1]);
}

void BOARD_InitOctaSPI1Pins (void)
{
	InitOctaSpi (XSpi_PinConfig[1]);
}

void BOARD_PerformJEDECReset_xSPI1 (void)
{
	PerformJEDECReset (XSpi_PinConfig[1]);
}


void BOARD_InitQuadSPI2Pins (void)
{
	InitQuadSpi (XSpi_PinConfig[2]);
}

void BOARD_InitOctaSPI2Pins (void)
{
	InitOctaSpi (XSpi_PinConfig[2]);
}

void BOARD_PerformJEDECReset_xSPI2 (void)
{
	PerformJEDECReset (XSpi_PinConfig[1]);
}
