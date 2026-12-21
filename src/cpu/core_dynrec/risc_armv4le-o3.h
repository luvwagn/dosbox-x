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

// lazy flags set inline (see gen_inline_flags_dop)
#define DRC_INLINE_LAZY_FLAGS 1
#if C_TARGETCPU == ARMV7LE
// SHLD/SHRD by a constant are shifted inline when their flags are not needed
#define DRC_INLINE_DSHIFT 1
#endif
bool drc_inline_lazy_flags=true;	// [cpu] dynrec inline flags

// the cache position up to which the host's flags are those of the last
// inline operation, and that operation's lazy flags type
static const uint8_t * drc_hf_pos=NULL;
static Bitu drc_hf_type=0;
// first instruction of every inline sequence (0: none emitted yet)
static uint32_t drc_inline_flags_sig=0;

// set in a queued entry's flags type (decoder_basic.h, mf_functions): a later
// instruction takes its carry from the host's flags this one sets, so when
// its lazy flags turn out to be unused it must still set the host's
#define DRC_FT_KEEP_S 0x40000000u

// around code that leaves the host's flags alone
#define DRC_HF_KEEP_BEGIN const bool drc_hf_keep=(drc_hf_pos==cache.pos)
#define DRC_HF_KEEP_END do { if (drc_hf_keep) drc_hf_pos=cache.pos; } while (0)

// move a 32bit constant value into dest_reg
static void gen_mov_dword_to_reg_imm(HostReg dest_reg,uint32_t imm) {
	DRC_HF_KEEP_BEGIN;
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
	DRC_HF_KEEP_END;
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
	DRC_HF_KEEP_BEGIN;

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
	DRC_HF_KEEP_END;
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
// Page faults in functions called from generated code (see "Page faults in
// helper functions" in decoder_basic.h): before a call to a function that
// may touch guest memory, the generated code stores which instruction it
// belongs to.
#define DRC_FAULT_MARKERS 1
static bool drc_emit_call_marker(void *func);	// decoder_basic.h
static bool drc_marker_done=false;		// the marker for the next call is out already ...
static bool drc_marker_thunk=false;		// ... and the call goes through drc_call_thunk

// *dest = value (a dword), through temp2 and possibly temp1
static void gen_store_marker(uint32_t value,void *dest) {
	gen_mov_dword_to_reg_imm(temp2,value);
	if (!gen_mov_memval_from_reg(temp2,dest,4)) {
		gen_mov_dword_to_reg_imm(temp1,(uint32_t)dest);
		cache_addd( STR_IMM(temp2, temp1, 0) );      // str temp2, [temp1]
	}
}

template <typename T> static void INLINE gen_call_function_raw(const T func) {
	const bool thunk=drc_marker_done ? drc_marker_thunk : drc_emit_call_marker((void*)(uintptr_t)func);
	const uint32_t target=thunk ? (uint32_t)(uintptr_t)drc_call_thunk : (uint32_t)func;
	drc_marker_done=false;
#if C_TARGETCPU == ARMV7LE
	cache_addd( MOVW(temp1, target & 0xffff) );      // movw temp1, #(target & 0xffff)
	cache_addd( MOVT(temp1, target >> 16) );      // movt temp1, #(target >> 16)
	cache_addd( BLX_REG(temp1) );      // blx temp1
#else
	cache_addd( LDR_IMM(temp1, HOST_pc, 4) );      // ldr temp1, [pc, #4]
	cache_addd( ADD_IMM(HOST_lr, HOST_pc, 4, 0) );      // add lr, pc, #4
	cache_addd( BX(temp1) );      // bx temp1
	cache_addd(target);      // .int target
#endif
}

// generate a call to a function with paramcount parameters
// note: the parameters are loaded in the architecture specific way
// using the gen_load_param_ functions below
template <typename T> static uint32_t INLINE gen_call_function_setup(const T func,Bitu paramcount,bool fastcall=false) {
	drc_marker_thunk=drc_emit_call_marker((void*)(uintptr_t)func);	// before the position of the call is taken
	drc_marker_done=true;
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

// calculate long relative offset and fill it into the location pointed to by data
static void INLINE gen_fill_branch_long(uint32_t data) {
	*(uint32_t*)data=( (*(uint32_t*)data) & 0xff000000 ) | ( ( ((uint32_t)cache.pos - (data+8)) >> 2 ) & 0x00ffffff );
}

static void gen_run_code(void) {
#if C_TARGETCPU == ARMV7LE
#ifdef C_AAR
	/* dosbox-x-aar: r9 holds the TLB base for the inline memory accesses
	 * (decoder_basic.h); a3 is pushed with it to keep sp 8-byte aligned. */
	cache_addd(0xe92d4ff8);			// stmfd sp!, {a4,v1-v8,lr}
	cache_addd( MOVW(HOST_r9, ((uint32_t)&paging.tlb.read[0]) & 0xffff) );
	cache_addd( MOVT(HOST_r9, ((uint32_t)&paging.tlb.read[0]) >> 16) );
#else
	cache_addd(0xe92d4df0);			// stmfd sp!, {v1-v5,v7,v8,lr}
#endif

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
#if defined(C_AAR) && (C_TARGETCPU == ARMV7LE)
	cache_addd(0xe8bd8ff8);			// ldmfd sp!, {a4,v1-v8,pc}
#else
	cache_addd(0xe8bd8df0);			// ldmfd sp!, {v1-v5,v7,v8,pc}
#endif
}

// ---- lazy flags set inline, and branches on the host's flags ----
//
// The 32-bit ADD, SUB, CMP, AND, OR, XOR and TEST leave their operands, the
// result and the type in lflags. When lflags can be addressed from
// FC_REGS_ADDR (it is within 4 KB of cpu_regs) that is six instructions,
// stored inline instead of through a function call. The operation itself is
// done with the host's flag-setting instruction, so a conditional jump that
// follows before anything else changes the host's flags is a single branch
// (gen_branch_on_host_flags).

// what an inline sequence looks like for a lazy flags type
enum { DRC_IF_NONE, DRC_IF_ADD, DRC_IF_SUB, DRC_IF_LOGIC, DRC_IF_INCDEC };
static int drc_inline_flags_kind(Bitu flags_type,uint32_t *shift,bool *discard) {
	*discard=false;
	switch (flags_type) {
		case t_ADDb: *shift=24; return DRC_IF_ADD;
		case t_ADDw: *shift=16; return DRC_IF_ADD;
		case t_ADDd: *shift=0; return DRC_IF_ADD;
		case t_CMPb: *discard=true; // fall through
		case t_SUBb: *shift=24; return DRC_IF_SUB;
		case t_CMPw: *discard=true; // fall through
		case t_SUBw: *shift=16; return DRC_IF_SUB;
		case t_CMPd: *discard=true; // fall through
		case t_SUBd: *shift=0; return DRC_IF_SUB;
		case t_TESTb: *discard=true; // fall through
		case t_ANDb: case t_ORb: case t_XORb: *shift=24; return DRC_IF_LOGIC;
		case t_TESTw: *discard=true; // fall through
		case t_ANDw: case t_ORw: case t_XORw: *shift=16; return DRC_IF_LOGIC;
		case t_TESTd: *discard=true; // fall through
		case t_ANDd: case t_ORd: case t_XORd: *shift=0; return DRC_IF_LOGIC;
		case t_INCd: case t_DECd: *shift=0; return DRC_IF_INCDEC;
		default: return DRC_IF_NONE;
	}
}

// lflags can be addressed from FC_REGS_ADDR
static bool drc_lflags_offset(intptr_t *off) {
	*off=(intptr_t)((uintptr_t)&lflags-(uintptr_t)&cpu_regs);
	return *off>=0 && *off+(intptr_t)sizeof(LazyFlags)<=4096;
}

static bool drc_inline_flags_offset(intptr_t *off) {
	return drc_lflags_offset(off) && drc_inline_lazy_flags;
}

// FC_RETOP = FC_OP1 <op> FC_OP2 with the lazy flags of type flags_type;
// returns false (and emits nothing) when that is not possible.
//
// 32 bits (24 bytes):          8 and 16 bits, ADD/SUB/CMP (32 bytes):
//   str a1, lflags.var1          str a1, lflags.var1
//   str a2, lflags.var2          str a2, lflags.var2
//   <op>s a1, a1, a2             mov ip, a1, lsl #shift
//   str a1, lflags.res           <op>s ip, ip, a2, lsl #shift
//   mov ip, #type                mov a1, ip, lsr #shift
//   str ip, lflags.type          str a1, lflags.res; mov ip, #type; str ip, lflags.type
// 8 and 16 bits, AND/OR/XOR/TEST (32 bytes): str; str; <op> a1, a1, a2;
//   uxtb/uxth a1, a1; movs ip, a1, lsl #shift; str a1, lflags.res; mov; str
// (operands shifted to the top of the register give the host's N, Z, C and V
// the meaning they have for the narrow operation)
static bool gen_inline_flags_dop(Bitu flags_type) {
	intptr_t off;
	uint32_t shift,op;
	bool discard;
	const int kind=drc_inline_flags_kind(flags_type,&shift,&discard);

	if (kind==DRC_IF_NONE || kind==DRC_IF_INCDEC) return false;
	if (!drc_inline_flags_offset(&off)) return false;
#if C_TARGETCPU != ARMV7LE
	if (shift) return false;
#endif
	drc_inline_flags_sig=STR_IMM(HOST_a1, FC_REGS_ADDR, off+offsetof(LazyFlags,var1));
	cache_addd( drc_inline_flags_sig );      // str a1, [FC_REGS_ADDR, #lflags.var1]
	cache_addd( STR_IMM(HOST_a2, FC_REGS_ADDR, off+offsetof(LazyFlags,var2)) );      // str a2, [FC_REGS_ADDR, #lflags.var2]
	if (kind==DRC_IF_LOGIC) {
		switch (flags_type) {
			case t_ORb: case t_ORw: case t_ORd: op=ORR_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0); break;
			case t_XORb: case t_XORw: case t_XORd: op=EOR_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0); break;
			default: op=AND_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0); break;
		}
		if (!shift) {
			cache_addd( op | 0x00100000u );      // <op>s FC_RETOP, a1, a2
		} else {
			cache_addd( op );      // <op> FC_RETOP, a1, a2
#if C_TARGETCPU == ARMV7LE
			cache_addd( shift==24 ? UXTB(FC_RETOP, FC_RETOP, 0) : UXTH(FC_RETOP, FC_RETOP, 0) );      // uxtb/uxth FC_RETOP, FC_RETOP
#endif
			cache_addd( MOV_REG_LSL_IMM(temp1, FC_RETOP, shift) | 0x00100000u );      // movs temp1, FC_RETOP, lsl #shift
		}
	} else {
		if (!shift) {
			op=(kind==DRC_IF_ADD) ? ADD_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0) : SUB_REG_LSL_IMM(FC_RETOP, HOST_a1, HOST_a2, 0);
			cache_addd( op | 0x00100000u );      // <op>s FC_RETOP, a1, a2
		} else {
			op=(kind==DRC_IF_ADD) ? ADD_REG_LSL_IMM(temp1, temp1, HOST_a2, shift) : SUB_REG_LSL_IMM(temp1, temp1, HOST_a2, shift);
			cache_addd( MOV_REG_LSL_IMM(temp1, HOST_a1, shift) );      // mov temp1, a1, lsl #shift
			cache_addd( op | 0x00100000u );      // <op>s temp1, temp1, a2, lsl #shift
			cache_addd( MOV_REG_LSR_IMM(FC_RETOP, temp1, shift) );      // mov FC_RETOP, temp1, lsr #shift
		}
	}
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off+offsetof(LazyFlags,res)) );      // str FC_RETOP, [FC_REGS_ADDR, #lflags.res]
	cache_addd( MOV_IMM(temp1, flags_type, 0) );      // mov temp1, #flags_type
	cache_addd( STR_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,type)) );      // str temp1, [FC_REGS_ADDR, #lflags.type]
	drc_hf_pos=cache.pos;
	drc_hf_type=flags_type;
	return true;
}

// What the host's C flag says about the x86 carry flag after the inline
// operation of lazy flags type t: DRC_IF_ADD when it is the carry (additions,
// and shifts by a constant, where it is the last bit shifted out), DRC_IF_SUB
// when it is "no borrow" (subtractions), DRC_IF_NONE when it says nothing.
static int drc_hf_carry_kind(Bitu t) {
	uint32_t shift;
	bool discard;
	const int hk=drc_inline_flags_kind(t,&shift,&discard);
	if (hk==DRC_IF_ADD || t==t_ADCd || t==t_SHLd || t==t_SHRd || t==t_SARd) return DRC_IF_ADD;
	if (hk==DRC_IF_SUB || t==t_SBBd) return DRC_IF_SUB;
	return DRC_IF_NONE;
}

// 32-bit SHL, SHR or SAR of FC_OP1 by a constant count (1..31) into FC_RETOP
// with its lazy flags (28 bytes); returns false and emits nothing when that
// is not possible. The queued entry must carry the count above the type
// (bits 8-12), which is how the sequence is recognised when it is cut down.
//   str a1, lflags.var1; mov temp1, #count; strb temp1, lflags.var2
//   movs a1, a1, lsl/lsr/asr #count; str a1, lflags.res; mov temp1, #type; str temp1, lflags.type
static bool gen_inline_shift_ok(Bitu flags_type,Bitu count) {
#if C_TARGETCPU == ARMV7LE
	intptr_t off;
	return (flags_type==t_SHLd || flags_type==t_SHRd || flags_type==t_SARd) &&
		count>=1 && count<=31 && drc_inline_flags_offset(&off);
#else
	(void)flags_type; (void)count;
	return false;
#endif
}

static void gen_inline_flags_shift(Bitu flags_type,Bitu count) {
	intptr_t off;
	const uint32_t how=(flags_type==t_SHLd) ? 0u : (flags_type==t_SHRd) ? 0x20u : 0x40u;

	drc_inline_flags_offset(&off);
	cache_addd( STR_IMM(HOST_a1, FC_REGS_ADDR, off+offsetof(LazyFlags,var1)) );      // str a1, [FC_REGS_ADDR, #lflags.var1]
	cache_addd( MOV_IMM(temp1, count, 0) );      // mov temp1, #count
	cache_addd( STRB_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,var2)) );      // strb temp1, [FC_REGS_ADDR, #lflags.var2]
	cache_addd( MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, count) | how | 0x00100000u );      // movs FC_RETOP, a1, <shift> #count
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off+offsetof(LazyFlags,res)) );      // str FC_RETOP, [FC_REGS_ADDR, #lflags.res]
	cache_addd( MOV_IMM(temp1, flags_type, 0) );      // mov temp1, #flags_type
	cache_addd( STR_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,type)) );      // str temp1, [FC_REGS_ADDR, #lflags.type]
	drc_hf_pos=cache.pos;
	drc_hf_type=flags_type;
}

// The x86 carry flag as 0 or 1 in temp1, worked out at translation time from
// what is known: the host's flags when they are still those of the last inline
// operation, otherwise the lazy flags type known_type. Uses a3. Returns false
// (and emits nothing) when neither tells.
#if C_TARGETCPU == ARMV7LE
static bool gen_known_carry_to_temp1(Bitu known_type) {
	intptr_t off;
	uint32_t shift;
	bool discard;

	if (!drc_lflags_offset(&off)) return false;
	if (drc_hf_pos==cache.pos) {
		const int hk=drc_hf_carry_kind(drc_hf_type);
		if (hk==DRC_IF_ADD || hk==DRC_IF_SUB) {
			// after an addition the host's C is the carry, after a subtraction "no borrow"
			cache_addd( MOV_IMM(temp1, 0, 0) );      // mov temp1, #0
			cache_addd( (MOV_IMM(temp1, 1, 0) & 0x0fffffffu) | (hk==DRC_IF_ADD ? 0x20000000u : 0x30000000u) );      // movcs/movcc temp1, #1
			return true;
		}
	}
	const int kind=drc_inline_flags_kind(known_type,&shift,&discard);
	if (known_type>=t_INCb && known_type<=t_DECd) {
		// INC and DEC left it in the flags register
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, offsetof(CPU_Regs,flags)) );      // ldr temp1, [FC_REGS_ADDR, #flags]
		cache_addd( AND_IMM(temp1, temp1, 1, 0) );      // and temp1, temp1, #1
	} else if (kind==DRC_IF_LOGIC) {
		cache_addd( MOV_IMM(temp1, 0, 0) );      // mov temp1, #0
	} else if (kind==DRC_IF_ADD || kind==DRC_IF_SUB) {
		// carry of an addition: result < first operand; borrow of a subtraction: first < second
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, off+(kind==DRC_IF_ADD ? offsetof(LazyFlags,res) : offsetof(LazyFlags,var1))) );
		cache_addd( LDR_IMM(HOST_a3, FC_REGS_ADDR, off+(kind==DRC_IF_ADD ? offsetof(LazyFlags,var1) : offsetof(LazyFlags,var2))) );
		if (shift) cache_addd( MOV_REG_LSL_IMM(temp1, temp1, shift) );      // mov temp1, temp1, lsl #shift
		cache_addd( 0xe1500000u + (temp1 << 16) + HOST_a3 + (shift << 7) );      // cmp temp1, a3, lsl #shift
		cache_addd( MOV_IMM(temp1, 0, 0) );      // mov temp1, #0
		cache_addd( (MOV_IMM(temp1, 1, 0) & 0x0fffffffu) | 0x30000000u );      // movcc temp1, #1
	} else if (known_type==t_ADCd) {
		// result < first operand, or equal to it with a carry coming in
		cache_addd( LDR_IMM(HOST_a3, FC_REGS_ADDR, off+offsetof(LazyFlags,res)) );
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,var1)) );
		cache_addd( 0xe1500000u + (HOST_a3 << 16) + temp1 );      // cmp a3, temp1
		cache_addd( LDRB_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,oldcf)) );      // ldrb temp1, [FC_REGS_ADDR, #lflags.oldcf]
		cache_addd( (MOV_IMM(temp1, 0, 0) & 0x0fffffffu) | 0x80000000u );      // movhi temp1, #0
		cache_addd( (MOV_IMM(temp1, 1, 0) & 0x0fffffffu) | 0x30000000u );      // movcc temp1, #1
	} else {
		return false;
	}
	return true;
}

// the host's flags are those of the last inline operation and hold its carry
static bool drc_hf_has_carry(void) {
	uint32_t shift;
	bool discard;
	intptr_t off;
	(void)shift; (void)discard;
	if (drc_hf_pos!=cache.pos || !drc_inline_flags_offset(&off)) return false;
	return drc_hf_carry_kind(drc_hf_type)!=DRC_IF_NONE;
}

// 32-bit ADC or SBB of FC_OP1 and FC_OP2 into FC_RETOP with its lazy flags,
// when the carry is known (gen_known_carry_to_temp1); returns false and emits
// nothing otherwise. *op_at is where, in bytes from the start, the part
// begins that shrinks to the plain operation when the flags are not needed:
//   <carry into temp1>
//   cmp temp1, #1 (ADC: host C = carry) or rsbs a3, temp1, #0 (SBB: host C = no borrow)
//   str a1, lflags.var1; str a2, lflags.var2; strb temp1, lflags.oldcf
//   adcs/sbcs a1, a1, a2; str a1, lflags.res; mov temp1, #type; str temp1, lflags.type
static bool gen_inline_flags_adc(Bitu flags_type,Bitu known_type,uint32_t *op_at) {
	intptr_t off;
	const uint8_t *start=cache.pos;

	if (flags_type!=t_ADCd && flags_type!=t_SBBd) return false;
	if (!drc_inline_flags_offset(&off)) return false;
	if (!gen_known_carry_to_temp1(known_type)) return false;
	if (flags_type==t_ADCd) cache_addd( CMP_IMM(temp1, 1, 0) );      // cmp temp1, #1
	else cache_addd( RSB_IMM(HOST_a3, temp1, 0, 0) | 0x00100000u );      // rsbs a3, temp1, #0
	*op_at=(uint32_t)(cache.pos-start);
	cache_addd( STR_IMM(HOST_a1, FC_REGS_ADDR, off+offsetof(LazyFlags,var1)) );      // str a1, [FC_REGS_ADDR, #lflags.var1]
	cache_addd( STR_IMM(HOST_a2, FC_REGS_ADDR, off+offsetof(LazyFlags,var2)) );      // str a2, [FC_REGS_ADDR, #lflags.var2]
	cache_addd( STRB_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,oldcf)) );      // strb temp1, [FC_REGS_ADDR, #lflags.oldcf]
	cache_addd( (flags_type==t_ADCd ? 0xe0b00000u : 0xe0d00000u) + (FC_RETOP << 12) + (HOST_a1 << 16) + HOST_a2 );      // adcs/sbcs FC_RETOP, a1, a2
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off+offsetof(LazyFlags,res)) );      // str FC_RETOP, [FC_REGS_ADDR, #lflags.res]
	cache_addd( MOV_IMM(temp1, flags_type, 0) );      // mov temp1, #flags_type
	cache_addd( STR_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,type)) );      // str temp1, [FC_REGS_ADDR, #lflags.type]
	drc_hf_pos=cache.pos;
	drc_hf_type=flags_type;
	return true;
}
#else
static bool drc_hf_has_carry(void) { return false; }
static bool gen_inline_flags_adc(Bitu,Bitu,uint32_t *) { return false; }
#endif

// 32-bit INC or DEC of FC_OP1 into FC_RETOP with its lazy flags. These keep
// the carry flag, so it first has to be in the flags register:
// - known_type (the lazy flags type before this instruction, 0 when not
//   known) is INC or DEC: it is there already;
// - a logic operation: it is clear;
// - ADD, SUB or CMP: it is worked out from the saved operands;
// - otherwise the type is looked at when the code runs, and unless it is
//   unknown, INC or DEC, load_cf(op) is called, which must put CF into the
//   flags register and return op.
// Then: str a1, lflags.var1; adds/subs a1, a1, #1; str a1, lflags.res;
//       mov ip, #type; str ip, lflags.type
#if C_TARGETCPU == ARMV7LE
template <typename T> static bool gen_inline_flags_incdec(Bitu flags_type,const T load_cf,Bitu known_type) {
	intptr_t off;
	uint32_t shift;
	bool discard;
	const uint32_t fo=(uint32_t)offsetof(CPU_Regs,flags);

	if (flags_type!=t_INCd && flags_type!=t_DECd) return false;
	if (!drc_inline_flags_offset(&off)) return false;
	const int kind=drc_inline_flags_kind(known_type,&shift,&discard);
	int hk=DRC_IF_NONE;
	if (drc_hf_pos==cache.pos) {
		hk=drc_hf_carry_kind(drc_hf_type);
	}
	if (known_type>=t_INCb && known_type<=t_DECd) {
		// CF is in the flags register
	} else if (hk==DRC_IF_ADD || hk==DRC_IF_SUB) {
		// the host's C is the carry (after an addition) or "no borrow"
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, fo) );      // ldr temp1, [FC_REGS_ADDR, #flags]
		cache_addd( BIC_IMM(temp1, temp1, 1, 0) );      // bic temp1, temp1, #1
		cache_addd( (ORR_IMM(temp1, temp1, 1, 0) & 0x0fffffffu) | (hk==DRC_IF_ADD ? 0x20000000u : 0x30000000u) );      // orrcs/orrcc temp1, temp1, #1
		cache_addd( STR_IMM(temp1, FC_REGS_ADDR, fo) );      // str temp1, [FC_REGS_ADDR, #flags]
	} else if (kind==DRC_IF_LOGIC) {
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, fo) );      // ldr temp1, [FC_REGS_ADDR, #flags]
		cache_addd( BIC_IMM(temp1, temp1, 1, 0) );      // bic temp1, temp1, #1
		cache_addd( STR_IMM(temp1, FC_REGS_ADDR, fo) );      // str temp1, [FC_REGS_ADDR, #flags]
	} else if (kind==DRC_IF_ADD || kind==DRC_IF_SUB) {
		// carry of an addition: result < first operand; borrow of a subtraction: first < second
		cache_addd( LDR_IMM(HOST_a2, FC_REGS_ADDR, off+(kind==DRC_IF_ADD ? offsetof(LazyFlags,res) : offsetof(LazyFlags,var1))) );
		cache_addd( LDR_IMM(HOST_a3, FC_REGS_ADDR, off+(kind==DRC_IF_ADD ? offsetof(LazyFlags,var1) : offsetof(LazyFlags,var2))) );
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, fo) );      // ldr temp1, [FC_REGS_ADDR, #flags]
		if (shift) cache_addd( MOV_REG_LSL_IMM(HOST_a2, HOST_a2, shift) );      // mov a2, a2, lsl #shift
		cache_addd( 0xe1500000u + (HOST_a2 << 16) + HOST_a3 + (shift << 7) );      // cmp a2, a3, lsl #shift
		cache_addd( BIC_IMM(temp1, temp1, 1, 0) );      // bic temp1, temp1, #1
		cache_addd( (ORR_IMM(temp1, temp1, 1, 0) & 0x0fffffffu) | 0x30000000u );      // orrcc temp1, temp1, #1
		cache_addd( STR_IMM(temp1, FC_REGS_ADDR, fo) );      // str temp1, [FC_REGS_ADDR, #flags]
	} else if (gen_known_carry_to_temp1(known_type)) {
		cache_addd( LDR_IMM(HOST_a3, FC_REGS_ADDR, fo) );      // ldr a3, [FC_REGS_ADDR, #flags]
		cache_addd( BIC_IMM(HOST_a3, HOST_a3, 1, 0) );      // bic a3, a3, #1
		cache_addd( ORR_REG_LSL_IMM(HOST_a3, HOST_a3, temp1, 0) );      // orr a3, a3, temp1
		cache_addd( STR_IMM(HOST_a3, FC_REGS_ADDR, fo) );      // str a3, [FC_REGS_ADDR, #flags]
	} else {
		cache_addd( LDR_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,type)) );      // ldr temp1, [FC_REGS_ADDR, #lflags.type]
		cache_addd( CMP_IMM(temp1, t_UNKNOWN, 0) );      // cmp temp1, #t_UNKNOWN
		cache_addd( (SUB_IMM(temp1, temp1, t_INCb, 0) & 0x0fffffffu) | 0x10000000u );      // subne temp1, temp1, #t_INCb
		cache_addd( (CMP_IMM(temp1, t_DECd-t_INCb, 0) & 0x0fffffffu) | 0x10000000u );      // cmpne temp1, #(t_DECd-t_INCb)
		cache_addd( 0x9a000002u );      // bls past the call
		cache_addd( MOVW(temp1, ((uint32_t)load_cf) & 0xffff) );      // movw temp1, #(load_cf & 0xffff)
		cache_addd( MOVT(temp1, ((uint32_t)load_cf) >> 16) );      // movt temp1, #(load_cf >> 16)
		cache_addd( BLX_REG(temp1) );      // blx temp1
	}
	cache_addd( STR_IMM(HOST_a1, FC_REGS_ADDR, off+offsetof(LazyFlags,var1)) );      // str a1, [FC_REGS_ADDR, #lflags.var1]
	cache_addd( (flags_type==t_INCd ? ADD_IMM(FC_RETOP, HOST_a1, 1, 0) : SUB_IMM(FC_RETOP, HOST_a1, 1, 0)) | 0x00100000u );      // adds/subs FC_RETOP, a1, #1
	cache_addd( STR_IMM(FC_RETOP, FC_REGS_ADDR, off+offsetof(LazyFlags,res)) );      // str FC_RETOP, [FC_REGS_ADDR, #lflags.res]
	cache_addd( MOV_IMM(temp1, flags_type, 0) );      // mov temp1, #flags_type
	cache_addd( STR_IMM(temp1, FC_REGS_ADDR, off+offsetof(LazyFlags,type)) );      // str temp1, [FC_REGS_ADDR, #lflags.type]
	drc_hf_pos=cache.pos;
	drc_hf_type=flags_type;
	return true;
}
#else
template <typename T> static bool gen_inline_flags_incdec(Bitu,const T,Bitu) { return false; }
#endif

// A branch on the host's flags when they are still those of the last inline
// operation and express the x86 condition (cond: 0 O, 1 NO, 2 B, 3 NB, 4 Z,
// 5 NZ, 6 BE, 7 NBE, 8 S, 9 NS, 10 P, 11 NP, 12 L, 13 NL, 14 LE, 15 NLE).
// Returns the position of the branch for gen_fill_branch, or 0.
static DRC_PTR_SIZE_IM gen_branch_on_host_flags(Bitu x86cond) {
	// host condition codes: EQ 0, NE 1, CS 2, CC 3, MI 4, PL 5, VS 6, VC 7,
	// HI 8, LS 9, GE 10, LT 11, GT 12, LE 13; -1: not expressible
	static const int8_t after_sub[16]={ 6, 7, 3, 2, 0, 1, 9, 8, 4, 5,-1,-1,11,10,13,12};	// C is "no borrow"
	static const int8_t after_add[16]={ 6, 7, 2, 3, 0, 1,-1,-1, 4, 5,-1,-1,11,10,13,12};
	// logic: only N and Z are the operation's; CF and OF are clear
	static const int8_t after_logic[16]={-1,-1,-1,-1, 0, 1, 0, 1, 4, 5,-1,-1, 4, 5,-1,-1};
	// INC and DEC: the host's C is not the x86 CF
	static const int8_t after_incdec[16]={ 6, 7,-1,-1, 0, 1,-1,-1, 4, 5,-1,-1,11,10,13,12};
	int cond;
	uint32_t shift;
	bool discard;

	if (drc_hf_pos!=cache.pos) return 0;
	// a shift by a constant: N, Z and the carry (the last bit shifted out)
	static const int8_t after_shift[16]={-1,-1, 2, 3, 0, 1,-1,-1, 4, 5,-1,-1,-1,-1,-1,-1};
	int hk=drc_inline_flags_kind(drc_hf_type,&shift,&discard);
	if (drc_hf_type==t_ADCd) hk=DRC_IF_ADD;
	if (drc_hf_type==t_SBBd) hk=DRC_IF_SUB;
	if (drc_hf_type==t_SHLd || drc_hf_type==t_SHRd || drc_hf_type==t_SARd) {
		cond=after_shift[x86cond&15];
		if (cond<0) return 0;
		cache_addd( ((uint32_t)cond << 28) | 0x0a000000u );      // b<cond> taken
		return (DRC_PTR_SIZE_IM)cache.pos-4;
	}
	switch (hk) {
		case DRC_IF_ADD: cond=after_add[x86cond&15]; break;
		case DRC_IF_SUB: cond=after_sub[x86cond&15]; break;
		case DRC_IF_LOGIC: cond=after_logic[x86cond&15]; break;
		case DRC_IF_INCDEC: cond=after_incdec[x86cond&15]; break;
		default: return 0;
	}
	if (cond<0) return 0;
	cache_addd( ((uint32_t)cond << 28) | 0x0a000000u );      // b<cond> taken
	return (DRC_PTR_SIZE_IM)cache.pos-4;
}

#ifdef DRC_FLAGS_INVALIDATION

// called when a call to a function can be replaced by a
// call to a simpler function
static void gen_fill_function_ptr(uint8_t * pos,void* fct_ptr,Bitu flags_type) {
	// the host's flags of this instruction are used by a later one
	const uint32_t s_bit=(flags_type & DRC_FT_KEEP_S) ? 0u : 0x00100000u;	// cleared from the operation unless kept
	flags_type&=~(Bitu)DRC_FT_KEEP_S;
#if C_TARGETCPU == ARMV7LE
	if ((flags_type>>8) && ((flags_type&0xff)==t_SHLd || (flags_type&0xff)==t_SHRd || (flags_type&0xff)==t_SARd)) {
		// gen_inline_flags_shift: only the shift is needed
		*(uint32_t*)pos=*(uint32_t*)(pos+12) & ~s_bit;			// mov FC_RETOP, a1, <shift> #count
		*(uint32_t*)(pos+4)=B_FWD(28-4-8);
		return;
	}
	if ((flags_type>>8) && ((flags_type&0xff)==t_ADCd || (flags_type&0xff)==t_SBBd)) {
		// gen_inline_flags_adc: bits 8-15 its length in words, bits 16-23 the
		// offset in words of the part that becomes the operation alone
		const uint32_t len=(uint32_t)((flags_type>>8)&0xff)*4, at=(uint32_t)((flags_type>>16)&0xff)*4;
		*(uint32_t*)(pos+at)=*(uint32_t*)(pos+at+12) & ~s_bit;	// adc/sbc FC_RETOP, a1, a2
		*(uint32_t*)(pos+at+4)=B_FWD(len-at-4-8);
		return;
	}
	if ((flags_type>>8) && ((flags_type&0xff)==t_INCd || (flags_type&0xff)==t_DECd)) {
		// gen_inline_flags_incdec, (flags_type>>8) words long: only the
		// addition, which is the fourth instruction from the end, is needed
		const uint32_t len=(uint32_t)((flags_type>>8)&0xff)*4;
		*(uint32_t*)pos=*(uint32_t*)(pos+len-16) & ~0x00100000u;		// add/sub FC_RETOP, a1, #1
		*(uint32_t*)(pos+4)=B_FWD(len-4-8);
		return;
	}
	if ((flags_type>>8) && ((flags_type&0xff)==t_DSHLd || (flags_type&0xff)==t_DSHRd)) {
		// SHLD/SHRD by a constant (DRC_INLINE_DSHIFT): the three words of the
		// call become the two shifts
		const uint32_t count=(uint32_t)(flags_type>>8);
		if ((flags_type&0xff)==t_DSHLd) {
			*(uint32_t*)pos=MOV_REG_LSL_IMM(FC_RETOP, HOST_a1, count);					// mov FC_RETOP, a1, lsl #count
			*(uint32_t*)(pos+4)=ORR_REG_LSL_IMM(FC_RETOP, FC_RETOP, HOST_a2, 32-count) | 0x20u;	// orr FC_RETOP, FC_RETOP, a2, lsr #(32-count)
		} else {
			*(uint32_t*)pos=MOV_REG_LSR_IMM(FC_RETOP, HOST_a1, count);					// mov FC_RETOP, a1, lsr #count
			*(uint32_t*)(pos+4)=ORR_REG_LSL_IMM(FC_RETOP, FC_RETOP, HOST_a2, 32-count);		// orr FC_RETOP, FC_RETOP, a2, lsl #(32-count)
		}
		*(uint32_t*)(pos+8)=NOP;
		return;
	}
#endif
	if (drc_inline_flags_sig!=0 && *(uint32_t*)pos==drc_inline_flags_sig) {
		// an inline sequence (gen_inline_flags_dop): only the operation is
		// needed, and not even that for CMP and TEST
		uint32_t shift;
		bool discard;
		const int kind=drc_inline_flags_kind(flags_type,&shift,&discard);
		(void)fct_ptr;
		if (discard && s_bit) {
			*(uint32_t*)pos=B_FWD((shift ? 32 : 24)-8);			// b past the sequence
		} else if (!shift) {
			*(uint32_t*)pos=*(uint32_t*)(pos+8) & ~s_bit;			// <op> FC_RETOP, a1, a2
			*(uint32_t*)(pos+4)=B_FWD(24-4-8);
		} else if (kind==DRC_IF_LOGIC) {
			const uint32_t flags=*(uint32_t*)(pos+16);
			*(uint32_t*)pos=*(uint32_t*)(pos+8);				// <op> FC_RETOP, a1, a2
			*(uint32_t*)(pos+4)=*(uint32_t*)(pos+12);			// uxtb/uxth
			if (s_bit) {
				*(uint32_t*)(pos+8)=B_FWD(32-8-8);
			} else {
				*(uint32_t*)(pos+8)=flags;				// movs temp1, FC_RETOP, lsl #shift
				*(uint32_t*)(pos+12)=B_FWD(32-12-8);
			}
		} else {
			const uint32_t op=*(uint32_t*)(pos+12) & ~s_bit, back=*(uint32_t*)(pos+16);
			*(uint32_t*)pos=*(uint32_t*)(pos+8);				// mov temp1, a1, lsl #shift
			*(uint32_t*)(pos+4)=op;						// <op> temp1, temp1, a2, lsl #shift
			*(uint32_t*)(pos+8)=back;					// mov FC_RETOP, temp1, lsr #shift
			*(uint32_t*)(pos+12)=B_FWD(32-12-8);
		}
		return;
	}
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
	DRC_HF_KEEP_BEGIN;
	cache_addd( LDR_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldr dest_reg, [FC_REGS_ADDR, #index]
	DRC_HF_KEEP_END;
}

// move a 32bit (dword==true) or 16bit (dword==false) value from cpu_regs[index] into dest_reg using FC_REGS_ADDR (if dword==true index modulo 4 must be zero) (if dword==false index modulo 2 must be zero)
// 16bit moves may destroy the upper 16bit of the destination register
static void gen_mov_regword_to_reg(HostReg dest_reg,Bitu index,bool dword) {
	DRC_HF_KEEP_BEGIN;
	if (dword) {
		cache_addd( LDR_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldr dest_reg, [FC_REGS_ADDR, #index]
	} else {
		cache_addd( LDRH_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrh dest_reg, [FC_REGS_ADDR, #index]
	}
	DRC_HF_KEEP_END;
}

// move an 8bit value from cpu_regs[index]  into dest_reg using FC_REGS_ADDR
// the upper 24bit of the destination register can be destroyed
// this function does not use FC_OP1/FC_OP2 as dest_reg as these
// registers might not be directly byte-accessible on some architectures
static void gen_mov_regbyte_to_reg_low(HostReg dest_reg,Bitu index) {
	DRC_HF_KEEP_BEGIN;
	cache_addd( LDRB_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrb dest_reg, [FC_REGS_ADDR, #index]
	DRC_HF_KEEP_END;
}

// move an 8bit value from cpu_regs[index]  into dest_reg using FC_REGS_ADDR
// the upper 24bit of the destination register can be destroyed
// this function can use FC_OP1/FC_OP2 as dest_reg which are
// not directly byte-accessible on some architectures
static void gen_mov_regbyte_to_reg_low_canuseword(HostReg dest_reg,Bitu index) {
	DRC_HF_KEEP_BEGIN;
	cache_addd( LDRB_IMM(dest_reg, FC_REGS_ADDR, index) );      // ldrb dest_reg, [FC_REGS_ADDR, #index]
	DRC_HF_KEEP_END;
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
	DRC_HF_KEEP_BEGIN;
	cache_addd( STR_IMM(src_reg, FC_REGS_ADDR, index) );      // str src_reg, [FC_REGS_ADDR, #index]
	DRC_HF_KEEP_END;
}

// move 32bit (dword==true) or 16bit (dword==false) of a register into cpu_regs[index] using FC_REGS_ADDR (if dword==true index modulo 4 must be zero) (if dword==false index modulo 2 must be zero)
static void gen_mov_regword_from_reg(HostReg src_reg,Bitu index,bool dword) {
	DRC_HF_KEEP_BEGIN;
	if (dword) {
		cache_addd( STR_IMM(src_reg, FC_REGS_ADDR, index) );      // str src_reg, [FC_REGS_ADDR, #index]
	} else {
		cache_addd( STRH_IMM(src_reg, FC_REGS_ADDR, index) );      // strh src_reg, [FC_REGS_ADDR, #index]
	}
	DRC_HF_KEEP_END;
}

// move the lowest 8bit of a register into cpu_regs[index] using FC_REGS_ADDR
static void gen_mov_regbyte_from_reg_low(HostReg src_reg,Bitu index) {
	DRC_HF_KEEP_BEGIN;
	cache_addd( STRB_IMM(src_reg, FC_REGS_ADDR, index) );      // strb src_reg, [FC_REGS_ADDR, #index]
	DRC_HF_KEEP_END;
}

#endif
