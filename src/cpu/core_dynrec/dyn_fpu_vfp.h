/*
 *  Copyright (C) 2002-2026  The DOSBox Team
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

/* x87 instructions in VFP registers, for the ARMv7 backend (DRC_VFP_FPU, risc_armv4le-o3.h).
 *
 * Without an 80-bit host type the common FPU code (fpu.cpp) computes on host doubles. Here the
 * recompiler does the same operations itself. While it translates a block it knows
 *  - the top of the stack: a block is translated for the TOP (and rounding control, and "PE is
 *    set") the guest has at that moment, and tests them once, before its first x87 instruction.
 *    When they differ at run time the block is dropped and translated again, a few times per
 *    address; after that its x87 instructions are left to the common code;
 *  - which registers are empty, and which hold an ordinary double: valid, not an 80-bit value,
 *    zero or a finite normal number. Those live in d8-d15, which C functions preserve.
 * TOP, the tags, C1 and the register values are written back to fpu.* when the block is left and
 * before any C code that looks at them.
 *
 * Whatever is not the ordinary case (an empty or 80-bit register, a stack overflow, a NaN,
 * infinity or subnormal operand, a result that is not a normal number, a page without a direct
 * pointer) branches to a stub behind the block, which writes the state back, runs the whole
 * instruction through the code of dyn_fpu.h and comes back, or leaves the block when the
 * outcome is not what the code after it was translated for. So the results, the exceptions and
 * the page faults are those of the common FPU code.
 *
 * No unmasked exception is pending while such code runs: that is tested with TOP, and the
 * instructions that could change it are followed by a test that leaves the block. */

#include "fpu/fpu_float80.h"
#include "fpu/fpu_helpers.h"

enum DynVfpTag : uint8_t { VFP_UNKNOWN=0, VFP_EMPTY, VFP_DOUBLE };

struct DynVfpState {
	bool on;			// the x87 state is tracked
	bool off;			// not tracked in the rest of this block
	bool pe;			// the status word's PE is set
	bool base;			// VFP_BASE holds the address of fpu (vfp_base)
	bool c1clr;			// C1 is 0, not yet written to the status word
	bool a4sw;			// a4 holds the status word (after a compare)
	bool dir;			// the host rounds in the guest's direction (rc), not to nearest (vfp_arith)
	uint8_t rc;			// rounding control, 0xff when not known
	uint8_t top;		// the guest's TOP
	uint8_t mtop;		// TOP in fpu.sw
	uint8_t dirty;		// registers whose double is not in fpu.regs yet
	uint8_t u80z;		// registers with fpu.use80 0
	uint8_t mv;			// fpu.regvalid, for the registers whose tag is known
	DynVfpTag tag[8];
	uint8_t dreg[8];	// d8-d15 of each VFP_DOUBLE register
};

enum DynVfpAsideKind : uint8_t { VFP_ZERO, VFP_EITHER_ZERO, VFP_BOTH_ZERO, VFP_EXACT, VFP_ROUNDED, VFP_ZERO80 };

struct DynVfpStub {
	DrcInlineMemFix fix;			// the branches to the common code
	struct {						// short out-of-line pieces of the fast path
		uint8_t * pos;
		uint8_t * back;
		DynVfpAsideKind kind;
		uint32_t a,b;
	} aside[6];
	unsigned int asides;
	uint8_t * back;
	bool guard;						// the test before the first x87 instruction
	DynVfpState before,after;
	uint8_t touched;				// registers the instruction writes
	uint8_t esc;
	Bitu mod,reg;
	uint8_t rm;
	bool big_op;
	PhysPt op_start,code;
	Bitu cycles;
	uint32_t fpu_last_insn;			// decode.fpu_last.insn at this instruction
};

#define DYN_VFP_STUBS 64u
static DynVfpState vfp;
static DynVfpStub vfp_stub[DYN_VFP_STUBS];
static unsigned int vfp_stubs=0;
static DynVfpState vfp_save[512];		// for save_info_dynrec: the state to write back there
static Bitu vfp_marked=0;				// entries of it that are set
static Bitu vfp_flush_bytes=0;			// code size of those
static bool vfp_last=false;				// the last instruction was an x87 one done here
static struct { DynVfpState state; unsigned int stubs; Bitu flush_bytes; } vfp_insn;
static const uint8_t * vfp_nearest_end=nullptr;	// the code behind the vfp_round of dyn_vfp_insn_start, if it made one
static Bitu vfp_stub_bytes_max=384;
#define VFP_COUNTS 1024u
static uint8_t vfp_respec[VFP_COUNTS];	// how often a block was translated again, by the address of its first x87 instruction
static uint16_t vfp_left[VFP_COUNTS];	// how often a block was left by dyn_vfp_slow_done, by its address
static CacheBlockDynRec * vfp_clear_block=nullptr;

#define VFP_BASE FC_OP3
#define VFP_BASE_OFS 192

// VFP instructions; d is 0-15, s 0-31
#define VFP_ADD  0xee300b00u
#define VFP_SUB  0xee300b40u
#define VFP_MUL  0xee200b00u
#define VFP_DIV  0xee800b00u
#define VFP_OP3(op, d, n, m) ((op) + ((uint32_t)(n) << 16) + ((uint32_t)(d) << 12) + (uint32_t)(m))
#define VFP_MOV  0xeeb00b40u
#define VFP_ABS  0xeeb00bc0u
#define VFP_NEG  0xeeb10b40u
#define VFP_SQRT 0xeeb10bc0u
#define VFP_CMP  0xeeb40b40u
#define VFP_OP2(op, d, m) ((op) + ((uint32_t)(d) << 12) + (uint32_t)(m))
#define VFP_CMP0(d) (0xeeb50b40u + ((uint32_t)(d) << 12))				// vcmp.f64 d, #0
#define VFP_ONE(d) (0xeeb70b00u + ((uint32_t)(d) << 12))				// vmov.f64 d, #1.0
#define VFP_FLAGS 0xeef1fa10u											// vmrs APSR_nzcv, fpscr
#define VFP_RDSCR(r) (0xeef10a10u + ((uint32_t)(r) << 12))				// vmrs r, fpscr
#define VFP_WRSCR(r) (0xeee10a10u + ((uint32_t)(r) << 12))				// vmsr fpscr, r
#define VFP_D_FROM_F32(d, s) (0xeeb70ac0u + ((uint32_t)(d) << 12) + ((s) >> 1) + (((s) & 1) << 5))	// vcvt.f64.f32 d, s
#define VFP_D_FROM_S32(d, s) (0xeeb80bc0u + ((uint32_t)(d) << 12) + ((s) >> 1) + (((s) & 1) << 5))	// vcvt.f64.s32 d, s
#define VFP_S32_CHOP(s, d) (0xeebd0bc0u + (((s) >> 1) << 12) + (((s) & 1) << 22) + (uint32_t)(d))	// vcvt.s32.f64 s, d
#define VFP_S32_ROUND(s, d) (0xeebd0b40u + (((s) >> 1) << 12) + (((s) & 1) << 22) + (uint32_t)(d))	// vcvtr.s32.f64 s, d
#define VFP_S_FROM_R(s, r) (0xee000a10u + (((uint32_t)(s) >> 1) << 16) + (((s) & 1) << 7) + ((uint32_t)(r) << 12))	// vmov s, r
#define VFP_R_FROM_S(r, s) (0xee100a10u + (((uint32_t)(s) >> 1) << 16) + (((s) & 1) << 7) + ((uint32_t)(r) << 12))	// vmov r, s
#define VFP_D_FROM_RR(d, lo, hi) (0xec400b10u + ((uint32_t)(hi) << 16) + ((uint32_t)(lo) << 12) + (uint32_t)(d))	// vmov d, lo, hi
#define VFP_RR_FROM_D(lo, hi, d) (0xec500b10u + ((uint32_t)(hi) << 16) + ((uint32_t)(lo) << 12) + (uint32_t)(d))	// vmov lo, hi, d
#define VFP_SBFX(rd, rn, lsb, w) (0xe7a00050u + (((w) - 1u) << 16) + ((uint32_t)(rd) << 12) + ((lsb) << 7) + (uint32_t)(rn))
#define VFP_UBFX(rd, rn, lsb, w) (0xe7e00050u + (((w) - 1u) << 16) + ((uint32_t)(rd) << 12) + ((lsb) << 7) + (uint32_t)(rn))
#define VFP_IF(cond, ins) (((uint32_t)(ins) & 0x0fffffffu) + ((uint32_t)(cond) << 28))
#define VFP_CMP_IMM8(rn, imm, sh) CMP_IMM(rn, imm, ROTATE_SCALE(sh))	// cmp rn, #imm << sh

static int32_t vfp_ofs(const void* data) {
	return (int32_t)((uintptr_t)data-(uintptr_t)&fpu)-VFP_BASE_OFS;
}

// a transfer between reg and fpu.* through the address in base (&fpu + VFP_BASE_OFS)
static void vfp_ldst(uint32_t plus,uint32_t minus,HostReg base,const void* data,unsigned int scale) {
	const int32_t ofs=vfp_ofs(data);
	uint32_t o=(uint32_t)(ofs<0 ? -ofs : ofs);
	const uint32_t limit=(scale==4) ? 1020u : (scale==2 ? 255u : 4095u);
	if (o>limit || (scale==4 && (o & 3u))) E_Exit("dyn_fpu_vfp: offset %d",(int)ofs);
	if (scale==4) o>>=2;
	else if (scale==2) o=((o & 0xf0u) << 4) | (o & 0x0fu);
	cache_addd( (ofs<0 ? minus : plus) + ((uint32_t)base << 16) + o );
}
static void vfp_ld_d(unsigned int d,HostReg base,unsigned int p) { vfp_ldst(0xed900b00u+(d<<12),0xed100b00u+(d<<12),base,&fpu.regs[p],4); }
static void vfp_st_d(unsigned int d,HostReg base,unsigned int p) { vfp_ldst(0xed800b00u+(d<<12),0xed000b00u+(d<<12),base,&fpu.regs[p],4); }
static void vfp_ld_b(HostReg r,HostReg base,const void* data) { vfp_ldst(0xe5d00000u+((uint32_t)r<<12),0xe5500000u+((uint32_t)r<<12),base,data,1); }
static void vfp_st_b(HostReg r,HostReg base,const void* data) { vfp_ldst(0xe5c00000u+((uint32_t)r<<12),0xe5400000u+((uint32_t)r<<12),base,data,1); }
static void vfp_ld_h(HostReg r,HostReg base,const void* data) { vfp_ldst(0xe1d000b0u+((uint32_t)r<<12),0xe15000b0u+((uint32_t)r<<12),base,data,2); }
static void vfp_st_h(HostReg r,HostReg base,const void* data) { vfp_ldst(0xe1c000b0u+((uint32_t)r<<12),0xe14000b0u+((uint32_t)r<<12),base,data,2); }

static void vfp_load_base(HostReg base) {
	gen_mov_dword_to_reg_imm(base,(uint32_t)(uintptr_t)&fpu+VFP_BASE_OFS);
}
static void vfp_base(void) {
	if (!vfp.base) vfp_load_base(VFP_BASE);
	vfp.base=true;
}

// FPSCR for rounding control rc of the x87, through r; keeps the integer flags
static void vfp_round(unsigned int rc,HostReg r) {
	cache_addd( MOV_IMM(r,fpu_detail::ArmRoundingMode(rc) << 6,ROTATE_SCALE(16)) );	// mov r, #mode << 22
	cache_addd( VFP_WRSCR(r) );
}

/* what has to be written for the memory to hold state s */
static uint8_t vfp_valid_diff(const DynVfpState& s) {
	uint8_t diff=0;
	for (unsigned int p=0;p<8;p++) {
		if (s.tag[p]!=VFP_UNKNOWN && ((s.mv >> p) & 1)!=(s.tag[p]==VFP_DOUBLE ? 1 : 0)) diff|=(uint8_t)(1u << p);
	}
	return diff;
}

static Bitu vfp_count(uint8_t bits) {
	Bitu n=0;
	for (;bits;bits&=(uint8_t)(bits-1)) n++;
	return n;
}

// the instructions vfp_flush emits for s, in bytes (at most)
static Bitu vfp_flush_size(const DynVfpState& s) {
	if (!s.on) return 0;
	return 4*(2 + vfp_count(s.dirty) + 2 + vfp_count(vfp_valid_diff(s)) + 4 + (s.dir ? 2 : 0));
}

// fpu.sw with TOP and C1 as in s: the RMW through base, in reg r. clear and set: more bits, << 8
static void vfp_sw_update(const DynVfpState& s,HostReg base,HostReg r,uint32_t clear=0) {
	vfp_ld_h(r,base,&fpu.sw.reg);
	if (s.mtop!=s.top) clear|=0x38u;
	if (s.c1clr) clear|=0x02u;
	if (clear) cache_addd( BIC_IMM(r,r,clear,ROTATE_SCALE(8)) );
	if (s.mtop!=s.top && s.top) cache_addd( ORR_IMM(r,r,(uint32_t)s.top << 3,ROTATE_SCALE(8)) );
}

// write what s keeps in registers or in the translator back to fpu.*, and round to nearest; uses base and ip
static void vfp_flush(const DynVfpState& s,HostReg base,bool have_base) {
	if (s.dir) vfp_round(FPUControlWord::Nearest,temp1);
	const uint8_t diff=vfp_valid_diff(s);
	const bool sw=s.mtop!=s.top || s.c1clr;
	if (!s.dirty && !diff && !sw) return;
	if (!have_base) vfp_load_base(base);
	for (unsigned int p=0;p<8;p++) if (s.dirty & (1u << p)) vfp_st_d(s.dreg[p],base,p);
	for (unsigned int v=0;v<2;v++) {
		bool have=false;
		for (unsigned int p=0;p<8;p++) {
			if (!(diff & (1u << p)) || (s.tag[p]==VFP_DOUBLE ? 1u : 0u)!=v) continue;
			if (!have) cache_addd( MOV_IMM(temp1,v,0) );
			have=true;
			vfp_st_b(temp1,base,&fpu.regvalid[p]);
		}
	}
	if (sw) {
		vfp_sw_update(s,base,temp1);
		vfp_st_h(temp1,base,&fpu.sw.reg);
	}
}

// the state after vfp_flush
static void vfp_flushed(DynVfpState& s) {
	for (unsigned int p=0;p<8;p++) {
		if (s.tag[p]==VFP_UNKNOWN) continue;
		s.mv=(uint8_t)((s.mv & ~(1u << p)) | ((s.tag[p]==VFP_DOUBLE ? 1u : 0u) << p));
	}
	s.dirty=0;
	s.mtop=s.top;
	s.c1clr=false;
	s.dir=false;
}

// the exits added to save_info_dynrec since the last call write back the state as it is now
static void dyn_vfp_mark(void) {
	for (;vfp_marked<used_save_info_dynrec;vfp_marked++) {
		vfp_save[vfp_marked]=vfp;
		vfp_flush_bytes+=vfp_flush_size(vfp);
	}
}

static void dyn_vfp_block_start(void) {
	vfp=DynVfpState();
	vfp_stubs=0;
	vfp_marked=0;
	vfp_flush_bytes=0;
	vfp_last=false;
	dyn_vfp_mark();
}

// before each instruction
static void dyn_vfp_insn_start(void) {
	dyn_vfp_mark();
	if (!vfp_last) {
		vfp.base=false;
		vfp.a4sw=false;
	}
	vfp_last=false;
	vfp_insn.state=vfp;
	vfp_insn.stubs=vfp_stubs;
	vfp_insn.flush_bytes=vfp_flush_bytes;
	// dyn_pf_drop_insn goes back to before this, and vfp_insn.state is the state there
	vfp_nearest_end=nullptr;
	if (vfp.dir) {
		vfp_round(FPUControlWord::Nearest,temp1);
		vfp.dir=false;
		vfp_nearest_end=cache.pos;
	}
}

// at the start of an x87 instruction: the direction stays, the code that dyn_vfp_insn_start just made for the others goes
static void vfp_keep_direction(void) {
	if (vfp_nearest_end!=cache.pos) return;
	cache.pos-=8;
	vfp.dir=true;
	vfp_nearest_end=nullptr;
}

// dyn_pf_drop_insn: the code of the current instruction is dropped
static void dyn_vfp_insn_drop(void) {
	vfp=vfp_insn.state;
	vfp_stubs=vfp_insn.stubs;
	vfp_flush_bytes=vfp_insn.flush_bytes;
	vfp_marked=used_save_info_dynrec;
}

// the block ends: the code that follows leaves it. Uses lr and ip, keeps the host flags.
static void dyn_vfp_finish(void) {
	if (!vfp.on) return;
	dyn_vfp_mark();
	vfp_flush(vfp,HOST_lr,false);
	vfp=DynVfpState();
	vfp.off=true;
}

// bytes the code owed at the end of the block needs
static Bitu dyn_vfp_reserve(void) {
	if (!vfp.on && !vfp_stubs) return 0;
	return vfp_flush_bytes+(vfp_stubs+2)*vfp_stub_bytes_max+128;
}
static bool dyn_vfp_full(void) { return vfp_stubs+2>DYN_VFP_STUBS; }

static void dyn_vfp_init(void) {
	memset(vfp_respec,0,sizeof(vfp_respec));
	memset(vfp_left,0,sizeof(vfp_left));
	vfp_clear_block=nullptr;
}

static uint8_t& vfp_respec_count(uint32_t lin) {
	return vfp_respec[(lin ^ (lin >> 10)) & (VFP_COUNTS-1)];
}

/* called by the generated code */

static bool vfp_is_ordinary(unsigned int p) {
	if (!fpu.regvalid[p]) return false;
	if (fpu.use80[p]) fpu.regs[p].v=float80::convertToDouble(fpu.regs_80[p]);	// regs[p] is not kept up to date then
	const uint32_t exponent=(uint32_t)(fpu.regs[p].raw >> 52) & 0x7ffu;
	if (exponent==0x7ffu || (exponent==0 && (fpu.regs[p].raw << 1)!=0)) return false;
	if (fpu.use80[p]) {
		// an 80-bit value that is a double: the common code computes with that double already
		FPU_Reg_80 exact;
		float80::convertFrom(exact,fpu.regs[p]);
		if (exact.raw.l!=fpu.regs_80[p].raw.l || exact.raw.h!=fpu.regs_80[p].raw.h) return false;
		fpu.use80[p]=false;
	}
	return true;
}

/* After an instruction that ran in the common FPU code: 0 to go on in the block, or 1 + the return
 * code to leave it with, also when an exception is pending now (it comes at the next instruction that
 * waits, which is not in a block with tracking) or a store changed translated code. next_offset: of the
 * next instruction from the block's start; cycles: those of the block so far; want: the
 * registers that have to hold ordinary doubles, and TOP. A block that is left often because of
 * those (it works on 80-bit values) is translated again without tracking. */
static uint32_t dyn_vfp_slow_done(uint32_t next_offset,uint32_t cycles,uint32_t want,CacheBlockDynRec* block) {
	bool stay=!PIC_IRQCheck && !((fpu.sw.reg & ~fpu.cw.reg) & FPUStatusWord::exceptionMask) && (uint32_t)TOP==((want >> 8) & 7u);
	// the block goes on with C1 clear (its write is still owed)
	if ((want & 0x10000u) && fpu.sw.C1) stay=false;
	for (unsigned int p=0;stay && p<8;p++) {
		if ((want >> p) & 1u) stay=vfp_is_ordinary(p);
	}
	if (stay && GCC_LIKELY(!cache_cleared)) return 0;
	if (GCC_UNLIKELY(cache_cleared)) {
		// the block may be gone
	} else if (!PIC_IRQCheck) {
		const uint32_t lin=(uint32_t)SegPhys(cs)+reg_eip;
		if (++vfp_left[(lin ^ (lin >> 10)) & (VFP_COUNTS-1)]>=1000) {
			vfp_left[(lin ^ (lin >> 10)) & (VFP_COUNTS-1)]=0;
			vfp_respec_count(lin+block->vfp_first)=4;
			vfp_clear_block=block;
		}
	}
	if (cpu.code.big) reg_eip+=next_offset;
	else reg_ip=(uint16_t)(reg_ip+next_offset);
	CPU_Cycles-=cycles;
	return 1u+(uint32_t)(PIC_IRQCheck ? BR_Cycles : BR_Normal);
}

// the block was translated for another x87 state: leave before the instruction, drop the block
static uint32_t dyn_vfp_guard_failed(uint32_t info,CacheBlockDynRec* block) {
	uint8_t& count=vfp_respec_count((uint32_t)SegPhys(cs)+reg_eip+(info & 0xffffu));
	if (count<255) count++;
	if (cpu.code.big) reg_eip+=info & 0xffffu;
	else reg_ip=(uint16_t)(reg_ip+(info & 0xffffu));
	CPU_Cycles-=info >> 16;
	vfp_clear_block=block;
	return (uint32_t)BR_Normal;
}

// the run loop, after a block returned
static void dyn_vfp_after_run(void) {
	if (GCC_LIKELY(vfp_clear_block==nullptr)) return;
	CacheBlockDynRec* const block=vfp_clear_block;
	vfp_clear_block=nullptr;
	if (block->page.handler) block->Clear();
}

/* the instruction being translated: its stub */

static DynVfpStub * vfp_cur=nullptr;

static void vfp_open(unsigned int esc) {
	dyn_vfp_mark();
	vfp_cur=&vfp_stub[vfp_stubs];
	vfp_cur->fix.count=0;
	vfp_cur->asides=0;
	vfp_cur->guard=false;
	vfp_cur->before=vfp;
	vfp_cur->touched=0;
	vfp_cur->esc=(uint8_t)esc;
	vfp_cur->mod=decode.modrm.mod;
	vfp_cur->reg=decode.modrm.reg;
	vfp_cur->rm=decode.modrm.rm;
	vfp_cur->big_op=decode.big_op;
	vfp_cur->op_start=decode.op_start;
	vfp_cur->cycles=decode.cycles;
	vfp_cur->fpu_last_insn=decode.fpu_last.insn;
	vfp.a4sw=false;
}

static void vfp_close(void) {
	vfp_last=true;
	if (!vfp_cur->fix.count && !vfp_cur->asides) return;
	vfp_cur->after=vfp;
	vfp_cur->code=decode.code;
	vfp_cur->back=cache.pos;
	vfp_stubs++;
}

static void vfp_slow_if(unsigned int cond) { gen_im_jcc(vfp_cur->fix,B_COND(cond)); }

// b<cond> to a piece behind the block that comes back here or goes to the common code
static unsigned int vfp_aside_if(unsigned int cond,DynVfpAsideKind kind,uint32_t a,uint32_t b=0) {
	if (vfp_cur->asides>=6) E_Exit("dyn_fpu_vfp: asides");
	const unsigned int i=vfp_cur->asides++;
	vfp_cur->aside[i].pos=cache.pos;
	vfp_cur->aside[i].kind=kind;
	vfp_cur->aside[i].a=a;
	vfp_cur->aside[i].b=b;
	cache_addd( B_COND(cond) );
	vfp_cur->aside[i].back=cache.pos;
	return i;
}

// a free one of d8-d15, or 0 when all are in use
static unsigned int vfp_alloc(void) {
	uint32_t used=0;
	for (unsigned int p=0;p<8;p++) if (vfp.tag[p]==VFP_DOUBLE) used|=1u << vfp.dreg[p];
	for (unsigned int d=8;d<16;d++) if (!(used & (1u << d))) return d;
	return 0;
}

// the high word of a double in hi: go on when its exponent is above limit-2 and not that of a NaN
// or infinity (limit 1: a normal number; 2: and not the smallest exponent). Uses a4.
static void vfp_test_exponent(HostReg hi,unsigned int bits,unsigned int limit) {
	cache_addd( VFP_SBFX(HOST_a4,hi,bits==11 ? 20u : 23u,bits) );	// sbfx a4, hi, #20, #11: -1 or 0 when special
	cache_addd( ADD_IMM(HOST_a4,HOST_a4,1,0) );						// add a4, a4, #1
	cache_addd( CMP_IMM(HOST_a4,limit,0) );							// cmp a4, #limit
}

// stack register p as an ordinary double in one of d8-d15
static unsigned int vfp_need(unsigned int p) {
	if (vfp.tag[p]==VFP_DOUBLE) return vfp.dreg[p];
	const unsigned int d=vfp_alloc();
	vfp_base();
	vfp_ld_b(HOST_a3,VFP_BASE,&fpu.use80[p]);
	vfp_ld_b(HOST_a4,VFP_BASE,&fpu.regvalid[p]);
	cache_addd( IM_CMP_REG(HOST_a4,HOST_a3) );				// cmp a4, a3: 1 and 0 for a valid double
	vfp_slow_if(DRC_CC_LS);
	vfp_ld_d(d,VFP_BASE,p);
	cache_addd( VFP_R_FROM_S(HOST_a4,2*d+1) );
	vfp_test_exponent(HOST_a4,11,1);
	vfp_aside_if(DRC_CC_LS,VFP_ZERO,d);
	vfp.tag[p]=VFP_DOUBLE;
	vfp.dreg[p]=(uint8_t)d;
	vfp.dirty&=(uint8_t)~(1u << p);
	vfp.u80z|=(uint8_t)(1u << p);
	vfp.mv|=(uint8_t)(1u << p);
	return d;
}

// the register a push goes to has to be empty
static void vfp_need_empty(unsigned int p) {
	if (vfp.tag[p]==VFP_EMPTY) return;
	vfp_base();
	vfp_ld_b(HOST_a4,VFP_BASE,&fpu.regvalid[p]);
	cache_addd( CMP_IMM(HOST_a4,0,0) );
	vfp_slow_if(DRC_CC_NE);
	vfp.tag[p]=VFP_EMPTY;
	vfp.mv&=(uint8_t)~(1u << p);
}

// register p is an ordinary double now, in d (which is not p's register so far, or is)
static void vfp_set(unsigned int p,unsigned int d) {
	const uint8_t bit=(uint8_t)(1u << p);
	if (vfp.tag[p]==VFP_UNKNOWN) {
		vfp_base();
		cache_addd( MOV_IMM(HOST_a4,1,0) );
		vfp_st_b(HOST_a4,VFP_BASE,&fpu.regvalid[p]);
		vfp.mv|=bit;
	}
	if (!(vfp.u80z & bit)) {
		vfp_base();
		cache_addd( MOV_IMM(HOST_a4,0,0) );
		vfp_st_b(HOST_a4,VFP_BASE,&fpu.use80[p]);
		vfp.u80z|=bit;
	}
	vfp.tag[p]=VFP_DOUBLE;
	vfp.dreg[p]=(uint8_t)d;
	vfp.dirty|=bit;
	vfp_cur->touched|=bit;
}

static void vfp_push(unsigned int d) {
	vfp.top=(uint8_t)((vfp.top-1) & 7);
	vfp_set(vfp.top,d);
	vfp.c1clr=true;
}

static void vfp_pop(void) {
	vfp.tag[vfp.top]=VFP_EMPTY;
	vfp.dirty&=(uint8_t)~(1u << vfp.top);
	vfp.top=(uint8_t)((vfp.top+1) & 7);
}

static unsigned int vfp_st(unsigned int i) { return (vfp.top+i) & 7u; }

// the host rounds in the guest's direction, which is known, from here on
static void vfp_direction(void) {
	if (vfp.rc==FPUControlWord::Nearest || vfp.dir) return;
	vfp_round(vfp.rc,HOST_a4);
	vfp.dir=true;
}

/* dst = op(a, b) as fpu_detail's FPU_HOST_OP: with PE set only the result's exponent has to be
 * looked at; without it the host's inexact flag decides (VFP_EXACT). A zero result is as exact
 * as zero_kind says of zero_a (-1: the result) and zero_b. The host rounds as the guest wants,
 * as with fpu_detail's HostRounding. Setting the direction waits for the operations in flight, so it stays
 * (vfp.dir) until something else than an x87 instruction done here follows: nothing in those minds. Quake
 * draws its picture with rounding toward zero. Where the direction is not known, nearest is the fast
 * path and VFP_ROUNDED does the others. */
static void vfp_arith(unsigned int dst,uint32_t ins,DynVfpAsideKind zero_kind,int zero_a,int zero_b=0) {
	const unsigned int r=vfp_alloc();
	ins+=(uint32_t)r << 12;
	int rounded=-1;
	if (vfp.rc==0xff) {
		vfp_base();
		vfp_ld_h(HOST_a4,VFP_BASE,&fpu.cw.reg);
		cache_addd( TST_IMM(HOST_a4,0x0c,ROTATE_SCALE(8)) );				// tst a4, #0xc00
		rounded=(int)vfp_aside_if(DRC_CC_NE,VFP_ROUNDED,ins,vfp.pe ? 0 : 1);
	} else vfp_direction();
	if (!vfp.pe) {
		vfp_base();
		vfp_ld_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
		cache_addd( TST_IMM(HOST_a4,0x20,0) );
		const unsigned int i=vfp_aside_if(DRC_CC_EQ,VFP_EXACT,ins);
		cache_addd( ins );
		vfp_cur->aside[i].back=cache.pos;
	} else cache_addd( ins );
	if (rounded>=0) vfp_cur->aside[rounded].back=cache.pos;
	cache_addd( VFP_R_FROM_S(HOST_a4,2*r+1) );
	vfp_test_exponent(HOST_a4,11,2);
	vfp_aside_if(DRC_CC_LS,zero_kind,(uint32_t)(zero_a<0 ? (int)r : zero_a),(uint32_t)zero_b);
	unsigned int d=r;
	if (!r) {
		d=vfp.dreg[dst];
		cache_addd( VFP_OP2(VFP_MOV,d,0) );
	}
	vfp_set(dst,d);
}

/* the arithmetic instructions by their number in the ModR/M byte, dst = dst op src as the
 * functions FPU_FADD(dst,src) and so on: 0 add, 1 mul, 4 sub, 5 subr, 6 div, 7 divr */
static void vfp_arith_op(unsigned int op,unsigned int dst,unsigned int src) {
	const unsigned int d=vfp.dreg[dst];
	switch (op) {
	case 0: vfp_arith(dst,VFP_OP3(VFP_ADD,0,d,src),VFP_ZERO,-1); break;
	case 1: vfp_arith(dst,VFP_OP3(VFP_MUL,0,d,src),VFP_EITHER_ZERO,(int)d,(int)src); break;
	case 4: vfp_arith(dst,VFP_OP3(VFP_SUB,0,d,src),VFP_ZERO,-1); break;
	case 5: vfp_arith(dst,VFP_OP3(VFP_SUB,0,src,d),VFP_ZERO,-1); break;
	// the zero of a zero dividend (zero divided by zero is a NaN)
	case 6: vfp_arith(dst,VFP_OP3(VFP_DIV,0,d,src),VFP_BOTH_ZERO,-1,(int)d); break;
	case 7: vfp_arith(dst,VFP_OP3(VFP_DIV,0,src,d),VFP_BOTH_ZERO,-1,(int)src); break;
	default: E_Exit("dyn_fpu_vfp: arithmetic %u",op);
	}
}

// compare st(0) with src, then pop
static void vfp_compare(unsigned int src,unsigned int pops) {
	cache_addd( VFP_OP2(VFP_CMP,vfp.dreg[vfp.top],src) );
	cache_addd( VFP_FLAGS );
	cache_addd( MOV_IMM(HOST_lr,0,0) );
	cache_addd( VFP_IF(DRC_CC_EQ,MOV_IMM(HOST_lr,0x40,ROTATE_SCALE(8))) );	// moveq lr, #0x4000: C3
	cache_addd( VFP_IF(DRC_CC_MI,MOV_IMM(HOST_lr,0x01,ROTATE_SCALE(8))) );	// movmi lr, #0x100: C0
	while (pops--) vfp_pop();
	vfp_base();
	vfp_sw_update(vfp,VFP_BASE,HOST_a4,0x47);
	cache_addd( ORR_REG_LSL_IMM(HOST_a4,HOST_a4,HOST_lr,0) );
	vfp_st_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
	vfp.mtop=vfp.top;
	vfp.c1clr=false;
	vfp.a4sw=true;
}

/* memory operands: the address is in FC_ADDR, the limit was checked */

// the first 8 of the 8 or 10 bytes at FC_ADDR, and the host address in ip
static void vfp_mem(unsigned int size,bool write) {
	cache_addd( MOV_REG_LSL_IMM(temp1,FC_ADDR,20) );						// mov ip, addr, lsl #20
	cache_addd( 0xe3700000u+((uint32_t)temp1 << 16)+(size-1u)+(12u << 7) );	// cmn ip, #(size-1) << 20
	vfp_slow_if(DRC_CC_CS);													// a page crossing
	cache_addd( MOV_REG_LSR_IMM(temp1,FC_ADDR,12) );
	if (write) cache_addd( ADD_IMM(temp2,DRC_TLB_READ,1,10) );				// the write table
	cache_addd( LDR_REG_LSL_IMM(temp1,write ? temp2 : DRC_TLB_READ,temp1,2) );
	cache_addd( CMP_IMM(temp1,0,0) );
	vfp_slow_if(DRC_CC_EQ);
	cache_addd( ADD_REG_LSL_IMM(temp1,temp1,FC_ADDR,0) );
	if (!write) {
		cache_addd( LDR_IMM(HOST_a1,temp1,0) );
		cache_addd( LDR_IMM(HOST_a2,temp1,4) );
	}
}

enum DynVfpOperand : uint8_t { VFP_F32, VFP_I32, VFP_F64, VFP_I16 };

// the memory operand as an ordinary double in d
static void vfp_operand(DynVfpOperand type,unsigned int d) {
	switch (type) {
	case VFP_F32:
		gen_im_tlb_access(vfp_cur->fix,FC_ADDR,HOST_a1,4,false);
		cache_addd( VFP_S_FROM_R(0,HOST_a1) );
		cache_addd( VFP_D_FROM_F32(d,0u) );
		vfp_test_exponent(HOST_a1,8,1);
		vfp_aside_if(DRC_CC_LS,VFP_ZERO,d);
		break;
	case VFP_F64:
		vfp_mem(8,false);
		cache_addd( VFP_D_FROM_RR(d,HOST_a1,HOST_a2) );
		vfp_test_exponent(HOST_a2,11,1);
		vfp_aside_if(DRC_CC_LS,VFP_ZERO,d);
		break;
	case VFP_I16:
	case VFP_I32:
		gen_im_tlb_access(vfp_cur->fix,FC_ADDR,HOST_a1,type==VFP_I16 ? 2 : 4,false);
		if (type==VFP_I16) cache_addd( SXTH(HOST_a1,HOST_a1,0) );
		cache_addd( VFP_S_FROM_R(0,HOST_a1) );
		cache_addd( VFP_D_FROM_S32(d,0u) );
		break;
	}
}

// PE is about to be set by an inexact store: only when it is set already (inexact is the
// condition the host flags hold now)
static void vfp_inexact_needs_pe(unsigned int exact_cond) {
	uint8_t* const exact=cache.pos;
	cache_addd( B_COND(exact_cond) );
	vfp_ld_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
	cache_addd( TST_IMM(HOST_a4,0x20,0) );
	vfp_slow_if(DRC_CC_EQ);
	gen_im_fill(exact);
}

// after the store: C1 from lr (0 or 1), or 0
static void vfp_store_done(bool c1_in_lr,unsigned int pops) {
	while (pops--) vfp_pop();
	if (!c1_in_lr) {
		vfp.c1clr=true;
		return;
	}
	vfp_base();
	vfp_sw_update(vfp,VFP_BASE,HOST_a4,0x02);
	cache_addd( ORR_REG_LSL_IMM(HOST_a4,HOST_a4,HOST_lr,9) );
	vfp_st_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
	vfp.mtop=vfp.top;
	vfp.c1clr=false;
}

// rounding control not known: r is 0 for nearest, 0xc00 for toward zero, else the common code
static void vfp_get_rc(HostReg r) {
	vfp_ld_h(r,VFP_BASE,&fpu.cw.reg);
	cache_addd( AND_IMM(r,r,0x0c,ROTATE_SCALE(8)) );
	cache_addd( VFP_CMP_IMM8(r,0x0c,8) );
	cache_addd( VFP_IF(DRC_CC_NE,CMP_IMM(r,0,0)) );
	vfp_slow_if(DRC_CC_NE);
}

// FST m32 with rounding to nearest or toward zero, on the double's bits
static void vfp_store_f32(unsigned int pops) {
	const HostReg lo=HOST_a1,hi=HOST_a2,f=HOST_a3;
	const unsigned int d=vfp.dreg[vfp.top];
	const bool nearest=vfp.rc!=FPUControlWord::Chop;
	if (!vfp.pe || vfp.rc==0xff) vfp_base();
	cache_addd( VFP_RR_FROM_D(lo,hi,d) );
	// a double exponent of 381h to 47Dh becomes a normal float whatever the rounding does
	cache_addd( VFP_UBFX(HOST_a4,hi,20u,11u) );
	cache_addd( SUB_IMM(HOST_a4,HOST_a4,0xe0,ROTATE_SCALE(2)) );			// sub a4, a4, #0x380
	cache_addd( SUB_IMM(HOST_a4,HOST_a4,1,0) );
	cache_addd( CMP_IMM(HOST_a4,252,0) );
	cache_addd( MOV_REG_LSL_IMM(f,hi,3) );									// mov f, hi, lsl #3
	cache_addd( ORR_REG_LSR_IMM(f,f,lo,29) );								// orr f, f, lo, lsr #29
	cache_addd( ADD_IMM(f,f,1,ROTATE_SCALE(30)) );							// add f, f, #0x40000000: the exponent's bias
	cache_addd( MOV_REG_LSR_IMM(HOST_a4,hi,31) );
	cache_addd( BFI(f,HOST_a4,31,1) );										// the sign
	if (nearest) cache_addd( MOV_IMM(HOST_lr,0,0) );
	cache_addd( MOV_REG_LSL_IMM(temp3,lo,3) );								// the bits that are cut off
	vfp_aside_if(DRC_CC_HI,VFP_ZERO,d,1);
	if (!vfp.pe) {
		cache_addd( CMP_IMM(temp3,0,0) );
		vfp_inexact_needs_pe(DRC_CC_EQ);
	}
	if (nearest) {
		uint8_t* chop=nullptr;
		if (vfp.rc==0xff) {
			vfp_get_rc(HOST_a4);
			cache_addd( CMP_IMM(HOST_a4,0,0) );
			chop=cache.pos;
			cache_addd( B_COND(DRC_CC_NE) );
		}
		cache_addd( AND_IMM(HOST_a4,f,1,0) );
		cache_addd( ORR_REG_LSL_IMM(HOST_a4,HOST_a4,temp3,0) );				// a tie rounds to even
		cache_addd( VFP_CMP_IMM8(HOST_a4,2,30) );							// cmp a4, #0x80000000
		cache_addd( VFP_IF(DRC_CC_HI,ADD_IMM(f,f,1,0)) );
		cache_addd( VFP_IF(DRC_CC_HI,MOV_IMM(HOST_lr,1,0)) );				// C1: rounded up
		if (chop) gen_im_fill(chop);
	}
	gen_im_tlb_access(vfp_cur->fix,FC_ADDR,f,4,true);
	vfp_store_done(nearest,pops);
}

static void vfp_store_f64(unsigned int pops) {
	cache_addd( VFP_RR_FROM_D(HOST_a1,HOST_a2,vfp.dreg[vfp.top]) );
	vfp_mem(8,true);
	cache_addd( STR_IMM(HOST_a1,temp1,0) );
	cache_addd( STR_IMM(HOST_a2,temp1,4) );
	vfp_store_done(false,pops);
}

// FIST m32
static void vfp_store_i32(unsigned int pops) {
	const unsigned int d=vfp.dreg[vfp.top];
	const bool chop=vfp.rc==FPUControlWord::Chop;
	if (!vfp.pe || vfp.rc==0xff) vfp_base();
	if (vfp.rc==0xff) {
		vfp_ld_h(HOST_a4,VFP_BASE,&fpu.cw.reg);
		cache_addd( AND_IMM(HOST_a4,HOST_a4,0x0c,ROTATE_SCALE(8)) );
		cache_addd( VFP_S32_ROUND(0u,d) );
		cache_addd( VFP_CMP_IMM8(HOST_a4,0x0c,8) );
		cache_addd( VFP_IF(DRC_CC_EQ,VFP_S32_CHOP(0u,d)) );
		cache_addd( VFP_IF(DRC_CC_NE,CMP_IMM(HOST_a4,0,0)) );
		vfp_aside_if(DRC_CC_NE,VFP_ROUNDED,VFP_S32_ROUND(0u,d),0);
	} else {
		if (!chop) vfp_direction();
		cache_addd( chop ? VFP_S32_CHOP(0u,d) : VFP_S32_ROUND(0u,d) );
	}
	cache_addd( VFP_R_FROM_S(HOST_a1,0) );
	// 80000000h and 7FFFFFFFh are also what a value out of range gives
	cache_addd( ADD_IMM(HOST_a4,HOST_a1,2,ROTATE_SCALE(30)) );				// add a4, a1, #0x80000000
	cache_addd( ADD_IMM(HOST_a4,HOST_a4,1,0) );
	cache_addd( CMP_IMM(HOST_a4,1,0) );
	vfp_slow_if(DRC_CC_LS);
	if (!chop || !vfp.pe) {
		cache_addd( VFP_D_FROM_S32(1,0u) );
		cache_addd( VFP_OP2(VFP_CMP,1,d) );
		cache_addd( VFP_FLAGS );
	}
	if (!chop) {
		// C1: the magnitude was rounded up, that is value > d for a positive d and < for a negative
		cache_addd( VFP_R_FROM_S(HOST_a4,2*d+1) );
		cache_addd( MOV_REG_LSR_IMM(HOST_a4,HOST_a4,31) );
		cache_addd( MOV_IMM(HOST_lr,0,0) );
		cache_addd( VFP_IF(DRC_CC_GT,0xe2200001u+((uint32_t)HOST_lr << 12)+((uint32_t)HOST_a4 << 16)) );	// eorgt lr, a4, #1
		cache_addd( VFP_IF(DRC_CC_MI,MOV_REG_LSL_IMM(HOST_lr,HOST_a4,0)) );		// movmi lr, a4
	}
	if (!vfp.pe) vfp_inexact_needs_pe(DRC_CC_EQ);
	gen_im_tlb_access(vfp_cur->fix,FC_ADDR,HOST_a1,4,true);
	vfp_store_done(!chop,pops);
}

/* FLD m80 of a zero or of a value that is an ordinary double (what FSTP m80 saved, mostly). Others go
 * to the common code and stay 80-bit values, so the register is not taken for a double after this. */
static void vfp_load_f80(void) {
	const unsigned int p=vfp_st(7);
	const HostReg lo=HOST_a1,hi=HOST_a2,se=HOST_a3;
	vfp_need_empty(p);
	vfp_base();
	vfp_mem(10,false);
	cache_addd( LDRH_IMM(se,temp1,8) );
	cache_addd( MOV_REG_LSL_IMM(HOST_a4,lo,21) | (1u << 20) );				// movs a4, lo, lsl #21: the bits a double has not
	vfp_slow_if(DRC_CC_NE);
	cache_addd( VFP_UBFX(HOST_a4,se,0u,15u) );
	cache_addd( SUB_IMM(HOST_a4,HOST_a4,0x3c,ROTATE_SCALE(8)) );			// sub a4, a4, #0x3c00: the double's exponent
	cache_addd( SUB_IMM(HOST_lr,HOST_a4,1,0) );
	cache_addd( CMP_IMM(HOST_lr,0x7e,ROTATE_SCALE(4)) );
	const unsigned int zero=vfp_aside_if(DRC_CC_HI,VFP_ZERO80,0);
	cache_addd( CMP_IMM(hi,0,0) );
	vfp_slow_if(DRC_CC_PL);													// no integer bit
	cache_addd( MOV_REG_LSR_IMM(lo,lo,11) );
	cache_addd( ORR_REG_LSL_IMM(lo,lo,hi,21) );
	cache_addd( VFP_UBFX(hi,hi,11u,20u) );
	cache_addd( BFI(hi,HOST_a4,20,11) );
	cache_addd( MOV_REG_LSR_IMM(se,se,15) );
	vfp_cur->aside[zero].back=cache.pos;
	cache_addd( BFI(hi,se,31,1) );
	cache_addd( VFP_D_FROM_RR(0,lo,hi) );
	vfp_st_d(0,VFP_BASE,p);
	cache_addd( MOV_IMM(HOST_a4,1,0) );
	vfp_st_b(HOST_a4,VFP_BASE,&fpu.regvalid[p]);
	cache_addd( MOV_IMM(HOST_a4,0,0) );
	vfp_st_b(HOST_a4,VFP_BASE,&fpu.use80[p]);
	vfp.top=(uint8_t)p;
	vfp.tag[p]=VFP_UNKNOWN;
	vfp.mv|=(uint8_t)(1u << p);
	vfp.u80z&=(uint8_t)~(1u << p);
	vfp.c1clr=true;
}

// FSTP m80
static void vfp_store_f80(void) {
	const HostReg lo=HOST_a1,hi=HOST_lr,se=HOST_a3;
	cache_addd( VFP_RR_FROM_D(lo,HOST_a2,vfp.dreg[vfp.top]) );
	cache_addd( VFP_UBFX(se,HOST_a2,20u,11u) );
	cache_addd( MOV_REG_LSR_IMM(HOST_a4,HOST_a2,31) );
	cache_addd( MOV_REG_LSL_IMM(hi,HOST_a2,11) );
	cache_addd( ORR_REG_LSR_IMM(hi,hi,lo,21) );
	cache_addd( MOV_REG_LSL_IMM(lo,lo,11) );
	cache_addd( CMP_IMM(se,0,0) );											// a zero, or
	cache_addd( VFP_IF(DRC_CC_NE,ORR_IMM(hi,hi,2,ROTATE_SCALE(30))) );		// the integer bit
	cache_addd( VFP_IF(DRC_CC_NE,ADD_IMM(se,se,0x3c,ROTATE_SCALE(8))) );	// and the exponent's bias
	cache_addd( ORR_REG_LSL_IMM(se,se,HOST_a4,15) );
	vfp_mem(10,true);
	cache_addd( STR_IMM(lo,temp1,0) );
	cache_addd( STR_IMM(hi,temp1,4) );
	cache_addd( STRH_IMM(se,temp1,8) );
	vfp_store_done(false,1);
}

/* the instructions that stay calls of the common FPU code: how they change the stack */
enum : uint8_t { VFP_OFF=0xff, VFP_T0=1, VFP_T1=2, VFP_FLDCW=4, VFP_PUSH=0x10, VFP_POP=0x20 };

// VFP_OFF: anything may change (or not known here), no tracking after it
static uint8_t vfp_call_kind(unsigned int esc) {
	const Bitu reg=decode.modrm.reg,rm=decode.modrm.rm;
	if (decode.modrm.mod==3) {
		switch (esc) {
		// arithmetic with an empty register or the like: the result is in ST(0), or in
		// ST(i) for the groups 4 and 6
		case 0: return (reg==2 || reg==3) ? VFP_OFF : VFP_T0;
		case 4: return (reg==2 || reg==3 || rm>1) ? VFP_OFF : (rm ? VFP_T1 : VFP_T0);
		case 6: return (reg==2 || reg==3 || rm!=1) ? VFP_OFF : (VFP_POP|VFP_T0);
		case 1:
			if (reg==2) return 0;									// FNOP
			if (reg==4) return (rm==4 || rm==5) ? VFP_T0 : VFP_OFF;	// FTST, FXAM
			if (reg==5) return rm<7 ? (VFP_PUSH|VFP_T0) : VFP_OFF;	// the constants
			if (reg==6) {
				if (rm==0 || rm==5) return VFP_T0;					// F2XM1, FPREM1
				if (rm==1 || rm==3) return VFP_POP|VFP_T0;			// FYL2X, FPATAN
				if (rm==2 || rm==4) return VFP_PUSH|VFP_T0|VFP_T1;	// FPTAN, FXTRACT
			}
			if (reg==7) {
				if (rm==1) return VFP_POP|VFP_T0;					// FYL2XP1
				if (rm==3) return VFP_PUSH|VFP_T0|VFP_T1;			// FSINCOS
				return VFP_T0;
			}
			return VFP_OFF;
		case 2: return reg<4 ? VFP_T0 : VFP_OFF;					// FCMOVcc
		case 3: return reg<4 ? VFP_T0 : ((reg==5 || reg==6) ? 0 : VFP_OFF);	// FCMOVcc, FUCOMI, FCOMI
		case 7: return (reg==5 || reg==6) ? VFP_POP : VFP_OFF;		// FUCOMIP, FCOMIP
		default: return VFP_OFF;
		}
	}
	switch (esc) {
	case 0: case 2: case 4: case 6: return (reg==2 || reg==3) ? VFP_OFF : VFP_T0;	// arithmetic, as above
	case 1: return reg==5 ? VFP_FLDCW : (reg==7 ? 0 : (reg==2 ? VFP_T0 : (reg==3 ? VFP_POP : VFP_OFF)));
	case 3:
		if (reg==1 || reg==3 || reg==7) return VFP_POP;				// FISTTP, FISTP, FSTP m80
		return reg==2 ? VFP_T0 : (reg==5 ? (VFP_PUSH|VFP_T0) : VFP_OFF);
	case 5: return reg==1 || reg==3 ? VFP_POP : (reg==2 ? VFP_T0 : (reg==7 ? 0 : VFP_OFF));
	case 7:
		if (reg==4 || reg==5) return VFP_PUSH|VFP_T0;				// FBLD, FILD m64
		return reg==2 ? VFP_T0 : (reg==0 ? VFP_OFF : VFP_POP);
	default: return VFP_OFF;
	}
}

static void dyn_vfp_common_esc(unsigned int esc);

// the instruction through dyn_fpu.h (its ModR/M byte is read), with the state written back
static void vfp_call(unsigned int esc,uint8_t kind) {
	dyn_vfp_mark();
	vfp_flush(vfp,VFP_BASE,vfp.base);
	vfp_flushed(vfp);
	vfp.base=false;
	vfp.a4sw=false;
	dyn_vfp_common_esc(esc);
	if (kind==VFP_OFF) {
		dyn_vfp_mark();
		vfp=DynVfpState();
		vfp.off=true;
		dyn_fpu_check_code_changed(esc);
		dyn_fpu_post_instruction();
		return;
	}
	dyn_fpu_check_code_changed(esc);
	// as dyn_fpu_post_instruction, and the block ends when an exception that is not masked is pending
	// now: the instructions after this one do not look for it
	uint8_t* const none=gen_fpu_no_unmasked_exception();
	gen_mov_dword_to_reg_imm(FC_RETOP,1);
	dyn_fpu_exit_after(gen_create_branch_long_nonzero(FC_RETOP,true));
	gen_im_fill(none);
	dyn_fpu_check_irqrequest();

	if (kind & VFP_PUSH) vfp.top=(uint8_t)((vfp.top-1) & 7);
	if (kind & VFP_POP) {
		vfp.tag[vfp.top]=VFP_EMPTY;
		vfp.mv&=(uint8_t)~(1u << vfp.top);
		vfp.top=(uint8_t)((vfp.top+1) & 7);
	}
	vfp.mtop=vfp.top;
	for (unsigned int i=0;i<2;i++) {
		if (!(kind & (i ? VFP_T1 : VFP_T0))) continue;
		vfp.tag[vfp_st(i)]=VFP_UNKNOWN;
		vfp.u80z&=(uint8_t)~(1u << vfp_st(i));
	}
	if (kind & (VFP_PUSH|VFP_POP)) {
		// some of them leave the stack as it is in special cases
		vfp_base();
		vfp_ld_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
		cache_addd( VFP_UBFX(HOST_a4,HOST_a4,11u,3u) );
		cache_addd( 0xe2200000u+((uint32_t)HOST_a4 << 12)+((uint32_t)HOST_a4 << 16)+vfp.top );	// eor a4, a4, #top
		dyn_fpu_exit_after(gen_create_branch_long_nonzero(HOST_a4,true));
	}
	if (kind==VFP_FLDCW) {
		vfp.rc=0xff;
	}
	dyn_vfp_mark();
	vfp_last=true;
}

// the test before a block's first x87 instruction, for the state the guest is in now
static bool vfp_start(void) {
	if (vfp_respec_count((uint32_t)decode.op_start)>=4) return false;
	if (fpu_detail::extended_precision) return false;		// "fpu precision=extended"
	if ((fpu.sw.reg & ~fpu.cw.reg) & FPUStatusWord::exceptionMask) return false;
	vfp_open(0);
	decode.block->vfp_first=(uint16_t)(decode.op_start-decode.code_start);
	vfp.on=true;
	vfp.pe=fpu.sw.PE;
	vfp.rc=(uint8_t)(unsigned)fpu.cw.RC;
	vfp.top=vfp.mtop=(uint8_t)TOP;
	vfp_base();
	vfp_ld_h(HOST_a3,VFP_BASE,&fpu.cw.reg);
	vfp_ld_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
	cache_addd( BIC_REG_LSL_IMM(HOST_a2,HOST_a4,HOST_a3,0) );
	cache_addd( TST_IMM(HOST_a2,0x3f,0) );									// tst a2, #0x3f: nothing pending
	cache_addd( VFP_IF(DRC_CC_EQ,VFP_UBFX(HOST_a2,HOST_a4,11u,3u)) );
	cache_addd( VFP_IF(DRC_CC_EQ,CMP_IMM(HOST_a2,vfp.top,0)) );
	cache_addd( VFP_IF(DRC_CC_EQ,VFP_UBFX(HOST_a2,HOST_a3,10u,2u)) );
	cache_addd( VFP_IF(DRC_CC_EQ,CMP_IMM(HOST_a2,vfp.rc,0)) );
	if (vfp.pe) {
		cache_addd( VFP_IF(DRC_CC_EQ,AND_IMM(HOST_a2,HOST_a4,0x20,0)) );
		cache_addd( VFP_IF(DRC_CC_EQ,CMP_IMM(HOST_a2,0x20,0)) );
	}
	vfp_slow_if(DRC_CC_NE);
	vfp_cur->guard=true;
	vfp_cur->cycles=decode.cycles-1;
	vfp_close();
	return true;
}

// before the direction changes: to nearest
static void vfp_nearest(void) {
	if (vfp.dir) vfp_round(FPUControlWord::Nearest,HOST_a4);
	vfp.dir=false;
}

// the memory operand's address in FC_ADDR, its limit checked, and the instruction opened
static void vfp_open_mem(unsigned int esc) {
	dyn_vfp_mark();
	dyn_fill_ea(FC_ADDR);
	dyn_fpu_ea_limit_check(esc);
	vfp.base=false;							// the address calculation uses that register
	vfp_open(esc);
}

// the instruction in VFP registers; false when it is not one of those (nothing emitted then)
static bool vfp_inline(unsigned int esc) {
	const unsigned int reg=(unsigned int)decode.modrm.reg,rm=decode.modrm.rm;
	const unsigned int st0=vfp_st(0);
	const bool have0=vfp.tag[st0]!=VFP_EMPTY;
	const bool room=vfp.tag[vfp_st(7)]!=VFP_DOUBLE;
	const bool rounds=vfp.rc!=FPUControlWord::Down && vfp.rc!=FPUControlWord::Up;

	if (decode.modrm.mod!=3) {
		if (!(esc & 1)) {
			// ST(0) and a memory operand
			if (!have0) return false;
			vfp_open_mem(esc);
			vfp_need(st0);
			vfp_operand((DynVfpOperand)(esc >> 1),1);
			if (reg==2 || reg==3) vfp_compare(1,reg==3 ? 1 : 0);
			else vfp_arith_op(reg,st0,1);
			vfp_close();
			return true;
		}
		const DynVfpOperand type=(esc==1) ? VFP_F32 : (esc==3 ? VFP_I32 : (esc==5 ? VFP_F64 : VFP_I16));
		if (reg==0) {						// FLD, FILD
			if (!room) return false;
			vfp_open_mem(esc);
			vfp_need_empty(vfp_st(7));
			const unsigned int d=vfp_alloc();
			vfp_operand(type,d);
			vfp_push(d);
			vfp_close();
			return true;
		}
		if ((reg==2 || reg==3) && type!=VFP_I16) {	// FST(P), FIST(P)
			if (!have0 || (type==VFP_F32 && !rounds)) return false;
			vfp_open_mem(esc);
			vfp_need(st0);
			if (type==VFP_F32) vfp_store_f32(reg==3 ? 1 : 0);
			else if (type==VFP_F64) vfp_store_f64(reg==3 ? 1 : 0);
			else vfp_store_i32(reg==3 ? 1 : 0);
			vfp_close();
			return true;
		}
		if (esc==3 && reg==5) {								// FLD m80
			if (!room) return false;
			vfp_open_mem(esc);
			vfp_load_f80();
			vfp_close();
			return true;
		}
		if (esc==3 && reg==7) {								// FSTP m80
			if (!have0) return false;
			vfp_open_mem(esc);
			vfp_need(st0);
			vfp_store_f80();
			vfp_close();
			return true;
		}
		if (esc==1 && reg==5 && FPU_ArchitectureType>FPU_ARCHTYPE_8087) {	// FLDCW
			// nothing is pending: when nothing is with the new masks either, ES, B and the IRQ stay as they are
			vfp_open_mem(esc);
			vfp_nearest();
			vfp_base();
			gen_im_tlb_access(vfp_cur->fix,FC_ADDR,HOST_a1,2,false);
			vfp_ld_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
			cache_addd( BIC_REG_LSL_IMM(HOST_a4,HOST_a4,HOST_a1,0) );
			cache_addd( TST_IMM(HOST_a4,0x3f,0) );
			vfp_slow_if(DRC_CC_NE);
			// as FPUControlWord's operator=
			cache_addd( VFP_UBFX(HOST_a1,HOST_a1,0u,13u) );
			cache_addd( BIC_IMM(HOST_a1,HOST_a1,0x80,0) );
			cache_addd( ORR_IMM(HOST_a1,HOST_a1,0x40,0) );
			vfp_st_h(HOST_a1,VFP_BASE,&fpu.cw.reg);
			vfp.rc=0xff;
			vfp_close();
			return true;
		}
		if (esc==1 && reg==7) {								// FNSTCW
			vfp_open_mem(esc);
			vfp_base();
			vfp_ld_h(HOST_a1,VFP_BASE,&fpu.cw.reg);
			gen_im_tlb_access(vfp_cur->fix,FC_ADDR,HOST_a1,2,true);
			vfp_close();
			return true;
		}
		return false;
	}

	const unsigned int sti=vfp_st(rm);
	const bool havei=vfp.tag[sti]!=VFP_EMPTY;
	bool compare=false;
	unsigned int pops=0;
	switch (esc) {
	case 0:
		if (reg==2 || reg==3) { compare=true; pops=reg-2; break; }
		if (!have0 || !havei) return false;
		vfp_open(esc);
		vfp_need(st0);
		vfp_arith_op(reg,st0,vfp_need(sti));
		vfp_close();
		return true;
	case 4:
	case 6:
		if (esc==4 && (reg==2 || reg==3)) { compare=true; pops=reg-2; break; }
		if (reg==2) { compare=true; pops=1; break; }
		if (reg==3) {
			if (rm!=1) return false;
			compare=true; pops=2; break;
		}
		if (!have0 || !havei) return false;
		vfp_open(esc);
		vfp_need(sti);
		// 4 to 7 are the reversed operation first here
		vfp_arith_op(reg>=4 ? (reg ^ 1u) : reg,sti,vfp_need(st0));
		if (esc==6) vfp_pop();
		vfp_close();
		return true;
	case 1:
		switch (reg) {
		case 0:								// FLD ST(i)
			if (!havei || !room) return false;
			vfp_open(esc);
			vfp_need(sti);
			vfp_need_empty(vfp_st(7));
			{
				const unsigned int d=vfp_alloc();
				cache_addd( VFP_OP2(VFP_MOV,d,vfp.dreg[sti]) );
				vfp_push(d);
			}
			vfp_close();
			return true;
		case 1: goto fxch;
		case 3: pops=1; goto fst;
		case 4:
			if (rm>1 || !have0) return false;	// FCHS, FABS
			vfp_open(esc);
			vfp_need(st0);
			cache_addd( VFP_OP2(rm ? VFP_ABS : VFP_NEG,vfp.dreg[st0],vfp.dreg[st0]) );
			vfp.dirty|=(uint8_t)(1u << st0);
			vfp_cur->touched|=(uint8_t)(1u << st0);
			vfp.c1clr=true;
			vfp_close();
			return true;
		case 5:
			if ((rm!=0 && rm!=6) || !room) return false;	// FLD1, FLDZ
			vfp_open(esc);
			vfp_need_empty(vfp_st(7));
			{
				const unsigned int d=vfp_alloc();
				if (rm==0) cache_addd( VFP_ONE(d) );
				else {
					cache_addd( MOV_IMM(HOST_a4,0,0) );
					cache_addd( VFP_D_FROM_RR(d,HOST_a4,HOST_a4) );
				}
				vfp_push(d);
			}
			vfp_close();
			return true;
		case 7:
			if (rm!=2 || !have0) return false;	// FSQRT
			vfp_open(esc);
			vfp_need(st0);
			cache_addd( VFP_R_FROM_S(HOST_a4,2*vfp.dreg[st0]+1) );
			cache_addd( CMP_IMM(HOST_a4,0,0) );
			vfp_slow_if(DRC_CC_MI);
			vfp_arith(st0,VFP_OP2(VFP_SQRT,0,vfp.dreg[st0]),VFP_ZERO,-1);
			vfp.c1clr=true;
			vfp_close();
			return true;
		default:
			return false;
		}
	case 2:
		if (reg!=5 || rm!=1) return false;					// FUCOMPP
		compare=true;
		pops=2;
		break;
	case 5:
		if (reg==1) goto fxch;
		if (reg==2 || reg==3) { pops=reg-2; goto fst; }
		if (reg==4 || reg==5) { compare=true; pops=reg-4; break; }
		return false;
	case 7:
		if (reg==1) goto fxch;
		if (reg==2 || reg==3) { pops=1; goto fst; }
		if (reg==4 && rm==0) {								// FNSTSW AX
			const bool have_sw=vfp.a4sw && vfp.mtop==vfp.top && !vfp.c1clr;
			vfp_open(esc);
			if (!have_sw) {
				vfp_base();
				vfp_sw_update(vfp,VFP_BASE,HOST_a4);
				if (vfp.mtop!=vfp.top || vfp.c1clr) vfp_st_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
				vfp.mtop=vfp.top;
				vfp.c1clr=false;
			}
			MOV_REG_WORD16_FROM_HOST_REG(HOST_a4,DRC_REG_EAX);
			vfp_close();
			return true;
		}
		return false;
	default:
		return false;
	}
	if (compare) {
		if (!have0 || !havei) return false;
		vfp_open(esc);
		vfp_need(st0);
		vfp_compare(vfp_need(sti),pops);
		vfp_close();
		return true;
	}
	return false;

fxch:
	if (!have0 || !havei) return false;
	vfp_open(esc);
	vfp_need(st0);
	vfp_need(sti);
	if (sti!=st0) {
		const uint8_t d=vfp.dreg[st0];
		vfp.dreg[st0]=vfp.dreg[sti];
		vfp.dreg[sti]=d;
		const uint8_t both=(uint8_t)((1u << st0) | (1u << sti));
		vfp.dirty|=both;
		vfp_cur->touched|=both;
	}
	vfp.c1clr=true;
	vfp_close();
	return true;

fst:
	if (!have0) return false;
	vfp_open(esc);
	vfp_need(st0);
	if (sti!=st0) {
		if (pops) vfp_set(sti,vfp.dreg[st0]);				// the pop frees the register
		else {
			const unsigned int d=(vfp.tag[sti]==VFP_DOUBLE) ? vfp.dreg[sti] : vfp_alloc();
			cache_addd( VFP_OP2(VFP_MOV,d,vfp.dreg[st0]) );
			vfp_set(sti,d);
		}
	}
	if (pops) vfp_pop();
	vfp.c1clr=true;
	vfp_close();
	return true;
}

/* An x87 instruction, after its first byte: true when its code is complete, false to leave it to
 * the code of dyn_fpu.h as without this file (nothing read or emitted then). */
static bool dyn_vfp_instruction(unsigned int esc) {
	if (vfp.off) return false;
	vfp_keep_direction();
	if (!vfp.on) dyn_fpu_pre_instruction();
	dyn_get_modrm();
	dyn_fpu_decoded=1;
	if (!vfp.on) {
		dyn_vfp_mark();
		if (!vfp_start()) {
			vfp.off=true;
			if (FPU_Waits(esc,(Bitu)((decode.modrm.mod << 6) | (decode.modrm.reg << 3) | decode.modrm.rm))) dyn_fpu_wait();
			if (decode.modrm.mod==3) dyn_fpu_last_instruction(esc);
			dyn_vfp_common_esc(esc);
			dyn_fpu_check_code_changed(esc);
			dyn_fpu_post_instruction();
			dyn_fpu_decoded=0;
			return true;
		}
	}
	// no exception is pending in a block with tracking, so nothing waits for one here
	if (decode.modrm.mod==3) dyn_fpu_last_instruction(esc);
	if (!vfp_inline(esc)) {
		uint8_t kind=vfp_call_kind(esc);
		// a stack fault that is certain already: not worth following
		if (vfp.tag[vfp_st(0)]==VFP_EMPTY && !(kind & VFP_PUSH) && kind!=0 && kind!=VFP_FLDCW) kind=VFP_OFF;
		if ((kind & VFP_PUSH) && vfp.tag[vfp_st(7)]==VFP_DOUBLE) kind=VFP_OFF;
		// ST(i), except of the instructions without one (D9h from group 2 on)
		if (decode.modrm.mod==3 && !(esc==1 && decode.modrm.reg>=2) && vfp.tag[vfp_st(decode.modrm.rm)]==VFP_EMPTY) kind=VFP_OFF;
		vfp_call(esc,kind);
	}
	dyn_fpu_decoded=0;
	return true;
}

static void dyn_vfp_common_esc(unsigned int esc) {
	switch (esc) {
	case 0: dyn_fpu_esc0(); break;
	case 1: dyn_fpu_esc1(); break;
	case 2: dyn_fpu_esc2(); break;
	case 3: dyn_fpu_esc3(); break;
	case 4: dyn_fpu_esc4(); break;
	case 5: dyn_fpu_esc5(); break;
	case 6: dyn_fpu_esc6(); break;
	case 7: dyn_fpu_esc7(); break;
	}
}

/* the code behind the block */

static void vfp_fill_aside(DynVfpStub& s,unsigned int i) {
	gen_im_patch(s.aside[i].pos);
	const uint32_t a=s.aside[i].a,b=s.aside[i].b;
	switch (s.aside[i].kind) {
	case VFP_ZERO:						// go on if d<a> is zero
		cache_addd( VFP_CMP0(a) );
		cache_addd( VFP_FLAGS );
		break;
	case VFP_EITHER_ZERO:
		cache_addd( VFP_CMP0(a) );
		cache_addd( VFP_FLAGS );
		cache_addd( VFP_IF(DRC_CC_NE,VFP_CMP0(b)) );
		cache_addd( VFP_IF(DRC_CC_NE,VFP_FLAGS) );
		break;
	case VFP_BOTH_ZERO:
		cache_addd( VFP_CMP0(a) );
		cache_addd( VFP_FLAGS );
		cache_addd( VFP_IF(DRC_CC_EQ,VFP_CMP0(b)) );
		cache_addd( VFP_IF(DRC_CC_EQ,VFP_FLAGS) );
		break;
	case VFP_EXACT:						// do operation a, go on if it was exact
		cache_addd( VFP_RDSCR(HOST_a4) );
		cache_addd( BIC_IMM(HOST_a4,HOST_a4,0x9f,0) );
		cache_addd( VFP_WRSCR(HOST_a4) );
		cache_addd( a );
		cache_addd( VFP_RDSCR(HOST_a4) );
		cache_addd( TST_IMM(HOST_a4,0x10,0) );
		break;
	case VFP_ROUNDED:					// do operation a in the direction of the control word in a4
		if (b) {						// an inexact result needs PE set already
			vfp_ld_h(HOST_lr,VFP_BASE,&fpu.sw.reg);
			cache_addd( TST_IMM(HOST_lr,0x20,0) );
			gen_im_jcc(s.fix,B_COND(DRC_CC_EQ));
		}
		cache_addd( VFP_UBFX(HOST_lr,HOST_a4,11u,1u) );
		cache_addd( VFP_UBFX(HOST_a4,HOST_a4,10u,1u) );
		cache_addd( ORR_REG_LSL_IMM(HOST_a4,HOST_lr,HOST_a4,1) );
		cache_addd( MOV_REG_LSL_IMM(HOST_a4,HOST_a4,22) );
		cache_addd( VFP_WRSCR(HOST_a4) );
		cache_addd( a );
		vfp_round(FPUControlWord::Nearest,HOST_a4);
		gen_im_b_to(s.aside[i].back);
		return;
	case VFP_ZERO80:					// vfp_load_f80: go on if all but the sign is zero
		cache_addd( VFP_UBFX(HOST_lr,HOST_a3,0u,15u) );
		cache_addd( ORR_REG_LSL_IMM(HOST_lr,HOST_lr,HOST_a1,0) );
		cache_addd( ORR_REG_LSL_IMM(HOST_lr,HOST_lr,HOST_a2,0) );
		cache_addd( CMP_IMM(HOST_lr,0,0) );
		cache_addd( MOV_REG_LSR_IMM(HOST_a3,HOST_a3,15) );
		break;
	}
	if (s.aside[i].kind==VFP_ZERO && b) {
		// the float of a stored zero is its sign
		cache_addd( VFP_IF(DRC_CC_EQ,VFP_R_FROM_S(HOST_a3,2*a+1)) );
	}
	cache_addd( B_COND(DRC_CC_EQ) | ((((uint32_t)(s.aside[i].back-(cache.pos+8))) >> 2) & 0x00ffffffu) );
	gen_im_jcc(s.fix,B_COND(DRC_CC_AL));
}

static void vfp_fill_stub(DynVfpStub& s) {
	const uint32_t op_offset=(uint32_t)(s.op_start-decode.code_start) & 0xffffu;
	if (s.guard) {
		gen_im_fill_all(s.fix);
		gen_mov_dword_to_reg_imm(FC_OP1,op_offset | ((uint32_t)s.cycles << 16));
		gen_mov_dword_to_reg_imm(FC_OP2,(uint32_t)(uintptr_t)decode.block);
		gen_call_function_raw(dyn_vfp_guard_failed);
		gen_return_function();
		return;
	}
	for (unsigned int i=0;i<s.asides;i++) vfp_fill_aside(s,i);
	gen_im_fill_all(s.fix);

	vfp_flush(s.before,HOST_lr,false);
	if (s.after.dir && !s.before.dir) vfp_round(FPUControlWord::Nearest,temp1);
	decode.modrm.mod=s.mod;
	decode.modrm.reg=s.reg;
	decode.modrm.rm=s.rm;
	decode.big_op=s.big_op;
	decode.op_start=s.op_start;
	decode.code=s.code;
	decode.cycles=s.cycles;
	decode.ea_seg=DRC_EA_SEG_NONE;
	decode.pf_restore=0;
	decode.pf_eip_set=false;
	dyn_fpu_decoded=2;
	decode.fpu_last.insn=s.fpu_last_insn;
	dyn_vfp_common_esc(s.esc);
	dyn_fpu_last_flush();						// dyn_vfp_slow_done may leave the block
	decode.fpu_last.insn=0;
	dyn_fpu_decoded=0;

	const DynVfpState& a=s.after;
	uint32_t want=(uint32_t)a.top << 8;
	if (a.c1clr) want|=0x10000u;
	// an 80-bit value that was popped: its register is taken to have use80 0 from here on
	const uint8_t clear80=(uint8_t)(a.u80z & ~s.before.u80z);
	uint8_t reload=0,valid=0,popped80=0;
	for (unsigned int p=0;p<8;p++) {
		if (a.tag[p]==VFP_UNKNOWN) continue;
		if (((a.mv >> p) & 1)!=(a.tag[p]==VFP_DOUBLE ? 1 : 0)) valid|=(uint8_t)(1u << p);
		if (a.tag[p]!=VFP_DOUBLE) {
			popped80|=(uint8_t)(clear80 & (1u << p));
			continue;
		}
		const bool changed=((s.touched >> p) & 1) || s.before.tag[p]!=VFP_DOUBLE;
		if (changed) want|=1u << p;
		if (changed || s.before.dreg[p]!=a.dreg[p]) reload|=(uint8_t)(1u << p);
	}
	const uint32_t next=(uint32_t)(s.code-decode.code_start) & 0xffffu;
	gen_mov_dword_to_reg_imm(HOST_a1,next);
	gen_mov_dword_to_reg_imm(HOST_a2,(uint32_t)s.cycles);
	gen_mov_dword_to_reg_imm(HOST_a3,want);
	gen_mov_dword_to_reg_imm(HOST_a4,(uint32_t)(uintptr_t)decode.block);
	gen_call_function_raw(dyn_vfp_slow_done);
	cache_addd( CMP_IMM(HOST_a1,0,0) );
	uint8_t* const stay=cache.pos;
	cache_addd( B_COND(DRC_CC_EQ) );
	cache_addd( SUB_IMM(HOST_a1,HOST_a1,1,0) );
	gen_return_function();
	gen_im_fill(stay);

	// as the fast path leaves it: the registers, and what it has not written to fpu.* yet
	if (reload || valid || popped80 || a.mtop!=a.top || a.base || a.a4sw) vfp_load_base(VFP_BASE);
	for (unsigned int p=0;p<8;p++) if (reload & (1u << p)) vfp_ld_d(a.dreg[p],VFP_BASE,p);
	if (popped80) cache_addd( MOV_IMM(temp1,0,0) );
	for (unsigned int p=0;p<8;p++) if (popped80 & (1u << p)) vfp_st_b(temp1,VFP_BASE,&fpu.use80[p]);
	for (unsigned int v=0;v<2;v++) {
		bool have=false;
		for (unsigned int p=0;p<8;p++) {
			if (!(valid & (1u << p)) || ((a.mv >> p) & 1u)!=v) continue;
			if (!have) cache_addd( MOV_IMM(temp1,v,0) );
			have=true;
			vfp_st_b(temp1,VFP_BASE,&fpu.regvalid[p]);
		}
	}
	if (a.mtop!=a.top) {
		vfp_ld_h(temp1,VFP_BASE,&fpu.sw.reg);
		cache_addd( BIC_IMM(temp1,temp1,0x38,ROTATE_SCALE(8)) );
		if (a.mtop) cache_addd( ORR_IMM(temp1,temp1,(uint32_t)a.mtop << 3,ROTATE_SCALE(8)) );
		vfp_st_h(temp1,VFP_BASE,&fpu.sw.reg);
	}
	if (a.dir) vfp_round(a.rc,temp1);
	if (a.a4sw) vfp_ld_h(HOST_a4,VFP_BASE,&fpu.sw.reg);
	gen_im_b_to(s.back);
}

// dyn_fill_blocks, before the exits of save_info_dynrec: the stubs may add some
static void dyn_vfp_fill_stubs(void) {
	dyn_vfp_mark();
	vfp=DynVfpState();
	vfp.off=true;
	if (!vfp_stubs) return;
	const auto keep=decode;
	for (unsigned int i=0;i<vfp_stubs;i++) {
		const uint8_t* const start=cache.pos;
		vfp_fill_stub(vfp_stub[i]);
		const Bitu bytes=(Bitu)(cache.pos-start);
		if (bytes>vfp_stub_bytes_max) vfp_stub_bytes_max=bytes;
	}
	decode=keep;
	vfp_stubs=0;
	dyn_vfp_mark();
}

// at the start of the exit save_info_dynrec[i]: the bytes of the code that writes the state back
static Bitu dyn_vfp_exit(Bitu i) {
	const uint8_t* const start=cache.pos;
	if (vfp_save[i].on) vfp_flush(vfp_save[i],HOST_lr,false);
	return (Bitu)(cache.pos-start);
}
