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



/* ARMv4/ARMv7 (little endian) backend by M-HT (arm version) */


// temporary registers
#define temp1 HOST_ip
#define temp2 HOST_v3
#define temp3 HOST_v4

// register that holds function return values
#define FC_RETOP HOST_a1

// register used for address calculations,
#define FC_ADDR HOST_v1			// has to be saved across calls, see DRC_PROTECT_ADDR_REG

// register that holds the first parameter
#define FC_OP1 HOST_a1

// register that holds the second parameter
#define FC_OP2 HOST_a2

// special register that holds the third parameter for _R3 calls (byte accessible)
#define FC_OP3 HOST_v2

// register that holds byte-accessible temporary values
#define FC_TMP_BA1 HOST_a1

// register that holds byte-accessible temporary values
#define FC_TMP_BA2 HOST_a2

// holds &paging.tlb.read[0] (ARMv7: the inline memory accesses, gen_mem_inline)
#define DRC_TLB_READ HOST_v6

/* x87 instructions in VFP registers (dyn_fpu_vfp.h), when the common FPU code computes on host
 * doubles and the host has a double precision VFP: the stack registers are kept in d8-d15 */
#if C_TARGETCPU == ARMV7LE && C_FPU && !defined(HAS_LONG_DOUBLE) && defined(__ARM_FP) && (__ARM_FP & 8) && defined(__ARM_PCS_VFP)
#define DRC_VFP_FPU
#endif

// temporary register for LEA
#define TEMP_REG_DRC HOST_v2

// used to hold the address of "cpu_regs" - preferably filled in function gen_run_code
#define FC_REGS_ADDR HOST_v7

// used to hold the address of "Segs" - preferably filled in function gen_run_code
#define FC_SEGS_ADDR HOST_v8

// used to hold the address of "core_dynrec.readdata" - filled in function gen_run_code
#define readdata_addr HOST_v5


// helper macro
#define ROTATE_SCALE(x) ( (x)?(32 - x):(0) )


// instruction encodings

// move
// mov dst, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define MOV_IMM(dst, imm, rimm) (0xe3a00000 + ((dst) << 12) + (imm) + ((rimm) << 7) )
// mov dst, src, lsl #imm
#define MOV_REG_LSL_IMM(dst, src, imm) (0xe1a00000 + ((dst) << 12) + (src) + ((imm) << 7) )
// movs dst, src, lsl #imm
#define MOVS_REG_LSL_IMM(dst, src, imm) (0xe1b00000 + ((dst) << 12) + (src) + ((imm) << 7) )
// mov dst, src, lsr #imm
#define MOV_REG_LSR_IMM(dst, src, imm) (0xe1a00020 + ((dst) << 12) + (src) + ((imm) << 7) )
// mov dst, src, asr #imm
#define MOV_REG_ASR_IMM(dst, src, imm) (0xe1a00040 + ((dst) << 12) + (src) + ((imm) << 7) )
// mov dst, src, lsl rreg
#define MOV_REG_LSL_REG(dst, src, rreg) (0xe1a00010 + ((dst) << 12) + (src) + ((rreg) << 8) )
// mov dst, src, lsr rreg
#define MOV_REG_LSR_REG(dst, src, rreg) (0xe1a00030 + ((dst) << 12) + (src) + ((rreg) << 8) )
// mov dst, src, asr rreg
#define MOV_REG_ASR_REG(dst, src, rreg) (0xe1a00050 + ((dst) << 12) + (src) + ((rreg) << 8) )
// mov dst, src, ror rreg
#define MOV_REG_ROR_REG(dst, src, rreg) (0xe1a00070 + ((dst) << 12) + (src) + ((rreg) << 8) )
// mvn dst, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define MVN_IMM(dst, imm, rimm) (0xe3e00000 + ((dst) << 12) + (imm) + ((rimm) << 7) )
#if C_TARGETCPU == ARMV7LE
// movw dst, #imm		@	0 <= imm <= 65535
#define MOVW(dst, imm) (0xe3000000 + ((dst) << 12) + (((imm) & 0xf000) << 4) + ((imm) & 0x0fff) )
// movt dst, #imm		@	0 <= imm <= 65535
#define MOVT(dst, imm) (0xe3400000 + ((dst) << 12) + (((imm) & 0xf000) << 4) + ((imm) & 0x0fff) )
#endif

// arithmetic
// add dst, src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define ADD_IMM(dst, src, imm, rimm) (0xe2800000 + ((dst) << 12) + ((src) << 16) + (imm) + ((rimm) << 7) )
// add dst, src1, src2, lsl #imm
#define ADD_REG_LSL_IMM(dst, src1, src2, imm) (0xe0800000 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )
// sub dst, src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define SUB_IMM(dst, src, imm, rimm) (0xe2400000 + ((dst) << 12) + ((src) << 16) + (imm) + ((rimm) << 7) )
// sub dst, src1, src2, lsl #imm
#define SUB_REG_LSL_IMM(dst, src1, src2, imm) (0xe0400000 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )
// rsb dst, src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define RSB_IMM(dst, src, imm, rimm) (0xe2600000 + ((dst) << 12) + ((src) << 16) + (imm) + ((rimm) << 7) )
// cmp src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define CMP_IMM(src, imm, rimm) (0xe3500000 + ((src) << 16) + (imm) + ((rimm) << 7) )
// nop
#if C_TARGETCPU == ARMV7LE
#define NOP (0xe320f000)
#else
#define NOP MOV_REG_LSL_IMM(HOST_r0, HOST_r0, 0)
#endif

// logical
// tst src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define TST_IMM(src, imm, rimm) (0xe3100000 + ((src) << 16) + (imm) + ((rimm) << 7) )
// and dst, src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define AND_IMM(dst, src, imm, rimm) (0xe2000000 + ((dst) << 12) + ((src) << 16) + (imm) + ((rimm) << 7) )
// and dst, src1, src2, lsl #imm
#define AND_REG_LSL_IMM(dst, src1, src2, imm) (0xe0000000 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )
// orr dst, src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define ORR_IMM(dst, src, imm, rimm) (0xe3800000 + ((dst) << 12) + ((src) << 16) + (imm) + ((rimm) << 7) )
// orr dst, src1, src2, lsl #imm
#define ORR_REG_LSL_IMM(dst, src1, src2, imm) (0xe1800000 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )
// orr dst, src1, src2, lsr #imm
#define ORR_REG_LSR_IMM(dst, src1, src2, imm) (0xe1800020 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )
// eor dst, src1, src2, lsl #imm
#define EOR_REG_LSL_IMM(dst, src1, src2, imm) (0xe0200000 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )
// bic dst, src, #(imm ror rimm)		@	0 <= imm <= 255	&	rimm mod 2 = 0
#define BIC_IMM(dst, src, imm, rimm) (0xe3c00000 + ((dst) << 12) + ((src) << 16) + (imm) + ((rimm) << 7) )
// bic dst, src1, src2, lsl #imm		@	0 <= imm <= 31
#define BIC_REG_LSL_IMM(dst, src1, src2, imm) (0xe1c00000 + ((dst) << 12) + ((src1) << 16) + (src2) + ((imm) << 7) )

// load
// ldr reg, [addr, #imm]		@	0 <= imm < 4096
#define LDR_IMM(reg, addr, imm) (0xe5900000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// ldr reg, [addr, #-(imm)]		@	0 <= imm < 4096
#define LDR_IMM_M(reg, addr, imm) (0xe5100000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// ldrh reg, [addr, #imm]		@	0 <= imm < 256
#define LDRH_IMM(reg, addr, imm) (0xe1d000b0 + ((reg) << 12) + ((addr) << 16) + (((imm) & 0xf0) << 4) + ((imm) & 0x0f) )
// ldrh reg, [addr, #-(imm)]		@	0 <= imm < 256
#define LDRH_IMM_M(reg, addr, imm) (0xe15000b0 + ((reg) << 12) + ((addr) << 16) + (((imm) & 0xf0) << 4) + ((imm) & 0x0f) )
// ldrb reg, [addr, #imm]		@	0 <= imm < 4096
#define LDRB_IMM(reg, addr, imm) (0xe5d00000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// ldrb reg, [addr, #-(imm)]		@	0 <= imm < 4096
#define LDRB_IMM_M(reg, addr, imm) (0xe5500000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// ldr reg, [addr1, addr2, lsl #imm]		@	0 <= imm < 31
#define LDR_REG_LSL_IMM(reg, addr1, addr2, imm) (0xe7900000 + ((reg) << 12) + ((addr1) << 16) + (addr2) + ((imm) << 7) )

// store
// str reg, [addr, #imm]		@	0 <= imm < 4096
#define STR_IMM(reg, addr, imm) (0xe5800000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// str reg, [addr, #-(imm)]		@	0 <= imm < 4096
#define STR_IMM_M(reg, addr, imm) (0xe5000000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// strh reg, [addr, #imm]		@	0 <= imm < 256
#define STRH_IMM(reg, addr, imm) (0xe1c000b0 + ((reg) << 12) + ((addr) << 16) + (((imm) & 0xf0) << 4) + ((imm) & 0x0f) )
// strh reg, [addr, #-(imm)]		@	0 <= imm < 256
#define STRH_IMM_M(reg, addr, imm) (0xe14000b0 + ((reg) << 12) + ((addr) << 16) + (((imm) & 0xf0) << 4) + ((imm) & 0x0f) )
// strb reg, [addr, #imm]		@	0 <= imm < 4096
#define STRB_IMM(reg, addr, imm) (0xe5c00000 + ((reg) << 12) + ((addr) << 16) + (imm) )
// strb reg, [addr, #-(imm)]		@	0 <= imm < 4096
#define STRB_IMM_M(reg, addr, imm) (0xe5400000 + ((reg) << 12) + ((addr) << 16) + (imm) )

// branch
// beq pc+imm		@	0 <= imm < 32M	&	imm mod 4 = 0
#define BEQ_FWD(imm) (0x0a000000 + ((imm) >> 2) )
// bne pc+imm		@	0 <= imm < 32M	&	imm mod 4 = 0
#define BNE_FWD(imm) (0x1a000000 + ((imm) >> 2) )
// ble pc+imm		@	0 <= imm < 32M	&	imm mod 4 = 0
#define BLE_FWD(imm) (0xda000000 + ((imm) >> 2) )
// b pc+imm		@	0 <= imm < 32M	&	imm mod 4 = 0
#define B_FWD(imm) (0xea000000 + ((imm) >> 2) )
// bx reg
#define BX(reg) (0xe12fff10 + (reg) )
#if C_TARGETCPU == ARMV7LE
// blx reg
#define BLX_REG(reg) (0xe12fff30 + (reg) )

// extend
// sxth dst, src, ror #rimm		@	rimm = 0 | 8 | 16 | 24
#define SXTH(dst, src, rimm) (0xe6bf0070 + ((dst) << 12) + (src) + (((rimm) & 24) << 7) )
// sxtb dst, src, ror #rimm		@	rimm = 0 | 8 | 16 | 24
#define SXTB(dst, src, rimm) (0xe6af0070 + ((dst) << 12) + (src) + (((rimm) & 24) << 7) )
// uxth dst, src, ror #rimm		@	rimm = 0 | 8 | 16 | 24
#define UXTH(dst, src, rimm) (0xe6ff0070 + ((dst) << 12) + (src) + (((rimm) & 24) << 7) )
// uxtb dst, src, ror #rimm		@	rimm = 0 | 8 | 16 | 24
#define UXTB(dst, src, rimm) (0xe6ef0070 + ((dst) << 12) + (src) + (((rimm) & 24) << 7) )

// bit field
// bfi dst, src, #lsb, #width		@	lsb >= 0, width >= 1, lsb+width <= 32
#define BFI(dst, src, lsb, width) (0xe7c00010 + ((dst) << 12) + (src) + ((lsb) << 7) + (((lsb) + (width) - 1) << 16) )
// bfc dst, #lsb, #width		@	lsb >= 0, width >= 1, lsb+width <= 32
#define BFC(dst, lsb, width) (0xe7c0001f + ((dst) << 12) + ((lsb) << 7) + (((lsb) + (width) - 1) << 16) )
#endif


// move a full register from reg_src to reg_dst
static void gen_mov_regs(HostReg reg_dst,HostReg reg_src) {
	if(reg_src == reg_dst) return;
	cache_addd( MOV_REG_LSL_IMM(reg_dst, reg_src, 0) );      // mov reg_dst, reg_src
}

// helper function
static bool val_is_operand2(uint32_t value, uint32_t *val_shift) {
	uint32_t shift;

	if (GCC_UNLIKELY(value == 0)) {
		*val_shift = 0;
		return true;
	}

	shift = 0;
	while ((value & 3) == 0) {
		value>>=2;
		shift+=2;
	}

	if ((value >> 8) != 0) return false;

	*val_shift = shift;
	return true;
}

#if C_TARGETCPU != ARMV7LE
// helper function
static Bits get_imm_gen_len(uint32_t imm) {
	Bits ret;
	if (imm == 0) {
		return 1;
	} else {
		ret = 0;
		while (imm) {
			while ((imm & 3) == 0) {
				imm>>=2;
			}
			ret++;
			imm>>=8;
		}
		return ret;
	}
}

// helper function
static Bits get_min_imm_gen_len(uint32_t imm) {
	Bits num1, num2;

	num1 = get_imm_gen_len(imm);
	num2 = get_imm_gen_len(~imm);

	return (num1 <= num2)?num1:num2;
}
#endif

// move a 32bit constant value into dest_reg
static void gen_mov_dword_to_reg_imm(HostReg dest_reg,uint32_t imm) {
#if C_TARGETCPU == ARMV7LE
	uint32_t scale;

	if ( val_is_operand2(imm, &scale) ) {
		cache_addd( MOV_IMM(dest_reg, imm >> scale, ROTATE_SCALE(scale)) );      // mov dest_reg, #imm
	} else if ( val_is_operand2(~imm, &scale) ) {
		cache_addd( MVN_IMM(dest_reg, (~imm) >> scale, ROTATE_SCALE(scale)) );      // mvn dest_reg, #~imm
	} else {
		cache_addd( MOVW(dest_reg, imm & 0xffff) );      // movw dest_reg, #(imm & 0xffff)

		if (imm >= 0x10000)
		{
			cache_addd( MOVT(dest_reg, imm >> 16) );      // movt dest_reg, #(imm >> 16)
		}
	}
#else
	uint32_t imm2, first, scale;

	scale = 0;
	first = 1;
	imm2 = ~imm;

	if (get_imm_gen_len(imm) <= get_imm_gen_len(imm2)) {
		if (imm == 0) {
			cache_addd( MOV_IMM(dest_reg, 0, 0) );      // mov dest_reg, #0
		} else {
			while (imm) {
				while ((imm & 3) == 0) {
					imm>>=2;
					scale+=2;
				}
				if (first) {
					cache_addd( MOV_IMM(dest_reg, imm & 0xff, ROTATE_SCALE(scale)) );      // mov dest_reg, #((imm & 0xff) << scale)
					first = 0;
				} else {
					cache_addd( ORR_IMM(dest_reg, dest_reg, imm & 0xff, ROTATE_SCALE(scale)) );      // orr dest_reg, dest_reg, #((imm & 0xff) << scale)
				}
				imm>>=8;
				scale+=8;
			}
		}
	} else {
		if (imm2 == 0) {
			cache_addd( MVN_IMM(dest_reg, 0, 0) );      // mvn dest_reg, #0
		} else {
			while (imm2) {
				while ((imm2 & 3) == 0) {
					imm2>>=2;
					scale+=2;
				}
				if (first) {
					cache_addd( MVN_IMM(dest_reg, imm2 & 0xff, ROTATE_SCALE(scale)) );      // mvn dest_reg, #((imm2 & 0xff) << scale)
					first = 0;
				} else {
					cache_addd( BIC_IMM(dest_reg, dest_reg, imm2 & 0xff, ROTATE_SCALE(scale)) );      // bic dest_reg, dest_reg, #((imm2 & 0xff) << scale)
				}
				imm2>>=8;
				scale+=8;
			}
		}
	}
#endif
}

// helper function
static bool gen_mov_memval_to_reg_helper(HostReg dest_reg, uint32_t data, Bitu size, HostReg addr_reg, uint32_t addr_data) {
	switch (size) {
		case 4:
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
			if ((data & 3) == 0)
#endif
			{
				if ((data >= addr_data) && (data < addr_data + 4096)) {
					cache_addd( LDR_IMM(dest_reg, addr_reg, data - addr_data) );      // ldr dest_reg, [addr_reg, #(data - addr_data)]
					return true;
				} else if ((data < addr_data) && (data > addr_data - 4096)) {
					cache_addd( LDR_IMM_M(dest_reg, addr_reg, addr_data - data) );      // ldr dest_reg, [addr_reg, #-(addr_data - data)]
					return true;
				}
			}
			break;
		case 2:
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
			if ((data & 1) == 0)
#endif
			{
				if ((data >= addr_data) && (data < addr_data + 256)) {
					cache_addd( LDRH_IMM(dest_reg, addr_reg, data - addr_data) );      // ldrh dest_reg, [addr_reg, #(data - addr_data)]
					return true;
				} else if ((data < addr_data) && (data > addr_data - 256)) {
					cache_addd( LDRH_IMM_M(dest_reg, addr_reg, addr_data - data) );      // ldrh dest_reg, [addr_reg, #-(addr_data - data)]
					return true;
				}
			}
			break;
		case 1:
			if ((data >= addr_data) && (data < addr_data + 4096)) {
				cache_addd( LDRB_IMM(dest_reg, addr_reg, data - addr_data) );      // ldrb dest_reg, [addr_reg, #(data - addr_data)]
				return true;
			} else if ((data < addr_data) && (data > addr_data - 4096)) {
				cache_addd( LDRB_IMM_M(dest_reg, addr_reg, addr_data - data) );      // ldrb dest_reg, [addr_reg, #-(addr_data - data)]
				return true;
			}
		default:
			break;
	}
	return false;
}

// helper function
static bool gen_mov_memval_to_reg(HostReg dest_reg, void *data, Bitu size) {
	if (gen_mov_memval_to_reg_helper(dest_reg, (uint32_t)data, size, FC_REGS_ADDR, (uint32_t)&cpu_regs)) return true;
	if (gen_mov_memval_to_reg_helper(dest_reg, (uint32_t)data, size, readdata_addr, (uint32_t)&core_dynrec.readdata)) return true;
	if (gen_mov_memval_to_reg_helper(dest_reg, (uint32_t)data, size, FC_SEGS_ADDR, (uint32_t)&Segs)) return true;
	return false;
}

// helper function for gen_mov_word_to_reg
static void gen_mov_word_to_reg_helper(HostReg dest_reg,void* data,bool dword,HostReg data_reg) {
	// alignment....
	if (dword) {
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
		if ((uint32_t)data & 3) {
			if ( ((uint32_t)data & 3) == 2 ) {
				cache_addd( LDRH_IMM(dest_reg, data_reg, 0) );      // ldrh dest_reg, [data_reg]
				cache_addd( LDRH_IMM(temp2, data_reg, 2) );      // ldrh temp2, [data_reg, #2]
				cache_addd( ORR_REG_LSL_IMM(dest_reg, dest_reg, temp2, 16) );      // orr dest_reg, dest_reg, temp2, lsl #16
			} else {
				cache_addd( LDRB_IMM(dest_reg, data_reg, 0) );      // ldrb dest_reg, [data_reg]
				cache_addd( LDRH_IMM(temp2, data_reg, 1) );      // ldrh temp2, [data_reg, #1]
				cache_addd( ORR_REG_LSL_IMM(dest_reg, dest_reg, temp2, 8) );      // orr dest_reg, dest_reg, temp2, lsl #8
				cache_addd( LDRB_IMM(temp2, data_reg, 3) );      // ldrb temp2, [data_reg, #3]
				cache_addd( ORR_REG_LSL_IMM(dest_reg, dest_reg, temp2, 24) );      // orr dest_reg, dest_reg, temp2, lsl #24
			}
		} else
#endif
		{
			cache_addd( LDR_IMM(dest_reg, data_reg, 0) );      // ldr dest_reg, [data_reg]
		}
	} else {
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
		if ((uint32_t)data & 1) {
			cache_addd( LDRB_IMM(dest_reg, data_reg, 0) );      // ldrb dest_reg, [data_reg]
			cache_addd( LDRB_IMM(temp2, data_reg, 1) );      // ldrb temp2, [data_reg, #1]
			cache_addd( ORR_REG_LSL_IMM(dest_reg, dest_reg, temp2, 8) );      // orr dest_reg, dest_reg, temp2, lsl #8
		} else
#endif
		{
			cache_addd( LDRH_IMM(dest_reg, data_reg, 0) );      // ldrh dest_reg, [data_reg]
		}
	}
}

// move a 32bit (dword==true) or 16bit (dword==false) value from memory into dest_reg
// 16bit moves may destroy the upper 16bit of the destination register
static void gen_mov_word_to_reg(HostReg dest_reg,void* data,bool dword) {
	if (!gen_mov_memval_to_reg(dest_reg, data, (dword)?4:2)) {
		gen_mov_dword_to_reg_imm(temp1, (uint32_t)data);
		gen_mov_word_to_reg_helper(dest_reg, data, dword, temp1);
	}
}

// move a 16bit constant value into dest_reg
// the upper 16bit of the destination register may be destroyed
static void INLINE gen_mov_word_to_reg_imm(HostReg dest_reg,uint16_t imm) {
	gen_mov_dword_to_reg_imm(dest_reg, (uint32_t)imm);
}

// helper function
static bool gen_mov_memval_from_reg_helper(HostReg src_reg, uint32_t data, Bitu size, HostReg addr_reg, uint32_t addr_data) {
	switch (size) {
		case 4:
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
			if ((data & 3) == 0)
#endif
			{
				if ((data >= addr_data) && (data < addr_data + 4096)) {
					cache_addd( STR_IMM(src_reg, addr_reg, data - addr_data) );      // str src_reg, [addr_reg, #(data - addr_data)]
					return true;
				} else if ((data < addr_data) && (data > addr_data - 4096)) {
					cache_addd( STR_IMM_M(src_reg, addr_reg, addr_data - data) );      // str src_reg, [addr_reg, #-(addr_data - data)]
					return true;
				}
			}
			break;
		case 2:
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
			if ((data & 1) == 0)
#endif
			{
				if ((data >= addr_data) && (data < addr_data + 256)) {
					cache_addd( STRH_IMM(src_reg, addr_reg, data - addr_data) );      // strh src_reg, [addr_reg, #(data - addr_data)]
					return true;
				} else if ((data < addr_data) && (data > addr_data - 256)) {
					cache_addd( STRH_IMM_M(src_reg, addr_reg, addr_data - data) );      // strh src_reg, [addr_reg, #-(addr_data - data)]
					return true;
				}
			}
			break;
		case 1:
			if ((data >= addr_data) && (data < addr_data + 4096)) {
				cache_addd( STRB_IMM(src_reg, addr_reg, data - addr_data) );      // strb src_reg, [addr_reg, #(data - addr_data)]
				return true;
			} else if ((data < addr_data) && (data > addr_data - 4096)) {
				cache_addd( STRB_IMM_M(src_reg, addr_reg, addr_data - data) );      // strb src_reg, [addr_reg, #-(addr_data - data)]
				return true;
			}
		default:
			break;
	}
	return false;
}

// helper function
static bool gen_mov_memval_from_reg(HostReg src_reg, void *dest, Bitu size) {
	if (gen_mov_memval_from_reg_helper(src_reg, (uint32_t)dest, size, FC_REGS_ADDR, (uint32_t)&cpu_regs)) return true;
	if (gen_mov_memval_from_reg_helper(src_reg, (uint32_t)dest, size, readdata_addr, (uint32_t)&core_dynrec.readdata)) return true;
	if (gen_mov_memval_from_reg_helper(src_reg, (uint32_t)dest, size, FC_SEGS_ADDR, (uint32_t)&Segs)) return true;
	return false;
}

// helper function for gen_mov_word_from_reg
static void gen_mov_word_from_reg_helper(HostReg src_reg,void* dest,bool dword, HostReg data_reg) {
	// alignment....
	if (dword) {
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
		if ((uint32_t)dest & 3) {
			if ( ((uint32_t)dest & 3) == 2 ) {
				cache_addd( STRH_IMM(src_reg, data_reg, 0) );      // strh src_reg, [data_reg]
				cache_addd( MOV_REG_LSR_IMM(temp2, src_reg, 16) );      // mov temp2, src_reg, lsr #16
				cache_addd( STRH_IMM(temp2, data_reg, 2) );      // strh temp2, [data_reg, #2]
			} else {
				cache_addd( STRB_IMM(src_reg, data_reg, 0) );      // strb src_reg, [data_reg]
				cache_addd( MOV_REG_LSR_IMM(temp2, src_reg, 8) );      // mov temp2, src_reg, lsr #8
				cache_addd( STRH_IMM(temp2, data_reg, 1) );      // strh temp2, [data_reg, #1]
				cache_addd( MOV_REG_LSR_IMM(temp2, temp2, 16) );      // mov temp2, temp2, lsr #16
				cache_addd( STRB_IMM(temp2, data_reg, 3) );      // strb temp2, [data_reg, #3]
			}
		} else
#endif
		{
			cache_addd( STR_IMM(src_reg, data_reg, 0) );      // str src_reg, [data_reg]
		}
	} else {
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
		if ((uint32_t)dest & 1) {
			cache_addd( STRB_IMM(src_reg, data_reg, 0) );      // strb src_reg, [data_reg]
			cache_addd( MOV_REG_LSR_IMM(temp2, src_reg, 8) );      // mov temp2, src_reg, lsr #8
			cache_addd( STRB_IMM(temp2, data_reg, 1) );      // strb temp2, [data_reg, #1]
		} else
#endif
		{
			cache_addd( STRH_IMM(src_reg, data_reg, 0) );      // strh src_reg, [data_reg]
		}
	}
}

// move 32bit (dword==true) or 16bit (dword==false) of a register into memory
static void gen_mov_word_from_reg(HostReg src_reg,void* dest,bool dword) {
	if (!gen_mov_memval_from_reg(src_reg, dest, (dword)?4:2)) {
		gen_mov_dword_to_reg_imm(temp1, (uint32_t)dest);
		gen_mov_word_from_reg_helper(src_reg, dest, dword, temp1);
	}
}

// move an 8bit value from memory into dest_reg
// the upper 24bit of the destination register can be destroyed
// this function does not use FC_OP1/FC_OP2 as dest_reg as these
// registers might not be directly byte-accessible on some architectures
static void gen_mov_byte_to_reg_low(HostReg dest_reg,void* data) {
	if (!gen_mov_memval_to_reg(dest_reg, data, 1)) {
		gen_mov_dword_to_reg_imm(temp1, (uint32_t)data);
		cache_addd( LDRB_IMM(dest_reg, temp1, 0) );      // ldrb dest_reg, [temp1]
	}
}

// move an 8bit value from memory into dest_reg
// the upper 24bit of the destination register can be destroyed
// this function can use FC_OP1/FC_OP2 as dest_reg which are
// not directly byte-accessible on some architectures
static void INLINE gen_mov_byte_to_reg_low_canuseword(HostReg dest_reg,void* data) {
	gen_mov_byte_to_reg_low(dest_reg, data);
}

// move an 8bit constant value into dest_reg
// the upper 24bit of the destination register can be destroyed
// this function does not use FC_OP1/FC_OP2 as dest_reg as these
// registers might not be directly byte-accessible on some architectures
static void gen_mov_byte_to_reg_low_imm(HostReg dest_reg,uint8_t imm) {
	cache_addd( MOV_IMM(dest_reg, imm, 0) );      // mov dest_reg, #(imm)
}

// move an 8bit constant value into dest_reg
// the upper 24bit of the destination register can be destroyed
// this function can use FC_OP1/FC_OP2 as dest_reg which are
// not directly byte-accessible on some architectures
static void INLINE gen_mov_byte_to_reg_low_imm_canuseword(HostReg dest_reg,uint8_t imm) {
	gen_mov_byte_to_reg_low_imm(dest_reg, imm);
}

// move the lowest 8bit of a register into memory
static void gen_mov_byte_from_reg_low(HostReg src_reg,void* dest) {
	if (!gen_mov_memval_from_reg(src_reg, dest, 1)) {
		gen_mov_dword_to_reg_imm(temp1, (uint32_t)dest);
		cache_addd( STRB_IMM(src_reg, temp1, 0) );      // strb src_reg, [temp1]
	}
}



// convert an 8bit word to a 32bit dword
// the register is zero-extended (sign==false) or sign-extended (sign==true)
static void gen_extend_byte(bool sign,HostReg reg) {
	if (sign) {
#if C_TARGETCPU == ARMV7LE
		cache_addd( SXTB(reg, reg, 0) );      // sxtb reg, reg
#else
		cache_addd( MOV_REG_LSL_IMM(reg, reg, 24) );      // mov reg, reg, lsl #24
		cache_addd( MOV_REG_ASR_IMM(reg, reg, 24) );      // mov reg, reg, asr #24
#endif
	} else {
#if C_TARGETCPU == ARMV7LE
		cache_addd( UXTB(reg, reg, 0) );      // uxtb reg, reg
#else
		cache_addd( AND_IMM(reg, reg, 0xff, 0) );      // and reg, reg, #0xff
#endif
	}
}

// convert a 16bit word to a 32bit dword
// the register is zero-extended (sign==false) or sign-extended (sign==true)
static void gen_extend_word(bool sign,HostReg reg) {
	if (sign) {
#if C_TARGETCPU == ARMV7LE
		cache_addd( SXTH(reg, reg, 0) );      // sxth reg, reg
#else
		cache_addd( MOV_REG_LSL_IMM(reg, reg, 16) );      // mov reg, reg, lsl #16
		cache_addd( MOV_REG_ASR_IMM(reg, reg, 16) );      // mov reg, reg, asr #16
#endif
	} else {
#if C_TARGETCPU == ARMV7LE
		cache_addd( UXTH(reg, reg, 0) );      // uxth reg, reg
#else
		cache_addd( MOV_REG_LSL_IMM(reg, reg, 16) );      // mov reg, reg, lsl #16
		cache_addd( MOV_REG_LSR_IMM(reg, reg, 16) );      // mov reg, reg, lsr #16
#endif
	}
}

// add a 32bit value from memory to a full register
static void gen_add(HostReg reg,void* op) {
	gen_mov_word_to_reg(temp3, op, 1);
	cache_addd( ADD_REG_LSL_IMM(reg, reg, temp3, 0) );      // add reg, reg, temp3
}

// add a 32bit constant value to a full register
static void gen_add_imm(HostReg reg,uint32_t imm) {
	uint32_t imm2, scale;

	if(!imm) return;

	imm2 = (uint32_t) (-((int32_t)imm));

	if ( val_is_operand2(imm, &scale) ) {
		cache_addd( ADD_IMM(reg, reg, imm >> scale, ROTATE_SCALE(scale)) );      // add reg, reg, #imm
	} else if ( val_is_operand2(imm2, &scale) ) {
		cache_addd( SUB_IMM(reg, reg, imm2 >> scale, ROTATE_SCALE(scale)) );      // sub reg, reg, #(-imm)
#if C_TARGETCPU == ARMV7LE
	} else if (imm2 < 0x10000) {
		cache_addd( MOVW(temp2, imm2) );      // movw temp2, #(-imm)
		cache_addd( SUB_REG_LSL_IMM(reg, reg, temp2, 0) );      // sub reg, reg, temp2
#endif
	} else {
#if C_TARGETCPU != ARMV7LE
		if (get_min_imm_gen_len(imm) <= get_min_imm_gen_len(imm2)) {
#endif
			gen_mov_dword_to_reg_imm(temp2, imm);
			cache_addd( ADD_REG_LSL_IMM(reg, reg, temp2, 0) );      // add reg, reg, temp2
#if C_TARGETCPU != ARMV7LE
		} else {
			gen_mov_dword_to_reg_imm(temp2, imm2);
			cache_addd( SUB_REG_LSL_IMM(reg, reg, temp2, 0) );      // sub reg, reg, temp2
		}
#endif
	}
}

// and a 32bit constant value with a full register
static void gen_and_imm(HostReg reg,uint32_t imm) {
	uint32_t imm2, scale;

	imm2 = ~imm;
	if(!imm2) return;

	if (!imm) {
		cache_addd( MOV_IMM(reg, 0, 0) );      // mov reg, #0
	} else if ( val_is_operand2(imm, &scale) ) {
		cache_addd( AND_IMM(reg, reg, imm >> scale, ROTATE_SCALE(scale)) );      // and reg, reg, #imm
	} else if ( val_is_operand2(imm2, &scale) ) {
		cache_addd( BIC_IMM(reg, reg, imm2 >> scale, ROTATE_SCALE(scale)) );      // bic reg, reg, #(~imm)
#if C_TARGETCPU == ARMV7LE
	} else if (imm2 < 0x10000) {
		cache_addd( MOVW(temp2, imm2) );      // movw temp2, #(~imm)
		cache_addd( BIC_REG_LSL_IMM(reg, reg, temp2, 0) );      // bic reg, reg, temp2
#endif
	} else {
		gen_mov_dword_to_reg_imm(temp2, imm);
		cache_addd( AND_REG_LSL_IMM(reg, reg, temp2, 0) );      // and reg, reg, temp2
	}
}

// shift right a register by an 8-bit constant
static void gen_shr_imm(HostReg reg,uint8_t imm) {
    cache_addd( MOV_REG_LSR_IMM(reg, reg, imm) );
}


// move a 32bit constant value into memory
static void gen_mov_direct_dword(void* dest,uint32_t imm) {
	gen_mov_dword_to_reg_imm(temp3, imm);
	gen_mov_word_from_reg(temp3, dest, 1);
}

// move an address into memory
static void INLINE gen_mov_direct_ptr(void* dest,DRC_PTR_SIZE_IM imm) {
	gen_mov_direct_dword(dest,(uint32_t)imm);
}

// the same; FC_RETOP and the function parameter registers keep their values
static void INLINE gen_mov_direct_ptr_keep(void* dest,DRC_PTR_SIZE_IM imm) {
	gen_mov_direct_ptr(dest,imm);
}

// add a 32bit (dword==true) or 16bit (dword==false) constant value to a memory value
static void gen_add_direct_word(void* dest,uint32_t imm,bool dword) {
	if (!dword) imm &= 0xffff;
	if(!imm) return;

	if (!gen_mov_memval_to_reg(temp3, dest, (dword)?4:2)) {
		gen_mov_dword_to_reg_imm(temp1, (uint32_t)dest);
		gen_mov_word_to_reg_helper(temp3, dest, dword, temp1);
	}
	gen_add_imm(temp3, imm);
	if (!gen_mov_memval_from_reg(temp3, dest, (dword)?4:2)) {
		gen_mov_word_from_reg_helper(temp3, dest, dword, temp1);
	}
}

// add an 8bit constant value to a dword memory value
static void gen_add_direct_byte(void* dest,int8_t imm) {
	gen_add_direct_word(dest, (int32_t)imm, 1);
}

// subtract a 32bit (dword==true) or 16bit (dword==false) constant value from a memory value
static void gen_sub_direct_word(void* dest,uint32_t imm,bool dword) {
	uint32_t imm2, scale;

	if (!dword) imm &= 0xffff;
	if(!imm) return;

	if (!gen_mov_memval_to_reg(temp3, dest, (dword)?4:2)) {
		gen_mov_dword_to_reg_imm(temp1, (uint32_t)dest);
		gen_mov_word_to_reg_helper(temp3, dest, dword, temp1);
	}

	imm2 = (uint32_t) (-((int32_t)imm));

	if ( val_is_operand2(imm, &scale) ) {
		cache_addd( SUB_IMM(temp3, temp3, imm >> scale, ROTATE_SCALE(scale)) );      // sub temp3, temp3, #imm
	} else if ( val_is_operand2(imm2, &scale) ) {
		cache_addd( ADD_IMM(temp3, temp3, imm2 >> scale, ROTATE_SCALE(scale)) );      // add temp3, temp3, #(-imm)
#if C_TARGETCPU == ARMV7LE
	} else if (imm2 < 0x10000) {
		cache_addd( MOVW(temp2, imm2) );      // movw temp2, #(-imm)
		cache_addd( ADD_REG_LSL_IMM(temp3, temp3, temp2, 0) );      // add temp3, temp3, temp2
#endif
	} else {
#if C_TARGETCPU != ARMV7LE
		if (get_min_imm_gen_len(imm) <= get_min_imm_gen_len(imm2)) {
#endif
			gen_mov_dword_to_reg_imm(temp2, imm);
			cache_addd( SUB_REG_LSL_IMM(temp3, temp3, temp2, 0) );      // sub temp3, temp3, temp2
#if C_TARGETCPU != ARMV7LE
		} else {
			gen_mov_dword_to_reg_imm(temp2, imm2);
			cache_addd( ADD_REG_LSL_IMM(temp3, temp3, temp2, 0) );      // add temp3, temp3, temp2
		}
#endif
	}

	if (!gen_mov_memval_from_reg(temp3, dest, (dword)?4:2)) {
		gen_mov_word_from_reg_helper(temp3, dest, dword, temp1);
	}
}

// subtract an 8bit constant value from a dword memory value
static void gen_sub_direct_byte(void* dest,int8_t imm) {
	gen_sub_direct_word(dest, (int32_t)imm, 1);
}

// effective address calculation, destination is dest_reg
// scale_reg is scaled by scale (scale_reg*(2^scale)) and
// added to dest_reg, then the immediate value is added
static INLINE void gen_lea(HostReg dest_reg,HostReg scale_reg,Bitu scale,Bits imm) {
	cache_addd( ADD_REG_LSL_IMM(dest_reg, dest_reg, scale_reg, scale) );      // add dest_reg, dest_reg, scale_reg, lsl #(scale)
	gen_add_imm(dest_reg, imm);
}

// effective address calculation, destination is dest_reg
// dest_reg is scaled by scale (dest_reg*(2^scale)),
// then the immediate value is added
static INLINE void gen_lea(HostReg dest_reg,Bitu scale,Bits imm) {
	if (scale) {
		cache_addd( MOV_REG_LSL_IMM(dest_reg, dest_reg, scale) );      // mov dest_reg, dest_reg, lsl #(scale)
	}
	gen_add_imm(dest_reg, imm);
}

// generate a call to a parameterless function
template <typename T> static void INLINE gen_call_function_raw(const T func) {
#if C_TARGETCPU == ARMV7LE
	cache_addd( MOVW(temp1, ((uint32_t)func) & 0xffff) );      // movw temp1, #(func & 0xffff)
	cache_addd( MOVT(temp1, ((uint32_t)func) >> 16) );      // movt temp1, #(func >> 16)
	cache_addd( BLX_REG(temp1) );      // blx temp1
#else
	cache_addd( LDR_IMM(temp1, HOST_pc, 4) );      // ldr temp1, [pc, #4]
	cache_addd( ADD_IMM(HOST_lr, HOST_pc, 4, 0) );      // add lr, pc, #4
	cache_addd( BX(temp1) );      // bx temp1
	cache_addd((uint32_t)func);      // .int func
#endif
}

// generate a call to a function with paramcount parameters
// note: the parameters are loaded in the architecture specific way
// using the gen_load_param_ functions below
template <typename T> static uint32_t INLINE gen_call_function_setup(const T func,Bitu paramcount,bool fastcall=false) {
	uint32_t proc_addr = (uint32_t)cache.pos;
	gen_call_function_raw(func);
	return proc_addr;
}

#if (1)
// max of 4 parameters in a1-a4

// load an immediate value as param'th function parameter
static void INLINE gen_load_param_imm(Bitu imm,Bitu param) {
	gen_mov_dword_to_reg_imm(param, imm);
}

// load an address as param'th function parameter
static void INLINE gen_load_param_addr(Bitu addr,Bitu param) {
	gen_mov_dword_to_reg_imm(param, addr);
}

// load a host-register as param'th function parameter
static void INLINE gen_load_param_reg(Bitu reg,Bitu param) {
	gen_mov_regs(param, reg);
}

// load a value from memory as param'th function parameter
static void INLINE gen_load_param_mem(Bitu mem,Bitu param) {
	gen_mov_word_to_reg(param, (void *)mem, 1);
}
#else
	other arm abis
#endif

// jump to an address pointed at by ptr, offset is in imm
static void gen_jmp_ptr(void * ptr,Bits imm=0) {
//	uint32_t scale; // unused

	gen_mov_word_to_reg(temp3, ptr, 1);

#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
// (*ptr) should be word aligned
	if ((imm & 0x03) == 0) {
#endif
		if ((imm >= 0) && (imm < 4096)) {
			cache_addd( LDR_IMM(temp1, temp3, imm) );      // ldr temp1, [temp3, #imm]
		} else {
			gen_mov_dword_to_reg_imm(temp2, imm);
			cache_addd( LDR_REG_LSL_IMM(temp1, temp3, temp2, 0) );      // ldr temp1, [temp3, temp2]
		}
#if !(defined(C_UNALIGNED_MEMORY) || (C_TARGETCPU == ARMV7LE))
	} else {
		gen_add_imm(temp3, imm);

		cache_addd( LDRB_IMM(temp1, temp3, 0) );      // ldrb temp1, [temp3]
		cache_addd( LDRB_IMM(temp2, temp3, 1) );      // ldrb temp2, [temp3, #1]
		cache_addd( ORR_REG_LSL_IMM(temp1, temp1, temp2, 8) );      // orr temp1, temp1, temp2, lsl #8
		cache_addd( LDRB_IMM(temp2, temp3, 2) );      // ldrb temp2, [temp3, #2]
		cache_addd( ORR_REG_LSL_IMM(temp1, temp1, temp2, 16) );      // orr temp1, temp1, temp2, lsl #16
		cache_addd( LDRB_IMM(temp2, temp3, 3) );      // ldrb temp2, [temp3, #3]
		cache_addd( ORR_REG_LSL_IMM(temp1, temp1, temp2, 24) );      // orr temp1, temp1, temp2, lsl #24
	}
#endif

	cache_addd( BX(temp1) );      // bx temp1
}

// short conditional jump (+-127 bytes) if register is zero
// the destination is set by gen_fill_branch() later
static uint32_t gen_create_branch_on_zero(HostReg reg,bool dword) {
	if (dword) {
		cache_addd( CMP_IMM(reg, 0, 0) );      // cmp reg, #0
	} else {
		cache_addd( MOVS_REG_LSL_IMM(temp1, reg, 16) );      // movs temp1, reg, lsl #16
	}
	cache_addd( BEQ_FWD(0) );      // beq j
	return ((uint32_t)cache.pos-4);
}

// short conditional jump (+-127 bytes) if register is nonzero
// the destination is set by gen_fill_branch() later
static uint32_t gen_create_branch_on_nonzero(HostReg reg,bool dword) {
	if (dword) {
		cache_addd( CMP_IMM(reg, 0, 0) );      // cmp reg, #0
	} else {
		cache_addd( MOVS_REG_LSL_IMM(temp1, reg, 16) );      // movs temp1, reg, lsl #16
	}
	cache_addd( BNE_FWD(0) );      // bne j
	return ((uint32_t)cache.pos-4);
}

// calculate relative offset and fill it into the location pointed to by data
static void INLINE gen_fill_branch(DRC_PTR_SIZE_IM data) {
#if C_DEBUG
	Bits len=(uint32_t)cache.pos-(data+8);
	if (len<0) len=-len;
	if (len>0x02000000) LOG_MSG("Big jump %d",len);
#endif
	*(uint32_t*)data=( (*(uint32_t*)data) & 0xff000000 ) | ( ( ((uint32_t)cache.pos - (data+8)) >> 2 ) & 0x00ffffff );
}

// conditional jump if register is nonzero
// for isdword==true the 32bit of the register are tested
// for isdword==false the lowest 8bit of the register are tested
static uint32_t gen_create_branch_long_nonzero(HostReg reg,bool isdword) {
	if (isdword) {
		cache_addd( CMP_IMM(reg, 0, 0) );      // cmp reg, #0
	} else {
		cache_addd( TST_IMM(reg, 0xff, 0) );      // tst reg, #0xff
	}
	cache_addd( BNE_FWD(0) );      // bne j
	return ((uint32_t)cache.pos-4);
}

// compare 32bit-register against zero and jump if value less/equal than zero
static uint32_t gen_create_branch_long_leqzero(HostReg reg) {
	cache_addd( CMP_IMM(reg, 0, 0) );      // cmp reg, #0
	cache_addd( BLE_FWD(0) );      // ble j
	return ((uint32_t)cache.pos-4);
}

// this backend supports translating code that can be restarted after a guest
// page fault raised inside a helper (see dyn_pf_safe_call in decoder_basic.h)
#define DRC_PAGING_SAFE

// conditional jump if the byte at flag is nonzero; does not touch FC_RETOP,
// so it can follow a helper call whose return value is still needed
// the destination is set by gen_fill_branch_long() later
static uint32_t gen_create_branch_long_on_byte_nonzero(void* flag) {
	gen_mov_byte_to_reg_low(temp2, flag);
	return gen_create_branch_long_nonzero(temp2, false);
}

// calculate long relative offset and fill it into the location pointed to by data
static void INLINE gen_fill_branch_long(uint32_t data) {
	*(uint32_t*)data=( (*(uint32_t*)data) & 0xff000000 ) | ( ( ((uint32_t)cache.pos - (data+8)) >> 2 ) & 0x00ffffff );
}

static void gen_run_code(void) {
#if C_TARGETCPU == ARMV7LE
	// v6 (r9) holds the TLB for the inline memory accesses (gen_mem_inline); a4 is
	// pushed with it to keep sp 8-byte aligned
	cache_addd(0xe92d4ff8);			// stmfd sp!, {a4,v1-v8,lr}
#ifdef DRC_VFP_FPU
	cache_addd(0xed2d8b10);			// vpush {d8-d15}
#endif
	cache_addd( MOVW(DRC_TLB_READ, ((uint32_t)&paging.tlb.read[0]) & 0xffff) );      // movw r9, #(&paging.tlb.read & 0xffff)
	cache_addd( MOVT(DRC_TLB_READ, ((uint32_t)&paging.tlb.read[0]) >> 16) );      // movt r9, #(&paging.tlb.read >> 16)

	cache_addd( MOVW(FC_SEGS_ADDR, ((uint32_t)&Segs) & 0xffff) );      // movw FC_SEGS_ADDR, #(&Segs & 0xffff)
	cache_addd( MOVT(FC_SEGS_ADDR, ((uint32_t)&Segs) >> 16) );      // movt FC_SEGS_ADDR, #(&Segs >> 16)

	cache_addd( MOVW(FC_REGS_ADDR, ((uint32_t)&cpu_regs) & 0xffff) );      // movw FC_REGS_ADDR, #(&cpu_regs & 0xffff)
	cache_addd( MOVT(FC_REGS_ADDR, ((uint32_t)&cpu_regs) >> 16) );      // movt FC_REGS_ADDR, #(&cpu_regs >> 16)

	cache_addd( MOVW(readdata_addr, ((Bitu)&core_dynrec.readdata) & 0xffff) );      // movw readdata_addr, #(&core_dynrec.readdata & 0xffff)
	cache_addd( MOVT(readdata_addr, ((Bitu)&core_dynrec.readdata) >> 16) );      // movt readdata_addr, #(&core_dynrec.readdata >> 16)

	cache_addd( BX(HOST_r0) );			// bx r0
#else
	uint8_t *pos1, *pos2, *pos3;

	cache_addd(0xe92d4df0);			// stmfd sp!, {v1-v5,v7,v8,lr}

	pos1 = cache.pos;
	cache_addd( 0 );
	pos2 = cache.pos;
	cache_addd( 0 );
	pos3 = cache.pos;
	cache_addd( 0 );

	cache_addd( BX(HOST_r0) );			// bx r0

	// align cache.pos to 32 bytes
	if ((((Bitu)cache.pos) & 0x1f) != 0) {
		cache.pos = cache.pos + (32 - (((Bitu)cache.pos) & 0x1f));
	}

	*(uint32_t*)pos1 = LDR_IMM(FC_SEGS_ADDR, HOST_pc, cache.pos - (pos1 + 8));      // ldr FC_SEGS_ADDR, [pc, #(&Segs)]
	cache_addd((uint32_t)&Segs);      // address of "Segs"

	*(uint32_t*)pos2 = LDR_IMM(FC_REGS_ADDR, HOST_pc, cache.pos - (pos2 + 8));      // ldr FC_REGS_ADDR, [pc, #(&cpu_regs)]
	cache_addd((uint32_t)&cpu_regs);  // address of "cpu_regs"

	*(uint32_t*)pos3 = LDR_IMM(readdata_addr, HOST_pc, cache.pos - (pos3 + 8));      // ldr readdata_addr, [pc, #(&core_dynrec.readdata)]
	cache_addd((uint32_t)&core_dynrec.readdata);  // address of "core_dynrec.readdata"

	// align cache.pos to 32 bytes
	if ((((Bitu)cache.pos) & 0x1f) != 0) {
		cache.pos = cache.pos + (32 - (((Bitu)cache.pos) & 0x1f));
	}
#endif
}

// return from a function
static void gen_return_function(void) {
#if C_TARGETCPU == ARMV7LE
#ifdef DRC_VFP_FPU
	cache_addd(0xecbd8b10);			// vpop {d8-d15}
#endif
	cache_addd(0xe8bd8ff8);			// ldmfd sp!, {a4,v1-v8,pc}
#else
	cache_addd(0xe8bd8df0);			// ldmfd sp!, {v1-v5,v7,v8,pc}
#endif
}

#ifdef DRC_FLAGS_INVALIDATION

// called when a call to a function can be replaced by a
// call to a simpler function
#if C_TARGETCPU == ARMV7LE
static uint32_t gen_lazycall_site_len(const uint8_t * pos);
#endif

// the call site at pos as gen_call_function_raw wrote it
static void gen_fill_function_ptr_call(uint8_t * pos,void* fct_ptr,Bitu flags_type) {
#ifdef DRC_FLAGS_INVALIDATION_DCODE
	// try to avoid function calls but rather directly fill in code
	switch (flags_type) {
		case t_ADDb:
		case t_ADDw:
		case t_ADDd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=ADD_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0);	// add FC_RETOP, a1, a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_ORb:
		case t_ORw:
		case t_ORd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=ORR_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0);	// orr FC_RETOP, a1, a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_ANDb:
		case t_ANDw:
		case t_ANDd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=AND_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0);	// and FC_RETOP, a1, a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_SUBb:
		case t_SUBw:
		case t_SUBd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=SUB_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0);	// sub FC_RETOP, a1, a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_XORb:
		case t_XORw:
		case t_XORd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=EOR_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0);	// eor FC_RETOP, a1, a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_CMPb:
		case t_CMPw:
		case t_CMPd:
		case t_TESTb:
		case t_TESTw:
		case t_TESTd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=NOP;				// nop
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_INCb:
		case t_INCw:
		case t_INCd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=ADD_IMM(FC_RETOP, HOST_a1, 1, 0);	// add FC_RETOP, a1, #1
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_DECb:
		case t_DECw:
		case t_DECd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=SUB_IMM(FC_RETOP, HOST_a1, 1, 0);	// sub FC_RETOP, a1, #1
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_SHLb:
		case t_SHLw:
		case t_SHLd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=MOV_REG_LSL_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, lsl a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_SHRb:
			*(uint32_t*)pos=NOP;					// nop
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)(pos+4)=BFC(HOST_a1, 8, 24);	// bfc a1, 8, 24
			*(uint32_t*)(pos+8)=MOV_REG_LSR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, lsr a2
#else
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=AND_IMM(FC_RETOP, HOST_a1, 0xff, 0);				// and FC_RETOP, a1, #0xff
			*(uint32_t*)(pos+12)=MOV_REG_LSR_REG(FC_RETOP, FC_RETOP, HOST_a2);	// mov FC_RETOP, FC_RETOP, lsr a2
#endif
			break;
		case t_SHRw:
			*(uint32_t*)pos=NOP;					// nop
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)(pos+4)=BFC(HOST_a1, 16, 16);	// bfc a1, 16, 16
			*(uint32_t*)(pos+8)=MOV_REG_LSR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, lsr a2
#else
			*(uint32_t*)(pos+4)=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, 16);			// mov FC_RETOP, a1, lsl #16
			*(uint32_t*)(pos+8)=MOV_REG_LSR_IMM(FC_RETOP, FC_RETOP, 16);			// mov FC_RETOP, FC_RETOP, lsr #16
			*(uint32_t*)(pos+12)=MOV_REG_LSR_REG(FC_RETOP, FC_RETOP, HOST_a2);	// mov FC_RETOP, FC_RETOP, lsr a2
#endif
			break;
		case t_SHRd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=MOV_REG_LSR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, lsr a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_SARb:
			*(uint32_t*)pos=NOP;					// nop
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)(pos+4)=SXTB(FC_RETOP, HOST_a1, 0);					// sxtb FC_RETOP, a1
			*(uint32_t*)(pos+8)=MOV_REG_ASR_REG(FC_RETOP, FC_RETOP, HOST_a2);	// mov FC_RETOP, FC_RETOP, asr a2
#else
			*(uint32_t*)(pos+4)=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, 24);			// mov FC_RETOP, a1, lsl #24
			*(uint32_t*)(pos+8)=MOV_REG_ASR_IMM(FC_RETOP, FC_RETOP, 24);			// mov FC_RETOP, FC_RETOP, asr #24
			*(uint32_t*)(pos+12)=MOV_REG_ASR_REG(FC_RETOP, FC_RETOP, HOST_a2);	// mov FC_RETOP, FC_RETOP, asr a2
#endif
			break;
		case t_SARw:
			*(uint32_t*)pos=NOP;					// nop
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)(pos+4)=SXTH(FC_RETOP, HOST_a1, 0);					// sxth FC_RETOP, a1
			*(uint32_t*)(pos+8)=MOV_REG_ASR_REG(FC_RETOP, FC_RETOP, HOST_a2);	// mov FC_RETOP, FC_RETOP, asr a2
#else
			*(uint32_t*)(pos+4)=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, 16);			// mov FC_RETOP, a1, lsl #16
			*(uint32_t*)(pos+8)=MOV_REG_ASR_IMM(FC_RETOP, FC_RETOP, 16);			// mov FC_RETOP, FC_RETOP, asr #16
			*(uint32_t*)(pos+12)=MOV_REG_ASR_REG(FC_RETOP, FC_RETOP, HOST_a2);	// mov FC_RETOP, FC_RETOP, asr a2
#endif
			break;
		case t_SARd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=MOV_REG_ASR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, asr a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_RORb:
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)pos=BFI(HOST_a1, HOST_a1, 8, 8);						// bfi a1, a1, 8, 8
			*(uint32_t*)(pos+4)=BFI(HOST_a1, HOST_a1, 16, 16);				// bfi a1, a1, 16, 16
			*(uint32_t*)(pos+8)=MOV_REG_ROR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, ror a2
#else
			*(uint32_t*)pos=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, 24);					// mov FC_RETOP, a1, lsl #24
			*(uint32_t*)(pos+4)=ORR_REG_LSR_IMM(FC_RETOP, FC_RETOP, FC_RETOP, 8);		// orr FC_RETOP, FC_RETOP, FC_RETOP, lsr #8
			*(uint32_t*)(pos+8)=ORR_REG_LSR_IMM(FC_RETOP, FC_RETOP, FC_RETOP, 16);	// orr FC_RETOP, FC_RETOP, FC_RETOP, lsr #16
			*(uint32_t*)(pos+12)=MOV_REG_ROR_REG(FC_RETOP, FC_RETOP, HOST_a2);		// mov FC_RETOP, FC_RETOP, ror a2
#endif
			break;
		case t_RORw:
			*(uint32_t*)pos=NOP;					// nop
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)(pos+4)=BFI(HOST_a1, HOST_a1, 16, 16);				// bfi a1, a1, 16, 16
			*(uint32_t*)(pos+8)=MOV_REG_ROR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, ror a2
#else
			*(uint32_t*)(pos+4)=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, 16);				// mov FC_RETOP, a1, lsl #16
			*(uint32_t*)(pos+8)=ORR_REG_LSR_IMM(FC_RETOP, FC_RETOP, FC_RETOP, 16);	// orr FC_RETOP, FC_RETOP, FC_RETOP, lsr #16
			*(uint32_t*)(pos+12)=MOV_REG_ROR_REG(FC_RETOP, FC_RETOP, HOST_a2);		// mov FC_RETOP, FC_RETOP, ror a2
#endif
			break;
		case t_RORd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=MOV_REG_ROR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, ror a2
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		case t_ROLw:
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)pos=BFI(HOST_a1, HOST_a1, 16, 16);					// bfi a1, a1, 16, 16
			*(uint32_t*)(pos+4)=RSB_IMM(HOST_a2, HOST_a2, 32, 0);				// rsb a2, a2, #32
			*(uint32_t*)(pos+8)=MOV_REG_ROR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, ror a2
#else
			*(uint32_t*)pos=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, 16);					// mov FC_RETOP, a1, lsl #16
			*(uint32_t*)(pos+4)=RSB_IMM(HOST_a2, HOST_a2, 32, 0);						// rsb a2, a2, #32
			*(uint32_t*)(pos+8)=ORR_REG_LSR_IMM(FC_RETOP, FC_RETOP, FC_RETOP, 16);	// orr FC_RETOP, FC_RETOP, FC_RETOP, lsr #16
			*(uint32_t*)(pos+12)=MOV_REG_ROR_REG(FC_RETOP, FC_RETOP, HOST_a2);		// mov FC_RETOP, FC_RETOP, ror a2
#endif
			break;
		case t_ROLd:
			*(uint32_t*)pos=NOP;					// nop
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)(pos+4)=RSB_IMM(HOST_a2, HOST_a2, 32, 0);				// rsb a2, a2, #32
			*(uint32_t*)(pos+8)=MOV_REG_ROR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, ror a2
#else
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=RSB_IMM(HOST_a2, HOST_a2, 32, 0);				// rsb a2, a2, #32
			*(uint32_t*)(pos+12)=MOV_REG_ROR_REG(FC_RETOP, HOST_a1, HOST_a2);	// mov FC_RETOP, a1, ror a2
#endif
			break;
		case t_NEGb:
		case t_NEGw:
		case t_NEGd:
			*(uint32_t*)pos=NOP;					// nop
			*(uint32_t*)(pos+4)=NOP;				// nop
			*(uint32_t*)(pos+8)=RSB_IMM(FC_RETOP, HOST_a1, 0, 0);	// rsb FC_RETOP, a1, #0
#if C_TARGETCPU != ARMV7LE
			*(uint32_t*)(pos+12)=NOP;				// nop
#endif
			break;
		default:
#if C_TARGETCPU == ARMV7LE
			*(uint32_t*)pos=MOVW(temp1, ((uint32_t)fct_ptr) & 0xffff);      // movw temp1, #(fct_ptr & 0xffff)
			*(uint32_t*)(pos+4)=MOVT(temp1, ((uint32_t)fct_ptr) >> 16);      // movt temp1, #(fct_ptr >> 16)
#else
			*(uint32_t*)(pos+12)=(uint32_t)fct_ptr;		// simple_func
#endif
			break;

	}
#else
#if C_TARGETCPU == ARMV7LE
	*(uint32_t*)pos=MOVW(temp1, ((uint32_t)fct_ptr) & 0xffff);      // movw temp1, #(fct_ptr & 0xffff)
	*(uint32_t*)(pos+4)=MOVT(temp1, ((uint32_t)fct_ptr) >> 16);      // movt temp1, #(fct_ptr >> 16)
#else
	*(uint32_t*)(pos+12)=(uint32_t)fct_ptr;		// simple_func
#endif
#endif
}

// generate a call to a function without parameters that was already
// written at pos; fct_ptr is the function without flag generation of flags_type
static void gen_fill_function_ptr(uint8_t * pos,void* fct_ptr,Bitu flags_type) {
#if C_TARGETCPU == ARMV7LE
	/* an inline lazy flags sequence (gen_lazyflags_call_dword) is longer than a call: the
	 * operation alone goes first, then a branch over the rest */
	const uint32_t len=gen_lazycall_site_len(pos);
	if (len) {
		uint32_t tmp[4];
		gen_fill_function_ptr_call((uint8_t*)tmp,fct_ptr,flags_type);	// nop, nop, the operation (or nop)
		uint32_t * w=(uint32_t*)pos;
		unsigned int n=0;
		if (tmp[2]!=NOP) w[n++]=tmp[2];
		// b to the end of the sequence
		w[n]=0xea000000u | ((uint32_t)((int32_t)(len-n)-2) & 0x00ffffffu);
		return;
	}
#endif
	gen_fill_function_ptr_call(pos,fct_ptr,flags_type);
}
#endif

static void cache_block_before_close(void) { }

#ifdef DRC_USE_SEGS_ADDR

// mov 16bit value from Segs[index] into dest_reg using FC_SEGS_ADDR (index modulo 2 must be zero)
// 16bit moves may destroy the upper 16bit of the destination register
static void gen_mov_seg16_to_reg(HostReg dest_reg,Bitu index) {
	cache_addd( LDRH_IMM(dest_reg, FC_SEGS_ADDR, index) );      // ldrh dest_reg, [FC_SEGS_ADDR, #index]
}

// mov 32bit value from Segs[index] into dest_reg using FC_SEGS_ADDR (index modulo 4 must be zero)
static void gen_mov_seg32_to_reg(HostReg dest_reg,Bitu index) {
	cache_addd( LDR_IMM(dest_reg, FC_SEGS_ADDR, index) );      // ldr dest_reg, [FC_SEGS_ADDR, #index]
}

// add a 32bit value from Segs[index] to a full register using FC_SEGS_ADDR (index modulo 4 must be zero)
static void gen_add_seg32_to_reg(HostReg reg,Bitu index) {
	cache_addd( LDR_IMM(temp1, FC_SEGS_ADDR, index) );      // ldr temp1, [FC_SEGS_ADDR, #index]
	cache_addd( ADD_REG_LSL_IMM(reg, reg, temp1, 0) );      // add reg, reg, temp1
}

#endif

#ifdef DRC_USE_REGS_ADDR

// mov 16bit value from cpu_regs[index] into dest_reg using FC_REGS_ADDR (index modulo 2 must be zero)
// 16bit moves may destroy the upper 16bit of the destination register
static void gen_mov_regval16_to_reg(HostReg dest_reg,Bitu index) {
	cache_addd( LDRH_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrh dest_reg, [FC_REGS_ADDR, #index]
}

// mov 32bit value from cpu_regs[index] into dest_reg using FC_REGS_ADDR (index modulo 4 must be zero)
static void gen_mov_regval32_to_reg(HostReg dest_reg,Bitu index) {
	cache_addd( LDR_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldr dest_reg, [FC_REGS_ADDR, #index]
}

// move a 32bit (dword==true) or 16bit (dword==false) value from cpu_regs[index] into dest_reg using FC_REGS_ADDR (if dword==true index modulo 4 must be zero) (if dword==false index modulo 2 must be zero)
// 16bit moves may destroy the upper 16bit of the destination register
static void gen_mov_regword_to_reg(HostReg dest_reg,Bitu index,bool dword) {
	if (dword) {
		cache_addd( LDR_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldr dest_reg, [FC_REGS_ADDR, #index]
	} else {
		cache_addd( LDRH_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrh dest_reg, [FC_REGS_ADDR, #index]
	}
}

// move an 8bit value from cpu_regs[index]  into dest_reg using FC_REGS_ADDR
// the upper 24bit of the destination register can be destroyed
// this function does not use FC_OP1/FC_OP2 as dest_reg as these
// registers might not be directly byte-accessible on some architectures
static void gen_mov_regbyte_to_reg_low(HostReg dest_reg,Bitu index) {
	cache_addd( LDRB_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrb dest_reg, [FC_REGS_ADDR, #index]
}

// move an 8bit value from cpu_regs[index]  into dest_reg using FC_REGS_ADDR
// the upper 24bit of the destination register can be destroyed
// this function can use FC_OP1/FC_OP2 as dest_reg which are
// not directly byte-accessible on some architectures
static void gen_mov_regbyte_to_reg_low_canuseword(HostReg dest_reg,Bitu index) {
	cache_addd( LDRB_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrb dest_reg, [FC_REGS_ADDR, #index]
}


// add a 32bit value from cpu_regs[index] to a full register using FC_REGS_ADDR (index modulo 4 must be zero)
static void gen_add_regval32_to_reg(HostReg reg,Bitu index) {
	cache_addd( LDR_IMM(temp2, FC_REGS_ADDR, index) );      // ldr temp2, [FC_REGS_ADDR, #index]
	cache_addd( ADD_REG_LSL_IMM(reg, reg, temp2, 0) );      // add reg, reg, temp2
}


// move 16bit of register into cpu_regs[index] using FC_REGS_ADDR (index modulo 2 must be zero)
static void gen_mov_regval16_from_reg(HostReg src_reg,Bitu index) {
	cache_addd( STRH_IMM(src_reg, FC_REGS_ADDR, index) );      // strh src_reg, [FC_REGS_ADDR, #index]
}

// move 32bit of register into cpu_regs[index] using FC_REGS_ADDR (index modulo 4 must be zero)
static void gen_mov_regval32_from_reg(HostReg src_reg,Bitu index) {
	cache_addd( STR_IMM(src_reg, FC_REGS_ADDR, index) );      // str src_reg, [FC_REGS_ADDR, #index]
}

// move 32bit (dword==true) or 16bit (dword==false) of a register into cpu_regs[index] using FC_REGS_ADDR (if dword==true index modulo 4 must be zero) (if dword==false index modulo 2 must be zero)
static void gen_mov_regword_from_reg(HostReg src_reg,Bitu index,bool dword) {
	if (dword) {
		cache_addd( STR_IMM(src_reg, FC_REGS_ADDR, index) );      // str src_reg, [FC_REGS_ADDR, #index]
	} else {
		cache_addd( STRH_IMM(src_reg, FC_REGS_ADDR, index) );      // strh src_reg, [FC_REGS_ADDR, #index]
	}
}

// move the lowest 8bit of a register into cpu_regs[index] using FC_REGS_ADDR
static void gen_mov_regbyte_from_reg_low(HostReg src_reg,Bitu index) {
	cache_addd( STRB_IMM(src_reg, FC_REGS_ADDR, index) );      // strb src_reg, [FC_REGS_ADDR, #index]
}

#endif


#if C_TARGETCPU == ARMV7LE
/* Inline fast path for guest memory accesses (as the x86-64 and ARMv8 backends', see
 * risc_armv8le.h): the segment limit check of the *_seg_drc helpers and the TLB lookup of the
 * *_checked_drc helpers, done in the generated code. Anything the fast compares cannot decide
 * (a segment that needs the slow limit or type check, an access past the limit or crossing a
 * page, a page without a direct TLB pointer) branches to the slow path, the helper call the
 * decoder emits right after gen_mem_inline. Uses temp1-temp3, a3, a4 and lr (the slow path's C
 * call clobbers the caller-saved ones) and the destination register of a read. The TLB is in
 * DRC_TLB_READ (gen_run_code); the write table follows the read table. */
#define DRC_INLINE_MEM

#define DRC_IM_NOSEG	0xFFu

#define DRC_CC_EQ 0x0
#define DRC_CC_NE 0x1
#define DRC_CC_CS 0x2
#define DRC_CC_CC 0x3
#define DRC_CC_MI 0x4
#define DRC_CC_PL 0x5
#define DRC_CC_VS 0x6
#define DRC_CC_VC 0x7
#define DRC_CC_HI 0x8
#define DRC_CC_LS 0x9
#define DRC_CC_GE 0xa
#define DRC_CC_LT 0xb
#define DRC_CC_GT 0xc
#define DRC_CC_LE 0xd
#define DRC_CC_AL 0xe
#define B_COND(cond) (0x0a000000u + ((uint32_t)(cond) << 28) )		// b<cond>, offset filled later
#define IM_LDR_REG(rt, rn, rm)  (0xe7900000u + ((rt) << 12) + ((rn) << 16) + (rm))	// ldr rt, [rn, rm]
#define IM_LDRB_REG(rt, rn, rm) (0xe7d00000u + ((rt) << 12) + ((rn) << 16) + (rm))
#define IM_LDRH_REG(rt, rn, rm) (0xe19000b0u + ((rt) << 12) + ((rn) << 16) + (rm))
#define IM_STR_REG(rt, rn, rm)  (0xe7800000u + ((rt) << 12) + ((rn) << 16) + (rm))
#define IM_STRB_REG(rt, rn, rm) (0xe7c00000u + ((rt) << 12) + ((rn) << 16) + (rm))
#define IM_STRH_REG(rt, rn, rm) (0xe18000b0u + ((rt) << 12) + ((rn) << 16) + (rm))
#define IM_CMP_REG(rn, rm) (0xe1500000u + ((rn) << 16) + (rm))			// cmp rn, rm
#define IM_ADDS_IMM(rd, rn, imm) (0xe2900000u + ((rd) << 12) + ((rn) << 16) + (imm))	// adds rd, rn, #imm (imm < 256)
#define IM_ADDS_REG(rd, rn, rm) (0xe0900000u + ((rd) << 12) + ((rn) << 16) + (rm))	// adds rd, rn, rm
#define IM_SUBS_IMM(rd, rn, imm) (0xe2500000u + ((rd) << 12) + ((rn) << 16) + (imm))	// subs rd, rn, #imm (imm < 256)

// a list of forward branches to the same place (the slow path), filled by gen_im_fill_all
struct DrcInlineMemFix {
	uint8_t* pos[16];
	unsigned int count = 0;
};

// fill the forward branch at pos to go to cache.pos
static void gen_im_patch(uint8_t* pos) {
	const uint32_t ins = *(uint32_t*)pos;
	*(uint32_t*)pos = (ins & 0xff000000u) | ((((uint32_t)(cache.pos - (pos + 8))) >> 2) & 0x00ffffffu);
}

static void gen_im_fill(uint8_t* pos) {
	gen_im_patch(pos);
}

// emit a branch (opcode with a zero offset) to the slow path, filled by gen_im_fill_all
static void gen_im_jcc(DrcInlineMemFix& fix, uint32_t op) {
	if (fix.count >= 16) E_Exit("dynrec inline memory access: too many branches");
	fix.pos[fix.count++] = cache.pos;
	cache_addd( op );
}

static void gen_im_fill_all(DrcInlineMemFix& fix) {
	for (unsigned int i=0;i<fix.count;i++) gen_im_patch(fix.pos[i]);
}

// emit "b" with the offset filled later (gen_im_fill), returns its position
static uint8_t* gen_im_b(void) {
	uint8_t* pos = cache.pos;
	cache_addd( B_COND(DRC_CC_AL) );
	return pos;
}

// emit "b target" (a position already emitted)
static void gen_im_b_to(const uint8_t* target) {
	cache_addd( B_COND(DRC_CC_AL) | ((((uint32_t)(target - (cache.pos + 8))) >> 2) & 0x00ffffffu) );
}

// load size (1, 2, 4) bytes of static data into reg (zero extended); may use temp1
static void gen_im_ld(HostReg reg, const void* data, Bitu size) {
	if (gen_mov_memval_to_reg(reg, (void*)data, size)) return;
	gen_mov_dword_to_reg_imm(temp1, (uint32_t)data);
	if (size==1) cache_addd( LDRB_IMM(reg, temp1, 0) );
	else if (size==2) cache_addd( LDRH_IMM(reg, temp1, 0) );
	else cache_addd( LDR_IMM(reg, temp1, 0) );
}

// store size bytes of reg into static data; may use temp1
static void gen_im_st(HostReg reg, const void* data, Bitu size) {
	if (gen_mov_memval_from_reg(reg, (void*)data, size)) return;
	gen_mov_dword_to_reg_imm(temp1, (uint32_t)data);
	if (size==1) cache_addd( STRB_IMM(reg, temp1, 0) );
	else if (size==2) cache_addd( STRH_IMM(reg, temp1, 0) );
	else cache_addd( STR_IMM(reg, temp1, 0) );
}

// true if neither register is one the fast path uses itself
static bool gen_im_regs_ok(HostReg a, HostReg b) {
	return a != temp1 && a != temp2 && a != temp3 && b != temp1 && b != temp2 && b != temp3;
}

/* The page and TLB part of the fast path: the size byte access at the linear address in addr,
 * a read into reg (zero extended) or a write of reg; branches to the slow path go into fix (a
 * page crossing into crossfix when given). rmw (reads only): the page must also have a direct
 * write pointer, so the write that follows cannot fault. done (reads only, for a slow path that
 * follows at once): the load is conditional and *done gets the branch over the slow path, taken
 * with it; a page without a direct pointer falls through, reg untouched.
 * Uses temp1 and temp2; a write leaves the page number in temp1 (gen_im_cold_write). */
static void gen_im_tlb_access(DrcInlineMemFix& fix,HostReg addr,HostReg reg,unsigned int size,bool write,bool rmw=false,DrcInlineMemFix* crossfix=nullptr,uint8_t** cold=nullptr,uint8_t** done=nullptr) {
	const HostReg ptr = write ? temp2 : temp1;
	// load the pointer first, the page crossing check then covers the load's latency
	const bool early = done && !rmw && size>1;
	if (early) {
		cache_addd( MOV_REG_LSR_IMM(temp1, addr, 12) );				// mov temp1, addr, lsr #12: the page
		cache_addd( LDR_REG_LSL_IMM(temp1, DRC_TLB_READ, temp1, 2) );		// ldr temp1, [r9, temp1, lsl #2]
	}
	if (size>1) {
		// crosses a page when (addr & 0xfff) + size - 1 carries out of 12 bits
		const HostReg low = early ? temp2 : temp1;
		cache_addd( MOV_REG_LSL_IMM(low, addr, 20) );				// mov low, addr, lsl #20
		cache_addd( 0xe3700000u + (low << 16) + (uint32_t)(size - 1) + (12u << 7) );	// cmn low, #(size-1) << 20
		gen_im_jcc(crossfix ? *crossfix : fix, B_COND(DRC_CC_CS));		// bcs slow
	}
	if (!early) {
		cache_addd( MOV_REG_LSR_IMM(temp1, addr, 12) );				// mov temp1, addr, lsr #12: the page
		if (write || rmw) cache_addd( ADD_IMM(temp2, DRC_TLB_READ, 1, 10) );	// add temp2, r9, #0x400000: the write table
		if (rmw && !write) {
			cache_addd( LDR_REG_LSL_IMM(temp2, temp2, temp1, 2) );		// ldr temp2, [temp2, temp1, lsl #2]
			cache_addd( CMP_IMM(temp2, 0, 0) );				// cmp temp2, #0
			gen_im_jcc(fix, B_COND(DRC_CC_EQ));				// beq slow: the write could fault
		}
		cache_addd( LDR_REG_LSL_IMM(ptr, write ? temp2 : DRC_TLB_READ, temp1, 2) );	// ldr ptr, [table, temp1, lsl #2]
	}
	cache_addd( CMP_IMM(ptr, 0, 0) );						// cmp ptr, #0
	uint32_t access;								// ldr/str reg, [ptr, addr]
	if (write) access = size==1 ? IM_STRB_REG(reg, ptr, addr) : (size==2 ? IM_STRH_REG(reg, ptr, addr) : IM_STR_REG(reg, ptr, addr));
	else access = size==1 ? IM_LDRB_REG(reg, ptr, addr) : (size==2 ? IM_LDRH_REG(reg, ptr, addr) : IM_LDR_REG(reg, ptr, addr));
	if (done) {
		cache_addd( (access & 0x0fffffffu) | ((uint32_t)DRC_CC_NE << 28) );	// ldr<ne>: only with a pointer
		*done = cache.pos;
		cache_addd( B_COND(DRC_CC_NE) );					// bne done
		return;
	}
	if (write && cold) {
		*cold = cache.pos;
		cache_addd( B_COND(DRC_CC_EQ) );					// beq cold: no direct pointer
	} else gen_im_jcc(fix, B_COND(DRC_CC_EQ));					// beq slow: no direct pointer
	cache_addd( access );
}

/* The write to a page without a direct pointer that gen_im_tlb_access branched to (cold), away
 * from the fast path, the page number still in temp1: when the page's write handler has a
 * direct_write function (PageHandler; a dynrec code page has none), that is called (a C call:
 * only where the slow path's call could be instead, the caller-saved registers are not kept),
 * then on to done, the branch over the slow path. Else to the slow path.
 * Uses temp1-temp3 and lr. */
static void gen_im_cold_write(uint8_t* cold,const uint8_t* done,DrcInlineMemFix& fix,HostReg addr,HostReg reg,unsigned int size) {
	drc_codepage_layout_init();
	gen_im_patch(cold);
	cache_addd( ADD_IMM(temp2, DRC_TLB_READ, 3, 10) );				// add temp2, r9, #0xC00000: the write handlers
	cache_addd( LDR_REG_LSL_IMM(temp2, temp2, temp1, 2) );				// ldr temp2, [temp2, temp1, lsl #2]: the handler
	const unsigned int i = (size==1) ? 0u : (size==2 ? 1u : 2u);
	cache_addd( LDR_IMM(temp3, temp2, (uint32_t)drc_codepage_layout.direct_write + 4u*i) );	// ldr temp3, [temp2, #direct_write[i]]
	cache_addd( CMP_IMM(temp3, 0, 0) );						// cmp temp3, #0
	gen_im_jcc(fix, B_COND(DRC_CC_EQ));						// beq slow: none
	if (addr == FC_OP2) {								// a1=addr, a2=reg
		gen_mov_regs(temp1, reg);						// mov temp1, reg
		gen_mov_regs(FC_OP1, addr);						// mov a1, a2
		gen_mov_regs(FC_OP2, temp1);						// mov a2, temp1
	} else {
		gen_mov_regs(FC_OP2, reg);						// mov a2, reg
		gen_mov_regs(FC_OP1, addr);						// mov a1, addr
	}
	cache_addd( BLX_REG(temp3) );							// blx temp3
	gen_im_b_to(done);								// b done
}

// the segment check part: the offset of the size byte access at the linear address in addr
// through segment seg must be within the limit of a Segs_fast segment that allows the access.
// flags: a register that already holds Segs_fast[seg], or HOST_pc to load it. Uses temp1-temp3.
static void gen_im_seg_check(DrcInlineMemFix& fix,HostReg addr,unsigned int size,bool write,unsigned int seg,HostReg flags=HOST_pc) {
	if (flags==HOST_pc) {
		gen_im_ld(temp2, &Segs_fast[seg], 1);					// ldrb temp2, [Segs_fast+seg]
		flags=temp2;
	}
	cache_addd( TST_IMM(flags, write ? 2 : 1, 0) );					// tst flags, #read 1 / write 2
	gen_im_jcc(fix, B_COND(DRC_CC_EQ));						// beq slow
	gen_im_ld(temp2, &Segs.phys[seg], 4);						// ldr temp2, [Segs.phys+seg]
	cache_addd( SUB_REG_LSL_IMM(temp3, addr, temp2, 0) );				// sub temp3, addr, temp2: the offset
	if (size>1) {
		cache_addd( IM_ADDS_IMM(temp3, temp3, size-1) );			// adds temp3, temp3, #(size-1)
		gen_im_jcc(fix, B_COND(DRC_CC_CS));					// bcs slow: past FFFFFFFFh
	}
	gen_im_ld(temp2, &Segs.limit[seg], 4);						// ldr temp2, [Segs.limit+seg]
	cache_addd( IM_CMP_REG(temp3, temp2) );						// cmp temp3, temp2
	gen_im_jcc(fix, B_COND(DRC_CC_HI));						// bhi slow
}

/* Emit the fast path of a size byte access at the linear address in addr: a read into reg
 * (zero extended like gen_mov_*_to_reg) or a write of reg. seg is the segment register to check
 * the limit of, or DRC_IM_NOSEG. Returns the branch over the slow path that follows, to be
 * filled with gen_im_fill after it, or nullptr when there is no fast path for these registers. */
static uint8_t* gen_mem_inline(HostReg addr,HostReg reg,unsigned int size,bool write,unsigned int seg,bool rmw=false) {
	if (!gen_im_regs_ok(addr,reg)) return nullptr;
	DrcInlineMemFix fix;
	uint8_t* cold=nullptr;
	if (seg==DRC_IM_NOSEG) {
		uint8_t* done=nullptr;
		gen_im_tlb_access(fix, addr, reg, size, write, rmw, nullptr, write ? &cold : nullptr, write ? nullptr : &done);
		if (write) done = gen_im_b();						// b over the slow path (a read has its own)
		if (cold) gen_im_cold_write(cold, done, fix, addr, reg, size);
		gen_im_fill_all(fix);
		return done;
	}
	/* a flat segment that allows the access falls through to the TLB access; the others branch
	 * to the limit check after it, which branches back. A page crossing goes to the slow path
	 * (flat skipped the wrap past 4 GB). */
	gen_im_ld(temp2, &Segs_fast[seg], 1);						// ldrb temp2, [Segs_fast+seg]
	cache_addd( TST_IMM(temp2, 1u << (write ? SEGS_FAST_FLAT_WRITE_BIT : SEGS_FAST_FLAT_READ_BIT), 0) );	// tst temp2, #flat r/w
	uint8_t* check = cache.pos;
	cache_addd( B_COND(DRC_CC_EQ) );						// beq check
	uint8_t* const access = cache.pos;
	gen_im_tlb_access(fix, addr, reg, size, write, rmw, nullptr, write ? &cold : nullptr);
	uint8_t* done = gen_im_b();							// b over the slow path
	gen_im_patch(check);
	gen_im_seg_check(fix, addr, size, write, seg, temp2);
	gen_im_b_to(access);								// b access
	if (cold) gen_im_cold_write(cold, done, fix, addr, reg, size);
	gen_im_fill_all(fix);
	return done;
}

/* The segment limit check alone of a size byte operand (up to 108, the FPU's) at the linear
 * address in addr through segment seg, for an expand-up Segs_fast segment whose type allows the
 * access: returns the branch over the C check that follows (fill with gen_im_fill after it);
 * the other cases fall into the C check. Uses temp1-temp3. */
static uint8_t* gen_seg_limit_inline(HostReg addr,unsigned int size,bool write,unsigned int seg) {
	DrcInlineMemFix fix;
	gen_im_seg_check(fix, addr, size, write, seg);
	uint8_t* done = gen_im_b();							// b over the C check
	gen_im_fill_all(fix);
	return done;
}

/* The segment limit check of a MOVS/LODS/STOS (dynrec_string_slow, info as there) for the common
 * cases: no REP (one access at (E)SI/(E)DI), or REP with DF=0 (count accesses upwards). When every
 * access is inside the limit of a Segs_fast segment, FC_RETOP=0 and a branch over the C call that
 * follows (returned, to be filled with gen_im_fill after it); else the C call decides.
 * Uses temp1-temp3, a3, a4 and FC_RETOP. */
static uint8_t* gen_string_limit_inline(uint32_t info) {
	DrcInlineMemFix fix;
	const bool big=(info & 0x100u)!=0;
	const bool rep=(info & 0x80u)!=0;
	const unsigned int size=(info >> 4u) & 7u;
	const unsigned int shift=(size==4) ? 2u : (size==2 ? 1u : 0u);
	const HostReg count=HOST_a3, last=HOST_a4;
	uint8_t* zero_count=nullptr;

	if (rep) {
		gen_im_ld(count, &cpu.direction, 4);					// ldr a3, [cpu.direction]
		cache_addd( CMP_IMM(count, 0, 0) );					// cmp a3, #0
		gen_im_jcc(fix, B_COND(DRC_CC_LE));					// ble C: DF=1
		gen_im_ld(count, &reg_ecx, big ? 4 : 2);				// ldr / ldrh a3, [ecx]
		cache_addd( CMP_IMM(count, 0, 0) );					// cmp a3, #0
		zero_count = cache.pos;
		cache_addd( B_COND(DRC_CC_EQ) );					// beq ok: nothing is accessed
		if (shift) {
			cache_addd( 0xe1b00020u + (temp3 << 12) + count + ((32u-shift) << 7) );	// movs temp3, a3, lsr #(32-shift)
			gen_im_jcc(fix, B_COND(DRC_CC_NE));				// bne C: more than 4 GB
		}
	}
	for (unsigned int pass=0;pass<2;pass++) {
		unsigned int seg;
		const void* index_reg;
		unsigned int need_bit;
		if (pass==0) {
			if ((info & 7u)==7u) continue;
			seg=info & 7u; index_reg=&reg_esi; need_bit=0;
		} else {
			if (!(info & 8u)) continue;
			seg=es; index_reg=&reg_edi; need_bit=(info & 0x200u) ? 0 : 1;	// bit 9: ES only read
		}
		gen_im_ld(temp2, &Segs_fast[seg], 1);					// ldrb temp2, [Segs_fast+seg]
		cache_addd( TST_IMM(temp2, 1u << need_bit, 0) );			// tst temp2, #need
		gen_im_jcc(fix, B_COND(DRC_CC_EQ));					// beq C
		gen_im_ld(last, index_reg, big ? 4 : 2);				// ldr / ldrh a4, [esi/edi]
		if (rep) {
			cache_addd( 0xe0900000u + (last << 12) + (last << 16) + count + (shift << 7) );	// adds a4, a4, a3, lsl #shift
			gen_im_jcc(fix, B_COND(DRC_CC_CS));				// bcs C: past FFFFFFFFh
			cache_addd( SUB_IMM(last, last, 1, 0) );			// sub a4, a4, #1: the last byte
		} else if (size>1) {
			cache_addd( IM_ADDS_IMM(last, last, size-1) );			// adds a4, a4, #(size-1)
			gen_im_jcc(fix, B_COND(DRC_CC_CS));				// bcs C
		}
		if (!big) {
			cache_addd( MOVW(temp2, 0xffff) );				// movw temp2, #0xffff
			cache_addd( IM_CMP_REG(last, temp2) );				// cmp a4, temp2
			gen_im_jcc(fix, B_COND(DRC_CC_HI));				// bhi C: wraps or crosses the 64 KB end
		}
		gen_im_ld(temp2, &Segs.limit[seg], 4);					// ldr temp2, [Segs.limit+seg]
		cache_addd( IM_CMP_REG(last, temp2) );					// cmp a4, temp2
		gen_im_jcc(fix, B_COND(DRC_CC_HI));					// bhi C
	}
	if (zero_count) gen_im_patch(zero_count);
	cache_addd( MOV_IMM(FC_RETOP, 0, 0) );						// mov a1, #0
	uint8_t* done = gen_im_b();							// b over the C call
	gen_im_fill_all(fix);
	return done;
}

/* Fast path of PUSH (size bytes of val) and POP (into FC_RETOP, zero extended) through SS:ESP,
 * the work of dynrec_push_* / dynrec_pop_*: the new ESP from cpu.stack.mask/notmask at run
 * time, the expand-up SS limit check, the TLB access, then ESP. A stack the fast compare cannot
 * decide (expand-down, past the limit), a page crossing or a page without a direct pointer go
 * to the slow path, the C call that follows. Returns the branch over it.
 * Uses temp1-temp3, a3 (the new ESP), a4 (the offset) and lr (the linear address). */
static uint8_t* gen_stack_inline(bool push,unsigned int size,HostReg val) {
	DrcInlineMemFix fix;
	const HostReg e=HOST_a3;							// the new ESP
	const HostReg off=HOST_a4;							// the offset of the access
	const HostReg lin=HOST_lr;

	gen_im_ld(e, &reg_esp, 4);							// ldr a3, [reg_esp]
	gen_im_ld(temp2, &cpu.stack.mask, 4);						// ldr temp2, [mask]
	gen_im_ld(temp3, &cpu.stack.notmask, 4);					// ldr temp3, [notmask]
	if (push) {
		cache_addd( SUB_IMM(off, e, size, 0) );					// sub a4, a3, #size
		cache_addd( AND_REG_LSL_IMM(off, off, temp2, 0) );			// and a4, a4, temp2: offset of the push
		cache_addd( AND_REG_LSL_IMM(e, e, temp3, 0) );				// and a3, a3, temp3
		cache_addd( ORR_REG_LSL_IMM(e, e, off, 0) );				// orr a3, a3, a4: the new ESP
	} else {
		cache_addd( ADD_IMM(lin, e, size, 0) );					// add lr, a3, #size
		cache_addd( AND_REG_LSL_IMM(lin, lin, temp2, 0) );			// and lr, lr, temp2
		cache_addd( AND_REG_LSL_IMM(off, e, temp2, 0) );			// and a4, a3, temp2: offset of the pop
		cache_addd( AND_REG_LSL_IMM(e, e, temp3, 0) );				// and a3, a3, temp3
		cache_addd( ORR_REG_LSL_IMM(e, e, lin, 0) );				// orr a3, a3, lr: the new ESP
	}
	/* a flat SS that allows the access: the offset is the linear address, and a page crossing
	 * (a wrap past 4 GB is one) goes to the slow path; others branch to the check after the fast
	 * path, which branches back */
	gen_im_ld(temp3, &Segs_fast[ss], 1);						// ldrb temp3, [Segs_fast+ss]
	cache_addd( TST_IMM(temp3, 1u << (push ? SEGS_FAST_FLAT_WRITE_BIT : SEGS_FAST_FLAT_READ_BIT), 0) );	// tst temp3, #flat r/w
	uint8_t* check = cache.pos;
	cache_addd( B_COND(DRC_CC_EQ) );						// beq check
	cache_addd( MOV_REG_LSL_IMM(lin, off, 0) );					// mov lr, a4: linear
	uint8_t* const access = cache.pos;
	gen_im_tlb_access(fix, lin, push ? val : (HostReg)FC_RETOP, size, push);
	gen_im_st(e, &reg_esp, 4);							// str a3, [reg_esp]
	uint8_t* done = gen_im_b();							// b over the slow path

	gen_im_patch(check);
	cache_addd( TST_IMM(temp3, 3, 0) );						// tst temp3, #3: expand-up
	gen_im_jcc(fix, B_COND(DRC_CC_EQ));						// beq slow
	cache_addd( IM_ADDS_IMM(lin, off, size-1) );					// adds lr, a4, #(size-1)
	gen_im_jcc(fix, B_COND(DRC_CC_CS));						// bcs slow
	gen_im_ld(temp2, &Segs.limit[ss], 4);						// ldr temp2, [Segs.limit+ss]
	cache_addd( IM_CMP_REG(lin, temp2) );						// cmp lr, temp2
	gen_im_jcc(fix, B_COND(DRC_CC_HI));						// bhi slow
	gen_im_ld(temp2, &Segs.phys[ss], 4);						// ldr temp2, [Segs.phys+ss]
	cache_addd( ADD_REG_LSL_IMM(lin, off, temp2, 0) );				// add lr, a4, temp2: linear
	gen_im_b_to(access);								// b access
	gen_im_fill_all(fix);
	return done;
}


/* Inline condition for Jcc and LOOPE/LOOPNE (cc is the x86 condition code, BR_* order) when
 * lflags.type is ftype, the type of the block's last flag-setting instruction: the operation
 * is redone on the host from the lazy flag operands and FC_RETOP gets the result.
 * Any other type at run time goes to the slow path, the C getter call that follows.
 * Byte and word operations run in the top bits of a register (operands shifted left by 24 or
 * 16), so N, Z, C and V are those of the narrow operation. The host carry after a subtraction
 * is the inverse of x86's CF, so the condition mapping depends on the operation.
 * (As the ARMv8 backend's, see risc_armv8le.h.) Uses temp1-temp3 and lr. */
#define DRC_INLINE_CONDITIONS

#define IM_ALU_S(op, rd, rn, rm) (0xe0100000u + ((uint32_t)(op) << 21) + ((rd) << 12) + ((rn) << 16) + (rm))	// <op>s rd, rn, rm
#define IM_OP_SUB 2u
#define IM_OP_ADD 4u
#define IM_OP_ADC 5u
#define IM_OP_SBC 6u
#define IM_RSBS_IMM0(rd, rn) (0xe2700000u + ((rd) << 12) + ((rn) << 16))		// rsbs rd, rn, #0
#define IM_MOVCC_IMM(cond, rd, imm) (0x03a00000u + ((uint32_t)(cond) << 28) + ((rd) << 12) + (imm))	// mov<cond> rd, #imm
#define IM_EOR_LSR(rd, rn, rm, sh) (0xe0200020u + ((rd) << 12) + ((rn) << 16) + (rm) + ((sh) << 7))	// eor rd, rn, rm, lsr #sh

enum DrcFlagKind { DRC_FK_ADD, DRC_FK_ADC, DRC_FK_SUB, DRC_FK_SBB, DRC_FK_LOGIC, DRC_FK_INC, DRC_FK_DEC, DRC_FK_NEG, DRC_FK_SHIFT };

// the kind and size (0 byte, 1 word, 2 dword) of a lazy flags type; false for others
static bool gen_flag_kind(Bitu ftype,DrcFlagKind& kind,Bitu& size) {
	if (ftype>=t_ADDb && ftype<=t_ADDd) { kind=DRC_FK_ADD; size=ftype-t_ADDb; }
	else if (ftype>=t_ADCb && ftype<=t_ADCd) { kind=DRC_FK_ADC; size=ftype-t_ADCb; }
	else if (ftype>=t_SUBb && ftype<=t_SUBd) { kind=DRC_FK_SUB; size=ftype-t_SUBb; }
	else if (ftype>=t_SBBb && ftype<=t_SBBd) { kind=DRC_FK_SBB; size=ftype-t_SBBb; }
	else if (ftype>=t_CMPb && ftype<=t_CMPd) { kind=DRC_FK_SUB; size=ftype-t_CMPb; }
	else if (ftype>=t_ORb && ftype<=t_ORd) { kind=DRC_FK_LOGIC; size=ftype-t_ORb; }
	else if (ftype>=t_ANDb && ftype<=t_ANDd) { kind=DRC_FK_LOGIC; size=ftype-t_ANDb; }
	else if (ftype>=t_XORb && ftype<=t_XORd) { kind=DRC_FK_LOGIC; size=ftype-t_XORb; }
	else if (ftype>=t_TESTb && ftype<=t_TESTd) { kind=DRC_FK_LOGIC; size=ftype-t_TESTb; }
	else if (ftype>=t_INCb && ftype<=t_INCd) { kind=DRC_FK_INC; size=ftype-t_INCb; }
	else if (ftype>=t_DECb && ftype<=t_DECd) { kind=DRC_FK_DEC; size=ftype-t_DECb; }
	else if (ftype>=t_NEGb && ftype<=t_NEGd) { kind=DRC_FK_NEG; size=ftype-t_NEGb; }
	else if (ftype>=t_SHLb && ftype<=t_SHLd) { kind=DRC_FK_SHIFT; size=ftype-t_SHLb; }
	else if (ftype>=t_SHRb && ftype<=t_SHRd) { kind=DRC_FK_SHIFT; size=ftype-t_SHRb; }
	else if (ftype>=t_SARb && ftype<=t_SARd) { kind=DRC_FK_SHIFT; size=ftype-t_SARb; }
	else return false;
	return size<=2;
}

// whether condition cc can be had inline after an operation of this kind and size
static bool gen_flag_cc_ok(DrcFlagKind kind,Bitu size,unsigned int cc) {
	const bool cf_cond=(cc==2 || cc==3 || cc==6 || cc==7);		// B, NB, BE, NBE
	const bool of_cond=(cc==0 || cc==1 || cc>=12);			// O, NO, L, NL, LE, NLE
	// the carry-in of ADC/SBB at the bit position of a narrow operation: dword only
	if ((kind==DRC_FK_ADC || kind==DRC_FK_SBB) && size!=2) return false;
	// INC/DEC keep CF; shifts: CF and OF only defined for a count of 1
	if ((kind==DRC_FK_INC || kind==DRC_FK_DEC) && cf_cond) return false;
	if (kind==DRC_FK_SHIFT && (cf_cond || of_cond)) return false;
	return true;
}

// host C is x86's CF after these (the inverse after a subtraction)
static bool gen_flag_add_sense(DrcFlagKind kind) {
	return kind==DRC_FK_ADD || kind==DRC_FK_ADC || kind==DRC_FK_INC;
}

/* Redo the operation of the lazy flags on the host: NZCV as x86's flags, the result in temp3,
 * both in the top bits for byte and word (shift 24 or 16). Uses temp1-temp3 and lr. */
static void gen_flags_redo(DrcFlagKind kind,unsigned int shift) {
	switch (kind) {
	case DRC_FK_ADD: case DRC_FK_ADC: case DRC_FK_SUB: case DRC_FK_SBB:
		gen_im_ld(temp2, &lflags.var2, 4);
		gen_im_ld(temp3, &lflags.var1, 4);
		if (shift) {
			cache_addd( MOV_REG_LSL_IMM(temp3, temp3, shift) );	// mov temp3, temp3, lsl #shift
			cache_addd( MOV_REG_LSL_IMM(temp2, temp2, shift) );	// mov temp2, temp2, lsl #shift
		}
		if (kind==DRC_FK_ADC || kind==DRC_FK_SBB) {
			gen_im_ld(HOST_lr, &lflags.oldcf, 1);			// ldrb lr, [oldcf] (0 or 1)
			if (kind==DRC_FK_ADC) cache_addd( CMP_IMM(HOST_lr, 1, 0) );	// cmp lr, #1: C = oldcf
			else cache_addd( IM_RSBS_IMM0(HOST_lr, HOST_lr) );	// rsbs lr, lr, #0: C = !oldcf
		}
		if (kind==DRC_FK_ADD) cache_addd( IM_ALU_S(IM_OP_ADD, temp3, temp3, temp2) );
		else if (kind==DRC_FK_ADC) cache_addd( IM_ALU_S(IM_OP_ADC, temp3, temp3, temp2) );
		else if (kind==DRC_FK_SUB) cache_addd( IM_ALU_S(IM_OP_SUB, temp3, temp3, temp2) );
		else cache_addd( IM_ALU_S(IM_OP_SBC, temp3, temp3, temp2) );
		break;
	case DRC_FK_LOGIC: case DRC_FK_SHIFT:
		gen_im_ld(temp3, &lflags.res, 4);
		if (shift) cache_addd( MOV_REG_LSL_IMM(temp3, temp3, shift) );
		cache_addd( CMP_IMM(temp3, 0, 0) );				// cmp temp3, #0: N, Z; C=1 (no borrow), V=0
		break;
	case DRC_FK_NEG:
		gen_im_ld(temp3, &lflags.var1, 4);
		if (shift) cache_addd( MOV_REG_LSL_IMM(temp3, temp3, shift) );
		cache_addd( IM_RSBS_IMM0(temp3, temp3) );			// rsbs temp3, temp3, #0
		break;
	case DRC_FK_INC: case DRC_FK_DEC:
		gen_im_ld(temp3, &lflags.var1, 4);
		if (shift) cache_addd( MOV_REG_LSL_IMM(temp3, temp3, shift) );
		// 1 at the bit position of the operation: 1 << shift is an ARM immediate (rotate by 32-shift)
		if (kind==DRC_FK_INC) cache_addd( IM_ADDS_IMM(temp3, temp3, 1) + (((32u-shift) & 31u) << 7) );
		else cache_addd( IM_SUBS_IMM(temp3, temp3, 1) + (((32u-shift) & 31u) << 7) );
		break;
	}
}

// the host condition for x86 condition cc, or -1 for the ones that need more (P, NP; BE and NBE
// with the host carry as CF)
static int gen_x86cc_to_host(unsigned int cc,bool add_sense) {
	static const int8_t sub_map[16]={
		DRC_CC_VS, DRC_CC_VC, DRC_CC_CC, DRC_CC_CS, DRC_CC_EQ, DRC_CC_NE, DRC_CC_LS, DRC_CC_HI,
		DRC_CC_MI, DRC_CC_PL, -1, -1, DRC_CC_LT, DRC_CC_GE, DRC_CC_LE, DRC_CC_GT };
	cc&=15;
	if (add_sense) {
		if (cc==2) return DRC_CC_CS;
		if (cc==3) return DRC_CC_CC;
		if (cc==6 || cc==7) return -1;
	}
	return sub_map[cc];
}

// reg = 1 if the host condition holds, else 0 (the flags stay)
static void gen_cset(HostReg reg,unsigned int cond) {
	cache_addd( IM_MOVCC_IMM(cond, reg, 1) );				// mov<cond> reg, #1
	cache_addd( IM_MOVCC_IMM(cond ^ 1u, reg, 0) );				// mov<!cond> reg, #0
}

// FC_RETOP = x86 condition cc (0/1) from the host flags and result of gen_flags_redo
static void gen_cset_x86cc(unsigned int cc,bool add_sense,unsigned int shift) {
	const int c=gen_x86cc_to_host(cc,add_sense);
	if (c>=0) {
		gen_cset(FC_RETOP, (unsigned int)c);
	} else if (cc==10 || cc==11) {						// P, NP: parity of the low result byte
		if (shift) cache_addd( MOV_REG_LSR_IMM(HOST_lr, temp3, shift) );	// mov lr, temp3, lsr #shift
		else cache_addd( MOV_REG_LSL_IMM(HOST_lr, temp3, 0) );		// mov lr, temp3 (lsr #0 would be lsr #32)
		cache_addd( IM_EOR_LSR(HOST_lr, HOST_lr, HOST_lr, 4) );		// eor lr, lr, lr, lsr #4
		cache_addd( IM_EOR_LSR(HOST_lr, HOST_lr, HOST_lr, 2) );		// eor lr, lr, lr, lsr #2
		cache_addd( IM_EOR_LSR(HOST_lr, HOST_lr, HOST_lr, 1) );		// eor lr, lr, lr, lsr #1
		cache_addd( TST_IMM(HOST_lr, 1, 0) );				// tst lr, #1: odd number of bits set
		gen_cset(FC_RETOP, cc==10 ? DRC_CC_EQ : DRC_CC_NE);		// PF=1 for an even number
	} else if (cc==6) {							// BE, host carry as CF
		cache_addd( IM_MOVCC_IMM(DRC_CC_AL, FC_RETOP, 0) );		// mov a1, #0
		cache_addd( IM_MOVCC_IMM(DRC_CC_EQ, FC_RETOP, 1) );		// moveq a1, #1: ZF
		cache_addd( IM_MOVCC_IMM(DRC_CC_CS, FC_RETOP, 1) );		// movcs a1, #1: or CF
	} else {								// NBE, host carry as CF
		cache_addd( IM_MOVCC_IMM(DRC_CC_AL, FC_RETOP, 1) );		// mov a1, #1
		cache_addd( IM_MOVCC_IMM(DRC_CC_EQ, FC_RETOP, 0) );		// moveq a1, #0: !ZF
		cache_addd( IM_MOVCC_IMM(DRC_CC_CS, FC_RETOP, 0) );		// movcs a1, #0: and !CF
	}
}

static uint8_t* gen_branchflag_inline(unsigned int cc,Bitu ftype) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size) || ftype>255) return nullptr;
	if (!gen_flag_cc_ok(kind,size,cc)) return nullptr;
	const unsigned int shift=(size==0) ? 24 : (size==1 ? 16 : 0);	// the operation in the top bits

	DrcInlineMemFix fix;
	gen_im_ld(temp1, &lflags.type, 4);					// ldr temp1, [lflags.type]
	cache_addd( CMP_IMM(temp1, ftype, 0) );					// cmp temp1, #ftype
	gen_im_jcc(fix, B_COND(DRC_CC_NE));					// bne slow
	gen_flags_redo(kind,shift);
	gen_cset_x86cc(cc,gen_flag_add_sense(kind),shift);

	uint8_t* done = gen_im_b();						// b over the slow path
	gen_im_fill_all(fix);
	return done;
}


/* ADD/SUB/CMP/AND/OR/XOR/TEST on dwords whose flags the next instruction (a Jcc) reads: the
 * lazy flags are set in the generated code instead of the dynrec_*_dword helper call, the same
 * stores (var1, var2, res, type). Operands in FC_OP1/FC_OP2, result in FC_RETOP. The flags
 * optimization never rewrites this code: it is not queued with a position (dyn_queue_ftype). */
#define DRC_INLINE_LAZYFLAGS
static_assert(sizeof(lflags.type)==4,"gen_lazyflags_dword: lflags.type");

static void gen_lazyflags_dword(Bitu ftype) {
	gen_im_st(FC_OP1, &lflags.var1, 4);					// str a1, [var1]
	gen_im_st(FC_OP2, &lflags.var2, 4);					// str a2, [var2]
	switch (ftype) {
		case t_ADDd: cache_addd( ADD_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_SUBd: case t_CMPd: cache_addd( SUB_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_ANDd: case t_TESTd: cache_addd( AND_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_ORd: cache_addd( ORR_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_XORd: cache_addd( EOR_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		default: E_Exit("gen_lazyflags_dword: type %d",(int)ftype);
	}
	gen_im_st(FC_RETOP, &lflags.res, 4);					// str a1, [res]
	gen_mov_dword_to_reg_imm(HOST_lr, (uint32_t)ftype);
	gen_im_st(HOST_lr, &lflags.type, 4);					// str lr, [type]
}

/* INC (inc) or DEC of the dword in FC_OP1 into FC_RETOP whose flags the next instruction (a Jcc)
 * reads, done in the generated code instead of dynrec_inc_dword/dynrec_dec_dword: those keep CF by
 * LoadCF, get_CF of the lazy flags before. prev is the type of the block's last flag-setting
 * instruction; when lflags.type is that at run time, CF comes from redoing it on the host
 * (gen_flags_redo), or stays in reg_flags (t_UNKNOWN, INC, DEC). Any other type goes to the slow
 * path, the helper call that follows. Returns the branch over it, or nullptr when there is no
 * inline form for prev. Uses temp1-temp3 and lr. */
#define DRC_INLINE_INCDEC

static uint8_t* gen_incdec_dword_inline(bool inc,Bitu prev) {
	DrcFlagKind kind=DRC_FK_ADD;
	Bitu size=2;
	bool need_cf=true;
	if (prev==t_UNKNOWN || (prev>=t_INCb && prev<=t_DECd)) need_cf=false;
	else if (!gen_flag_kind(prev,kind,size) || !gen_flag_cc_ok(kind,size,2)) return nullptr;
	if (prev>255) return nullptr;
	DrcInlineMemFix fix;
	gen_im_ld(temp1, &lflags.type, 4);					// ldr temp1, [lflags.type]
	cache_addd( CMP_IMM(temp1, prev, 0) );					// cmp temp1, #prev
	gen_im_jcc(fix, B_COND(DRC_CC_NE));					// bne slow
	if (need_cf) {
		gen_flags_redo(kind,size==0 ? 24u : (size==1 ? 16u : 0u));
		gen_im_ld(temp2, &reg_flags, 4);				// ldr temp2, [reg_flags] (keeps the host flags)
		const unsigned int cf=gen_flag_add_sense(kind) ? DRC_CC_CS : DRC_CC_CC;
		cache_addd( 0x03800001u + ((uint32_t)cf << 28) + (temp2 << 12) + (temp2 << 16) );		// orr<cf> temp2, temp2, #1
		cache_addd( 0x03c00001u + ((uint32_t)(cf ^ 1u) << 28) + (temp2 << 12) + (temp2 << 16) );	// bic<!cf> temp2, temp2, #1
		gen_im_st(temp2, &reg_flags, 4);				// str temp2, [reg_flags]
	}
	gen_im_st(FC_OP1, &lflags.var1, 4);					// str a1, [var1]
	if (inc) cache_addd( ADD_IMM(FC_RETOP, FC_OP1, 1, 0) );			// add a1, a1, #1
	else cache_addd( SUB_IMM(FC_RETOP, FC_OP1, 1, 0) );			// sub a1, a1, #1
	gen_im_st(FC_RETOP, &lflags.res, 4);					// str a1, [res]
	gen_mov_dword_to_reg_imm(HOST_lr, (uint32_t)(inc ? t_INCd : t_DECd));
	gen_im_st(HOST_lr, &lflags.type, 4);					// str lr, [type]
	uint8_t* done = gen_im_b();						// b over the slow path
	gen_im_fill_all(fix);
	return done;
}

/* The Jcc (cc in BR_* order, the x86 condition code) right after gen_lazyflags_dword: lflags.type
 * is ftype for sure, so the op is redone on the host from the stored lazy flags and the branch is
 * taken on the host flags (the code in between changed them). Returns the position of the taken
 * branch, for gen_fill_branch, as gen_create_branch_on_nonzero. */
static DRC_PTR_SIZE_IM gen_lazyflags_jcc(unsigned int cc,Bitu ftype) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size) || size!=2) E_Exit("gen_lazyflags_jcc: type %d",(int)ftype);
	gen_flags_redo(kind,0);
	const int c=gen_x86cc_to_host(cc,gen_flag_add_sense(kind));
	if (c>=0) {
		cache_addd( B_COND((unsigned int)c) );				// b<cond> taken
	} else {
		gen_cset_x86cc(cc,gen_flag_add_sense(kind),0);
		cache_addd( CMP_IMM(FC_RETOP, 0, 0) );				// cmp a1, #0
		cache_addd( B_COND(DRC_CC_NE) );				// bne taken
	}
	return (DRC_PTR_SIZE_IM)cache.pos-4;
}


/* Block exits whose target is only known at run time (near RET, JMP/CALL Ev, far transfers, INT,
 * mode changes; dyn_return(BR_Normal)) jump to a shared stub instead of returning to the run loop.
 * The stub looks the linear CS:EIP up in drc_dispatch, which the run loop fills, and jumps to the
 * code of the entry when the TLB read handler of its page is still the code page the block was
 * found in. (As the ARMv8 backend's, see risc_armv8le.h.) */
#define DRC_DISPATCH
#define DRC_DISPATCH_FORGET
#define DRC_DISPATCH_SIZE 2048u
static struct DrcDispatchEntry {
	uint32_t lin;
	void * handler;			// the block's code page; never a TLB read handler when free
	uint8_t * xstart;		// the block's code, executable address
	CacheBlockDynRec * block;
} drc_dispatch[DRC_DISPATCH_SIZE];
static_assert(sizeof(DrcDispatchEntry)==16,"the stub indexes drc_dispatch with lsl #4");
static uint8_t * drc_dispatch_stub = nullptr;	/* executable address */
static void * const drc_dispatch_free = (void*)(uintptr_t)1;

static INLINE void gen_dispatch_note(uint32_t lin,CacheBlockDynRec * block) {
	const uint32_t idx = (lin ^ (lin >> 11u)) & (DRC_DISPATCH_SIZE - 1u);
	DrcDispatchEntry &e = drc_dispatch[idx];
	/* A block is in one entry at most, the one gen_dispatch_forget drops: a page mapped at
	 * several linear addresses (a shared library in two processes) gets its blocks noted under
	 * each, and an entry left behind would name the block after it is cleared. */
	if (block->dispatch_slot && block->dispatch_slot != idx + 1u) {
		DrcDispatchEntry &old = drc_dispatch[block->dispatch_slot - 1u];
		if (old.block == block) {
			old.handler = drc_dispatch_free;
			old.block = nullptr;
		}
	}
	e.lin = lin;
	e.handler = block->page.handler;
	e.xstart = block->cache.xstart;
	e.block = block;
	block->dispatch_slot = idx + 1u;
}

static void gen_dispatch_forget(CacheBlockDynRec * block) {
	if (!block->dispatch_slot) return;
	DrcDispatchEntry &e = drc_dispatch[block->dispatch_slot - 1u];
	if (e.block == block) {
		e.handler = drc_dispatch_free;
		e.block = nullptr;
	}
	block->dispatch_slot = 0;
}

/* the lookup at cache.pos (the link block page): jumps to the block on a hit and falls
 * through on a miss, where the caller emits the BR_Normal return */
static void gen_dispatch_init(void) {
	DrcInlineMemFix fix;
	for (Bitu i=0;i<DRC_DISPATCH_SIZE;i++) {
		drc_dispatch[i].lin = 0;
		drc_dispatch[i].handler = drc_dispatch_free;
		drc_dispatch[i].xstart = nullptr;
		drc_dispatch[i].block = nullptr;
	}
	drc_dispatch_stub=(uint8_t*)cache_rwtox(cache.pos);

	gen_im_ld(temp1, &Segs.phys[cs], 4);					// ldr temp1, [cs base]
	gen_im_ld(temp2, &reg_eip, 4);						// ldr temp2, [eip]
	cache_addd( ADD_REG_LSL_IMM(temp1, temp1, temp2, 0) );			// add temp1, temp1, temp2: linear CS:EIP
	cache_addd( IM_EOR_LSR(temp2, temp1, temp1, 11) );			// eor temp2, temp1, temp1, lsr #11
	cache_addd( MOV_REG_LSL_IMM(temp2, temp2, 21) );			// mov temp2, temp2, lsl #21
	cache_addd( MOV_REG_LSR_IMM(temp2, temp2, 21) );			// mov temp2, temp2, lsr #21: & (DRC_DISPATCH_SIZE-1)
	gen_mov_dword_to_reg_imm(temp3, (uint32_t)&drc_dispatch[0]);		// temp3 = drc_dispatch
	cache_addd( ADD_REG_LSL_IMM(temp3, temp3, temp2, 4) );			// add temp3, temp3, temp2, lsl #4: the entry
	cache_addd( MOV_REG_LSR_IMM(HOST_a3, temp1, 12) );			// mov a3, temp1, lsr #12: the page
	cache_addd( ADD_IMM(HOST_a4, DRC_TLB_READ, 2, 10) );			// add a4, r9, #0x800000: the read handlers
	cache_addd( LDR_REG_LSL_IMM(HOST_a4, HOST_a4, HOST_a3, 2) );		// ldr a4, [a4, a3, lsl #2]
	cache_addd( LDR_IMM(HOST_a3, temp3, 0) );				// ldr a3, [temp3]: entry.lin
	cache_addd( IM_CMP_REG(HOST_a3, temp1) );				// cmp a3, temp1
	gen_im_jcc(fix, B_COND(DRC_CC_NE));					// bne miss
	cache_addd( LDR_IMM(HOST_a3, temp3, 4) );				// ldr a3, [temp3, #4]: entry.handler
	cache_addd( IM_CMP_REG(HOST_a4, HOST_a3) );				// cmp a4, a3
	gen_im_jcc(fix, B_COND(DRC_CC_NE));					// bne miss
	cache_addd( LDR_IMM(HOST_pc, temp3, 8) );				// ldr pc, [temp3, #8]: entry.xstart
	gen_im_fill_all(fix);
}

/* b to the dispatch stub (between executable addresses of the code cache) */
static void gen_dispatch_jmp(void) {
	const int32_t diff = (int32_t)(drc_dispatch_stub - ((uint8_t*)cache_rwtox(cache.pos) + 8));
	cache_addd( B_COND(DRC_CC_AL) | (((uint32_t)diff >> 2) & 0x00ffffffu) );	// b drc_dispatch_stub
}


/* Linked block exits branch directly: each exit starts with a slot (dyn_jmp_link) that is a nop
 * while the exit is not linked, so the indirect jump through link[].to that follows runs, and a
 * "b" to the linked block once it is (gen_link_patch, called by LinkTo and when a link is
 * undone). Not done when the code cache is switched with mprotect (no writable alias), where
 * the slot stays a nop. */
#define DRC_LINK_PATCH

static void gen_link_site(void) {
	cache_addd( NOP );
}

static void gen_link_patch(CacheBlockDynRec * from,Bitu index) {
	uint8_t * site=from->link[index].site;
	if (site==nullptr || dyncore_method==DYNCOREM_MPROTECT_RW_RX) return;
	uint32_t ins=NOP;
	const CacheBlockDynRec * to=from->link[index].to;
	if (to!=&link_blocks[index]) {
		const int32_t diff=(int32_t)(to->cache.xstart-((uint8_t*)cache_rwtox(site)+8));
		if ((diff >= -(1 << 25)) && (diff < (1 << 25))) ins=B_COND(DRC_CC_AL) | (((uint32_t)diff >> 2) & 0x00ffffffu);
	}
	if (*(uint32_t*)site==ins) return;
	*(uint32_t*)site=ins;
#if defined(C_AAR)
	cache_block_closing(site,4);
#else
	uint8_t * xsite=(uint8_t*)cache_rwtox(site);
	__builtin___clear_cache((char*)xsite,(char*)(xsite+4));
#endif
}


/* The checks around each x87 instruction (dyn_fpu_pre_instruction, dyn_fpu_post_instruction)
 * test the state inline and only call C when it has something to do (decoder.h). */
#define DRC_INLINE_FPU_CHECKS
static_assert(FPUStatusWord::exceptionMask==0x3f,"gen_fpu_no_unmasked_exception: tst #0x3f");
static_assert((CR0_FPUEMULATION|CR0_TASKSWITCH)==0xc,"gen_fpu_no_coprocessor_exception: tst #0xc");

// no unmasked exception pending ((sw & ~cw & 3Fh) == 0): a beq to fill with gen_im_fill
static uint8_t* gen_fpu_no_unmasked_exception(void) {
	gen_im_ld(temp2, &fpu.cw.reg, 2);					// ldrh temp2, [fpu.cw]
	gen_im_ld(temp3, &fpu.sw.reg, 2);					// ldrh temp3, [fpu.sw]
	cache_addd( BIC_REG_LSL_IMM(temp2, temp3, temp2, 0) );			// bic temp2, temp3, temp2
	cache_addd( TST_IMM(temp2, 0x3f, 0) );					// tst temp2, #0x3f
	uint8_t* pos=cache.pos;
	cache_addd( B_COND(DRC_CC_EQ) );					// beq over the call
	return pos;
}

// CR0.EM and CR0.TS clear: a beq to fill with gen_im_fill
static uint8_t* gen_fpu_no_coprocessor_exception(void) {
	gen_im_ld(temp2, &cpu.cr0, 4);						// ldr temp2, [cpu.cr0]
	cache_addd( TST_IMM(temp2, 0xc, 0) );					// tst temp2, #0xc
	uint8_t* pos=cache.pos;
	cache_addd( B_COND(DRC_CC_EQ) );					// beq over the call
	return pos;
}


/* ADD/SUB/CMP/AND/OR/XOR/TEST on dwords whose flags may be needed later: the lazy flags are set
 * in the generated code where the dynrec_*_dword call would be (operands in FC_OP1/FC_OP2,
 * result in FC_RETOP, the same stores as the helper). When the flags turn out not to be needed
 * the flags optimization rewrites the sequence through gen_fill_function_ptr, which knows it by
 * its first instruction (gen_lazycall_site_len). lflags is addressed from FC_REGS_ADDR, or
 * through temp2 when it is too far from cpu_regs. */
#define DRC_INLINE_LAZYCALL

// lflags within reach of a load/store from FC_REGS_ADDR: the offset, else -1
static int32_t gen_lflags_near(void) {
	const intptr_t off=(intptr_t)((uintptr_t)&lflags-(uintptr_t)&cpu_regs);
	return (off>=0 && off+(intptr_t)sizeof(lflags)<4096) ? (int32_t)off : -1;
}

// the first instruction of the sequence when lflags is near
static uint32_t gen_lazycall_first_near(void) {
	return STR_IMM(FC_OP1, FC_REGS_ADDR, (uint32_t)gen_lflags_near() + offsetof(LazyFlags,var1));
}

// instructions of the inline lazy flags sequence at pos, 0 when pos is not one
static uint32_t gen_lazycall_site_len(const uint8_t * pos) {
	const uint32_t first=*(const uint32_t*)pos;
	if (gen_lflags_near()>=0) return (first==gen_lazycall_first_near()) ? 6u : 0u;
	// far: movw temp2, #lo(&lflags); a call starts with movw temp1
	return (first==MOVW(temp2, ((uint32_t)&lflags) & 0xffff)) ? 8u : 0u;
}

static void gen_lazyflags_call_dword(Bitu ftype) {
	HostReg base=FC_REGS_ADDR;
	uint32_t off;
	const int32_t near=gen_lflags_near();
	if (near>=0) {
		off=(uint32_t)near;
	} else {
		cache_addd( MOVW(temp2, ((uint32_t)&lflags) & 0xffff) );	// movw temp2, #lo(&lflags)
		cache_addd( MOVT(temp2, ((uint32_t)&lflags) >> 16) );		// movt temp2, #hi(&lflags)
		base=temp2;
		off=0;
	}
	HostReg res=FC_RETOP;
	cache_addd( STR_IMM(FC_OP1, base, off + offsetof(LazyFlags,var1)) );	// str a1, [lflags.var1]
	cache_addd( STR_IMM(FC_OP2, base, off + offsetof(LazyFlags,var2)) );	// str a2, [lflags.var2]
	switch (ftype) {
		case t_ADDd: cache_addd( ADD_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_SUBd: cache_addd( SUB_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_ANDd: cache_addd( AND_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_ORd: cache_addd( ORR_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		case t_XORd: cache_addd( EOR_REG_LSL_IMM(FC_RETOP, FC_OP1, FC_OP2, 0) ); break;
		// CMP and TEST give no result: FC_RETOP stays (as after the call, which nothing reads)
		case t_CMPd: res=temp1; cache_addd( SUB_REG_LSL_IMM(temp1, FC_OP1, FC_OP2, 0) ); break;
		case t_TESTd: res=temp1; cache_addd( AND_REG_LSL_IMM(temp1, FC_OP1, FC_OP2, 0) ); break;
		default: E_Exit("gen_lazyflags_call_dword: type %d",(int)ftype);
	}
	cache_addd( STR_IMM(res, base, off + offsetof(LazyFlags,res)) );	// str res, [lflags.res]
	cache_addd( MOV_IMM(temp1, (uint32_t)ftype, 0) );			// mov temp1, #type
	cache_addd( STR_IMM(temp1, base, off + offsetof(LazyFlags,type)) );	// str temp1, [lflags.type]
}

/* Lazy flags set in the generated code, with the operation done by the host's flag-setting
 * instruction (the operand in the top bits for bytes and words, so NZCV are those of the narrow
 * operation): ADD, SUB, CMP, AND, OR, XOR, TEST, INC and DEC of all sizes, SHL, SHR and SAR by a
 * constant, ADC and SBB of dwords. The stores to lflags are those of the dynrec_* helpers.
 *
 * While nothing emitted since changes the host's flags (gen_hostflags_live), a Jcc, a SETcc or an
 * instruction that needs CF takes them from there. Failing that, the type in lflags is known at
 * translation time (drc_known_type, decoder_basic.h) and the operation is redone without a check.
 *
 * What the flags optimization leaves of a sequence when its flags are not needed is described in
 * drc_flags_seq, which the caller puts into the queued entry. Only used when lflags is within
 * reach of FC_REGS_ADDR (gen_hostflags_ok). */
#define DRC_INLINE_HOSTFLAGS

#define IM_S_BIT 0x00100000u
#define IM_ADC_REG(rd, rn, rm) (0xe0a00000u + ((rd) << 12) + ((rn) << 16) + (rm))	// adc rd, rn, rm
#define IM_SBC_REG(rd, rn, rm) (0xe0c00000u + ((rd) << 12) + ((rn) << 16) + (rm))	// sbc rd, rn, rm

struct DrcFlagsSeq {
	uint32_t alone[2];		// the operation without flags
	uint32_t keep;			// the operation when only the host's flags are needed, 0 for none
	uint8_t n;			// instructions in alone
	uint8_t at;			// where the operation without flags goes, in instructions
	uint8_t len;			// instructions in the sequence, 0: not a sequence but a call
};
static DrcFlagsSeq drc_flags_seq;

static const uint8_t * drc_hf_pos=nullptr;	// the end of the last sequence
static Bitu drc_hf_type=0;			// its lazy flags type

static bool gen_hostflags_ok(void) {
	return gen_lflags_near()>=0;
}

static void gen_hostflags_forget(void) {
	drc_hf_pos=nullptr;
}

// cut the sequence at pos down to the operation (setting the host's flags with keep_s)
static void gen_fill_flags_seq(uint8_t * pos,const DrcFlagsSeq& seq,bool keep_s) {
	uint32_t * const w=(uint32_t*)pos;
	unsigned int i=seq.at;
	if (keep_s) w[i++]=seq.keep;
	else for (unsigned int n=0;n<seq.n;n++) w[i++]=seq.alone[n];
	const unsigned int left=seq.len-i;
	if (left==1) w[i]=NOP;
	else if (left>1) w[i]=B_COND(DRC_CC_AL) | (left-2);			// b to the end
}

// ins leaves the host's flags alone and goes on to the next instruction (only what this backend
// emits between two operations is known here, anything else gives false)
static bool gen_hostflags_neutral(uint32_t ins) {
	if ((ins>>28)!=DRC_CC_AL) return false;
	const uint32_t rd=(ins>>12) & 15u;
	switch ((ins>>25) & 7u) {
	case 0:
		if ((ins & 0x90u)==0x90u) return (ins & 0x60u)!=0 && rd!=15;	// ldrh, strh and the like; not multiplies
		/* fall through */
	case 1:
		if ((ins & 0x0fb00000u)==0x03000000u) return rd!=15;		// movw, movt
		if ((ins & 0x01900000u)==0x01000000u) return false;		// other instructions in the place of tst..cmn
		return (ins & IM_S_BIT)==0 && rd!=15;				// data processing without s
	case 2:
		return rd!=15;							// ldr, str, ldrb, strb [rn, #imm]
	case 3:
		if (ins & 0x10u) return (ins & 0x0f800070u)==0x06800070u && rd!=15;	// sxtb, sxth, uxtb, uxth
		return rd!=15;							// ldr, str, ldrb, strb [rn, rm]
	default:
		return false;
	}
}

// the host's flags at cache.pos are those of the last sequence
static bool gen_hostflags_live(void) {
	if (drc_hf_pos==nullptr || drc_hf_pos>cache.pos || cache.pos-drc_hf_pos>32*4) return false;
	for (const uint8_t * p=drc_hf_pos;p<cache.pos;p+=4) {
		if (!gen_hostflags_neutral(*(const uint32_t*)p)) return false;
	}
	return true;
}

// what the host's C is after the operation: 1 CF, 0 the inverse of CF, -1 neither
static int gen_hostflags_carry_sense(Bitu ftype) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size)) return -1;
	switch (kind) {
	case DRC_FK_ADD: case DRC_FK_ADC: case DRC_FK_SHIFT: return 1;	// a shift: the last bit shifted out
	case DRC_FK_SUB: case DRC_FK_SBB: return 0;
	default: return -1;
	}
}

static bool gen_hostflags_has_carry(void) {
	return gen_hostflags_live() && gen_hostflags_carry_sense(drc_hf_type)>=0;
}

// the host condition for x86 condition cc after a sequence of type ftype, or -1
static int gen_hostflags_cond(unsigned int cc,Bitu ftype) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size)) return -1;
	cc&=15;
	if (kind==DRC_FK_LOGIC) {						// N and Z only; CF and OF are clear
		static const int8_t logic_map[16]={
			-1, -1, -1, -1, DRC_CC_EQ, DRC_CC_NE, DRC_CC_EQ, DRC_CC_NE,
			DRC_CC_MI, DRC_CC_PL, -1, -1, DRC_CC_MI, DRC_CC_PL, -1, -1 };
		return logic_map[cc];
	}
	if (kind==DRC_FK_SHIFT) {						// N, Z and C
		if (cc==2 || cc==3) return gen_x86cc_to_host(cc,true);
	}
	if (!gen_flag_cc_ok(kind,size,cc)) return -1;
	return gen_x86cc_to_host(cc,gen_flag_add_sense(kind));
}

// str res, [lflags.res]; lflags.type = ftype; the end of every sequence
static void gen_hostflags_end(Bitu ftype) {
	const uint32_t off=(uint32_t)gen_lflags_near();
	cache_addd( MOV_IMM(temp1, (uint32_t)ftype, 0) );			// mov temp1, #type
	cache_addd( STR_IMM(temp1, FC_REGS_ADDR, off + offsetof(LazyFlags,type)) );	// str temp1, [lflags.type]
	drc_hf_pos=cache.pos;
	drc_hf_type=ftype;
}

static void gen_hostflags_seq(const uint8_t * start,const uint8_t * at,unsigned int n,uint32_t a0,uint32_t a1,uint32_t keep) {
	drc_flags_seq.alone[0]=a0;
	drc_flags_seq.alone[1]=a1;
	drc_flags_seq.keep=keep;
	drc_flags_seq.n=(uint8_t)n;
	drc_flags_seq.at=(uint8_t)((at-start)/4);
	drc_flags_seq.len=(uint8_t)((cache.pos-start)/4);
}

// ADD, SUB, CMP, AND, OR, XOR, TEST: FC_RETOP = FC_OP1 op FC_OP2 (CMP and TEST: no result)
static void gen_hostflags_dop(Bitu ftype) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size) || (kind!=DRC_FK_ADD && kind!=DRC_FK_SUB && kind!=DRC_FK_LOGIC))
		E_Exit("gen_hostflags_dop: type %d",(int)ftype);
	const uint32_t off=(uint32_t)gen_lflags_near();
	const uint8_t * const start=cache.pos;
	const uint32_t shift=(size==0) ? 24u : (size==1 ? 16u : 0u);
	const bool noresult=(ftype>=t_CMPb && ftype<=t_CMPd) || (ftype>=t_TESTb && ftype<=t_TESTd);
	const HostReg res=noresult ? temp1 : FC_RETOP;
	uint32_t op;
	if (kind==DRC_FK_ADD) op=ADD_REG_LSL_IMM(res, FC_OP1, FC_OP2, 0);
	else if (kind==DRC_FK_SUB) op=SUB_REG_LSL_IMM(res, FC_OP1, FC_OP2, 0);
	else if (ftype>=t_ORb && ftype<=t_ORd) op=ORR_REG_LSL_IMM(res, FC_OP1, FC_OP2, 0);
	else if (ftype>=t_XORb && ftype<=t_XORd) op=EOR_REG_LSL_IMM(res, FC_OP1, FC_OP2, 0);
	else op=AND_REG_LSL_IMM(res, FC_OP1, FC_OP2, 0);

	cache_addd( STR_IMM(FC_OP1, FC_REGS_ADDR, off + offsetof(LazyFlags,var1)) );	// str a1, [lflags.var1]
	cache_addd( STR_IMM(FC_OP2, FC_REGS_ADDR, off + offsetof(LazyFlags,var2)) );	// str a2, [lflags.var2]
	if (!shift) {
		cache_addd( op | IM_S_BIT );					// <op>s res, a1, a2
		cache_addd( STR_IMM(res, FC_REGS_ADDR, off + offsetof(LazyFlags,res)) );	// str res, [lflags.res]
	} else if (kind==DRC_FK_LOGIC) {
		cache_addd( op );						// <op> res, a1, a2
		cache_addd( STR_IMM(res, FC_REGS_ADDR, off + offsetof(LazyFlags,res)) );	// str res, [lflags.res]
		cache_addd( MOVS_REG_LSL_IMM(temp1, res, shift) );		// movs temp1, res, lsl #shift
	} else {
		cache_addd( MOV_REG_LSL_IMM(temp1, FC_OP1, shift) );		// mov temp1, a1, lsl #shift
		if (kind==DRC_FK_ADD) cache_addd( ADD_REG_LSL_IMM(temp1, temp1, FC_OP2, shift) | IM_S_BIT );	// adds temp1, temp1, a2, lsl #shift
		else cache_addd( SUB_REG_LSL_IMM(temp1, temp1, FC_OP2, shift) | IM_S_BIT );	// subs temp1, temp1, a2, lsl #shift
		cache_addd( MOV_REG_LSR_IMM(res, temp1, shift) );		// mov res, temp1, lsr #shift
		cache_addd( STR_IMM(res, FC_REGS_ADDR, off + offsetof(LazyFlags,res)) );	// str res, [lflags.res]
	}
	gen_hostflags_end(ftype);
	gen_hostflags_seq(start,start,noresult ? 0u : 1u,op,0,(shift || kind==DRC_FK_LOGIC) ? 0u : (op | IM_S_BIT));
}

// SHL, SHR, SAR by a constant below the operand size: FC_RETOP = FC_OP1 shifted (the count is not
// needed in FC_OP2). x86's CF is the last bit shifted out, as the host's C.
static bool gen_hostflags_shift_ok(Bitu ftype,Bitu count) {
	DrcFlagKind kind;
	Bitu size;
	return gen_hostflags_ok() && gen_flag_kind(ftype,kind,size) && kind==DRC_FK_SHIFT && count>=1 && count<(8u<<size);
}

static void gen_hostflags_shift(Bitu ftype,Bitu count) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size)) E_Exit("gen_hostflags_shift: type %d",(int)ftype);
	const uint32_t off=(uint32_t)gen_lflags_near();
	const uint8_t * const start=cache.pos;
	const uint32_t shift=(size==0) ? 24u : (size==1 ? 16u : 0u);
	const bool left=(ftype>=t_SHLb && ftype<=t_SHLd);
	const bool arith=(ftype>=t_SARb && ftype<=t_SARd);

	cache_addd( STR_IMM(FC_OP1, FC_REGS_ADDR, off + offsetof(LazyFlags,var1)) );	// str a1, [lflags.var1]
	cache_addd( MOV_IMM(temp1, (uint32_t)count, 0) );			// mov temp1, #count
	cache_addd( STRB_IMM(temp1, FC_REGS_ADDR, off + offsetof(LazyFlags,var2)) );	// strb temp1, [lflags.var2]
	const uint32_t op=left ? MOV_REG_LSL_IMM(FC_RETOP, FC_OP1, (uint32_t)count)
		: (arith ? MOV_REG_ASR_IMM(FC_RETOP, FC_OP1, (uint32_t)count) : MOV_REG_LSR_IMM(FC_RETOP, FC_OP1, (uint32_t)count));
	uint32_t ext=0;
	if (left && shift) {
		cache_addd( MOVS_REG_LSL_IMM(temp1, FC_OP1, shift + (uint32_t)count) );	// movs temp1, a1, lsl #(shift+count)
		cache_addd( MOV_REG_LSR_IMM(FC_RETOP, temp1, shift) );		// mov a1, temp1, lsr #shift
	} else {
		if (shift) {
			if (size==0) ext=arith ? SXTB(FC_OP1, FC_OP1, 0) : UXTB(FC_OP1, FC_OP1, 0);
			else ext=arith ? SXTH(FC_OP1, FC_OP1, 0) : UXTH(FC_OP1, FC_OP1, 0);
			cache_addd( ext );					// sxt/uxt a1, a1
		}
		cache_addd( op | IM_S_BIT );					// movs a1, a1, <shift> #count
	}
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off + offsetof(LazyFlags,res)) );	// str a1, [lflags.res]
	gen_hostflags_end(ftype);
	if (ext) gen_hostflags_seq(start,start,2,ext,op,0);
	else gen_hostflags_seq(start,start,1,op,0,shift ? 0u : (op | IM_S_BIT));
}

// CF can be had from lflags when their type is known to be ftype
static bool gen_known_carry_ok(Bitu ftype) {
	DrcFlagKind kind;
	Bitu size;
	if (!gen_flag_kind(ftype,kind,size)) return false;
	return kind==DRC_FK_INC || kind==DRC_FK_DEC || gen_flag_cc_ok(kind,size,2);
}

/* ADC, SBB of dwords: FC_RETOP = FC_OP1 op FC_OP2. CF from the host's flags (from_host, see
 * gen_hostflags_has_carry) or from lflags of the type known (gen_known_carry_ok). */
static void gen_hostflags_adc(Bitu ftype,bool from_host,Bitu known) {
	const uint32_t off=(uint32_t)gen_lflags_near();
	const uint8_t * const start=cache.pos;
	const bool adc=(ftype==t_ADCd);
	int sense=-1;								// as gen_hostflags_carry_sense; -1: CF is in temp1
	if (from_host) {
		sense=gen_hostflags_carry_sense(drc_hf_type);
	} else {
		DrcFlagKind kind;
		Bitu size;
		if (!gen_flag_kind(known,kind,size)) E_Exit("gen_hostflags_adc: type %d",(int)known);
		if (kind==DRC_FK_INC || kind==DRC_FK_DEC) {			// these left it in reg_flags
			gen_im_ld(temp1, &reg_flags, 4);			// ldr temp1, [reg_flags]
			cache_addd( AND_IMM(temp1, temp1, 1, 0) );		// and temp1, temp1, #1
		} else if (kind==DRC_FK_LOGIC) {
			cache_addd( MOV_IMM(temp1, 0, 0) );			// mov temp1, #0
		} else {
			gen_flags_redo(kind,size==0 ? 24u : (size==1 ? 16u : 0u));
			sense=gen_flag_add_sense(kind) ? 1 : 0;
		}
	}
	const uint8_t * at=cache.pos;
	if (sense>=0) gen_cset(temp1,sense ? DRC_CC_CS : DRC_CC_CC);		// temp1 = CF, the host's flags stay
	if (sense!=(adc ? 1 : 0)) {						// the host's C: CF for adcs, its inverse for sbcs
		if (adc) cache_addd( CMP_IMM(temp1, 1, 0) );			// cmp temp1, #1
		else cache_addd( IM_RSBS_IMM0(HOST_lr, temp1) );		// rsbs lr, temp1, #0
		at=cache.pos;
	}
	cache_addd( STR_IMM(FC_OP1, FC_REGS_ADDR, off + offsetof(LazyFlags,var1)) );	// str a1, [lflags.var1]
	cache_addd( STR_IMM(FC_OP2, FC_REGS_ADDR, off + offsetof(LazyFlags,var2)) );	// str a2, [lflags.var2]
	cache_addd( STRB_IMM(temp1, FC_REGS_ADDR, off + offsetof(LazyFlags,oldcf)) );	// strb temp1, [lflags.oldcf]
	const uint32_t op=adc ? IM_ADC_REG(FC_RETOP, FC_OP1, FC_OP2) : IM_SBC_REG(FC_RETOP, FC_OP1, FC_OP2);
	cache_addd( op | IM_S_BIT );						// adcs/sbcs a1, a1, a2
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off + offsetof(LazyFlags,res)) );	// str a1, [lflags.res]
	gen_hostflags_end(ftype);
	gen_hostflags_seq(start,at,1,op,0,op | IM_S_BIT);
}

/* INC, DEC: FC_RETOP = FC_OP1 +- 1. They keep CF, which has to be in reg_flags then: it is there
 * already (known is INC or DEC), comes from the host's flags or from lflags of the type known, or
 * else load_cf (which returns its argument) puts it there, called when the type at run time is not
 * unknown, INC or DEC. */
static void gen_hostflags_incdec(Bitu ftype,Bitu known,uint32_t (DRC_CALL_CONV *load_cf)(uint32_t)) {
	DrcFlagKind kind,kkind=DRC_FK_SHIFT;
	Bitu size,ksize=0;
	if (!gen_flag_kind(ftype,kind,size) || (kind!=DRC_FK_INC && kind!=DRC_FK_DEC)) E_Exit("gen_hostflags_incdec: type %d",(int)ftype);
	const uint32_t off=(uint32_t)gen_lflags_near();
	const uint8_t * const start=cache.pos;
	const uint32_t shift=(size==0) ? 24u : (size==1 ? 16u : 0u);
	const bool inc=(kind==DRC_FK_INC);
	const bool known_ok=gen_known_carry_ok(known) && gen_flag_kind(known,kkind,ksize);

	if (known_ok && (kkind==DRC_FK_INC || kkind==DRC_FK_DEC)) {
		// CF is in reg_flags
	} else if (known_ok && kkind==DRC_FK_LOGIC) {
		gen_im_ld(temp1, &reg_flags, 4);				// ldr temp1, [reg_flags]
		cache_addd( BIC_IMM(temp1, temp1, 1, 0) );			// bic temp1, temp1, #1
		cache_addd( STR_IMM(temp1, FC_REGS_ADDR, offsetof(CPU_Regs,flags)) );	// str temp1, [reg_flags]
	} else if (known_ok || gen_hostflags_has_carry()) {
		bool cf_sense;
		if (gen_hostflags_has_carry()) {
			cf_sense=(gen_hostflags_carry_sense(drc_hf_type)==1);
		} else {
			gen_flags_redo(kkind,ksize==0 ? 24u : (ksize==1 ? 16u : 0u));
			cf_sense=gen_flag_add_sense(kkind);
		}
		gen_im_ld(temp1, &reg_flags, 4);				// ldr temp1, [reg_flags]
		cache_addd( BIC_IMM(temp1, temp1, 1, 0) );			// bic temp1, temp1, #1
		cache_addd( (ORR_IMM(temp1, temp1, 1, 0) & 0x0fffffffu) | ((cf_sense ? DRC_CC_CS : DRC_CC_CC) << 28) );	// orr<cf> temp1, temp1, #1
		cache_addd( STR_IMM(temp1, FC_REGS_ADDR, offsetof(CPU_Regs,flags)) );	// str temp1, [reg_flags]
	} else {
		static_assert(t_UNKNOWN==0 && t_DECd-t_INCb==5,"gen_hostflags_incdec: the types that keep CF in reg_flags");
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, off + offsetof(LazyFlags,type)) );	// ldr temp1, [lflags.type]
		cache_addd( CMP_IMM(temp1, t_UNKNOWN, 0) );			// cmp temp1, #t_UNKNOWN
		cache_addd( (SUB_IMM(temp1, temp1, t_INCb, 0) & 0x0fffffffu) | ((uint32_t)DRC_CC_NE << 28) );	// subne temp1, temp1, #t_INCb
		cache_addd( (CMP_IMM(temp1, t_DECd-t_INCb, 0) & 0x0fffffffu) | ((uint32_t)DRC_CC_NE << 28) );	// cmpne temp1, #(t_DECd-t_INCb)
		uint8_t * const skip=cache.pos;
		cache_addd( B_COND(DRC_CC_LS) );				// bls past the call
		gen_call_function_raw(load_cf);					// a1 stays
		gen_im_fill(skip);
	}
	cache_addd( STR_IMM(FC_OP1, FC_REGS_ADDR, off + offsetof(LazyFlags,var1)) );	// str a1, [lflags.var1]
	const uint32_t op=inc ? ADD_IMM(FC_RETOP, FC_OP1, 1, 0) : SUB_IMM(FC_RETOP, FC_OP1, 1, 0);
	if (!shift) {
		cache_addd( op | IM_S_BIT );					// adds/subs a1, a1, #1
	} else {
		cache_addd( MOV_REG_LSL_IMM(temp1, FC_OP1, shift) );		// mov temp1, a1, lsl #shift
		if (inc) cache_addd( ADD_IMM(temp1, temp1, 1, 32u-shift) | IM_S_BIT );	// adds temp1, temp1, #(1 << shift)
		else cache_addd( SUB_IMM(temp1, temp1, 1, 32u-shift) | IM_S_BIT );	// subs temp1, temp1, #(1 << shift)
		cache_addd( MOV_REG_LSR_IMM(FC_RETOP, temp1, shift) );		// mov a1, temp1, lsr #shift
	}
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off + offsetof(LazyFlags,res)) );	// str a1, [lflags.res]
	gen_hostflags_end(ftype);
	gen_hostflags_seq(start,start,1,op,0,0);
}

// lflags of the type known give condition cc without a check at run time
static bool gen_known_cc_ok(unsigned int cc,Bitu known) {
	DrcFlagKind kind;
	Bitu size;
	return gen_flag_kind(known,kind,size) && gen_flag_cc_ok(kind,size,cc);
}

// FC_RETOP = x86 condition cc (0/1); false, and nothing emitted, when neither the host's flags nor
// the type known (0 for none) give it
static bool gen_hostflags_cset(unsigned int cc,Bitu known) {
	if (gen_hostflags_live()) {
		const int c=gen_hostflags_cond(cc,drc_hf_type);
		if (c>=0) {
			gen_cset(FC_RETOP,(unsigned int)c);
			return true;
		}
	}
	if (!gen_known_cc_ok(cc,known)) return false;
	DrcFlagKind kind;
	Bitu size;
	gen_flag_kind(known,kind,size);
	const unsigned int shift=(size==0) ? 24 : (size==1 ? 16 : 0);
	gen_flags_redo(kind,shift);
	gen_cset_x86cc(cc,gen_flag_add_sense(kind),shift);
	return true;
}

// the same as a branch taken when the condition holds: its position for gen_fill_branch, or 0
static DRC_PTR_SIZE_IM gen_hostflags_jcc(unsigned int cc,Bitu known) {
	int c=-1;
	if (gen_hostflags_live()) c=gen_hostflags_cond(cc,drc_hf_type);
	if (c<0) {
		if (!gen_known_cc_ok(cc,known)) return 0;
		DrcFlagKind kind;
		Bitu size;
		gen_flag_kind(known,kind,size);
		const unsigned int shift=(size==0) ? 24 : (size==1 ? 16 : 0);
		gen_flags_redo(kind,shift);
		c=gen_x86cc_to_host(cc,gen_flag_add_sense(kind));
		if (c<0) {
			gen_cset_x86cc(cc,gen_flag_add_sense(kind),shift);
			cache_addd( CMP_IMM(FC_RETOP, 0, 0) );			// cmp a1, #0
			c=DRC_CC_NE;
		}
	}
	cache_addd( B_COND((unsigned int)c) );					// b<cond> taken
	return (DRC_PTR_SIZE_IM)cache.pos-4;
}
#endif
