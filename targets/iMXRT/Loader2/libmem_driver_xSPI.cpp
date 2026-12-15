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


#include "libmem_driver_xSPI.h"
#if defined XSPI0 || defined XSPI1 || defined XSPI2
	#include "libmem_Tools.h"
	#include "libmem_callbacks.h"

	#include "FlexSPI_Generic.h"
	#include "FlexSPI_Adesto.h"
	#include "FlexSPI_Macronix.h"
	#include "FlexSPI_Winbond.h"
	#include "FlexSPI_ISSI.h"
	#include "FlexSPI_Spansion.h"
	#include "FlexSPI_Micron.h"
	#include "FlexSPI_Helper.h"

	#include "fsl_power.h"
	#include "fsl_xspi.h"


	namespace Xspi
	{
		namespace
		{
			constexpr size_t FlashSize {0x10000}; /* 64MB/KByte */
			constexpr size_t PageSize  {    256};
			xspi_device_ddr_config_t FlashDDrConfig
			{
				.enableDdr                 = true,
				.ddrDataAlignedClk         = kXSPI_DDRDataAlignedWith2xInternalRefClk,
				.enableByteSwapInOctalMode = false,
			};
			/*!
			* @brief Configuration for MX25UW51345GXD100.
			* 
			* General Features:
			*      - Density: 512 Mb
			*      - Page Size: 256 byte
			*      - Support Data strobe signal
			*      - Maximum frequency(DDR mode):
			*          - Single I/O mode: 133MHz
			*          - Octal I/O mode:  200MHz
			*/
			xspi_device_config_t DeviceConfig
			{
				.xspiRootClk           = 0,  /*!< Set target specific in Libmem_InitializeDriver_xSPI, after the clock is configured */
				.enableCknPad          = false,  /*!< Do not support differential clock */      
				.deviceInterface       = kXSPI_StrandardExtendedSPI,  /*!< Support Single IO and Octal IO */
				.interfaceSettings
				{
					.strandardExtendedSPISettings
					{
						.pageSize      = PageSize,   /*!< 256 byte page buffer. */
					},
/*					.hyperBusSettings // union definition, would override strandardExtendedSPISettings.pageSize
					{
						.x16Mode       = kXSPI_x16ModeDisable,
						.enableVariableLatency = false,
						.forceBit10To1 = false,
						.pageSize      = PageSize,
					}*/
				},
				.CSHoldTime            = 3,
				.CSSetupTime           = 3,
				.sampleClkConfig
				{
					.sampleClkSource   = kXSPI_SampleClkFromDqsPadLoopback, // ToDo Check this // kXSPI_SampleClkFromExternalDQS,  /*!< Device support Data strobe signal.  */
					#if (defined(FSL_FEATURE_XSPI_HAS_DQS_LAT_EN) && FSL_FEATURE_XSPI_HAS_DQS_LAT_EN)
						.enableDQSLatency  = false,
					#endif
					.dllConfig
					{
						.dllMode       = kXSPI_AutoUpdateMode,
						.useRefValue   = true,
						.dllCustomPara
						{
							.bypassModePara
							{
								.delayElementCoarseValue = 0,
								.delayElementFineValue   = 0,
								.offsetDelayElementCount = 0,
								.enableHighFreq          = 0,
								.bypassModeReserved      = 0,
							},
/*							.autoUpdateModoPara // union definition, would override bypassModePara
							{
								.referenceCounter              = 0,
								.resolution                    = 0,
								.offsetDelayElementCount       = 0,
								.tDiv16OffsetDelayElementCount = 0,
								.enableHighFreq                = 0,
							} */
						},
						.dllCustomDelayTapNum = 0,
						.enableCdl8           = true,
					},
				},
				#if (defined(FSL_FEATURE_XSPI_HAS_DDR) && FSL_FEATURE_XSPI_HAS_DDR)
					.ptrDeviceDdrConfig    = &FlashDDrConfig,
				#endif
				.addrMode              = kXSPI_DeviceByteAddressable,
				.columnAddrWidth       = 0U,
				.enableCASInterleaving = false,
				.deviceSize
				{
					FlashSize,
					FlashSize,   // Single DIE flash, so deviceSize1 should equal to deviceSize0
				},
				.ptrDeviceRegInfo      = nullptr,      /*!< Not used in this example. */
			};
		} // namespace 
	} // namespace Xspi

	namespace Hyperflash
	{
	}

	namespace
	{
		// Define the structure of the Flash (Sector Count and Size)
		libmem_geometry_t geometry []
		{ // count - size
			{0x2000, 4096},
			{0, 0} 
		};

		inline int GetPageSize (MemoryType memType)
		{
			if (memType == MemoryType::Hyperflash)
				return HYPERFLASH_PAGE_SIZE;

			return QSPIFLASH_PAGE_SIZE;

		}
	}

	/*! Libmem_InitializeDriver_xSPI:
	\brief Initialize the FlexSPI interface for using as a SPI-interface
	\param base The Flex-SPI-base to use
	\param memType The Type of SPI-interface to use if possible
	\return LibmemStatus_t LibmemStaus_Success if the operation was successfully */
	LibmemStatus_t Libmem_InitializeDriver_xSPI (FlexSPI_Helper *base, enum MemoryType memType)
	{
	#if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT735S_cm33_core1_SERIES) || \
		 defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || \
		 defined(MIMXRT798S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES))
		// Clock source, divider and power domains are per instance. Every instance has its own PLL-PFD.
		switch (base->GetBaseAddr ())
		{
			#ifdef XSPI0
				case XSPI0_BASE:
				case XSPI0_BASE_NS:
					CLOCK_AttachClk (kMAIN_PLL_PFD1_to_XSPI0);
					CLOCK_SetClkDiv (kCLOCK_DivXspi0Clk, 1U);     // 400MHz
					POWER_DisablePD (kPDRUNCFG_APD_XSPI0);
					POWER_DisablePD (kPDRUNCFG_PPD_XSPI0);
					break;
			#endif
			#ifdef XSPI1
				case XSPI1_BASE:
				case XSPI1_BASE_NS:
					CLOCK_AttachClk (kMAIN_PLL_PFD2_to_XSPI1);
					CLOCK_SetClkDiv (kCLOCK_DivXspi1Clk, 1U);
					POWER_DisablePD (kPDRUNCFG_APD_XSPI1);
					POWER_DisablePD (kPDRUNCFG_PPD_XSPI1);
					break;
			#endif
			#ifdef XSPI2
				case XSPI2_BASE:
				case XSPI2_BASE_NS:
					CLOCK_AttachClk (kMAIN_PLL_PFD3_to_XSPI2);
					CLOCK_SetClkDiv (kCLOCK_DivXspi2Clk, 1U);
					POWER_DisablePD (kPDRUNCFG_APD_XSPI2);
					POWER_DisablePD (kPDRUNCFG_PPD_XSPI2);
					break;
			#endif
			default:
				return LibmemStaus_InvalidDevice;
		}
		POWER_ApplyPD   ();
		Xspi::DeviceConfig.xspiRootClk = 400000000;   // All instances run with 400MHz (see above) ToDo: Check if a call of CLOCK_GetXspiClkFreq would also work
	#elif (defined(MIMXRT2661_SERIES) || defined(MIMXRT2662_SERIES) || defined(MIMXRT2663_SERIES))
		// The xspiN_fclk-root is fed by the Sys-PLL DIV4 (500 MHz)
		//    xspiN_fclk         = SysPllDiv4 / FclkDivider          --> "2x" serial memory clock (ipg_clk_2xsfif)
		//    xspiN_fclk_divided = xspiN_fclk / SckDivider           --> SCK (ipg_clk_sfck, ipg_clk_sfif)
		// The 2x clock has to be exactly twice the SCK. With SckDivider = 1 the read datapath and the DQS-pad-loopback sampling corrupt the data.
		static constexpr uint8_t FclkDivider {2};
		static constexpr uint8_t SckDivider  {2};
		// Clock gate, clock root and dividers are per instance. The Sys-PLL (DIV4 root) is already running (BOARD_BootClockRUN).
		clock_ip_name_t gate {};
		clock_root_t    root {};
		uint8_t         mux  {};
		switch (base->GetBaseAddr ())
		{
			#ifdef XSPI0
				case XSPI0_BASE:
				case XSPI0_BASE_NS:
					gate = kCLOCK_MAIN_xspi0;
					root = kCLOCK_Root_MAIN_xspi0_fclk_divided;
					mux  = static_cast<uint8_t>(kCLOCK_XSPI0_ClockRoot_SYSPLLDIV4);
					break;
			#endif
			#ifdef XSPI1
				case XSPI1_BASE:
				case XSPI1_BASE_NS:
					gate = kCLOCK_MAIN_xspi1;
					root = kCLOCK_Root_MAIN_xspi1_fclk_divided;
					mux  = static_cast<uint8_t>(kCLOCK_XSPI1_ClockRoot_SYSPLLDIV4);
					break;
			#endif
			default:
				return LibmemStaus_InvalidDevice;
		}

		// The gate has to be open before the registers of the controller can be accessed
		CLOCK_EnableClock (gate);

		// Quiesce the controller: block new AHB prefetches, abort running ones and wait until it is idle.
		// The module must be disabled while its clock is switched. The prefetch gets re-enabled by XSPI_Init.
		base->SPTRCLR |= XSPI_SPTRCLR_PREFETCH_DIS_MASK;
		base->SPTRCLR |= XSPI_SPTRCLR_ABRT_CLR_MASK;
		for (uint32_t timeout = 0; (base->SR & (XSPI_SR_BUSY_MASK | XSPI_SR_AHB_ACC_MASK | XSPI_SR_IP_ACC_MASK)) != 0 && timeout < 1000000UL; timeout++)
			;
		base->MCR |= XSPI_MCR_MDIS_MASK;

		// Select the source and set both dividers (CLOCK_SetRootClock expects the actual divider values)
		const clock_root_config_t rootConfig
		{
			.clockShutdown = false,
			.mux           = mux,
			.div           = FclkDivider,
			.sndDiv        = SckDivider,
		};
		CLOCK_SetRootClock (root, &rootConfig);

		// CLOCK_GetRootClockFreq returns the frequency of the xspiN_fclk_divided (=SCK). The driver needs the 2x clock (xspiN_fclk)
		const uint32_t sckFrequency = CLOCK_GetRootClockFreq (root);
		if (sckFrequency == 0)
		{
			DebugPrint ("xSPI clock not running\r\n");
			return LibmemStaus_InvalidDevice;
		}
		Xspi::DeviceConfig.xspiRootClk = sckFrequency * SckDivider;   // 250MHz (SCK = 125MHz)
	#endif

		xspi_ahb_access_config_t xspiAhbAccessConfig
		{
			.buffer
			{
				{
					.masterId               = 0,
					.enaPri
					{
						.enablePriority     = false,
					},
					.bufferSize             = 0x80U,
					.ptrSubBuffer0Config    = nullptr,
					.ptrSubBuffer1Config    = nullptr,
					.ptrSubBuffer2Config    = nullptr,
					.ptrSubBuffer3Config    = nullptr,
				},
				{
					.masterId               = 1,
					.enaPri
					{
						.enablePriority     = false,
					},
					.bufferSize             = 0x80U,
					.ptrSubBuffer0Config    = nullptr,
					.ptrSubBuffer1Config    = nullptr,
					.ptrSubBuffer2Config    = nullptr,
					.ptrSubBuffer3Config    = nullptr,
				},
				{
					.masterId               = 2,
					.enaPri
					{
						.enableAllMaster    = false,
					},
					.bufferSize             = 0x80U,
					.ptrSubBuffer0Config    = nullptr,
					.ptrSubBuffer1Config    = nullptr,
					.ptrSubBuffer2Config    = nullptr,
					.ptrSubBuffer3Config    = nullptr,
				},
				{
					.masterId               = 3,
					.enaPri
					{
						.enablePriority     = true,
					},
					.bufferSize             = 0x80U,
					.ptrSubBuffer0Config    = nullptr,
					.ptrSubBuffer1Config    = nullptr,
					.ptrSubBuffer2Config    = nullptr,
					.ptrSubBuffer3Config    = nullptr,
				},
			},
			.ARDSeqIndex               = LUT_ReadArray,
			.enableAHBPrefetch         = true,
			.enableAHBBufferWriteFlush = true,
			.ahbSplitSize              = kXSPI_AhbSplitSizeDisabled,
			.ahbAlignment              = kXSPI_AhbAlignmentNoLimit,
			.ptrAhbWriteConfig         = nullptr,
			.ahbErrorPayload
			{
				.highPayload           = 0x5A5A5A5AUL,
				.lowPayload            = 0x5A5A5A5AUL
			},
			#if (defined(FSL_FEATURE_XSPI_HAS_WRTER_EN_BIT) && FSL_FEATURE_XSPI_HAS_WRTER_EN_BIT)
				.enableWriteTerminate = true,
			#endif                         /* FSL_FEATURE_XSPI_HAS_WRTER_EN_BIT */
		};
		xspi_ip_access_config_t xspiIpAccessConfig
		{
			.ptrSfpMdadConfig               = nullptr,
			.ptrSfpFradConfig               = nullptr, // Disable SFD feature for now
			.sfpArbitrationLockTimeoutValue = 0xFFFFFFUL,
			.ipAccessTimeoutValue           = 0xFFFFFFFFUL
		};
		const xspi_config_t config
		{
			#if (defined(FSL_FEATURE_XSPI_HAS_END_CFG) && FSL_FEATURE_XSPI_HAS_END_CFG)
				.byteOrder = kXSPI_64BitLE,
			#endif
			#if (defined(FSL_FEATURE_XSPI_HAS_DOZE_MODE) && FSL_FEATURE_XSPI_HAS_DOZE_MODE)
				.enableDoze         = false,
			#endif
			.ptrAhbAccessConfig = &xspiAhbAccessConfig,
			.ptrIpAccessConfig  = &xspiIpAccessConfig
		};

		#if defined(CACHE64_CTRL0_BASE)
			// Disable the caches. Otherwise written data may not be visible
			XSPI_Cache64_DisableCache (CACHE64_CTRL0_NS);
			XSPI_Cache64_DisableCache (CACHE64_CTRL1_NS);
		#elif defined(CMPT__LLC)
			// Disable the caches. Otherwise written data may not be visible
			// The L1 caches (only if enabled) first, then the last-level cache (LLC), which caches the XSPI aperture.
			// The loader runs from ITCM, so switching off the LLC does not affect the code fetch.
			if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U)
				SCB_DisableDCache ();	// cleans, invalidates and disables the L1 data cache
			if ((SCB->CCR & SCB_CCR_IC_Msk) != 0U)
				SCB_DisableICache ();
			CMPT__LLC->CCUCTCR &= ~(LLC_CCUCTCR_LOOKUPEN_MASK | LLC_CCUCTCR_FILLEN_MASK);
			__DSB ();
			__ISB ();
		#endif

		// The Quad-SPI/Octa-SPI decision is made by the memory type passed by the host (like in the FlexSPI driver).
		// Only a DDR memory gets the DDR configuration. A Quad-SPI memory runs in SDR mode and has no data strobe.
		const bool ddrMemory = IsDdrMemory (memType);
		#if (defined(FSL_FEATURE_XSPI_HAS_DDR) && FSL_FEATURE_XSPI_HAS_DDR)
			Xspi::DeviceConfig.ptrDeviceDdrConfig = ddrMemory ? &Xspi::FlashDDrConfig : nullptr;
		#endif
		Xspi::DeviceConfig.sampleClkConfig.dllConfig.enableCdl8 = ddrMemory;

		// ToDo: Open points for the Quad-SPI flash of the iMXRT2660 (W25H512NW), to be verified on the hardware:
		//   - Pin drive strength: The SDK example uses 33 Ohm (0x3000/0x3080/0x3090), pin_mux.cpp uses 50 Ohm and the high-speed mode.
		//   - Flash left in QPI mode (4-4-4): The SDK example sends "Reset Enable" (0x66) and "Reset Memory" (0x99) on 4 pads
		//     before the first SPI command. The JEDEC-reset by GPIO in Init_Libmem may not be sufficient.
		//   - Winbond LUT (FlexSPI_Winbond.h) not touched yet, as it works on the other boards. The SDK differs in:
		//       * Read Status Register 3: 8 clocks dummy between command and data (otherwise the XSPI may stall). Unknown if the
		//         behavior is generic or specific for the iMXRT2660. ERR052528 (minimum read size of 8 bytes) is generic for the XSPI.
		//       * Fast Read Quad I/O: SDK uses 0xEC (1-4-4, 4-byte address) with a mode phase (2 clocks) + 4 dummy clocks, we use 0xEB with 6 dummy clocks.

		XSPI_Init            (base, &config);
		XSPI_SetDeviceConfig (base, &Xspi::DeviceConfig);
		XSPI_UpdateLUT       (base, 0, &Generic::LUT_SPI.front(), Generic::LUT_SPI.size()); // Update LUT table


		uint32_t flashSize {};
		// Reconfigure the interface according to the gathered flash information and configuration
		if (memType == MemoryType::Hyperflash)
		{
			// ToDo: We need to implement this
		}
		else if (memType == MemoryType::Hyperram)
		{
			// ToDo: We need to implement this
		}
		else
		{
			DeviceInfo info {};
			status_t status {};
			// ##########################
			// Copied - maybe place in a function
			// Get the JEDEC Informations
			static const std::array<status_t (*) (FlexSPI_Helper &, DeviceInfo &), 4> JedecReader
			{
				[](FlexSPI_Helper &b, DeviceInfo &i){return b.ReadJEDEC (&i);},
				Macronix::TryDetect,
				ISSI::TryDetect,
				Micron::TryDetect
			};
			for (auto reader : JedecReader)
			{
				status = reader (*base, info);
				if (status == kStatus_Success && info.ManufactureID != ManufactureID_UNDEF)
					break;
			}

			if (status != kStatus_Success || info.ManufactureID == ManufactureID_UNDEF)
			{
				DebugPrint ("JEDEC read Error\r\n");
				return LibmemStaus_InvalidDevice;
			}

			// Check for the Manufacture-ID and adapt the Configuration
			LibmemStatus_t res = LibmemStaus_Success;
			switch (info.ManufactureID)
			{
				case ManufactureID_AdestoTechnologies:
				case ManufactureID_Atmel:		// Renesas
					res = Adesto::Initialize (*base, memType, info);
					break;
				case ManufactureID_Nexcom:		// Winbond
					res = Winbond::Initialize (*base, memType, info);
					break;
				case ManufactureID_Macronix:	// Macronix
					res = Macronix::Initialize (*base, memType, info);
					break;
				case ManufactureID_Lucent:		// ISSI
					res = ISSI::Initialize (*base, memType, info);
					break;
				case ManufactureID_MicronTechnology:
					res = Micron::Initialize (*base, memType, info);
					break;
				default:
					DebugPrint ("unknown Flash-memory\r\n");
					return LibmemStaus_InvalidDevice;
			}

			if (res != LibmemStaus_Success)
				return res;
			// copy end
			// ###############################################################


			// Use the size information from the JEDEC-information to configure the interface
			flashSize = CalculateCapacity_KBytes (info.Capacity);
			Xspi::DeviceConfig.deviceSize[0] = flashSize;
			Xspi::DeviceConfig.deviceSize[1] = flashSize;
			geometry[0].count = flashSize / (geometry[0].size / 1024);
			flashSize *= 1024;	// Convert kBytes to bytes

			// To achieve high speeds with DDR memories - always use DQS. A Quad-SPI memory in SDR mode has no DQS
			// and keeps the sampling from the DQS pad loopback
			if (ddrMemory)
				Xspi::DeviceConfig.sampleClkConfig.sampleClkSource = kXSPI_SampleClkFromExternalDQS;
			XSPI_SetDeviceConfig (base, &Xspi::DeviceConfig); // changing the clock requires reinitialization
		}

		// ProgramPage hands the page buffer to the xSPI driver as an array of words
		alignas(uint32_t) static uint8_t writeBuffer[HYPERFLASH_PAGE_SIZE];
		LibmemDriver *FlashHandle = LibmemDriver::GetDriver ();
		// No use of the extended driver callbacks as the external Flash is memorry mapped. We use direct access for reading
//		libmem_register_driver (FlashHandle, GetBaseAddress(base), flashSize, &geometry[0], nullptr, &DriverFunctions, &DriverFunctions_Extended);
		libmem_register_driver (FlashHandle, base->GetAmbaAddress (), flashSize, &geometry[0], nullptr, &Xspi::DriverFunctions, nullptr);
		int err = libmem_driver_paged_write_init (&FlashHandle->PageWriteControlBlock, &writeBuffer[0], GetPageSize (memType), Xspi::ProgramPage, 4, 0);
		FlashHandle->user_data = reinterpret_cast<uint32_t>(base);
		DebugPrintf ("Driver: 0x%08X + 0x%X, %d sectors of %d bytes, page %d\r\n", FlashHandle->start, flashSize, geometry[0].count, geometry[0].size, GetPageSize (memType));

		uint8_t *AliasAddress = base->GetAmbaAliasAddress ();
		if (AliasAddress != nullptr && err == LIBMEM_STATUS_SUCCESS)
		{
			FlashHandle = LibmemDriver::GetDriver ();
			libmem_register_driver (FlashHandle, AliasAddress, flashSize, &geometry[0], nullptr, &Xspi::DriverFunctions, nullptr);
			err = libmem_driver_paged_write_init (&FlashHandle->PageWriteControlBlock, &writeBuffer[0], GetPageSize (memType), Xspi::ProgramPage, 4, 0);
			FlashHandle->user_data = reinterpret_cast<uint32_t>(base);
			DebugPrint ("### Add Driver for Alias\r\n");
		}

		return static_cast<LibmemStatus_t>(err);
	}

#endif  // defined XSPI0 || defined XSPI1 || defined XSPI2