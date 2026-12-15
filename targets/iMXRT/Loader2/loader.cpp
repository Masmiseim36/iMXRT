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

extern "C"
{
	#include <libmem.h>
	#include <libmem_loader.h>
}
#include <cstdio>

#include "libmem_Tools.h"
#include "libmem_driver_FlexSPI.h"
#include "libmem_driver_xSPI.h"
#include "FlexSPI_Helper.h"
#include "DebugPrint.h"
#include "board.h"


enum LibmemStatus Init_Libmem (FlexSPI_Helper *base, MemoryType memoryType);

uint32_t Compare (const uint32_t *memPointer, uint32_t Comp, size_t size)
{
	uint32_t errorCounter = 0;
	for (size_t i=0; i<size/sizeof(uint32_t); i++)
	{
		if (memPointer[i] != Comp)
			errorCounter++;
	}
	return errorCounter;
}

uint32_t Compare (const uint32_t *memPointer, const uint32_t *pComp, size_t size)
{
	uint32_t errorCounter = 0;
	for (size_t i=0; i<size/sizeof(uint32_t); i++)
	{
		if (memPointer[i] != pComp[i])
			errorCounter++;
	}
	return errorCounter;
}

/*! FirstMismatch:
\brief Byte offset of the first deviating word, or size when everything matches. The offset tells
in which page the deviation starts, which is what distinguishes a broken write from a broken
read-modify-write */
size_t FirstMismatch (const uint32_t *memPointer, const uint32_t *pComp, size_t size)
{
	for (size_t i=0; i<size/sizeof(uint32_t); i++)
	{
		if (memPointer[i] != pComp[i])
			return i * sizeof(uint32_t);
	}
	return size;
}

// Shared by both tests, which run one after the other. Four sectors worth of data, so a write
// spans more than a single sector
static std::array<uint32_t, 4096> buffer;

void ExecuteTest (uint32_t *memPointer)
{
	const size_t testSize = buffer.size () * sizeof(uint32_t);

	uint8_t *erase_start = nullptr;
	size_t erase_size    = 0;
	LibmemStatus_t res   = static_cast<LibmemStatus_t>(libmem_erase (reinterpret_cast<uint8_t *>(memPointer), testSize, &erase_start, &erase_size));
	if (res != LIBMEM_STATUS_SUCCESS)
	{
		DebugPrintf ("Error '%s' occurred\r\n", Libmem_GetErrorString (res));
		__BKPT(1);
	}
	res = static_cast<LibmemStatus_t>(libmem_flush ());

	// Check if everything is erased. Check the requested range and not erase_size, as a reported
	// erase_size of zero would make this check pass without looking at a single word
	libmem_read (reinterpret_cast<uint8_t *>(buffer.data()), reinterpret_cast<const uint8_t *>(memPointer), testSize);
	uint32_t errorCounter = Compare (memPointer, 0xFFFFFFFF, testSize);
	if (errorCounter > 0)
	{
		DebugPrintf ("Invalid memory-chunks on erase: %d\r\n", errorCounter);
		__BKPT(2);
	}

	// Initialize the array with test data
	for (size_t i=0; i<sizeof(buffer)/sizeof(buffer[0]); i++)
		buffer[i] = reinterpret_cast<uint32_t>((buffer.data ()) + i);
	res = static_cast<LibmemStatus_t>(libmem_write (reinterpret_cast<uint8_t *>(memPointer), (uint8_t *)buffer.data (), testSize));
	if (res != LIBMEM_STATUS_SUCCESS)
	{
		DebugPrintf ("Write error '%s'\r\n", Libmem_GetErrorString (res));
		__BKPT(3);
	}
	res = static_cast<LibmemStatus_t>(libmem_flush ());
	if (res != LIBMEM_STATUS_SUCCESS)
	{
		DebugPrintf ("Flush error '%s'\r\n", Libmem_GetErrorString (res));
		__BKPT(4);
	}

	errorCounter = Compare (memPointer, &buffer[0], sizeof (buffer));
	if (errorCounter > 0)
	{
		DebugPrintf ("Invalid memory-chunks on write %d\r\n", errorCounter);
		__BKPT(5);
	}
}

// ExecuteTest writes one page aligned block of whole pages. For such a write libmem bypasses its
// page buffer and hands our source pointer straight to ProgramPage, so the read-modify-write path
// is never taken. The RPC loader gets the image in chunks sized by the free SRAM, which is not a
// multiple of the page size, so from the second chunk on every page goes through the page buffer
// and gets preloaded from the flash first. ExecuteChunkedTest reproduces that access pattern at
// the same address, which leaves the access pattern as the only difference between the two tests.
static constexpr size_t RpcChunkSize = 1000;

void ExecuteChunkedTest (uint32_t *memPointer)
{
	const size_t testSize = buffer.size () * sizeof(uint32_t);
	uint8_t *const flash  = reinterpret_cast<uint8_t *>(memPointer);

	uint8_t *erase_start = nullptr;
	size_t erase_size    = 0;
	LibmemStatus_t res   = static_cast<LibmemStatus_t>(libmem_erase (flash, testSize, &erase_start, &erase_size));
	if (res != LIBMEM_STATUS_SUCCESS)
	{
		DebugPrintf ("Chunked: erase error '%s'\r\n", Libmem_GetErrorString (res));
		__BKPT(6);
	}
	res = static_cast<LibmemStatus_t>(libmem_flush ());

	uint32_t errorCounter = Compare (memPointer, 0xFFFFFFFF, testSize);
	if (errorCounter > 0)
	{
		DebugPrintf ("Chunked: %d words not erased\r\n", errorCounter);
		__BKPT(7);
	}

	// Encode the word index in every value, so a memory dump shows where a deviating word came from
	for (size_t i=0; i<buffer.size (); i++)
		buffer[i] = 0xA5A50000U | static_cast<uint32_t>(i);

	const uint8_t *const source = reinterpret_cast<const uint8_t *>(buffer.data ());
	for (size_t offset=0; offset<testSize; offset+=RpcChunkSize)
	{
		const size_t chunk = (testSize - offset) < RpcChunkSize ? (testSize - offset) : RpcChunkSize;
		res = static_cast<LibmemStatus_t>(libmem_write (flash + offset, source + offset, chunk));
		if (res != LIBMEM_STATUS_SUCCESS)
		{
			DebugPrintf ("Chunked: write error '%s' at offset 0x%X\r\n", Libmem_GetErrorString (res), offset);
			__BKPT(8);
		}
	}
	res = static_cast<LibmemStatus_t>(libmem_flush ());
	if (res != LIBMEM_STATUS_SUCCESS)
	{
		DebugPrintf ("Chunked: flush error '%s'\r\n", Libmem_GetErrorString (res));
		__BKPT(9);
	}

	errorCounter = Compare (memPointer, &buffer[0], testSize);
	if (errorCounter > 0)
	{
		DebugPrintf ("Chunked: %d wrong words, first at offset 0x%X\r\n", errorCounter, FirstMismatch (memPointer, &buffer[0], testSize));
		__BKPT(10);
	}
}

//static constexpr uint32_t FourMegabyteOffset = 4 * 1024 * 1024;
static constexpr uint32_t TwoMegabyteOffset = 2 * 1024 * 1024;

void InitializeAndTest (FlexSPI_Helper *base, MemoryType memoryType)
{
	const LibmemStatus res = Init_Libmem (base, memoryType);
	if (res == LibmemStaus_Success)
	{
		ExecuteTest        ((uint32_t *)(base->GetAmbaAddress () + TwoMegabyteOffset));
		ExecuteChunkedTest ((uint32_t *)(base->GetAmbaAddress () + TwoMegabyteOffset));
	}
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmain"
int main ([[maybe_unused]]uint32_t flags, [[maybe_unused]]uint32_t param)
{
#pragma GCC diagnostic pop
	BOARD_ConfigMPU     ();
//	BOARD_BootClockGate ();
	BOARD_BootClockRUN  ();
	ConfigUart ();
	DebugPrint ("Hello iMXRT Loader\r\n");

	enum LibmemStatus res {LibmemStaus_Success};
	#ifdef DEBUG
		// some test code, because the loader can not be debugged while using it in real scenarios
		#ifdef FLEXSPI
			InitializeAndTest (static_cast<FlexSPI_Helper *>(FLEXSPI), MemoryType::QuadSPI); // MemoryType::Hyperflash - MemoryType::OctaSPI_DDR - MemoryType::QuadSPI
		#endif
		#ifdef FLEXSPI0
			InitializeAndTest (static_cast<FlexSPI_Helper *>(FLEXSPI0), MemoryType::OctaSPI_DDR);
		#endif
		#ifdef FLEXSPI1
			InitializeAndTest (static_cast<FlexSPI_Helper *>(FLEXSPI1), MemoryType::OctaSPI_DDR);
		#endif
		#ifdef FLEXSPI2
			InitializeAndTest (static_cast<FlexSPI_Helper *>(FLEXSPI2), MemoryType::QuadSPI);
		#endif
		#ifdef XSPI0
			#if (defined(MIMXRT2661_SERIES) || defined(MIMXRT2662_SERIES) || defined(MIMXRT2663_SERIES))
				// The iMXRT2660-EVK has a Quad-SPI flash (Winbond W25H512NW) connected to XSPI0
				InitializeAndTest (static_cast<FlexSPI_Helper *>(XSPI0), MemoryType::QuadSPI);
			#else
				InitializeAndTest (static_cast<FlexSPI_Helper *>(XSPI0), MemoryType::OctaSPI_DDR); // MemType_Hyperflash - MemType_OctaSPI_DDR - MemType_QuadSPI
			#endif
		#endif
		#ifdef XSPI1
			InitializeAndTest (static_cast<FlexSPI_Helper *>(XSPI1), MemoryType::QuadSPI); // MemType_Hyperflash - MemType_OctaSPI_DDR - MemType_QuadSPI
		#endif
		#ifdef XSPI2
			InitializeAndTest (static_cast<FlexSPI_Helper *>(XSPI2), MemoryType::QuadSPI); // MemType_Hyperflash - MemType_OctaSPI_DDR - MemType_QuadSPI
		#endif
	#else
		if (param != 0)
		{
			DebugPrintf ("libmem parameter: 0x%X\r\n", param);
			// Register iMX-RT internal FLASH driver
			#if defined FLEXSPI
				// devices with a single FlexSPI interface or two interfaces (imxRT106x)
				res = Init_Libmem (static_cast<FlexSPI_Helper *>(FLEXSPI), static_cast<MemoryType>(param & 0x0F));
				#if defined FLEXSPI2
					LibmemStatus res2 = Init_Libmem (static_cast<FlexSPI_Helper *>(FLEXSPI2), static_cast<MemoryType>((param & 0xF0) >> 4));
				#endif
				if (res == LibmemStatus_InvalidMemoryType
				#if defined FLEXSPI2
					&& res2 == LibmemStatus_InvalidMemoryType
				#endif
				)
			#elif defined FLEXSPI0
				// devices with one or two FlexSPI Interfaces counting from zero
				LibmemStatus res0 = Init_Libmem (static_cast<FlexSPI_Helper *>(FLEXSPI0), static_cast<MemoryType>(param & 0x0F));
				#if defined FLEXSPI1
					LibmemStatus_t res1 = Init_Libmem (static_cast<FlexSPI_Helper *>(FLEXSPI1), static_cast<MemoryType>((param & 0xF0) >> 4));
				#endif
				if (res0 == LibmemStatus_InvalidMemoryType 
				#if defined FLEXSPI1
					&& res1 == LibmemStatus_InvalidMemoryType
				#endif
				)
			#elif defined FLEXSPI1
				// devices with two FlexSPI Interfaces counting from one
				LibmemStatus res1 = Init_Libmem (static_cast<FlexSPI_Helper *>(FLEXSPI1), static_cast<MemoryType>(param & 0x0F));
				LibmemStatus res2 = Init_Libmem (static_cast<FlexSPI_Helper *>(FLEXSPI2), static_cast<MemoryType>((param & 0xF0) >> 4));
				if (res1 == LibmemStatus_InvalidMemoryType && res2 == LibmemStatus_InvalidMemoryType)
			#elif defined XSPI0
				// devices with xSPI interfaces instead of FlexSPI (iMXRT700)
				LibmemStatus resX0 = Init_Libmem (static_cast<FlexSPI_Helper *>(XSPI0), static_cast<MemoryType>(param & 0x0F));
				#if defined XSPI1
					LibmemStatus resX1 = Init_Libmem (static_cast<FlexSPI_Helper *>(XSPI1), static_cast<MemoryType>((param & 0xF0) >> 4));
				#endif
				if (resX0 == LibmemStatus_InvalidMemoryType
				#if defined XSPI1
					&& resX1 == LibmemStatus_InvalidMemoryType
				#endif
				)
			#endif
			{
				// No valid option for an Flash-memory-interface selected
				char errorString[64];
				sprintf (errorString, "No valid interface selected. Parameter: 0x%X\r\n", param);
				DebugPrint (errorString);
				libmem_rpc_loader_exit (LIBMEM_STATUS_NO_DRIVER, errorString);
				return LIBMEM_STATUS_INVALID_DEVICE;
			}
		} 
		else
		{
			DebugPrintf ("No or invalid libmem parameter: 0x%X\r\n", param);
			return LIBMEM_STATUS_INVALID_PARAMETER;
		}
	#endif

	// Start loader
	DebugPrint ("Start RPC loader\r\n");
	#pragma GCC diagnostic push
	#pragma GCC diagnostic ignored "-Warray-bounds"
	#ifdef INITIALIZE_TCM_SECTIONS
		//extern uint8_t __DTCM_segment_start__;
		extern uint8_t __DTCM_segment_used_end__[];
		extern uint8_t __DTCM_segment_end__[];
		res = static_cast<LibmemStatus>(libmem_rpc_loader_start (__DTCM_segment_used_end__, __DTCM_segment_end__ - 1));
	#else
		#if (defined(MIMXRT533S_SERIES) || defined(MIMXRT555S_SERIES) || defined(MIMXRT595S_cm33_SERIES)) || \
			(defined(MIMXRT633S_SERIES) || defined(MIMXRT685S_cm33_SERIES))
			extern uint8_t __SRAM_data_segment_used_end__[];
			extern uint8_t __SRAM_data_segment_end__[];
			res = static_cast<LibmemStatus>(libmem_rpc_loader_start (__SRAM_data_segment_used_end__, __SRAM_data_segment_end__ - 1));
		#else
			extern uint8_t __SRAM_segment_used_end__[];
			extern uint8_t __SRAM_segment_end__[];
			res = static_cast<LibmemStatus>(libmem_rpc_loader_start (__SRAM_segment_used_end__, __SRAM_segment_end__ - 1));
		#endif
	#endif
	#pragma GCC diagnostic pop

	// Terminate loader and return error String if an Error occurred
	if (res == LIBMEM_STATUS_SUCCESS)
	{
		DebugPrint ("RPC loader finished successfully\r\n");
		for (int i=0; i<1024*1024;i++)
			;
		libmem_rpc_loader_exit (res, nullptr);
	}
	else
	{
		char errorString[64];
		sprintf (&errorString[0], "Error '%s' occurred\r\n", Libmem_GetErrorString (res));
		DebugPrint (&errorString[0]);
		libmem_rpc_loader_exit (res, &errorString[0]);
	}

	return 0;
}



enum LibmemStatus Init_Libmem (FlexSPI_Helper *base, MemoryType memoryType)
{
	enum LibmemStatus status {LibmemStaus_Success};
	uint32_t trials = 0;

	if (memoryType == MemoryType::Invalid)
		return status;

//	PrintMemTypeInfor (memoryType);
	base->PerformJEDECReset ();

	do
	{
		// A small delay is need here
		for (int i=0; i<1000000; i++)
			__asm__ volatile("nop");

		base->InitializeSpiPins (memoryType);
		status =  Libmem_InitializeDriver_xSPI (base, memoryType);
		if (status != LibmemStaus_Success)
		{
			trials ++;
			base->PerformJEDECReset ();
		}
	}
	while (status != LibmemStaus_Success && trials < 3);
	return status;
}


#ifdef MIMXRT685S_cm33_SERIES
	void SystemInitHook (void)
	{
		CACHE64->CCR &= ~CACHE64_CTRL_CCR_ENCACHE_MASK; // disable the cache
	}
#endif


extern "C" void SysTick_Handler (void)
{
}
