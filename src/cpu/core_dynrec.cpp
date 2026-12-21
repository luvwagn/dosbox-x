/*
 *  Copyright (C) 2002-2021  The DOSBox Team
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, write to the Free Software Foundation, Inc.,
 *  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

#include "config.h"

#if (C_DYNREC)
#include <string.h>

#if defined (WIN32)
#include <windows.h>
#include <winbase.h>
#endif

#if (C_HAVE_MPROTECT)
#include <sys/mman.h>

#include <limits.h>
#ifndef PAGESIZE
#define PAGESIZE 4096
#endif
#endif /* C_HAVE_MPROTECT */

#include "callback.h"
#include "regs.h"
#include "mem.h"
#include "cpu.h"
#include "debug.h"
#include "paging.h"
#include "control.h"
#ifdef C_AAR
#include "aar_prof.h" /* dosbox-x-aar platform glue: -aarprof */
#endif
#include "inout.h"
#include "lazyflags.h"
#include "pic.h"

extern bool do_lds_wraparound;
extern bool enable_fpu;

#define CACHE_MAXSIZE	(4096*3)
#if defined(C_AAR)
/* AAR: the cache plus its link page must fit one 8 MiB code region, the
   code_limit of the host runner (code regions come in 1 MiB granules). */
#define CACHE_TOTAL		(1024*1024*7)
#else
#define CACHE_TOTAL		(1024*1024*8)
#endif
#define CACHE_PAGES		(512)
#define CACHE_BLOCKS	(128*1024)
#define CACHE_ALIGN		(16)
#define DYN_HASH_SHIFT	(4)
#define DYN_PAGE_HASH	(4096>>DYN_HASH_SHIFT)
#define DYN_LINKS		(16)


//#define DYN_LOG 1 //Turn Logging on.


#if C_FPU
#define CPU_FPU 1                                               //Enable FPU escape instructions
#endif


// the emulated x86 registers
#define DRC_REG_EAX 0
#define DRC_REG_ECX 1
#define DRC_REG_EDX 2
#define DRC_REG_EBX 3
#define DRC_REG_ESP 4
#define DRC_REG_EBP 5
#define DRC_REG_ESI 6
#define DRC_REG_EDI 7

// the emulated x86 segment registers
#define DRC_SEG_ES 0
#define DRC_SEG_CS 1
#define DRC_SEG_SS 2
#define DRC_SEG_DS 3
#define DRC_SEG_FS 4
#define DRC_SEG_GS 5


// access to a general register
#define DRCD_REG_VAL(reg) (&cpu_regs.regs[reg].dword)
// access to the flags register
#define DRCD_REG_FLAGS (&cpu_regs.flags)
// access to a segment register
#define DRCD_SEG_VAL(seg) (&Segs.val[seg])
// access to the physical value of a segment register/selector
#define DRCD_SEG_PHYS(seg) (&Segs.phys[seg])

// access to an 8bit general register
#define DRCD_REG_BYTE(reg,idx) (&cpu_regs.regs[reg].byte[idx?BH_INDEX:BL_INDEX])
// access to  16/32bit general registers
#define DRCD_REG_WORD(reg,dwrd) ((dwrd)?((void*)(&cpu_regs.regs[reg].dword[DW_INDEX])):((void*)(&cpu_regs.regs[reg].word[W_INDEX])))


enum BlockReturnDynRec {
	BR_Normal=0,
	BR_Cycles,
	BR_Link1,BR_Link2,
	BR_Opcode,
#if (C_DEBUG)
	BR_OpcodeFull,
#endif
	BR_Iret,
	BR_CallBack,
	BR_SMCBlock,
	BR_Trap
};

// identificator to signal self-modification of the currently executed block
#define SMC_CURRENT_BLOCK	0xffff


static void IllegalOptionDynrec(const char* msg) {
	E_Exit("DynrecCore: illegal option in %s",msg);
}

static struct {
	BlockReturnDynRec (*runcode)(uint8_t*);		// points to code that can start a block
	Bitu callback;				// the occurred callback
	Bitu readdata;				// spare space used when reading from memory
	uint32_t protected_regs[8];	// space to save/restore register values
	uint32_t fault_marker;		// the instruction a called function belongs to (drc_emit_call_marker)
	uintptr_t call_target;		// the function drc_call_thunk is to call
	bool in_thunk;				// in a function called through drc_call_thunk
} core_dynrec;

// Page faults in helper functions, without recursion. Generated code calls C
// functions for the instructions it does not do inline, and some of those
// read or write guest memory with the functions that do not report a fault
// to their caller (string instructions, PUSHA/POPA, FPU operands, far calls
// ...). A page fault in there used to be handled "recursively": the guest's
// handler ran in a nested main loop until it returned to the faulting
// instruction, and then the function carried on. An operating system's
// handler often does not return there (it switches tasks, or ends the
// program), and the nesting never unwinds.
//
// Instead the fault is now thrown as a GuestPageFaultException, as it is for
// the normal core, so the functions that undo what they had done so far
// (cpu.cpp) do so here too. An exception cannot unwind through generated
// code, so such functions are called through drc_call_thunk, which catches it
// and longjmp()s to CPU_Core_Dynrec_Run. There reg_eip is put back to the
// instruction that made the call, which the generated code noted in
// core_dynrec.fault_marker, and the fault is raised as for any other
// instruction, to be executed again once the guest has dealt with it.
// [cpu] dynrec nonrecursive page fault=false gives the old way.
#include <setjmp.h>
static jmp_buf *drc_fault_jmp=NULL;	// set while generated code of the innermost dispatcher runs
#define drc_in_thunk core_dynrec.in_thunk
bool drc_nonrecursive_fault=true;
uint32_t drc_str_remaining=0;		// repeat count left in a string instruction (operators.h)

// marker: bits 0-15 offset of the instruction from the block's first, bits
// 16-17 a repeated string instruction (1: count in CX, 2: in ECX), bits 30-31
// where reg_eip is (0: at the block's first instruction, 1: at this
// instruction, 2: behind it, by bits 0-15)
#define DRC_MARK_STR_CX		0x00010000u
#define DRC_MARK_STR_ECX	0x00020000u
#define DRC_MARK_EIP_HERE	0x40000000u
#define DRC_MARK_EIP_END	0x80000000u

// a page fault now would be in a function that drc_call_thunk called
bool DRC_FaultCanThrow(void) {
	return drc_in_thunk && drc_fault_jmp!=NULL;
}

// Calls core_dynrec.call_target with up to four register arguments and hands
// back what it returns in the first return register (the functions called
// from generated code take and return nothing else).
static uintptr_t drc_call_thunk(uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d) {
	typedef uintptr_t (*target_t)(uintptr_t,uintptr_t,uintptr_t,uintptr_t);
	// one pointer for all three accesses (position independent code would
	// otherwise work out the address of each)
	auto * const state=&core_dynrec;
	try {
		state->in_thunk=true;
		const uintptr_t ret=((target_t)state->call_target)(a,b,c,d);
		state->in_thunk=false;
		return ret;
	}
	catch (const GuestPageFaultException &pf) {
		jmp_buf * const to=drc_fault_jmp;
		drc_in_thunk=false;
		drc_fault_jmp=NULL;
		paging.cr2=pf.lin_addr;
		cpu.exception.which=EXCEPTION_PF;
		cpu.exception.error=pf.faultcode;
		longjmp(*to,1);
	}
}

// around a nested main loop: a fault in there is not one of the generated code's
struct DrcFaultState { void *jmp; bool in_thunk; };
DrcFaultState DRC_FaultSuspend(void) {
	const DrcFaultState was={ (void*)drc_fault_jmp, drc_in_thunk };
	drc_fault_jmp=NULL;
	drc_in_thunk=false;
	return was;
}

void DRC_FaultResume(DrcFaultState was) {
	drc_fault_jmp=(jmp_buf*)was.jmp;
	drc_in_thunk=was.in_thunk;
}

// The page at lin is not present (or may not be read), found out without
// raising the fault or leaving a trace of the question.
static bool drc_page_unmapped(PhysPt lin) {
	if (!paging.enabled) return false;
	const auto cr2=paging.cr2;
	const auto which=cpu.exception.which;
	const auto error=cpu.exception.error;
	uint8_t value;
	const bool missing=mem_readb_checked(lin,&value);
	paging.cr2=cr2;
	cpu.exception.which=which;
	cpu.exception.error=error;
	return missing;
}

// Targets of near returns: the blocks that the dispatcher last ran at 1024
// linear addresses. A RET in generated code looks its target up here and
// jumps straight to the block, as a linked jump would, instead of going back
// to the dispatcher (which is several times more work than the RET). An
// entry is used only while the TLB still shows the code page handler it was
// found with, and all entries go whenever any block is removed.
struct DrcIndirectEntry {
	PhysPt ip_point;			// linear address of the block's first instruction
	const void *handler;		// the page's CodePageHandlerDynRec, as a PageHandler
	const uint8_t *start;		// the block's code (cache.xstart)
	uint32_t unused;
};
#define DRC_INDIRECT_ENTRIES 1024
static DrcIndirectEntry drc_indirect[DRC_INDIRECT_ENTRIES];
static bool drc_indirect_used=false;
static bool drc_paging_seen=false;	// paging.enabled when the dispatcher last looked
bool drc_indirect_cache=true;	// [cpu] dynrec return cache

static INLINE void drc_indirect_flush(void) {
	if (drc_indirect_used) {
		memset(drc_indirect,0,sizeof(drc_indirect));
		drc_indirect_used=false;
	}
}

#include "core_dynrec/cache.h"

#define X86			0x01
#define X86_64		0x02
#define MIPSEL		0x03
#define ARMV4LE		0x04
#define ARMV7LE		0x05
#define ARMV8LE		0x07

#if !defined(C_TARGETCPU)
# if defined(_MSC_VER) && defined(_M_AMD64)
#  define C_TARGETCPU X86_64
# elif defined(_MSC_VER) && defined(_M_ARM)
#  define C_TARGETCPU ARMV7LE
# elif defined(_MSC_VER) && defined(_M_ARM64)
#  define C_TARGETCPU ARMV8LE
# endif
#endif

#if C_TARGETCPU == X86_64
#include "core_dynrec/risc_x64.h"
#elif C_TARGETCPU == X86
#include "core_dynrec/risc_x86.h"
#elif C_TARGETCPU == MIPSEL
#include "core_dynrec/risc_mipsel32.h"
#elif (C_TARGETCPU == ARMV4LE) || (C_TARGETCPU == ARMV7LE)
#ifdef _MSC_VER
#pragma message("warning: Using ARMV4 or ARMV7")
#else
#warning Using ARMV4 or ARMV7
#endif
#include "core_dynrec/risc_armv4le.h"
#elif C_TARGETCPU == ARMV8LE
#include "core_dynrec/risc_armv8le.h"
#endif

#include "core_dynrec/decoder.h"

/* Dynarec on Windows ARM32 works, but only on Windows 10.
 * Windows RT 8.x only runs ARMv7 Thumb-2 code, which we don't have a backend for
 * Attempting to use dynarec on RT will result in an instant crash. 
 * So we need to detect the Windows version before enabling dynarec. */
#if defined(WIN32) && defined(_M_ARM)
bool IsWin10OrGreater() {
    HMODULE handle = GetModuleHandleW(L"ntdll.dll");
    if (handle) {
        typedef LONG(WINAPI* RtlGetVersionPtr)(RTL_OSVERSIONINFOW*);
        RtlGetVersionPtr getVersionPtr = (RtlGetVersionPtr)GetProcAddress(handle, "RtlGetVersion");
        if (getVersionPtr != NULL) {
            RTL_OSVERSIONINFOW info = { 0 };
            info.dwOSVersionInfoSize = sizeof(info);
            if (getVersionPtr(&info) == 0) { /* STATUS_SUCCESS == 0 */
                if (info.dwMajorVersion >= 10)
                    return true;
            }
        }
    }
    return false;
}

static bool is_win10 = false;
static bool winrt_warning = true;
#endif


CacheBlockDynRec * LinkBlocks(BlockReturnDynRec ret) {
	CacheBlockDynRec * block=NULL;
	// the last instruction was a control flow modifying instruction
	uint32_t temp_ip=SegPhys(cs)+reg_eip;
	CodePageHandlerDynRec * temp_handler=(CodePageHandlerDynRec *)get_tlb_readhandler(temp_ip);
	if (temp_handler->flags & PFLAG_HASCODE) {
		// see if the target is an already translated block
		block=temp_handler->FindCacheBlock(temp_ip & 4095);
		if (!block) return NULL;
		// a block that runs on into the next page is only entered through the
		// dispatcher, which checks that the next page is still the one it was
		// translated from
		if (paging.enabled && block->crossblock) return NULL;
		// with paging only links inside one page are made (dyn_exit_to)
		if (paging.enabled && static_cast<PageHandler*>(temp_handler)!=cache.block.running->page.handler) return NULL;

		// found it, link the current block to
		cache.block.running->LinkTo(ret==BR_Link2,block);
		return block;
	}
	return NULL;
}

/*
	The core tries to find the block that should be executed next.
	If such a block is found, it is run, otherwise the instruction
	stream starting at ip_point is translated (see decoder.h) and
	makes up a new code block that will be run.
	When control is returned to CPU_Core_Dynrec_Run (which might
	be right after the block is run, or somewhen long after that
	due to the direct cacheblock linking) the returncode decides
	the next action. This might be continuing the translation and
	execution process, or returning from the core etc.
*/

extern bool use_dynamic_core_with_paging;
extern int dynamic_core_cache_block_size;

static bool paging_warning = true;

static Bits CPU_Core_Dynrec_Run_Inner(jmp_buf *fault_jmp);

Bits CPU_Core_Dynrec_Run(void) {
	jmp_buf fault_jmp;
	jmp_buf * const outer=drc_fault_jmp;

	if (setjmp(fault_jmp)) {
		// a function called from generated code took a page fault (drc_call_thunk)
		const uint32_t marker=core_dynrec.fault_marker;
		drc_fault_jmp=outer;
		if (marker & DRC_MARK_EIP_END) reg_eip-=(marker&0xffffu);
		else if (!(marker & DRC_MARK_EIP_HERE)) reg_eip+=(marker&0xffffu);
		if (!cpu.code.big) reg_eip&=0xffffu;
		if (marker & DRC_MARK_STR_CX) reg_cx=(uint16_t)drc_str_remaining;
		else if (marker & DRC_MARK_STR_ECX) reg_ecx=drc_str_remaining;
		// as for a page fault in the normal core (Normal_Loop): the guest is
		// about to change its page tables
		PAGING_ClearTLB();
		FillFlags();
		dosbox_allow_nonrecursive_page_fault=false;
		CPU_Exception(cpu.exception.which,cpu.exception.error);
	}
	const Bits ret=CPU_Core_Dynrec_Run_Inner(&fault_jmp);
	drc_fault_jmp=outer;
	return ret;
}

static Bits CPU_Core_Dynrec_Run_Inner(jmp_buf *fault_jmp) {
    if (CPU_Cycles <= 0)
	    return CBRET_NONE;

#if defined(WIN32) && defined(_M_ARM)
    if (!is_win10) {
        if (winrt_warning) {
            LOG_MSG("Dynamic core warning: Windows RT 8.x requires ARMv7 Thumb-2 dynarec core, which is not supported yet.");
            winrt_warning = false;
        }
        return CPU_Core_Normal_Run();
    }
#endif

    /* Dynamic core is NOT compatible with the way page faults
     * in the guest are handled in this emulator. Do not use
     * dynamic core if paging is enabled. Do not comment this
     * out, even if it happens to work for a minute, a half
     * hour, a day, because it will turn around and cause
     * Windows 95 to crash when you've become most comfortable
     * with the idea that it works. This code cannot handle
     * the sudden context switch of a page fault and it never
     * will. Don't do it. You have been warned. */
    if (paging.enabled && !use_dynamic_core_with_paging) {
        if (paging_warning) {
            LOG_MSG("Dynamic core warning: The guest OS/Application has just switched on 80386 paging, which is not supported by the dynamic core. The normal core will be used until paging is switched off again.");
            paging_warning = false;
        }

        {
#ifdef C_AAR
            AARPROF_COUNT(AARPROF_C_NORMAL_PAGING);
            const uint64_t aarprof_nc = aarprof_begin();
            const Bits aarprof_ret = CPU_Core_Normal_Run();
            aarprof_end(AARPROF_NORMALCORE, aarprof_nc);
            return aarprof_ret;
#else
            return CPU_Core_Normal_Run();
#endif
        }
    }

	for (;;) {
		if (GCC_UNLIKELY(paging.enabled!=drc_paging_seen)) {
			// blocks made without paging are linked across pages: none of
			// them may be met again once pages can change under them
			drc_paging_seen=paging.enabled;
			if (paging.enabled) cache_reset();
		}
		dosbox_allow_nonrecursive_page_fault = false;
		// Determine the linear address of CS:EIP
		PhysPt ip_point=SegPhys(cs)+reg_eip;
		#if C_HEAVY_DEBUG
			if (DEBUG_HeavyIsBreakpoint()) return (Bits)debugCallback;
		#endif

		CodePageHandlerDynRec * chandler=nullptr;
		// see if the current page is present and contains code
		if (GCC_UNLIKELY(MakeCodePage(ip_point,chandler))) {
			// page not present, throw the exception
			CPU_Exception(cpu.exception.which,cpu.exception.error);
			continue;
		}

		// page doesn't contain code or is special
		if (GCC_UNLIKELY(!chandler)) {
			dosbox_allow_nonrecursive_page_fault = true;
			{
#ifdef C_AAR
            AARPROF_COUNT(AARPROF_C_NORMAL_NOCODE);
            const uint64_t aarprof_nc = aarprof_begin();
            const Bits aarprof_ret = CPU_Core_Normal_Run();
            aarprof_end(AARPROF_NORMALCORE, aarprof_nc);
            return aarprof_ret;
#else
            return CPU_Core_Normal_Run();
#endif
        }
		}

		// find correct Dynamic Block to run
		CacheBlockDynRec * block=chandler->FindCacheBlock(ip_point&4095);
		// With paging, a block that runs on into the next page holds only as long
		// as that linear page is the physical page it was translated from: the
		// page may be gone, or be another one in this address space. If it is
		// not, the normal core runs the instruction (and takes any page fault).
		bool cross_stale=false;
		if (block && block->crossblock && paging.enabled) {
			const PageHandler * const now=get_tlb_readhandler((ip_point&~(PhysPt)4095)+4096);
			cross_stale=(now!=static_cast<PageHandler*>(block->crossblock->page.handler));
		}
		if (!block || cross_stale) {
			// no block found, thus translate the instruction stream
			// unless the instruction is known to be modified
			// (an instruction that may reach into a page that is not there is
			// not translated: the normal core takes the page fault)
			if (!cross_stale && (!chandler->invalidation_map || (chandler->invalidation_map[ip_point&4095]<4)) &&
				!((ip_point&4095)>4096-16 && drc_page_unmapped((ip_point&~(PhysPt)4095)+4096))) {
				// translate up to 32 instructions
#ifdef C_AAR
				const uint64_t aarprof_tr = aarprof_begin();
				block=CreateCacheBlock(chandler,ip_point,32);
				aarprof_end(AARPROF_TRANSLATE, aarprof_tr);
#else
				block=CreateCacheBlock(chandler,ip_point,32);
#endif
			} else {
				dosbox_allow_nonrecursive_page_fault = true;
				// let the normal core handle this instruction to avoid zero-sized blocks
				cpu_cycles_count_t old_cycles=CPU_Cycles;
				CPU_Cycles=1;
				CPU_CycleLeft+=old_cycles;
#ifdef C_AAR
				AARPROF_COUNT(AARPROF_C_NORMAL_SMC);
#endif
				Bits nc_retcode=CPU_Core_Normal_Run();
				if (!nc_retcode) {
					CPU_Cycles=old_cycles-1;
					CPU_CycleLeft-=old_cycles;
					continue;
				}
				return nc_retcode;
			}
		}

		if (drc_indirect_cache && !block->crossblock) {
			DrcIndirectEntry &entry=drc_indirect[ip_point&(DRC_INDIRECT_ENTRIES-1)];
			entry.ip_point=ip_point;
			entry.handler=static_cast<PageHandler*>(chandler);
			entry.start=block->cache.xstart;
			drc_indirect_used=true;
		}

run_block:
#ifdef C_AAR
		AARPROF_COUNT(AARPROF_C_BLOCKS_RUN);
#endif
		cache.block.running=nullptr;
		// now we're ready to run the dynamic code block
//		BlockReturnDynRec ret=((BlockReturnDynRec (*)(void))(block->cache.start))();
		drc_fault_jmp=fault_jmp;
		BlockReturnDynRec ret=core_dynrec.runcode(block->cache.xstart);
		drc_fault_jmp=NULL;

        if (sizeof(CPU_Cycles) > 4) {
            // HACK: All dynrec cores for each processor assume CPU_Cycles is 32-bit wide.
            //       The purpose of this hack is to sign-extend the lower 32 bits so that
            //       when CPU_Cycles goes negative it doesn't suddenly appear as a very
            //       large integer value.
            //
            //       This hack is needed for dynrec to work on x86_64 targets.
            CPU_Cycles = (Bits)((int32_t)CPU_Cycles);
        }

		switch (ret) {
		case BR_Iret:
#if C_DEBUG
#if C_HEAVY_DEBUG
			if (DEBUG_HeavyIsBreakpoint()) return (Bits)debugCallback;
#endif
#endif
			if (!GETFLAG(TF)) {
				if (GETFLAG(IF) && PIC_IRQCheck) return CBRET_NONE;
				break;
			}
			// trapflag is set, switch to the trap-aware decoder
			cpudecoder=CPU_Core_Dynrec_Trap_Run;
			return CBRET_NONE;

		case BR_Normal:
			// the block was exited due to a non-predictable control flow
			// modifying instruction (like ret) or some nontrivial cpu state
			// changing instruction (for example switch to/from pmode),
			// or the maximum number of instructions to translate was reached
#if C_DEBUG
#if C_HEAVY_DEBUG
			if (DEBUG_HeavyIsBreakpoint()) return (Bits)debugCallback;
#endif
#endif
			break;

		case BR_Cycles:
			// cycles went negative, return from the core to handle
			// external events, schedule the pic...
#if C_DEBUG
#if C_HEAVY_DEBUG
			if (DEBUG_HeavyIsBreakpoint()) return (Bits)debugCallback;
#endif
#endif
			return CBRET_NONE;

		case BR_CallBack:
			// the callback code is executed in dosbox-x.conf, return the callback number
			FillFlags();
			return (Bits)core_dynrec.callback;

		case BR_SMCBlock:
//			LOG_MSG("selfmodification of running block at %x:%x",SegValue(cs),reg_eip);
			cpu.exception.which=0;
			// fallthrough, let the normal core handle the block-modifying instruction
		case BR_Opcode:
#if (C_DEBUG)
		case BR_OpcodeFull:
#endif
			// some instruction has been encountered that could not be translated
			// (thus it is not part of the code block), the normal core will
			// handle this instruction
			CPU_CycleLeft+=CPU_Cycles;
			CPU_Cycles=1;
			dosbox_allow_nonrecursive_page_fault = true;
#ifdef C_AAR
			AARPROF_COUNT(AARPROF_C_NORMAL_OPCODE);
#endif
			return CPU_Core_Normal_Run();

		case BR_Link1:
		case BR_Link2:
			block=LinkBlocks(ret);
			if (block) goto run_block;
			break;

		case BR_Trap:
			// trapflag is set, switch to the trap-aware decoder
	#if C_DEBUG
	#if C_HEAVY_DEBUG
			if (DEBUG_HeavyIsBreakpoint()) {
				return debugCallback;
			}
	#endif
	#endif
			cpudecoder=CPU_Core_Dynrec_Trap_Run;
			return CBRET_NONE;

		default:
			E_Exit("Invalid return code %d", ret);
		}
	}
	return CBRET_NONE;
}

Bits CPU_Core_Dynrec_Trap_Run(void) {
	Bits oldCycles = CPU_Cycles;
	CPU_Cycles = 1;
	cpu.trap_skip = false;

	// let the normal core execute the next (only one!) instruction
	Bits ret=CPU_Core_Normal_Run();

	// trap to int1 unless the last instruction deferred this
	// (allows hardware interrupts to be served without interaction)
	if (!cpu.trap_skip) CPU_DebugException(DBINT_STEP,reg_eip);

	CPU_Cycles = oldCycles-1;
	// continue (either the trapflag was clear anyways, or the int1 cleared it)
	cpudecoder = &CPU_Core_Dynrec_Run;

	return ret;
}

void CPU_Core_Dynrec_Init(void) {
#if defined(WIN32) && defined(_M_ARM)
    is_win10 = IsWin10OrGreater();
#endif
}

void CPU_Core_Dynrec_Cache_Init(bool enable_cache) {
	{
		Section_prop *section = static_cast<Section_prop *>(control->GetSection("cpu"));
		if (section != NULL) drc_branch_on_known_flags = section->Get_bool("dynrec known flags branch");
#ifdef DRC_INLINE_LAZY_FLAGS
		if (section != NULL) drc_inline_lazy_flags = section->Get_bool("dynrec inline flags");
#endif
		if (section != NULL) drc_indirect_cache = section->Get_bool("dynrec return cache");
		if (section != NULL) drc_nonrecursive_fault = section->Get_bool("dynrec nonrecursive page fault");
	}
	// Initialize code cache and dynamic blocks
	cache_init(enable_cache);
}

void CPU_Core_Dynrec_Cache_Close(void) {
	cache_close();
}

void CPU_Core_Dynrec_Cache_Reset(void) {
	cache_reset();
}
#endif
