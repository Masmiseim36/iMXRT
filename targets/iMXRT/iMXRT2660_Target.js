/*****************************************************************************
 * iMXRT2660_Target.js
 *
 * CrossWorks (CrossStudio / CrossConnect) target script for the NXP i.MX RT2660
 * family (RT2661 / RT2662 / RT2663). Single core: Cortex-M85.
 * 
 * Copyright (C) 2019-2026 Markus Klein
 * https://github.com/Masmiseim36/iMXRT
 * 
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 * 
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * -------------------------------------------------------------------------
 * Overview
 * -------------------------------------------------------------------------
 * Based on the NXP LinkServer scripts RT2660_connect.scp and RT2660_reset.scp
 * (LinkServer 26.12.162).
 *
 * NOT TESTED ON HARDWARE. This script was written from the NXP scripts and the
 * reference manual (draft for early customers) only. Statements which are not
 * confirmed by the manual or the NXP scripts are marked with [A] (assumption).
 *
 * Debug access points (RM chapter 7, Table 46):
 *    AP 0  Debug mailbox (ISP-AP, DBGMB, ID register 0x002A0000)
 *    AP 2  SoC AHB-AP (system bus)
 *    AP 3  Cortex-M85 CPU0 (AHB-AP)                  <- the debug target
 *    AP 4  APB-AP to the CoreSight components (APBIC, 0x41F0_0000)
 *    AP 6  MDM-AP
 *
 * Memory accesses of the script use the secure alias of the Cortex-M85
 * (TrustZone): the secure addresses are the non-secure ones + 0x1000_0000
 * (RM 3.2), e.g. the ROM at 0x1080_0000 and POWERCON_SOC_CTRL at 0x5054_8000.
 *
 * What the script does (all in the Reset hook, see Reset_RT2660 ()):
 *    The boot ROM is not allowed to run into the application: the NXP script
 *    halts the core inside the ROM with a DWT instruction match on a "trap"
 *    address of the ROM (the ROM boot flow would otherwise jump into the XiP
 *    image and leave the external flash in an access mode which can not be
 *    read by SFDP any more). The ROM trap address depends on the ROM version.
 *    If the trap did not fire (e.g. the core was halted by something else),
 *    the SoC is brought into a defined state by hand (stack limits, MPU, NVIC).
 *    Before the SYSRESETREQ the warm reset escalation to a cold reset is disabled
 *    (RESETCON.RTO), after the reset the LLC is flushed (updated to the NXP
 *    LinkServer scripts 26.12.162).
 *
 * What the script does NOT do (differences to the NXP scripts):
 *    - The NXP scripts also clean and invalidate the L1 I/D caches of the
 *      Cortex-M85. This is not done here: the IDE handles the core caches.
 *    - The NXP connect script resets the chip while connecting. Here the
 *      Connect and GetPartName hooks do not touch the target, so attaching to
 *      a running application does not change its state. The reset is done in
 *      the Reset hook only.
 *    - The NXP reset script returns a reset context (PC, SP, XPSR, VTOR) to the
 *      debugger and performs a soft reset for RAM based applications. CrossWorks
 *      has no such interface; the application is started by the debugger.
 *    - The debug mailbox is not used (the NXP scripts do not use it either).
 *
 *****************************************************************************/


// Version of the boot ROM (secure alias) and the pointer to the trap address.
var ROM_VERSION_ADDRESS_RT2660       = 0x1082FFE8;
var ROM_TRAP_POINTER_ADDRESS_RT2660  = 0x1082FFEC;

// ROM version for which the trap address is known; for all other versions the
// ROM provides the address in ROM_TRAP_POINTER_ADDRESS_RT2660 (bit 0 = Thumb).
var ROM_VERSION_KNOWN_RT2660         = 0x54010000;
var ROM_TRAP_ADDRESS_KNOWN_RT2660    = 0x1080B872;

// DWT_FUNCTIONn value for the ROM trap (Armv8.1-M DWT):
//    bits  3:0  MATCH     = 0b0010  instruction address match
//    bits  5:4  ACTION    = 0b01    generate a debug event (halt the core)
//    bits 11:10 DATAVSIZE = 0b01    halfword (Thumb instruction)
// = 0x412, value of the NXP script.
var DWT_FUNCTION_DEBUG_EVENT_EXEC_RT2660 = 0x00000412;
var DWT_FUNCTION_MATCHED_RT2660          = 0x01000000;   // bit 24: comparator matched

// POWERCON_SOC_CTRL (secure alias) GPR_COLD_0. NXP: "Force cold boot on next
// reset: set bit 0". The meaning of the bit is not documented in the RM [A]
// (the register is reset by a cold reset only).
var POWERCON_GPR_COLD0_RT2660        = 0x50548080;
var POWERCON_GPR_COLD0_FORCE_COLD    = 0x00000001;

// RESETCON (secure alias), RTO - Reset Timeout. NXP: "Disable warm reset escalation
// to cold reset (RTO[RTIMEOUT]=0 disables the function). Without this, after 15
// consecutive warm resets the next warm reset is escalated to a cold reset which
// resets the debug logic and disconnects the debugger." [S: NXP comment, not measured]
// Every Reset hook issues a SYSRESETREQ, so it has to be cleared in every Reset.
var RESETCON_RTO_RT2660              = 0x50530038;
var RESETCON_RTO_RTIMEOUT_MASK_RT2660 = 0x00000FFF;   // bits 11:0 (CMSIS: RESETCON_RTO_RTIMEOUT_MASK)

// LLC (Last Level Cache, CMPT__LLC) as addressed by the NXP scripts (non-secure
// alias; the secure alias is 0x541A0000). It caches the XSPI0 / XSPI1 windows, stale
// lines make a freshly programmed flash sector read back as pre-erase data [S].
// The L1 caches of the Cortex-M85 are NOT handled here: the IDE takes care of them.
var LLC_BASE_RT2660                  = 0x441A0000;
var LLC_CCUCTCR_RT2660               = LLC_BASE_RT2660 + 0x010;   // bit 0 LOOKUPEN, bit 1 FILLEN
var LLC_CCUCTAR_RT2660               = LLC_BASE_RT2660 + 0x014;   // bits 2:0 EVICTACTV / FLUSHACTV (in-flight)
var LLC_CCUCMCR_RT2660               = LLC_BASE_RT2660 + 0x100;   // bits 3:0 MNTOP, bits 21:16 ARRAYID
var LLC_CCUCMAR_RT2660               = LLC_BASE_RT2660 + 0x104;   // bit 0 MNTOPACTV
var LLC_CCUCMWVR_RT2660              = LLC_BASE_RT2660 + 0x118;   // way mask (8 ways)
var LLC_CCUIDR_RT2660                = LLC_BASE_RT2660 + 0x1C0;   // identification, used as presence probe
var LLC_CCUCTCR_ENABLE_MASK_RT2660   = 0x00000003;
var LLC_CCUCTAR_BUSY_MASK_RT2660     = 0x00000007;
var LLC_CCUCMAR_MNTOPACTV_RT2660     = 0x00000001;
var LLC_MNTOP_FLUSH_RT2660           = 0x00000004;   // MNTOP=0100b: evict dirty lines, invalidate all lines
var LLC_WAY_MASK_ALL_RT2660          = 0x000000FF;
var LLC_POLL_LIMIT_RT2660            = 1000;         // NXP: 1000 polls per step

// 1: call TargetInterface.resetDebugInterface() after the SYSRESETREQ.
// The NXP connect script re-attaches the debug link after the reset
// (WireSwdConnect / APList / CMInitApDp). The NXP reset script does not. It is
// harmless to re-establish the debug port: the debug registers of the core
// (DWT, DEMCR, DHCSR) are not touched by it [A].
var RESYNC_DAP_AFTER_SYSRESET_RT2660 = 1;

// Cortex-M85 registers used for the SoC cleanup (NXP: "CM85 SoC cleanup")
var DCRSR_RT2660           = 0xE000EDF4;   // Debug Core Register Selector Register
var DCRDR_RT2660           = 0xE000EDF8;   // Debug Core Register Data Register
var DCRSR_WRITE_MSPLIM_NS  = 0x0001001C;   // REGWnR = 1 (write), REGSEL = 0x1C (MSPLIM_NS)
var DCRSR_WRITE_MSPLIM_S   = 0x0001001D;   // REGWnR = 1 (write), REGSEL = 0x1D (MSPLIM_S)
var MSPLIM_RESET_VALUE_RT2660 = 0x20000000;   // start of the D-TCM
var MPU_CTRL_RT2660        = 0xE000ED94;
var MPU_RNR_RT2660         = 0xE000ED98;
var MPU_RBAR_RT2660        = 0xE000ED9C;
var MPU_RLAR_RT2660        = 0xE000EDA0;
var MPU_REGIONS_RT2660     = 16;
var NVIC_ICER0_RT2660      = 0xE000E180;   // NVIC_ICER0..7: 8 registers, 32 interrupt enable bits each


// Called from Connect ()
// Only debug interface properties are used here, no target memory access.
// Replaces the NXP lines
//    wireswdconnect p%        (SWD line reset / connect  -> CrossWorks engine)
//    selectprobecore p% 3     (select CPU0 = Cortex-M85 AHB-AP index 3)
//    cminitapdp this          (power up DP, init AP      -> CrossWorks engine)
function Connect_RT2660 ()
{
	// Use AHB-AP 3 (= Cortex-M85) for the memory accesses of the script and for
	// the identification of the core (the other APs: debug mailbox, SoC AHB-AP,
	// ...). CSW bit 30 = SPROT: 0 = "secure" transfers. The Cortex-M85 has
	// TrustZone; without this the debugger would access only the non-secure
	// alias and e.g. the ROM at 0x1080_0000 would not be accessible.
	TargetInterface.setDebugInterfaceProperty ("set_adiv5_AHB_ap_num", 3, 0x40000000, 0x00000000);
}


// Called from Reset ()
// Result: the core is halted inside the boot ROM (at the trap address of the
// ROM), before the ROM has started the application.
function Reset_RT2660 ()
{
	// NXP: CMHalt
	// C_DEBUGEN is required so that the DWT match generates a debug event (halt)
	// instead of a DebugMonitor exception.
	TargetInterface.stop (HALT_TIMEOUT_MS);

	// NXP: select the trap address from the ROM version
	var trapAddress = GetRomTrapAddress_RT2660 ();
	TargetInterface.message ("## ROM trap address: " + Hex (trapAddress));

	// NXP: DWT_COMP0 = trap address, DWT_FUNC0 = 0x412 (exec match, debug event)
	// DEMCR.TRCENA must be 1, otherwise the DWT registers are not accessible
	// [A: set explicitly here, the NXP script relies on the halt for it].
	ModifyRegister (DEMCR, 0, DEMCR_TRCENA);
	TargetInterface.pokeUint32 (DWT_FUNCTION0, 0);	// disable first (prevents a spurious match while changing COMP0)
	TargetInterface.pokeUint32 (DWT_COMP0, trapAddress);
	TargetInterface.pokeUint32 (DWT_FUNCTION0, DWT_FUNCTION_DEBUG_EVENT_EXEC_RT2660);

	// A reset vector catch would halt the core already at the reset vector of
	// the ROM, and the trap would never be reached [A: same as RT600/RT700].
	// It is re-enabled below.
	ModifyRegister (DEMCR, DEMCR_VC_CORERESET, 0);

	// NXP: force a cold boot of the ROM on the next reset
	ModifyRegister (POWERCON_GPR_COLD0_RT2660, 0, POWERCON_GPR_COLD0_FORCE_COLD);

	// NXP: disable the escalation of warm resets to a cold reset: RTO[RTIMEOUT] = 0.
	// NXP: Poke32 This 0x50530038 t% 0x00000000 - this line has four operands (Poke32
	// takes three). The comment of the NXP script says the value is 0, so 0 is written;
	// if the NXP interpreter takes t% (the ROM trap address) as value it behaves
	// differently [A]. Other bits of the register are preserved.
	ModifyRegister (RESETCON_RTO_RT2660, RESETCON_RTO_RTIMEOUT_MASK_RT2660, 0);

	// NXP: system reset request via AIRCR (0xE000ED0C = 0x05FA0004)
	TargetInterface.message ("## SYSRESETREQ");
	TargetInterface.pokeUint32 (AIRCR, AIRCR_SYSRESETREQ);
	TargetInterface.delay (RESET_SETTLE_MS);
	if (RESYNC_DAP_AFTER_SYSRESET_RT2660 != 0)
	{
		TargetInterface.resetDebugInterface ();
	}

	// The ROM runs now and the core is expected to halt at the trap address.
	// NXP: CMHalt (halt the core if it is not halted yet)
	if (WaitForHalt (HALT_TIMEOUT_MS) == 0)
	{
		TargetInterface.message ("## WARNING - the ROM trap did not halt the core within " + HALT_TIMEOUT_MS + " ms, halting the core manually");
		TargetInterface.stop (HALT_TIMEOUT_MS);
	}

	// NXP: check DWT_FUNC0 bit 24 (MATCHED). If the trap did not fire, the SoC
	// is in an unknown state: clean it up.
	var function0 = TargetInterface.peekUint32 (DWT_FUNCTION0);
	if ((function0 & DWT_FUNCTION_MATCHED_RT2660) != 0)
	{
		TargetInterface.message ("## core halted by the ROM trap (DWT_FUNCTION0=" + Hex (function0) + ")");
	}
	else
	{
		TargetInterface.message ("## ROM trap did not fire (DWT_FUNCTION0=" + Hex (function0) + ") - cleaning up the SoC");
		Cleanup_RT2660 ();
	}

	// Disarm the trap so that it does not influence the application
	TargetInterface.pokeUint32 (DWT_FUNCTION0, 0);
	TargetInterface.pokeUint32 (DWT_COMP0, 0);

	// NXP: "Put the caches into a known quiescent state" (GOSUB 16000).
	// Only the LLC is handled, the L1 caches of the core are handled by the IDE.
	FlushLlc_RT2660 ();

	// Re-enable the reset vector catch: resets issued later by the debugger
	// are caught at the reset vector then.
	ModifyRegister (DEMCR, 0, DEMCR_VC_CORERESET);
}


// Returns the address of the ROM trap: the boot ROM calls this address when it
// has finished its preparations and is about to start the application.
// The core must be halted and the memory access has to be secure.
function GetRomTrapAddress_RT2660 ()
{
	var romVersion = TargetInterface.peekUint32 (ROM_VERSION_ADDRESS_RT2660);
	TargetInterface.message ("## ROM version: " + Hex (romVersion));

	if (romVersion == ROM_VERSION_KNOWN_RT2660)
		return ROM_TRAP_ADDRESS_KNOWN_RT2660;

	// Newer ROM: the ROM provides the address, bit 0 is the Thumb bit
	var trapPointer = TargetInterface.peekUint32 (ROM_TRAP_POINTER_ADDRESS_RT2660);
	return trapPointer & 0xFFFFFFFE;
}


// Polls a LLC register until (value & mask) == 0.
// Returns 1 when done, 0 on timeout, -1 if the register reads 0xFFFFFFFF (NXP: the LLC
// "became unreadable").
function WaitLlcRegisterClear_RT2660 (address, mask)
{
	for (var i = 0; i < LLC_POLL_LIMIT_RT2660; i++)
	{
		var value = TargetInterface.peekUint32 (address);
		if (value == 0xFFFFFFFF)
			return -1;
		if ((value & mask) == 0)
			return 1;
	}
	return 0;
}


// Flushes and invalidates the LLC (NXP: cache quiesce, step 2). Lookup and fill are
// left as they were found: the XSPI windows are only decoded while the LLC is in the
// access path, clearing LOOKUPEN for good makes them raise a bus fault that leaves the
// target unrecoverable without an external reset (NXP comment). Therefore the original
// CCUCTCR value is also restored on every error path.
// Differences to the NXP script:
//    - the original CCUCTCR value is written back (NXP: always 0x3, even if only one
//      of the two bits was set; also not restored on timeouts)
//    - NXP block 16400..16478 ("Intialize entries") is never reached and not ported
// Not tested on hardware: if reading CCUIDR of a clock gated LLC aborts the hook (the
// NXP script tolerates failing reads), a clock / reset check has to be added [A].
function FlushLlc_RT2660 ()
{
	TargetInterface.message ("## LLC flush");

	// NXP: the LLC may be clock gated or in reset - probe CCUIDR first
	var id = TargetInterface.peekUint32 (LLC_CCUIDR_RT2660);
	TargetInterface.message ("## LLC CCUIDR = " + Hex (id));
	if (id == 0 || id == 0xFFFFFFFF)
	{
		TargetInterface.message ("## LLC not accessible - skipping LLC maintenance");
		return;
	}

	var control = TargetInterface.peekUint32 (LLC_CCUCTCR_RT2660);
	TargetInterface.message ("## LLC CCUCTCR = " + Hex (control));
	if ((control & LLC_CCUCTCR_ENABLE_MASK_RT2660) == 0)
	{
		TargetInterface.message ("## LLC already bypassed - nothing to do");
		return;
	}

	// NXP: disable the cache, then drain the in-flight transactions (CCUCTAR bits 2:0)
	TargetInterface.pokeUint32 (LLC_CCUCTCR_RT2660, 0);
	if (WaitLlcRegisterClear_RT2660 (LLC_CCUCTAR_RT2660, LLC_CCUCTAR_BUSY_MASK_RT2660) != 1)
	{
		TargetInterface.message ("## WARNING - LLC in-flight transactions did not complete");
		TargetInterface.pokeUint32 (LLC_CCUCTCR_RT2660, control);
		return;
	}

	// NXP: flush valid entries, MNTOP=0100b, ARRAYID=0, every way. This evicts all dirty
	// lines and invalidates all lines.
	TargetInterface.pokeUint32 (LLC_BASE_RT2660 + 0x108, 0);
	TargetInterface.pokeUint32 (LLC_BASE_RT2660 + 0x10C, 0);
	TargetInterface.pokeUint32 (LLC_BASE_RT2660 + 0x110, 0);
	TargetInterface.pokeUint32 (LLC_CCUCMWVR_RT2660, LLC_WAY_MASK_ALL_RT2660);
	TargetInterface.pokeUint32 (LLC_CCUCMCR_RT2660, LLC_MNTOP_FLUSH_RT2660);

	// NXP: poll CCUCMAR[MNTOPACTV]; only one maintenance operation may be in flight
	var result = WaitLlcRegisterClear_RT2660 (LLC_CCUCMAR_RT2660, LLC_CCUCMAR_MNTOPACTV_RT2660);
	if (result == 1)
		TargetInterface.message ("## LLC flushed, lookup left unchanged");
	else if (result == 0)
		TargetInterface.message ("## WARNING - LLC maintenance operation did not complete");
	else
		TargetInterface.message ("## WARNING - LLC became unreadable during maintenance");

	// NXP: leave LOOKUPEN and FILLEN as they were found
	TargetInterface.pokeUint32 (LLC_CCUCTCR_RT2660, control);
}


// Bring the Cortex-M85 into a defined state (NXP "CM85 SoC cleanup")
// The core must be halted.
function Cleanup_RT2660 ()
{
	TargetInterface.message ("## CM85 SoC cleanup");

	// Set MSPLIM_NS and MSPLIM_S to the start of the D-TCM via DCRDR / DCRSR.
	TargetInterface.pokeUint32 (DCRDR_RT2660, MSPLIM_RESET_VALUE_RT2660);
	TargetInterface.pokeUint32 (DCRSR_RT2660, DCRSR_WRITE_MSPLIM_NS);
	TargetInterface.pokeUint32 (DCRDR_RT2660, MSPLIM_RESET_VALUE_RT2660);
	TargetInterface.pokeUint32 (DCRSR_RT2660, DCRSR_WRITE_MSPLIM_S);

	// Disable and clear the MPU (16 regions)
	TargetInterface.pokeUint32 (MPU_CTRL_RT2660, 0);
	for (var region = 0; region < MPU_REGIONS_RT2660; region++)
	{
		TargetInterface.pokeUint32 (MPU_RNR_RT2660,  region);
		TargetInterface.pokeUint32 (MPU_RBAR_RT2660, 0);
		TargetInterface.pokeUint32 (MPU_RLAR_RT2660, 0);
	}

	// Disable all interrupts: NVIC_ICER0..7
	FillMemory (NVIC_ICER0_RT2660, 8 * 4, 0xFFFFFFFF);
}
