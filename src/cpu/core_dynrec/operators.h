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



static uint8_t DRC_CALL_CONV dynrec_add_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_add_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=(uint8_t)(lf_var1b+lf_var2b);
	lflags.type=t_ADDb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_add_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_add_byte_simple(uint8_t op1,uint8_t op2) {
	return op1+op2;
}

static uint8_t DRC_CALL_CONV dynrec_adc_byte(uint8_t op1,uint8_t op2) DRC_FC;
// The carry flag for the helpers below. The lazy flag types that 32-bit code
// leaves behind most often are answered here; get_CF() has the rest. (ADC and
// SBB chains and INC/DEC in loops ask for the carry on every instruction.)
static INLINE uint32_t drc_get_CF(void) {
	switch (lflags.type) {
	case t_UNKNOWN:
	case t_INCb: case t_INCw: case t_INCd:
	case t_DECb: case t_DECw: case t_DECd:
		return GETFLAG(CF);
	case t_ADDd:
		return (lf_resd<lf_var1d);
	case t_ADCd:
		return (lf_resd < lf_var1d) || (lflags.oldcf && (lf_resd == lf_var1d));
	case t_SUBd:
	case t_CMPd:
		return (lf_var1d<lf_var2d);
	default:
		return get_CF();
	}
}


static uint8_t DRC_CALL_CONV dynrec_adc_byte(uint8_t op1,uint8_t op2) {
	lflags.oldcf=drc_get_CF()!=0;
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=(uint8_t)(lf_var1b+lf_var2b+lflags.oldcf);
	lflags.type=t_ADCb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_adc_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_adc_byte_simple(uint8_t op1,uint8_t op2) {
	return (uint8_t)(op1+op2+(Bitu)(drc_get_CF()!=0));
}

static uint8_t DRC_CALL_CONV dynrec_sub_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_sub_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=(uint8_t)(lf_var1b-lf_var2b);
	lflags.type=t_SUBb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_sub_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_sub_byte_simple(uint8_t op1,uint8_t op2) {
	return op1-op2;
}

static uint8_t DRC_CALL_CONV dynrec_sbb_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_sbb_byte(uint8_t op1,uint8_t op2) {
	lflags.oldcf=drc_get_CF()!=0;
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=(uint8_t)(lf_var1b-(lf_var2b+lflags.oldcf));
	lflags.type=t_SBBb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_sbb_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_sbb_byte_simple(uint8_t op1,uint8_t op2) {
	return (uint8_t)(op1-(op2+(Bitu)(drc_get_CF()!=0)));
}

static void DRC_CALL_CONV dynrec_cmp_byte(uint8_t op1,uint8_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_cmp_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=(uint8_t)(lf_var1b-lf_var2b);
	lflags.type=t_CMPb;
}

static void DRC_CALL_CONV dynrec_cmp_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_cmp_byte_simple(uint8_t op1,uint8_t op2) {
	(void)op1;
	(void)op2;
}

static uint8_t DRC_CALL_CONV dynrec_xor_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_xor_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=lf_var1b ^ lf_var2b;
	lflags.type=t_XORb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_xor_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_xor_byte_simple(uint8_t op1,uint8_t op2) {
	return op1 ^ op2;
}

static uint8_t DRC_CALL_CONV dynrec_and_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_and_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=lf_var1b & lf_var2b;
	lflags.type=t_ANDb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_and_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_and_byte_simple(uint8_t op1,uint8_t op2) {
	return op1 & op2;
}

static uint8_t DRC_CALL_CONV dynrec_or_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_or_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=lf_var1b | lf_var2b;
	lflags.type=t_ORb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_or_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_or_byte_simple(uint8_t op1,uint8_t op2) {
	return op1 | op2;
}

static void DRC_CALL_CONV dynrec_test_byte(uint8_t op1,uint8_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_test_byte(uint8_t op1,uint8_t op2) {
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=lf_var1b & lf_var2b;
	lflags.type=t_TESTb;
}

static void DRC_CALL_CONV dynrec_test_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_test_byte_simple(uint8_t op1,uint8_t op2) {
	(void)op1;
	(void)op2;
}

static uint16_t DRC_CALL_CONV dynrec_add_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_add_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=(uint16_t)(lf_var1w+lf_var2w);
	lflags.type=t_ADDw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_add_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_add_word_simple(uint16_t op1,uint16_t op2) {
	return op1+op2;
}

static uint16_t DRC_CALL_CONV dynrec_adc_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_adc_word(uint16_t op1,uint16_t op2) {
	lflags.oldcf=drc_get_CF()!=0;
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=(uint16_t)(lf_var1w+lf_var2w+lflags.oldcf);
	lflags.type=t_ADCw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_adc_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_adc_word_simple(uint16_t op1,uint16_t op2) {
	return (uint16_t)(op1+op2+(Bitu)(drc_get_CF()!=0));
}

static uint16_t DRC_CALL_CONV dynrec_sub_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_sub_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=(uint16_t)(lf_var1w-lf_var2w);
	lflags.type=t_SUBw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_sub_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_sub_word_simple(uint16_t op1,uint16_t op2) {
	return op1-op2;
}

static uint16_t DRC_CALL_CONV dynrec_sbb_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_sbb_word(uint16_t op1,uint16_t op2) {
	lflags.oldcf=drc_get_CF()!=0;
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=(uint16_t)(lf_var1w-(lf_var2w+lflags.oldcf));
	lflags.type=t_SBBw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_sbb_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_sbb_word_simple(uint16_t op1,uint16_t op2) {
	return (uint16_t)(op1-(op2+(Bitu)(drc_get_CF()!=0)));
}

static void DRC_CALL_CONV dynrec_cmp_word(uint16_t op1,uint16_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_cmp_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=(uint16_t)(lf_var1w-lf_var2w);
	lflags.type=t_CMPw;
}

static void DRC_CALL_CONV dynrec_cmp_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_cmp_word_simple(uint16_t op1,uint16_t op2) {
	(void)op1;
	(void)op2;
}

static uint16_t DRC_CALL_CONV dynrec_xor_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_xor_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=lf_var1w ^ lf_var2w;
	lflags.type=t_XORw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_xor_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_xor_word_simple(uint16_t op1,uint16_t op2) {
	return op1 ^ op2;
}

static uint16_t DRC_CALL_CONV dynrec_and_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_and_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=lf_var1w & lf_var2w;
	lflags.type=t_ANDw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_and_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_and_word_simple(uint16_t op1,uint16_t op2) {
	return op1 & op2;
}

static uint16_t DRC_CALL_CONV dynrec_or_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_or_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=lf_var1w | lf_var2w;
	lflags.type=t_ORw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_or_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_or_word_simple(uint16_t op1,uint16_t op2) {
	return op1 | op2;
}

static void DRC_CALL_CONV dynrec_test_word(uint16_t op1,uint16_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_test_word(uint16_t op1,uint16_t op2) {
	lf_var1w=op1;
	lf_var2w=op2;
	lf_resw=lf_var1w & lf_var2w;
	lflags.type=t_TESTw;
}

static void DRC_CALL_CONV dynrec_test_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_test_word_simple(uint16_t op1,uint16_t op2) {
	(void)op1;
	(void)op2;
}

static uint32_t DRC_CALL_CONV dynrec_add_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_add_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d+lf_var2d;
	lflags.type=t_ADDd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_add_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_add_dword_simple(uint32_t op1,uint32_t op2) {
	return op1 + op2;
}

static uint32_t DRC_CALL_CONV dynrec_adc_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_adc_dword(uint32_t op1,uint32_t op2) {
	lflags.oldcf=drc_get_CF()!=0;
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d+lf_var2d+lflags.oldcf;
	lflags.type=t_ADCd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_adc_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_adc_dword_simple(uint32_t op1,uint32_t op2) {
	return op1+op2+(Bitu)(drc_get_CF()!=0);
}

static uint32_t DRC_CALL_CONV dynrec_sub_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_sub_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d-lf_var2d;
	lflags.type=t_SUBd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_sub_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_sub_dword_simple(uint32_t op1,uint32_t op2) {
	return op1-op2;
}

static uint32_t DRC_CALL_CONV dynrec_sbb_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_sbb_dword(uint32_t op1,uint32_t op2) {
	lflags.oldcf=drc_get_CF()!=0;
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d-(lf_var2d+lflags.oldcf);
	lflags.type=t_SBBd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_sbb_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_sbb_dword_simple(uint32_t op1,uint32_t op2) {
	return op1-(op2+(Bitu)(drc_get_CF()!=0));
}

static void DRC_CALL_CONV dynrec_cmp_dword(uint32_t op1,uint32_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_cmp_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d-lf_var2d;
	lflags.type=t_CMPd;
}

static void DRC_CALL_CONV dynrec_cmp_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_cmp_dword_simple(uint32_t op1,uint32_t op2) {
	(void)op1;
	(void)op2;
}

static uint32_t DRC_CALL_CONV dynrec_xor_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_xor_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d ^ lf_var2d;
	lflags.type=t_XORd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_xor_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_xor_dword_simple(uint32_t op1,uint32_t op2) {
	return op1 ^ op2;
}

static uint32_t DRC_CALL_CONV dynrec_and_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_and_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d & lf_var2d;
	lflags.type=t_ANDd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_and_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_and_dword_simple(uint32_t op1,uint32_t op2) {
	return op1 & op2;
}

static uint32_t DRC_CALL_CONV dynrec_or_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_or_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d | lf_var2d;
	lflags.type=t_ORd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_or_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_or_dword_simple(uint32_t op1,uint32_t op2) {
	return op1 | op2;
}

static void DRC_CALL_CONV dynrec_test_dword(uint32_t op1,uint32_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_test_dword(uint32_t op1,uint32_t op2) {
	lf_var1d=op1;
	lf_var2d=op2;
	lf_resd=lf_var1d & lf_var2d;
	lflags.type=t_TESTd;
}

static void DRC_CALL_CONV dynrec_test_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static void DRC_CALL_CONV dynrec_test_dword_simple(uint32_t op1,uint32_t op2) {
	(void)op1;
	(void)op2;
}


// 32-bit ADC/SBB. Inline where the backend can and the carry is known; the
// length of the sequence and where the operation is go into the queued entry.
// When the carry is the host's from the instruction before (ADD; ADC), that
// instruction's lazy flags are not needed for it: it stays queued, marked to
// keep setting the host's flags, and both can still lose their lazy flags.
#if defined(DRC_INLINE_LAZY_FLAGS) && defined(DRC_FLAGS_INVALIDATION)
# define DRC_ADC_GEN(type,simple,func) do { \
		uint32_t op_at=0; \
		const bool from_host=drc_hf_has_carry() && drc_hf_mf>=0 && drc_hf_mf<(int)mf_functions_num; \
		const int producer=drc_hf_mf; \
		if (!from_host) AcquireFlags(FLAG_CF); \
		InvalidateFlagsPartially(simple,type); \
		const uint8_t *seq_start=cache.pos; \
		if (gen_inline_flags_adc(type,drc_known_type,&op_at)) { \
			mf_functions[mf_functions_num-1].ftype|=((Bitu)((cache.pos-seq_start)/4)<<8)|((Bitu)(op_at/4)<<16); \
			if (from_host) mf_functions[producer].ftype|=DRC_FT_KEEP_S; \
			drc_hf_mf=(int)mf_functions_num-1; \
		} else gen_call_function_raw(func); \
	} while (0)
#else
# define DRC_ADC_GEN(type,simple,func) do { \
		AcquireFlags(FLAG_CF); \
		InvalidateFlagsPartially(simple,type); \
		gen_call_function_raw(func); \
	} while (0)
#endif

// the operation with its lazy flags stored inline where the backend can
#ifdef DRC_INLINE_LAZY_FLAGS
# define DRC_INLINE_FLAGS_OR_CALL(type,func) do { \
		if (gen_inline_flags_dop(type)) drc_hf_mf=(int)mf_functions_num-1; \
		else gen_call_function_raw(func); \
	} while (0)
#else
# define DRC_INLINE_FLAGS_OR_CALL(type,func) gen_call_function_raw(func)
#endif

static void dyn_dop_byte_gencall(DualOps op) {
	switch (op) {
		case DOP_ADD:
			InvalidateFlags(dynrec_add_byte_simple,t_ADDb);
			DRC_INLINE_FLAGS_OR_CALL(t_ADDb,dynrec_add_byte);
			break;
		case DOP_ADC:
			AcquireFlags(FLAG_CF);
			InvalidateFlagsPartially(dynrec_adc_byte_simple,t_ADCb);
			gen_call_function_raw(dynrec_adc_byte);
			break;
		case DOP_SUB:
			InvalidateFlags(dynrec_sub_byte_simple,t_SUBb);
			DRC_INLINE_FLAGS_OR_CALL(t_SUBb,dynrec_sub_byte);
			break;
		case DOP_SBB:
			AcquireFlags(FLAG_CF);
			InvalidateFlagsPartially(dynrec_sbb_byte_simple,t_SBBb);
			gen_call_function_raw(dynrec_sbb_byte);
			break;
		case DOP_CMP:
			InvalidateFlags(dynrec_cmp_byte_simple,t_CMPb);
			DRC_INLINE_FLAGS_OR_CALL(t_CMPb,dynrec_cmp_byte);
			break;
		case DOP_XOR:
			InvalidateFlags(dynrec_xor_byte_simple,t_XORb);
			DRC_INLINE_FLAGS_OR_CALL(t_XORb,dynrec_xor_byte);
			break;
		case DOP_AND:
			InvalidateFlags(dynrec_and_byte_simple,t_ANDb);
			DRC_INLINE_FLAGS_OR_CALL(t_ANDb,dynrec_and_byte);
			break;
		case DOP_OR:
			InvalidateFlags(dynrec_or_byte_simple,t_ORb);
			DRC_INLINE_FLAGS_OR_CALL(t_ORb,dynrec_or_byte);
			break;
		case DOP_TEST:
			InvalidateFlags(dynrec_test_byte_simple,t_TESTb);
			DRC_INLINE_FLAGS_OR_CALL(t_TESTb,dynrec_test_byte);
			break;
		default: IllegalOptionDynrec("dyn_dop_byte_gencall");
	}
}


static void dyn_dop_word_gencall(DualOps op,bool dword) {
	if (dword) {
		switch (op) {
			case DOP_ADD:
				InvalidateFlags(dynrec_add_dword_simple,t_ADDd);
				DRC_INLINE_FLAGS_OR_CALL(t_ADDd,dynrec_add_dword);
				break;
			case DOP_ADC:
				DRC_ADC_GEN(t_ADCd,dynrec_adc_dword_simple,dynrec_adc_dword);
				break;
			case DOP_SUB:
				InvalidateFlags(dynrec_sub_dword_simple,t_SUBd);
				DRC_INLINE_FLAGS_OR_CALL(t_SUBd,dynrec_sub_dword);
				break;
			case DOP_SBB:
				DRC_ADC_GEN(t_SBBd,dynrec_sbb_dword_simple,dynrec_sbb_dword);
				break;
			case DOP_CMP:
				InvalidateFlags(dynrec_cmp_dword_simple,t_CMPd);
				DRC_INLINE_FLAGS_OR_CALL(t_CMPd,dynrec_cmp_dword);
				break;
			case DOP_XOR:
				InvalidateFlags(dynrec_xor_dword_simple,t_XORd);
				DRC_INLINE_FLAGS_OR_CALL(t_XORd,dynrec_xor_dword);
				break;
			case DOP_AND:
				InvalidateFlags(dynrec_and_dword_simple,t_ANDd);
				DRC_INLINE_FLAGS_OR_CALL(t_ANDd,dynrec_and_dword);
				break;
			case DOP_OR:
				InvalidateFlags(dynrec_or_dword_simple,t_ORd);
				DRC_INLINE_FLAGS_OR_CALL(t_ORd,dynrec_or_dword);
				break;
			case DOP_TEST:
				InvalidateFlags(dynrec_test_dword_simple,t_TESTd);
				DRC_INLINE_FLAGS_OR_CALL(t_TESTd,dynrec_test_dword);
				break;
			default: IllegalOptionDynrec("dyn_dop_dword_gencall");
		}
	} else {
		switch (op) {
			case DOP_ADD:
				InvalidateFlags(dynrec_add_word_simple,t_ADDw);
				DRC_INLINE_FLAGS_OR_CALL(t_ADDw,dynrec_add_word);
				break;
			case DOP_ADC:
				AcquireFlags(FLAG_CF);
				InvalidateFlagsPartially(dynrec_adc_word_simple,t_ADCw);
				gen_call_function_raw(dynrec_adc_word);
				break;
			case DOP_SUB:
				InvalidateFlags(dynrec_sub_word_simple,t_SUBw);
				DRC_INLINE_FLAGS_OR_CALL(t_SUBw,dynrec_sub_word);
				break;
			case DOP_SBB:
				AcquireFlags(FLAG_CF);
				InvalidateFlagsPartially(dynrec_sbb_word_simple,t_SBBw);
				gen_call_function_raw(dynrec_sbb_word);
				break;
			case DOP_CMP:
				InvalidateFlags(dynrec_cmp_word_simple,t_CMPw);
				DRC_INLINE_FLAGS_OR_CALL(t_CMPw,dynrec_cmp_word);
				break;
			case DOP_XOR:
				InvalidateFlags(dynrec_xor_word_simple,t_XORw);
				DRC_INLINE_FLAGS_OR_CALL(t_XORw,dynrec_xor_word);
				break;
			case DOP_AND:
				InvalidateFlags(dynrec_and_word_simple,t_ANDw);
				DRC_INLINE_FLAGS_OR_CALL(t_ANDw,dynrec_and_word);
				break;
			case DOP_OR:
				InvalidateFlags(dynrec_or_word_simple,t_ORw);
				DRC_INLINE_FLAGS_OR_CALL(t_ORw,dynrec_or_word);
				break;
			case DOP_TEST:
				InvalidateFlags(dynrec_test_word_simple,t_TESTw);
				DRC_INLINE_FLAGS_OR_CALL(t_TESTw,dynrec_test_word);
				break;
			default: IllegalOptionDynrec("dyn_dop_word_gencall");
		}
	}
}


// INC and DEC keep the carry flag: it is fetched into the flags register
// before the lazy flags are overwritten. When the lazy flags already come
// from an INC or DEC (or are evaluated), CF is in the flags register
// already, as drc_get_CF() would find after its switch; this is the common
// case in counting loops.
#define DRC_LOAD_CF \
	do { \
		if (!(lflags.type==t_UNKNOWN || (lflags.type>=t_INCb && lflags.type<=t_DECd))) SETFLAGBIT(CF,drc_get_CF()); \
	} while (0)

static uint8_t DRC_CALL_CONV dynrec_inc_byte(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_inc_byte(uint8_t op) {
	DRC_LOAD_CF;
	lf_var1b=op;
	lf_resb=lf_var1b+1;
	lflags.type=t_INCb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_inc_byte_simple(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_inc_byte_simple(uint8_t op) {
	return op+1;
}

static uint8_t DRC_CALL_CONV dynrec_dec_byte(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_dec_byte(uint8_t op) {
	DRC_LOAD_CF;
	lf_var1b=op;
	lf_resb=lf_var1b-1;
	lflags.type=t_DECb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_dec_byte_simple(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_dec_byte_simple(uint8_t op) {
	return op-1;
}

static uint8_t DRC_CALL_CONV dynrec_not_byte(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_not_byte(uint8_t op) {
	return ~op;
}

static uint8_t DRC_CALL_CONV dynrec_neg_byte(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_neg_byte(uint8_t op) {
	lf_var1b=op;
	lf_resb=0-lf_var1b;
	lflags.type=t_NEGb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_neg_byte_simple(uint8_t op) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_neg_byte_simple(uint8_t op) {
	return 0-op;
}

static uint16_t DRC_CALL_CONV dynrec_inc_word(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_inc_word(uint16_t op) {
	DRC_LOAD_CF;
	lf_var1w=op;
	lf_resw=lf_var1w+1;
	lflags.type=t_INCw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_inc_word_simple(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_inc_word_simple(uint16_t op) {
	return op+1;
}

static uint16_t DRC_CALL_CONV dynrec_dec_word(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dec_word(uint16_t op) {
	DRC_LOAD_CF;
	lf_var1w=op;
	lf_resw=lf_var1w-1;
	lflags.type=t_DECw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_dec_word_simple(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dec_word_simple(uint16_t op) {
	return op-1;
}

static uint16_t DRC_CALL_CONV dynrec_not_word(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_not_word(uint16_t op) {
	return ~op;
}

static uint16_t DRC_CALL_CONV dynrec_neg_word(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_neg_word(uint16_t op) {
	lf_var1w=op;
	lf_resw=0-lf_var1w;
	lflags.type=t_NEGw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_neg_word_simple(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_neg_word_simple(uint16_t op) {
	return 0-op;
}

static uint32_t DRC_CALL_CONV dynrec_inc_dword(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_inc_dword(uint32_t op) {
	DRC_LOAD_CF;
	lf_var1d=op;
	lf_resd=lf_var1d+1;
	lflags.type=t_INCd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_inc_dword_simple(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_inc_dword_simple(uint32_t op) {
	return op+1;
}

static uint32_t DRC_CALL_CONV dynrec_dec_dword(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dec_dword(uint32_t op) {
	DRC_LOAD_CF;
	lf_var1d=op;
	lf_resd=lf_var1d-1;
	lflags.type=t_DECd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_dec_dword_simple(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dec_dword_simple(uint32_t op) {
	return op-1;
}

static uint32_t DRC_CALL_CONV dynrec_not_dword(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_not_dword(uint32_t op) {
	return ~op;
}

static uint32_t DRC_CALL_CONV dynrec_neg_dword(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_neg_dword(uint32_t op) {
	lf_var1d=op;
	lf_resd=0-lf_var1d;
	lflags.type=t_NEGd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_neg_dword_simple(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_neg_dword_simple(uint32_t op) {
	return 0-op;
}


static void dyn_sop_byte_gencall(SingleOps op) {
	switch (op) {
		case SOP_INC:
			InvalidateFlagsPartially(dynrec_inc_byte_simple,t_INCb);
			gen_call_function_raw(dynrec_inc_byte);
			break;
		case SOP_DEC:
			InvalidateFlagsPartially(dynrec_dec_byte_simple,t_DECb);
			gen_call_function_raw(dynrec_dec_byte);
			break;
		case SOP_NOT:
			gen_call_function_raw(dynrec_not_byte);
			break;
		case SOP_NEG:
			InvalidateFlags(dynrec_neg_byte_simple,t_NEGb);
			gen_call_function_raw(dynrec_neg_byte);
			break;
		default: IllegalOptionDynrec("dyn_sop_byte_gencall");
	}
}

// for the inline INC and DEC: put the carry flag into the flags register
static uint32_t DRC_CALL_CONV dynrec_load_cf_keep(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_load_cf_keep(uint32_t op) {
	SETFLAGBIT(CF,drc_get_CF());
	return op;
}

// 32-bit INC/DEC inline where the backend can; the length of the sequence
// goes into the queued entry (above the flags type) for when it is cut down
// to the addition
#if defined(DRC_INLINE_LAZY_FLAGS) && defined(DRC_FLAGS_INVALIDATION)
# define DRC_INLINE_INCDEC_OR_CALL(type,func) do { \
		const uint8_t *seq_start=cache.pos; \
		if (gen_inline_flags_incdec(type,dynrec_load_cf_keep,drc_known_type)) \
			mf_functions[mf_functions_num-1].ftype|=(Bitu)((cache.pos-seq_start)/4)<<8; \
		else gen_call_function_raw(func); \
		drc_hf_mf=-1; \
	} while (0)
#else
# define DRC_INLINE_INCDEC_OR_CALL(type,func) gen_call_function_raw(func)
#endif

static void dyn_sop_word_gencall(SingleOps op,bool dword) {
	if (dword) {
		switch (op) {
			case SOP_INC:
				InvalidateFlagsPartially(dynrec_inc_dword_simple,t_INCd);
				DRC_INLINE_INCDEC_OR_CALL(t_INCd,dynrec_inc_dword);
				break;
			case SOP_DEC:
				InvalidateFlagsPartially(dynrec_dec_dword_simple,t_DECd);
				DRC_INLINE_INCDEC_OR_CALL(t_DECd,dynrec_dec_dword);
				break;
			case SOP_NOT:
				gen_call_function_raw(dynrec_not_dword);
				break;
			case SOP_NEG:
				InvalidateFlags(dynrec_neg_dword_simple,t_NEGd);
				gen_call_function_raw(dynrec_neg_dword);
				break;
			default: IllegalOptionDynrec("dyn_sop_dword_gencall");
		}
	} else {
		switch (op) {
			case SOP_INC:
				InvalidateFlagsPartially(dynrec_inc_word_simple,t_INCw);
				gen_call_function_raw(dynrec_inc_word);
				break;
			case SOP_DEC:
				InvalidateFlagsPartially(dynrec_dec_word_simple,t_DECw);
				gen_call_function_raw(dynrec_dec_word);
				break;
			case SOP_NOT:
				gen_call_function_raw(dynrec_not_word);
				break;
			case SOP_NEG:
				InvalidateFlags(dynrec_neg_word_simple,t_NEGw);
				gen_call_function_raw(dynrec_neg_word);
				break;
			default: IllegalOptionDynrec("dyn_sop_word_gencall");
		}
	}
}


static uint8_t DRC_CALL_CONV dynrec_rol_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_rol_byte(uint8_t op1,uint8_t op2) {
	if (!(op2&0x7)) {
		if (op2&0x18) {
			FillFlagsNoCFOF();
			SETFLAGBIT(CF,op1 & 1);
			SETFLAGBIT(OF,(op1 & 1) ^ (op1 >> 7));
		}
		return op1;
	}
	FillFlagsNoCFOF();
	lf_var1b=op1;
	lf_var2b=op2&0x07;
	lf_resb=(lf_var1b << lf_var2b) | (lf_var1b >> (8-lf_var2b));
	SETFLAGBIT(CF,lf_resb & 1);
	SETFLAGBIT(OF,(lf_resb & 1) ^ (lf_resb >> 7));
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_rol_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_rol_byte_simple(uint8_t op1,uint8_t op2) {
	if (!(op2&0x7)) return op1;
	return (op1 << (op2&0x07)) | (op1 >> (8-(op2&0x07)));
}

static uint8_t DRC_CALL_CONV dynrec_ror_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_ror_byte(uint8_t op1,uint8_t op2) {
	if (!(op2&0x7)) {
		if (op2&0x18) {
			FillFlagsNoCFOF();
			SETFLAGBIT(CF,op1>>7);
			SETFLAGBIT(OF,(op1>>7) ^ ((op1>>6) & 1));
		}
		return op1;
	}
	FillFlagsNoCFOF();
	lf_var1b=op1;
	lf_var2b=op2&0x07;
	lf_resb=(lf_var1b >> lf_var2b) | (lf_var1b << (8-lf_var2b));
	SETFLAGBIT(CF,lf_resb & 0x80);
	SETFLAGBIT(OF,(lf_resb ^ (lf_resb<<1)) & 0x80);
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_ror_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_ror_byte_simple(uint8_t op1,uint8_t op2) {
	if (!(op2&0x7)) return op1;
	return (op1 >> (op2&0x07)) | (op1 << (8-(op2&0x07)));
}

static uint8_t DRC_CALL_CONV dynrec_rcl_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_rcl_byte(uint8_t op1,uint8_t op2) {
	if (op2%9) {
		uint8_t cf=(uint8_t)FillFlags()&0x1;
		lf_var1b=op1;
		lf_var2b=op2%9;
		lf_resb=(lf_var1b << lf_var2b) | (cf << (lf_var2b-1)) | (lf_var1b >> (9-lf_var2b));
		SETFLAGBIT(CF,((lf_var1b >> (8-lf_var2b)) & 1));
		SETFLAGBIT(OF,(reg_flags & 1) ^ (lf_resb >> 7));
		return lf_resb;
	} else return op1;
}

static uint8_t DRC_CALL_CONV dynrec_rcr_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_rcr_byte(uint8_t op1,uint8_t op2) {
	if (op2%9) {
		uint8_t cf=(uint8_t)FillFlags()&0x1;
		lf_var1b=op1;
		lf_var2b=op2%9;
	 	lf_resb=(lf_var1b >> lf_var2b) | (cf << (8-lf_var2b)) | (lf_var1b << (9-lf_var2b));					\
		SETFLAGBIT(CF,(lf_var1b >> (lf_var2b - 1)) & 1);
		SETFLAGBIT(OF,(lf_resb ^ (lf_resb<<1)) & 0x80);
		return lf_resb;
	} else return op1;
}

static uint8_t DRC_CALL_CONV dynrec_shl_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_shl_byte(uint8_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=lf_var1b << lf_var2b;
	lflags.type=t_SHLb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_shl_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_shl_byte_simple(uint8_t op1,uint8_t op2) {
	if (!op2) return op1;
	return op1 << op2;
}

static uint8_t DRC_CALL_CONV dynrec_shr_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_shr_byte(uint8_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1b=op1;
	lf_var2b=op2;
	lf_resb=lf_var1b >> lf_var2b;
	lflags.type=t_SHRb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_shr_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_shr_byte_simple(uint8_t op1,uint8_t op2) {
	if (!op2) return op1;
	return op1 >> op2;
}

static uint8_t DRC_CALL_CONV dynrec_sar_byte(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_sar_byte(uint8_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1b=op1;
	lf_var2b=op2;
	if (lf_var2b>8) lf_var2b=8;
    if (lf_var1b & 0x80) {
		lf_resb=(lf_var1b >> lf_var2b)| (0xff << (8 - lf_var2b));
	} else {
		lf_resb=lf_var1b >> lf_var2b;
    }
	lflags.type=t_SARb;
	return lf_resb;
}

static uint8_t DRC_CALL_CONV dynrec_sar_byte_simple(uint8_t op1,uint8_t op2) DRC_FC;
static uint8_t DRC_CALL_CONV dynrec_sar_byte_simple(uint8_t op1,uint8_t op2) {
	if (!op2) return op1;
	if (op2>8) op2=8;
    if (op1 & 0x80) return (op1 >> op2) | (0xff << (8 - op2));
	else return op1 >> op2;
}

static uint16_t DRC_CALL_CONV dynrec_rol_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_rol_word(uint16_t op1,uint8_t op2) {
	if (!(op2&0xf)) {
		if (op2&0x10) {
			FillFlagsNoCFOF();
			SETFLAGBIT(CF,op1 & 1);
			SETFLAGBIT(OF,(op1 & 1) ^ (op1 >> 15));
		}
		return op1;
	}
	FillFlagsNoCFOF();
	lf_var1w=op1;
	lf_var2b=op2&0xf;
	lf_resw=(lf_var1w << lf_var2b) | (lf_var1w >> (16-lf_var2b));
	SETFLAGBIT(CF,lf_resw & 1);
	SETFLAGBIT(OF,(lf_resw & 1) ^ (lf_resw >> 15));
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_rol_word_simple(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_rol_word_simple(uint16_t op1,uint8_t op2) {
	if (!(op2&0xf)) return op1;
	return (op1 << (op2&0xf)) | (op1 >> (16-(op2&0xf)));
}

static uint16_t DRC_CALL_CONV dynrec_ror_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_ror_word(uint16_t op1,uint8_t op2) {
	if (!(op2&0xf)) {
		if (op2&0x10) {
			FillFlagsNoCFOF();
			SETFLAGBIT(CF,op1>>15);
			SETFLAGBIT(OF,(op1>>15) ^ ((op1>>14) & 1));
		}
		return op1;
	}
	FillFlagsNoCFOF();
	lf_var1w=op1;
	lf_var2b=op2&0xf;
	lf_resw=(lf_var1w >> lf_var2b) | (lf_var1w << (16-lf_var2b));
	SETFLAGBIT(CF,lf_resw & 0x8000);
	SETFLAGBIT(OF,(lf_resw ^ (lf_resw<<1)) & 0x8000);
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_ror_word_simple(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_ror_word_simple(uint16_t op1,uint8_t op2) {
	if (!(op2&0xf)) return op1;
	return (op1 >> (op2&0xf)) | (op1 << (16-(op2&0xf)));
}

static uint16_t DRC_CALL_CONV dynrec_rcl_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_rcl_word(uint16_t op1,uint8_t op2) {
	if (op2%17) {
		uint16_t cf=(uint16_t)FillFlags()&0x1;
		lf_var1w=op1;
		lf_var2b=op2%17;
		lf_resw=(lf_var1w << lf_var2b) | (cf << (lf_var2b-1)) | (lf_var1w >> (17-lf_var2b));
		SETFLAGBIT(CF,((lf_var1w >> (16-lf_var2b)) & 1));
		SETFLAGBIT(OF,(reg_flags & 1) ^ (lf_resw >> 15));
		return lf_resw;
	} else return op1;
}

static uint16_t DRC_CALL_CONV dynrec_rcr_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_rcr_word(uint16_t op1,uint8_t op2) {
	if (op2%17) {
		uint16_t cf=(uint16_t)FillFlags()&0x1;
		lf_var1w=op1;
		lf_var2b=op2%17;
	 	lf_resw=(lf_var1w >> lf_var2b) | (cf << (16-lf_var2b)) | (lf_var1w << (17-lf_var2b));
		SETFLAGBIT(CF,(lf_var1w >> (lf_var2b - 1)) & 1);
		SETFLAGBIT(OF,(lf_resw ^ (lf_resw<<1)) & 0x8000);
		return lf_resw;
	} else return op1;
}

static uint16_t DRC_CALL_CONV dynrec_shl_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_shl_word(uint16_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1w=op1;
	lf_var2b=op2;
	lf_resw=lf_var1w << lf_var2b;
	lflags.type=t_SHLw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_shl_word_simple(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_shl_word_simple(uint16_t op1,uint8_t op2) {
	if (!op2) return op1;
	return op1 << op2;
}

static uint16_t DRC_CALL_CONV dynrec_shr_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_shr_word(uint16_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1w=op1;
	lf_var2b=op2;
	lf_resw=lf_var1w >> lf_var2b;
	lflags.type=t_SHRw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_shr_word_simple(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_shr_word_simple(uint16_t op1,uint8_t op2) {
	if (!op2) return op1;
	return op1 >> op2;
}

static uint16_t DRC_CALL_CONV dynrec_sar_word(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_sar_word(uint16_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1w=op1;
	lf_var2b=op2;
	if (lf_var2b>16) lf_var2b=16;
	if (lf_var1w & 0x8000) {
		lf_resw=(lf_var1w >> lf_var2b) | (0xffff << (16 - lf_var2b));
	} else {
		lf_resw=lf_var1w >> lf_var2b;
    }
	lflags.type=t_SARw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_sar_word_simple(uint16_t op1,uint8_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_sar_word_simple(uint16_t op1,uint8_t op2) {
	if (!op2) return op1;
	if (op2>16) op2=16;
	if (op1 & 0x8000) return (op1 >> op2) | (0xffff << (16 - op2));
	else return op1 >> op2;
}

static uint32_t DRC_CALL_CONV dynrec_rol_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_rol_dword(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	FillFlagsNoCFOF();
	lf_var1d=op1;
	lf_var2b=op2;
	lf_resd=(lf_var1d << lf_var2b) | (lf_var1d >> (32-lf_var2b));
	SETFLAGBIT(CF,lf_resd & 1);
	SETFLAGBIT(OF,(lf_resd & 1) ^ (lf_resd >> 31));
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_rol_dword_simple(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_rol_dword_simple(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	return (op1 << op2) | (op1 >> (32-op2));
}

static uint32_t DRC_CALL_CONV dynrec_ror_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_ror_dword(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	FillFlagsNoCFOF();
	lf_var1d=op1;
	lf_var2b=op2;
	lf_resd=(lf_var1d >> lf_var2b) | (lf_var1d << (32-lf_var2b));
	SETFLAGBIT(CF,lf_resd & 0x80000000);
	SETFLAGBIT(OF,(lf_resd ^ (lf_resd<<1)) & 0x80000000);
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_ror_dword_simple(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_ror_dword_simple(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	return (op1 >> op2) | (op1 << (32-op2));
}

static uint32_t DRC_CALL_CONV dynrec_rcl_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_rcl_dword(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	uint32_t cf=(uint32_t)FillFlags()&0x1;
	lf_var1d=op1;
	lf_var2b=op2;
	if (lf_var2b==1) {
		lf_resd=(lf_var1d << 1) | cf;
	} else 	{
		lf_resd=(lf_var1d << lf_var2b) | (cf << (lf_var2b-1)) | (lf_var1d >> (33-lf_var2b));
	}
	SETFLAGBIT(CF,((lf_var1d >> (32-lf_var2b)) & 1));
	SETFLAGBIT(OF,(reg_flags & 1) ^ (lf_resd >> 31));
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_rcr_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_rcr_dword(uint32_t op1,uint8_t op2) {
	if (op2) {
		uint32_t cf=(uint32_t)FillFlags()&0x1;
		lf_var1d=op1;
		lf_var2b=op2;
		if (lf_var2b==1) {
			lf_resd=lf_var1d >> 1 | cf << 31;
		} else {
 			lf_resd=(lf_var1d >> lf_var2b) | (cf << (32-lf_var2b)) | (lf_var1d << (33-lf_var2b));
		}
		SETFLAGBIT(CF,(lf_var1d >> (lf_var2b - 1)) & 1);
		SETFLAGBIT(OF,(lf_resd ^ (lf_resd<<1)) & 0x80000000);
		return lf_resd;
	} else return op1;
}

static uint32_t DRC_CALL_CONV dynrec_shl_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_shl_dword(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1d=op1;
	lf_var2b=op2;
	lf_resd=lf_var1d << lf_var2b;
	lflags.type=t_SHLd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_shl_dword_simple(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_shl_dword_simple(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	return op1 << op2;
}

static uint32_t DRC_CALL_CONV dynrec_shr_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_shr_dword(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var1d=op1;
	lf_var2b=op2;
	lf_resd=lf_var1d >> lf_var2b;
	lflags.type=t_SHRd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_shr_dword_simple(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_shr_dword_simple(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	return op1 >> op2;
}

static uint32_t DRC_CALL_CONV dynrec_sar_dword(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_sar_dword(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	lf_var2b=op2;
	lf_var1d=op1;
	if (lf_var1d & 0x80000000) {
		lf_resd=(lf_var1d >> lf_var2b) | (0xffffffff << (32 - lf_var2b));
	} else {
		lf_resd=lf_var1d >> lf_var2b;
    }
	lflags.type=t_SARd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_sar_dword_simple(uint32_t op1,uint8_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_sar_dword_simple(uint32_t op1,uint8_t op2) {
	if (!op2) return op1;
	if (op1 & 0x80000000) return (op1 >> op2) | (0xffffffff << (32 - op2));
	else return op1 >> op2;
}

static void dyn_shift_byte_gencall(ShiftOps op) {
	switch (op) {
		case SHIFT_ROL:
			InvalidateFlagsPartially(dynrec_rol_byte_simple,t_ROLb);
			gen_call_function_raw(dynrec_rol_byte);
			break;
		case SHIFT_ROR:
			InvalidateFlagsPartially(dynrec_ror_byte_simple,t_RORb);
			gen_call_function_raw(dynrec_ror_byte);
			break;
		case SHIFT_RCL:
			AcquireFlags(FLAG_CF);
			gen_call_function_raw(dynrec_rcl_byte);
			break;
		case SHIFT_RCR:
			AcquireFlags(FLAG_CF);
			gen_call_function_raw(dynrec_rcr_byte);
			break;
		case SHIFT_SHL:
		case SHIFT_SAL:
			InvalidateFlagsPartially(dynrec_shl_byte_simple,t_SHLb);
			gen_call_function_raw(dynrec_shl_byte);
			break;
		case SHIFT_SHR:
			InvalidateFlagsPartially(dynrec_shr_byte_simple,t_SHRb);
			gen_call_function_raw(dynrec_shr_byte);
			break;
		case SHIFT_SAR:
			InvalidateFlagsPartially(dynrec_sar_byte_simple,t_SARb);
			gen_call_function_raw(dynrec_sar_byte);
			break;
		default: IllegalOptionDynrec("dyn_shift_byte_gencall");
	}
}

// count: the shift count when it is a constant that is not 0, otherwise 0
static void dyn_shift_word_gencall(ShiftOps op,bool dword,Bitu count=0) {
#if defined(DRC_INLINE_LAZY_FLAGS) && defined(DRC_FLAGS_INVALIDATION)
	if (dword && count) {
		// SHL, SHR and SAR by a constant set all the flags: inline, with
		// the host's flags for a jump or a carry that follows
		Bitu type=0;
		void *simple=NULL;
		switch (op) {
			case SHIFT_SHL: case SHIFT_SAL: type=t_SHLd; simple=(void*)(uintptr_t)dynrec_shl_dword_simple; break;
			case SHIFT_SHR: type=t_SHRd; simple=(void*)(uintptr_t)dynrec_shr_dword_simple; break;
			case SHIFT_SAR: type=t_SARd; simple=(void*)(uintptr_t)dynrec_sar_dword_simple; break;
			default: break;
		}
		if (type && gen_inline_shift_ok(type,count)) {
			InvalidateFlags(simple,type|(count<<8));
			gen_inline_flags_shift(type,count);
			drc_hf_mf=(int)mf_functions_num-1;
			return;
		}
	}
#else
	(void)count;
#endif
	if (dword) {
		switch (op) {
			case SHIFT_ROL:
				InvalidateFlagsPartially(dynrec_rol_dword_simple,t_ROLd);
				gen_call_function_raw(dynrec_rol_dword);
				break;
			case SHIFT_ROR:
				InvalidateFlagsPartially(dynrec_ror_dword_simple,t_RORd);
				gen_call_function_raw(dynrec_ror_dword);
				break;
			case SHIFT_RCL:
				AcquireFlags(FLAG_CF);
				gen_call_function_raw(dynrec_rcl_dword);
				break;
			case SHIFT_RCR:
				AcquireFlags(FLAG_CF);
				gen_call_function_raw(dynrec_rcr_dword);
				break;
			case SHIFT_SHL:
			case SHIFT_SAL:
				InvalidateFlagsPartially(dynrec_shl_dword_simple,t_SHLd);
				gen_call_function_raw(dynrec_shl_dword);
				break;
			case SHIFT_SHR:
				InvalidateFlagsPartially(dynrec_shr_dword_simple,t_SHRd);
				gen_call_function_raw(dynrec_shr_dword);
				break;
			case SHIFT_SAR:
				InvalidateFlagsPartially(dynrec_sar_dword_simple,t_SARd);
				gen_call_function_raw(dynrec_sar_dword);
				break;
			default: IllegalOptionDynrec("dyn_shift_dword_gencall");
		}
	} else {
		switch (op) {
			case SHIFT_ROL:
				InvalidateFlagsPartially(dynrec_rol_word_simple,t_ROLw);
				gen_call_function_raw(dynrec_rol_word);
				break;
			case SHIFT_ROR:
				InvalidateFlagsPartially(dynrec_ror_word_simple,t_RORw);
				gen_call_function_raw(dynrec_ror_word);
				break;
			case SHIFT_RCL:
				AcquireFlags(FLAG_CF);
				gen_call_function_raw(dynrec_rcl_word);
				break;
			case SHIFT_RCR:
				AcquireFlags(FLAG_CF);
				gen_call_function_raw(dynrec_rcr_word);
				break;
			case SHIFT_SHL:
			case SHIFT_SAL:
				InvalidateFlagsPartially(dynrec_shl_word_simple,t_SHLw);
				gen_call_function_raw(dynrec_shl_word);
				break;
			case SHIFT_SHR:
				InvalidateFlagsPartially(dynrec_shr_word_simple,t_SHRw);
				gen_call_function_raw(dynrec_shr_word);
				break;
			case SHIFT_SAR:
				InvalidateFlagsPartially(dynrec_sar_word_simple,t_SARw);
				gen_call_function_raw(dynrec_sar_word);
				break;
			default: IllegalOptionDynrec("dyn_shift_word_gencall");
		}
	}
}

static uint16_t DRC_CALL_CONV dynrec_dshl_word(uint16_t op1,uint16_t op2,uint8_t op3) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dshl_word(uint16_t op1,uint16_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	lf_var2b=val;
	lf_var1d=(op1<<16)|op2;
	uint32_t tempd=lf_var1d << lf_var2b;
  	if (lf_var2b>16) tempd |= (op2 << (lf_var2b - 16));
	lf_resw=(uint16_t)(tempd >> 16);
	lflags.type=t_DSHLw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_dshl_word_simple(uint16_t op1,uint16_t op2,uint8_t op3) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dshl_word_simple(uint16_t op1,uint16_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	uint32_t tempd=(uint32_t)((((uint32_t)op1)<<16)|op2) << val;
  	if (val>16) tempd |= (op2 << (val - 16));
	return (uint16_t)(tempd >> 16);
}

static uint32_t DRC_CALL_CONV dynrec_dshl_dword(uint32_t op1,uint32_t op2,uint8_t op3) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dshl_dword(uint32_t op1,uint32_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	lf_var2b=val;
	lf_var1d=op1;
	lf_resd=(lf_var1d << lf_var2b) | (op2 >> (32-lf_var2b));
	lflags.type=t_DSHLd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_dshl_dword_simple(uint32_t op1,uint32_t op2,uint8_t op3) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dshl_dword_simple(uint32_t op1,uint32_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	return (op1 << val) | (op2 >> (32-val));
}

static uint16_t DRC_CALL_CONV dynrec_dshr_word(uint16_t op1,uint16_t op2,uint8_t op3) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dshr_word(uint16_t op1,uint16_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	lf_var2b=val;
	lf_var1d=(op2<<16)|op1;
	uint32_t tempd=lf_var1d >> lf_var2b;
  	if (lf_var2b>16) tempd |= (op2 << (32-lf_var2b ));
	lf_resw=(uint16_t)(tempd);
	lflags.type=t_DSHRw;
	return lf_resw;
}

static uint16_t DRC_CALL_CONV dynrec_dshr_word_simple(uint16_t op1,uint16_t op2,uint8_t op3) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dshr_word_simple(uint16_t op1,uint16_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	uint32_t tempd=(uint32_t)((((uint32_t)op2)<<16)|op1) >> val;
  	if (val>16) tempd |= (op2 << (32-val));
	return (uint16_t)(tempd);
}

static uint32_t DRC_CALL_CONV dynrec_dshr_dword(uint32_t op1,uint32_t op2,uint8_t op3) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dshr_dword(uint32_t op1,uint32_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	lf_var2b=val;
	lf_var1d=op1;
	lf_resd=(lf_var1d >> lf_var2b) | (op2 << (32-lf_var2b));
	lflags.type=t_DSHRd;
	return lf_resd;
}

static uint32_t DRC_CALL_CONV dynrec_dshr_dword_simple(uint32_t op1,uint32_t op2,uint8_t op3) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dshr_dword_simple(uint32_t op1,uint32_t op2,uint8_t op3) {
	uint8_t val=op3 & 0x1f;
	if (!val) return op1;
	return (op1 >> val) | (op2 << (32-val));
}

static void dyn_dpshift_word_gencall(bool left) {
	if (left) {
		DRC_PTR_SIZE_IM proc_addr=gen_call_function_R3(dynrec_dshl_word,FC_OP3);
		InvalidateFlagsPartially(dynrec_dshl_word_simple,proc_addr,t_DSHLw);
	} else {
		DRC_PTR_SIZE_IM proc_addr=gen_call_function_R3(dynrec_dshr_word,FC_OP3);
		InvalidateFlagsPartially(dynrec_dshr_word_simple,proc_addr,t_DSHRw);
	}
}

// count: the shift count when it is an immediate value, otherwise 0. A
// backend that defines DRC_INLINE_DSHIFT gets it in the bits above the
// lazy flags type, and can shift inline when the flags are not needed.
static void dyn_dpshift_dword_gencall(bool left,Bitu count=0) {
#ifdef DRC_INLINE_DSHIFT
	count=(count&0x1f)<<8;
#else
	count=0;
#endif
	if (left) {
		DRC_PTR_SIZE_IM proc_addr=gen_call_function_R3(dynrec_dshl_dword,FC_OP3);
		InvalidateFlagsPartially(dynrec_dshl_dword_simple,proc_addr,t_DSHLd|count);
	} else {
		DRC_PTR_SIZE_IM proc_addr=gen_call_function_R3(dynrec_dshr_dword,FC_OP3);
		InvalidateFlagsPartially(dynrec_dshr_dword_simple,proc_addr,t_DSHRd|count);
	}
}



static uint32_t DRC_CALL_CONV dynrec_get_of(void)		DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_of(void)		{ return TFLG_O; }
static uint32_t DRC_CALL_CONV dynrec_get_nof(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_nof(void)	{ return TFLG_NO; }
static uint32_t DRC_CALL_CONV dynrec_get_cf(void)		DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_cf(void)		{ return TFLG_B; }
static uint32_t DRC_CALL_CONV dynrec_get_ncf(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_ncf(void)	{ return TFLG_NB; }
static uint32_t DRC_CALL_CONV dynrec_get_zf(void)		DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_zf(void)		{ return TFLG_Z; }
static uint32_t DRC_CALL_CONV dynrec_get_nzf(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_nzf(void)	{ return TFLG_NZ; }
static uint32_t DRC_CALL_CONV dynrec_get_sf(void)		DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_sf(void)		{ return TFLG_S; }
static uint32_t DRC_CALL_CONV dynrec_get_nsf(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_nsf(void)	{ return TFLG_NS; }
static uint32_t DRC_CALL_CONV dynrec_get_pf(void)		DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_pf(void)		{ return TFLG_P; }
static uint32_t DRC_CALL_CONV dynrec_get_npf(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_npf(void)	{ return TFLG_NP; }

static uint32_t DRC_CALL_CONV dynrec_get_cf_or_zf(void)			DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_cf_or_zf(void)			{ return TFLG_BE; }
static uint32_t DRC_CALL_CONV dynrec_get_ncf_and_nzf(void)		DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_ncf_and_nzf(void)		{ return TFLG_NBE; }
static uint32_t DRC_CALL_CONV dynrec_get_sf_neq_of(void)			DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_sf_neq_of(void)			{ return TFLG_L; }
static uint32_t DRC_CALL_CONV dynrec_get_sf_eq_of(void)			DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_sf_eq_of(void)			{ return TFLG_NL; }
static uint32_t DRC_CALL_CONV dynrec_get_zf_or_sf_neq_of(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_zf_or_sf_neq_of(void)	{ return TFLG_LE; }
static uint32_t DRC_CALL_CONV dynrec_get_nzf_and_sf_eq_of(void)	DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_get_nzf_and_sf_eq_of(void)	{ return TFLG_NLE; }


static void dyn_branchflag_to_reg(BranchTypes btype) {
	switch (btype) {
		case BR_O:gen_call_function_raw(dynrec_get_of);break;
		case BR_NO:gen_call_function_raw(dynrec_get_nof);break;
		case BR_B:gen_call_function_raw(dynrec_get_cf);break;
		case BR_NB:gen_call_function_raw(dynrec_get_ncf);break;
		case BR_Z:gen_call_function_raw(dynrec_get_zf);break;
		case BR_NZ:gen_call_function_raw(dynrec_get_nzf);break;
		case BR_BE:gen_call_function_raw(dynrec_get_cf_or_zf);break;
		case BR_NBE:gen_call_function_raw(dynrec_get_ncf_and_nzf);break;

		case BR_S:gen_call_function_raw(dynrec_get_sf);break;
		case BR_NS:gen_call_function_raw(dynrec_get_nsf);break;
		case BR_P:gen_call_function_raw(dynrec_get_pf);break;
		case BR_NP:gen_call_function_raw(dynrec_get_npf);break;
		case BR_L:gen_call_function_raw(dynrec_get_sf_neq_of);break;
		case BR_NL:gen_call_function_raw(dynrec_get_sf_eq_of);break;
		case BR_LE:gen_call_function_raw(dynrec_get_zf_or_sf_neq_of);break;
		case BR_NLE:gen_call_function_raw(dynrec_get_nzf_and_sf_eq_of);break;
	}
}


#if (C_TARGETCPU == ARMV7LE)
/* A conditional jump right after an instruction whose lazy-flags type is
 * known: compare the operands (or test the result) that instruction left in
 * lflags with the host's own compare, and branch on the host's flags.
 * Emits the code and returns the position of the branch that is taken when
 * the x86 condition holds (for gen_fill_branch); returns 0 and emits
 * nothing when this type and condition are not handled.
 *
 * Operands of byte and word operations are shifted to the top of the
 * register, where the host's N, Z, C and V mean the same as for the narrow
 * operation. After a host compare a - b: x86 CF (borrow) is the host's C
 * clear; SF, ZF and OF are N, Z and V. */
static DRC_PTR_SIZE_IM dyn_branch_on_known_flags(BranchTypes btype,Bitu type) {
	enum { K_SUB, K_LOGIC, K_RES } kind;
	uint32_t shift, cond;

	switch (type) {
		case t_CMPb: case t_SUBb: kind=K_SUB; shift=24; break;
		case t_CMPw: case t_SUBw: kind=K_SUB; shift=16; break;
		case t_CMPd: case t_SUBd: kind=K_SUB; shift=0; break;
		case t_TESTb: case t_ANDb: case t_ORb: case t_XORb: kind=K_LOGIC; shift=24; break;
		case t_TESTw: case t_ANDw: case t_ORw: case t_XORw: kind=K_LOGIC; shift=16; break;
		case t_TESTd: case t_ANDd: case t_ORd: case t_XORd: kind=K_LOGIC; shift=0; break;
		case t_ADDb: case t_INCb: case t_DECb: kind=K_RES; shift=24; break;
		case t_ADDw: case t_INCw: case t_DECw: kind=K_RES; shift=16; break;
		case t_ADDd: case t_INCd: case t_DECd: kind=K_RES; shift=0; break;
		default: return 0;
	}
	// host condition codes: EQ 0, NE 1, CS 2, CC 3, MI 4, PL 5, VS 6, VC 7,
	// HI 8, LS 9, GE 10, LT 11, GT 12, LE 13
	if (kind==K_SUB) {
		switch (btype) {
			case BR_O: cond=6; break;	case BR_NO: cond=7; break;
			case BR_B: cond=3; break;	case BR_NB: cond=2; break;
			case BR_Z: cond=0; break;	case BR_NZ: cond=1; break;
			case BR_BE: cond=9; break;	case BR_NBE: cond=8; break;
			case BR_S: cond=4; break;	case BR_NS: cond=5; break;
			case BR_L: cond=11; break;	case BR_NL: cond=10; break;
			case BR_LE: cond=13; break;	case BR_NLE: cond=12; break;
			default: return 0;	// parity
		}
	} else if (kind==K_LOGIC) {
		// CF and OF are clear: compare the result with zero
		switch (btype) {
			case BR_Z: case BR_BE: cond=0; break;
			case BR_NZ: case BR_NBE: cond=1; break;
			case BR_S: case BR_L: cond=4; break;
			case BR_NS: case BR_NL: cond=5; break;
			case BR_LE: cond=13; break;	case BR_NLE: cond=12; break;
			default: return 0;
		}
	} else {
		// only the flags that depend on the result alone
		switch (btype) {
			case BR_Z: cond=0; break;	case BR_NZ: cond=1; break;
			case BR_S: cond=4; break;	case BR_NS: cond=5; break;
			default: return 0;
		}
	}

	intptr_t off=0;
	HostReg base=FC_REGS_ADDR;
	if (!drc_lflags_offset(&off)) {
		off=0;
		base=temp1;
		gen_mov_dword_to_reg_imm(temp1,(uint32_t)&lflags);
	}
	if (kind==K_SUB) {
		cache_addd( LDR_IMM(HOST_a1,base,off+offsetof(LazyFlags,var1)) );
		cache_addd( LDR_IMM(HOST_a2,base,off+offsetof(LazyFlags,var2)) );
		if (shift) cache_addd( MOV_REG_LSL_IMM(HOST_a1,HOST_a1,shift) );
		cache_addd( 0xe1500000u + (HOST_a1 << 16) + HOST_a2 + (shift << 7) );	// cmp a1, a2, lsl #shift
	} else {
		cache_addd( LDR_IMM(HOST_a1,base,off+offsetof(LazyFlags,res)) );
		if (shift) cache_addd( MOV_REG_LSL_IMM(HOST_a1,HOST_a1,shift) );
		cache_addd( CMP_IMM(HOST_a1,0,0) );
	}
	cache_addd( (cond << 28) | 0x0a000000u );	// b<cond> taken
	return (DRC_PTR_SIZE_IM)cache.pos-4;
}
#define DRC_BRANCH_ON_KNOWN_FLAGS 1
#endif

static void DRC_CALL_CONV dynrec_mul_byte(uint8_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_mul_byte(uint8_t op) {
	FillFlagsNoCFOF();
	reg_ax=reg_al*op;
	SETFLAGBIT(ZF,reg_al == 0);
	if (reg_ax & 0xff00) {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	} else {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	}
}

static void DRC_CALL_CONV dynrec_imul_byte(uint8_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_imul_byte(uint8_t op) {
	FillFlagsNoCFOF();
	reg_ax=((int8_t)reg_al) * ((int8_t)op);
	if ((reg_ax & 0xff80)==0xff80 || (reg_ax & 0xff80)==0x0000) {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	} else {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	}
}

static void DRC_CALL_CONV dynrec_mul_word(uint16_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_mul_word(uint16_t op) {
	FillFlagsNoCFOF();
	Bitu tempu=(Bitu)reg_ax*(Bitu)op;
	reg_ax=(uint16_t)(tempu);
	reg_dx=(uint16_t)(tempu >> 16);
	SETFLAGBIT(ZF,reg_ax == 0);
	if (reg_dx) {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	} else {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	}
}

static void DRC_CALL_CONV dynrec_imul_word(uint16_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_imul_word(uint16_t op) {
	FillFlagsNoCFOF();
	Bits temps=Bits((int16_t)reg_ax)*Bits((int16_t)op);
	reg_ax=(int16_t)(temps);
	reg_dx=(int16_t)(temps >> 16);
	if (((temps & 0xffff8000)==0xffff8000 || (temps & 0xffff8000)==0x0000)) {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	} else {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	}
}

static void DRC_CALL_CONV dynrec_mul_dword(uint32_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_mul_dword(uint32_t op) {
	FillFlagsNoCFOF();
	uint64_t tempu=(uint64_t)reg_eax*(uint64_t)op;
	reg_eax=(uint32_t)(tempu);
	reg_edx=(uint32_t)(tempu >> 32);
	SETFLAGBIT(ZF,reg_eax == 0);
	if (reg_edx) {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	} else {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	}
}

// MUL and IMUL without the flags, for when the next instructions overwrite
// them before anything reads them (the full versions first have to evaluate
// the lazy flags, because they keep the ones they do not define).
static void DRC_CALL_CONV dynrec_mul_dword_simple(uint32_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_mul_dword_simple(uint32_t op) {
	uint64_t tempu=(uint64_t)reg_eax*(uint64_t)op;
	reg_eax=(uint32_t)(tempu);
	reg_edx=(uint32_t)(tempu >> 32);
}

static void DRC_CALL_CONV dynrec_imul_dword_simple(uint32_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_imul_dword_simple(uint32_t op) {
	int64_t temps=((int64_t)((int32_t)reg_eax))*((int64_t)((int32_t)op));
	reg_eax=(uint32_t)(temps);
	reg_edx=(uint32_t)(temps >> 32);
}

static uint32_t DRC_CALL_CONV dynrec_dimul_dword_simple(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dimul_dword_simple(uint32_t op1,uint32_t op2) {
	return op1*op2;
}

static uint16_t DRC_CALL_CONV dynrec_dimul_word_simple(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dimul_word_simple(uint16_t op1,uint16_t op2) {
	return (uint16_t)(op1*op2);
}

static void DRC_CALL_CONV dynrec_imul_dword(uint32_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_imul_dword(uint32_t op) {
	FillFlagsNoCFOF();
	int64_t temps=((int64_t)((int32_t)reg_eax))*((int64_t)((int32_t)op));
	reg_eax=(uint32_t)(temps);
	reg_edx=(uint32_t)(temps >> 32);
	if ((reg_edx==0xffffffff) && (reg_eax & 0x80000000) ) {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	} else if ( (reg_edx==0x00000000) && (reg_eax< 0x80000000) ) {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	} else {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	}
}


static bool DRC_CALL_CONV dynrec_div_byte(uint8_t op) DRC_FC;
static bool DRC_CALL_CONV dynrec_div_byte(uint8_t op) {
	Bitu val=op;
	if (val==0) return CPU_PrepareException(0,0);
	Bitu quo=reg_ax / val;
	uint8_t rem=(uint8_t)(reg_ax % val);
	uint8_t quo8=(uint8_t)(quo&0xff);
	if (quo>0xff) return CPU_PrepareException(0,0);
	reg_ah=rem;
	reg_al=quo8;
	return false;
}

static bool DRC_CALL_CONV dynrec_idiv_byte(uint8_t op) DRC_FC;
static bool DRC_CALL_CONV dynrec_idiv_byte(uint8_t op) {
	Bits val=(int8_t)op;
	if (val==0) return CPU_PrepareException(0,0);
	Bits quo=((int16_t)reg_ax) / val;
	int8_t rem=(int8_t)((int16_t)reg_ax % val);
	int8_t quo8s=(int8_t)(quo&0xff);
	if (quo!=(int16_t)quo8s) return CPU_PrepareException(0,0);
	reg_ah=rem;
	reg_al=quo8s;
	return false;
}

// Division is a library routine on hosts without a divide instruction (32-bit
// ARM before ARMv7VE; the 64-bit by 32-bit one is long everywhere on 32-bit
// ARM). With a hardware FPU, DIV and IDIV are done there from an estimate in
// double precision that one multiplication puts right.
#if !defined(DRC_FAST_DIV64)
# if defined(__arm__) && defined(__VFP_FP__) && !defined(__SOFTFP__)
#  define DRC_FAST_DIV64 1
# else
#  define DRC_FAST_DIV64 0
# endif
#endif

#if DRC_FAST_DIV64
// hi:lo / d for hi < d (so the quotient fits in 32 bits)
static INLINE uint32_t drc_udiv64_32(uint32_t hi,uint32_t lo,uint32_t d,uint32_t *rem) {
	// the estimate is within one of the quotient: the dividend is rounded
	// to 53 bits and the division is correctly rounded, which moves a
	// quotient below 2^32 by far less than one
	const double qd=((double)hi*4294967296.0+(double)lo)/(double)d;
	uint32_t q=(qd>=4294967295.0) ? 0xffffffffu : (uint32_t)qd;
	const uint64_t n=(((uint64_t)hi)<<32)|lo;
	int64_t r=(int64_t)(n-(uint64_t)q*d);
	if (r<0) { q--; r+=d; }
	else if (r>=(int64_t)d) { q++; r-=d; }
	*rem=(uint32_t)r;
	return q;
}
#endif

#if DRC_FAST_DIV64
static INLINE uint32_t drc_udiv32(uint32_t n,uint32_t d,uint32_t *rem) {
	return drc_udiv64_32(0,n,d,rem);
}
// d is not 0; the most negative number divided by -1 gives the most negative number
static INLINE int32_t drc_sdiv32(int32_t n,int32_t d,int32_t *rem) {
	uint32_t ur;
	const uint32_t uq=drc_udiv32(n<0 ? 0u-(uint32_t)n : (uint32_t)n,d<0 ? 0u-(uint32_t)d : (uint32_t)d,&ur);
	*rem=(int32_t)(n<0 ? 0u-ur : ur);
	return (int32_t)(((n<0)!=(d<0)) ? 0u-uq : uq);
}
#else
static INLINE uint32_t drc_udiv32(uint32_t n,uint32_t d,uint32_t *rem) { *rem=n%d; return n/d; }
static INLINE int32_t drc_sdiv32(int32_t n,int32_t d,int32_t *rem) { *rem=n%d; return n/d; }
#endif

static bool DRC_CALL_CONV dynrec_div_word(uint16_t op) DRC_FC;
static bool DRC_CALL_CONV dynrec_div_word(uint16_t op) {
	Bitu val=op;
	if (val==0)	return CPU_PrepareException(0,0);
	Bitu num=((uint32_t)reg_dx<<16)|reg_ax;
	uint32_t rem32;
	Bitu quo=drc_udiv32((uint32_t)num,(uint32_t)val,&rem32);
	uint16_t rem=(uint16_t)rem32;
	uint16_t quo16=(uint16_t)(quo&0xffff);
	if (quo!=(uint32_t)quo16) return CPU_PrepareException(0,0);
	reg_dx=rem;
	reg_ax=quo16;
	return false;
}

static bool DRC_CALL_CONV dynrec_idiv_word(uint16_t op) DRC_FC;
static bool DRC_CALL_CONV dynrec_idiv_word(uint16_t op) {
	Bits val=(int16_t)op;
	if (val==0) return CPU_PrepareException(0,0);
	Bits num=(int32_t)((reg_dx<<16)|reg_ax);
	int32_t rem32;
	Bits quo=drc_sdiv32((int32_t)num,(int32_t)val,&rem32);
	int16_t rem=(int16_t)rem32;
	int16_t quo16s=(int16_t)quo;
	if (quo!=(int32_t)quo16s) return CPU_PrepareException(0,0);
	reg_dx=rem;
	reg_ax=quo16s;
	return false;
}

static bool DRC_CALL_CONV dynrec_div_dword(uint32_t op) DRC_FC;
static bool DRC_CALL_CONV dynrec_div_dword(uint32_t op) {
	Bitu val=op;
	if (val==0) return CPU_PrepareException(0,0);
#if DRC_FAST_DIV64
	if (reg_edx>=op) return CPU_PrepareException(0,0);	// the quotient needs more than 32 bits
	uint32_t rem;
	reg_eax=drc_udiv64_32(reg_edx,reg_eax,op,&rem);
	reg_edx=rem;
	return false;
#else
	uint64_t num=(((uint64_t)reg_edx)<<32)|reg_eax;
	uint64_t quo=num/val;
	uint32_t rem=(uint32_t)(num % val);
	uint32_t quo32=(uint32_t)(quo&0xffffffff);
	if (quo!=(uint64_t)quo32) return CPU_PrepareException(0,0);
	reg_edx=rem;
	reg_eax=quo32;
	return false;
#endif
}

static bool DRC_CALL_CONV dynrec_idiv_dword(uint32_t op) DRC_FC;
static bool DRC_CALL_CONV dynrec_idiv_dword(uint32_t op) {
	Bits val=(int32_t)op;
	if (val==0) return CPU_PrepareException(0,0);
#if DRC_FAST_DIV64
	{
		const bool nneg=(int32_t)reg_edx<0;
		const bool dneg=val<0;
		uint64_t un=(((uint64_t)reg_edx)<<32)|reg_eax;
		if (nneg) un=0-un;
		const uint32_t ud=dneg ? 0u-(uint32_t)op : (uint32_t)op;
		if ((uint32_t)(un>>32)>=ud) return CPU_PrepareException(0,0);
		uint32_t urem;
		const uint32_t uquo=drc_udiv64_32((uint32_t)(un>>32),(uint32_t)un,ud,&urem);
		if (nneg!=dneg) {
			if (uquo>0x80000000u) return CPU_PrepareException(0,0);
			reg_eax=0u-uquo;
		} else {
			if (uquo>0x7fffffffu) return CPU_PrepareException(0,0);
			reg_eax=uquo;
		}
		reg_edx=nneg ? 0u-urem : urem;
		return false;
	}
#endif
	int64_t num=(((uint64_t)reg_edx)<<32)|reg_eax;	
	int64_t quo=num/val;
	int32_t rem=(int32_t)(num % val);
	int32_t quo32s=(int32_t)(quo&0xffffffff);
	if (quo!=(int64_t)quo32s) return CPU_PrepareException(0,0);
	reg_edx=rem;
	reg_eax=quo32s;
	return false;
}


static uint16_t DRC_CALL_CONV dynrec_dimul_word(uint16_t op1,uint16_t op2) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_dimul_word(uint16_t op1,uint16_t op2) {
	FillFlagsNoCFOF();
	Bits res=Bits((int16_t)op1) * Bits((int16_t)op2);
	if ((res>=-32768)  && (res<=32767)) {	// the limits themselves fit (as in the normal core)
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	} else {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	}
	return (uint16_t)(res & 0xffff);
}

static uint32_t DRC_CALL_CONV dynrec_dimul_dword(uint32_t op1,uint32_t op2) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_dimul_dword(uint32_t op1,uint32_t op2) {
	FillFlagsNoCFOF();
	int64_t res=((int64_t)((int32_t)op1))*((int64_t)((int32_t)op2));
	if ((res>=-((int64_t)(2147483647)+1)) && (res<=(int64_t)2147483647)) {
		SETFLAGBIT(CF,false);
		SETFLAGBIT(OF,false);
	} else {
		SETFLAGBIT(CF,true);
		SETFLAGBIT(OF,true);
	}
	return (int32_t)res;
}



static uint16_t DRC_CALL_CONV dynrec_cbw(uint8_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_cbw(uint8_t op) {
	return (int8_t)op;
}

static uint32_t DRC_CALL_CONV dynrec_cwde(uint16_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_cwde(uint16_t op) {
	return (int16_t)op;
}

static uint16_t DRC_CALL_CONV dynrec_cwd(uint16_t op) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_cwd(uint16_t op) {
	if (op & 0x8000) return 0xffff;
	else return 0;
}

static uint32_t DRC_CALL_CONV dynrec_cdq(uint32_t op) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_cdq(uint32_t op) {
	if (op & 0x80000000) return 0xffffffff;
	else return 0;
}


static void DRC_CALL_CONV dynrec_sahf(uint16_t op) DRC_FC;
static void DRC_CALL_CONV dynrec_sahf(uint16_t op) {
	SETFLAGBIT(OF,get_OF());
	lflags.type=t_UNKNOWN;
	CPU_SetFlags(op>>8,FMASK_NORMAL & 0xff);
}


static void DRC_CALL_CONV dynrec_cmc(void) DRC_FC;
static void DRC_CALL_CONV dynrec_cmc(void) {
	FillFlags();
	SETFLAGBIT(CF,!(reg_flags & FLAG_CF));
}
static void DRC_CALL_CONV dynrec_clc(void) DRC_FC;
static void DRC_CALL_CONV dynrec_clc(void) {
	FillFlags();
	SETFLAGBIT(CF,false);
}
static void DRC_CALL_CONV dynrec_stc(void) DRC_FC;
static void DRC_CALL_CONV dynrec_stc(void) {
	FillFlags();
	SETFLAGBIT(CF,true);
}
// BT, BTS, BTR, BTC: the bit (0..31, the caller has masked it) goes to the
// carry flag and nothing else changes in the flags, as in the normal core;
// the last three return the value with the bit changed
static void DRC_CALL_CONV dynrec_bt(uint32_t value,uint32_t bit) DRC_FC;
static void DRC_CALL_CONV dynrec_bt(uint32_t value,uint32_t bit) {
	FillFlags();
	SETFLAGBIT(CF,(value>>bit)&1u);
}
static uint32_t DRC_CALL_CONV dynrec_bts(uint32_t value,uint32_t bit) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_bts(uint32_t value,uint32_t bit) {
	FillFlags();
	SETFLAGBIT(CF,(value>>bit)&1u);
	return value|(1u<<bit);
}
static uint32_t DRC_CALL_CONV dynrec_btr(uint32_t value,uint32_t bit) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_btr(uint32_t value,uint32_t bit) {
	FillFlags();
	SETFLAGBIT(CF,(value>>bit)&1u);
	return value&~(1u<<bit);
}
static uint32_t DRC_CALL_CONV dynrec_btc(uint32_t value,uint32_t bit) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_btc(uint32_t value,uint32_t bit) {
	FillFlags();
	SETFLAGBIT(CF,(value>>bit)&1u);
	return value^(1u<<bit);
}
// with the bit number in a register and the operand in memory, the number
// also selects the word (dword) of memory
static uint32_t DRC_CALL_CONV dynrec_bt_ea_word(uint32_t ea,uint32_t index) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_bt_ea_word(uint32_t ea,uint32_t index) {
	return ea+(uint32_t)((((int16_t)index)>>4)*2);
}
static uint32_t DRC_CALL_CONV dynrec_bt_ea_dword(uint32_t ea,uint32_t index) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_bt_ea_dword(uint32_t ea,uint32_t index) {
	return ea+(uint32_t)((((int32_t)index)>>5)*4);
}

// SETcc: 1 when the condition (the low four bits of the opcode) holds
static uint32_t DRC_CALL_CONV dynrec_setcc(uint32_t cc) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_setcc(uint32_t cc) {
	bool is;
	switch (cc>>1) {
		case 0: is=get_OF()!=0; break;
		case 1: is=get_CF()!=0; break;
		case 2: is=get_ZF()!=0; break;
		case 3: is=get_CF()!=0 || get_ZF()!=0; break;
		case 4: is=get_SF()!=0; break;
		case 5: is=get_PF()!=0; break;
		case 6: is=(get_SF()!=0)!=(get_OF()!=0); break;
		default: is=get_ZF()!=0 || ((get_SF()!=0)!=(get_OF()!=0)); break;
	}
	return (is!=((cc&1u)!=0)) ? 1u : 0u;
}

// BSF, BSR: the zero flag says whether the value was 0, in which case the
// target ('old') stays; the other flags are kept as they are
static uint32_t DRC_CALL_CONV dynrec_bsf(uint32_t value,uint32_t old) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_bsf(uint32_t value,uint32_t old) {
	FillFlags();
	if (value==0) { SETFLAGBIT(ZF,true); return old; }
	uint32_t result=0;
	while ((value&1u)==0) { result++; value>>=1; }
	SETFLAGBIT(ZF,false);
	return result;
}
static uint32_t DRC_CALL_CONV dynrec_bsr_word(uint32_t value,uint32_t old) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_bsr_word(uint32_t value,uint32_t old) {
	FillFlags();
	value&=0xffffu;
	if (value==0) { SETFLAGBIT(ZF,true); return old; }
	uint32_t result=15;
	while ((value&0x8000u)==0) { result--; value<<=1; }
	SETFLAGBIT(ZF,false);
	return result;
}
static uint32_t DRC_CALL_CONV dynrec_bsr_dword(uint32_t value,uint32_t old) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_bsr_dword(uint32_t value,uint32_t old) {
	FillFlags();
	if (value==0) { SETFLAGBIT(ZF,true); return old; }
	uint32_t result=31;
	while ((value&0x80000000u)==0) { result--; value<<=1; }
	SETFLAGBIT(ZF,false);
	return result;
}

// CMPXCHG: returns what is to be written to the target (which is always
// written), sets the zero flag and loads the accumulator as the normal core
// does
static uint32_t DRC_CALL_CONV dynrec_cmpxchg_byte(uint32_t dest,uint32_t src) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_cmpxchg_byte(uint32_t dest,uint32_t src) {
	FillFlags();
	if ((uint8_t)dest==reg_al) { SETFLAGBIT(ZF,true); return src; }
	reg_al=(uint8_t)dest;
	SETFLAGBIT(ZF,false);
	return dest;
}
static uint32_t DRC_CALL_CONV dynrec_cmpxchg_word(uint32_t dest,uint32_t src) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_cmpxchg_word(uint32_t dest,uint32_t src) {
	FillFlags();
	if ((uint16_t)dest==reg_ax) { SETFLAGBIT(ZF,true); return src; }
	reg_ax=(uint16_t)dest;
	SETFLAGBIT(ZF,false);
	return dest;
}
static uint32_t DRC_CALL_CONV dynrec_cmpxchg_dword(uint32_t dest,uint32_t src) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_cmpxchg_dword(uint32_t dest,uint32_t src) {
	FillFlags();
	if (dest==reg_eax) { SETFLAGBIT(ZF,true); return src; }
	reg_eax=dest;
	SETFLAGBIT(ZF,false);
	return dest;
}

static void DRC_CALL_CONV dynrec_cld(void) DRC_FC;
static void DRC_CALL_CONV dynrec_cld(void) {
	SETFLAGBIT(DF,false);
	cpu.direction=1;
}
static void DRC_CALL_CONV dynrec_std(void) DRC_FC;
static void DRC_CALL_CONV dynrec_std(void) {
	SETFLAGBIT(DF,true);
	cpu.direction=-1;
}


// REP MOVS and REP STOS going up through memory: the elements up to the end
// of the page are done in one go when the page is mapped straight to host
// memory (the same test the one-element path makes for each element). The
// functions return how many elements they did; 0 leaves the next element to
// the ordinary path. A page without host memory is asked about three times:
// under paging the first accesses to a page go through handlers that then
// map it, but a string in the VGA's memory, say, is not to ask for each
// element.
struct DrcStrFast {
	uint32_t page;			// the target page that had no host memory
	unsigned int misses;	// how often in a row
};

static INLINE bool drc_str_ask(const DrcStrFast &fast,PhysPt dst) {
	return fast.page!=(dst>>12) || fast.misses<3;
}

static INLINE void drc_str_miss(DrcStrFast &fast,PhysPt dst) {
	if (fast.page==(dst>>12)) fast.misses++;
	else { fast.page=dst>>12; fast.misses=1; }
}

static INLINE uint32_t drc_str_room(PhysPt lin,uint32_t count,unsigned int shift) {
	const uint32_t room=(4096u-(lin&4095u))>>shift;
	return count<room ? count : room;
}

// 16-bit index registers wrap at 64K: no further than that in one go
static INLINE uint32_t drc_str_room16(uint16_t index,uint32_t count,unsigned int shift) {
	const uint32_t room=(0x10000u-index)>>shift;
	return count<room ? count : room;
}

static uint32_t drc_movs_run(PhysPt src,PhysPt dst,uint32_t count,unsigned int shift,DrcStrFast &fast) {
	count=drc_str_room(dst,drc_str_room(src,count,shift),shift);
	if (count<2 || !drc_str_ask(fast,dst)) return 0;
	const HostPt hs=get_tlb_read(src);
	const HostPt hd=get_tlb_write(dst);
	if (!hs || !hd) { drc_str_miss(fast,dst); return 0; }
	const uint8_t * const ps=hs+src;
	uint8_t * const pd=hd+dst;
	const size_t bytes=(size_t)count<<shift;
	if (pd+bytes<=ps || ps+bytes<=pd) memcpy(pd,ps,bytes);
	else if (pd<=ps) memmove(pd,ps,bytes);
	else {
		// the target overlaps the source from above: every element is to
		// see what the elements before it wrote
		const size_t size=(size_t)1u<<shift;
		for (size_t at=0;at<bytes;at+=size) {
			uint8_t element[4];
			for (size_t i=0;i<size;i++) element[i]=ps[at+i];
			for (size_t i=0;i<size;i++) pd[at+i]=element[i];
		}
	}
	return count;
}

static uint32_t drc_stos_run(PhysPt dst,uint32_t count,unsigned int shift,uint32_t val,DrcStrFast &fast) {
	count=drc_str_room(dst,count,shift);
	if (count<2 || !drc_str_ask(fast,dst)) return 0;
	const HostPt hd=get_tlb_write(dst);
	if (!hd) { drc_str_miss(fast,dst); return 0; }
	uint8_t * const pd=hd+dst;
	if (shift==0) memset(pd,(int)(val&0xffu),count);
	else if (shift==1) { for (uint32_t i=0;i<count;i++) host_writew(pd+i*2u,(uint16_t)val); }
	else { for (uint32_t i=0;i<count;i++) host_writed(pd+i*4u,val); }
	return count;
}


static uint16_t DRC_CALL_CONV dynrec_movsb_word(uint16_t count,int16_t add_index,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_movsb_word(uint16_t count,int16_t add_index,PhysPt si_base,PhysPt di_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_movs_run(si_base+reg_si,di_base+reg_di,drc_str_room16(reg_di,drc_str_room16(reg_si,count,0),0),0,fast);
			if (n) { reg_si+=n; reg_di+=n; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writeb_inline(di_base+reg_di,mem_readb_inline(si_base+reg_si));
		reg_si+=add_index;
		reg_di+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_movsb_dword(uint32_t count,int32_t add_index,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_movsb_dword(uint32_t count,int32_t add_index,PhysPt si_base,PhysPt di_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count-CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_movs_run(si_base+reg_esi,di_base+reg_edi,count,0,fast);
			if (n) { reg_esi+=n; reg_edi+=n; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writeb_inline(di_base+reg_edi,mem_readb_inline(si_base+reg_esi));
		reg_esi+=add_index;
		reg_edi+=add_index;
	}
	return count_left;
}

static uint16_t DRC_CALL_CONV dynrec_movsw_word(uint16_t count,int16_t add_index,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_movsw_word(uint16_t count,int16_t add_index,PhysPt si_base,PhysPt di_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=1;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_movs_run(si_base+reg_si,di_base+reg_di,drc_str_room16(reg_di,drc_str_room16(reg_si,count,1),1),1,fast);
			if (n) { reg_si+=n<<1; reg_di+=n<<1; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writew_inline(di_base+reg_di,mem_readw_inline(si_base+reg_si));
		reg_si+=add_index;
		reg_di+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_movsw_dword(uint32_t count,int32_t add_index,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_movsw_dword(uint32_t count,int32_t add_index,PhysPt si_base,PhysPt di_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count-CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=1;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_movs_run(si_base+reg_esi,di_base+reg_edi,count,1,fast);
			if (n) { reg_esi+=n<<1; reg_edi+=n<<1; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writew_inline(di_base+reg_edi,mem_readw_inline(si_base+reg_esi));
		reg_esi+=add_index;
		reg_edi+=add_index;
	}
	return count_left;
}

static uint16_t DRC_CALL_CONV dynrec_movsd_word(uint16_t count,int16_t add_index,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_movsd_word(uint16_t count,int16_t add_index,PhysPt si_base,PhysPt di_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=2;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_movs_run(si_base+reg_si,di_base+reg_di,drc_str_room16(reg_di,drc_str_room16(reg_si,count,2),2),2,fast);
			if (n) { reg_si+=n<<2; reg_di+=n<<2; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writed_inline(di_base+reg_di,mem_readd_inline(si_base+reg_si));
		reg_si+=add_index;
		reg_di+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_movsd_dword(uint32_t count,int32_t add_index,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_movsd_dword(uint32_t count,int32_t add_index,PhysPt si_base,PhysPt di_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=2;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_movs_run(si_base+reg_esi,di_base+reg_edi,count,2,fast);
			if (n) { reg_esi+=n<<2; reg_edi+=n<<2; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writed_inline(di_base+reg_edi,mem_readd_inline(si_base+reg_esi));
		reg_esi+=add_index;
		reg_edi+=add_index;
	}
	return count_left;
}


// SCAS and CMPS, with or without REPE/REPNE. 'info': bits 0-1 the element
// size (0, 1, 2 for 1, 2, 4 bytes), bit 2 32-bit index registers, bit 3 a REP
// prefix, bit 4 that prefix is REPE. The functions do what the normal core's
// DoString does: compare until the count is used up, the condition ends the
// loop or the cycles are used up, then set the flags of the last comparison
// and the registers. They return 1 when the instruction is to be run again
// (out of cycles with work left). Nothing is changed before the last memory
// access, so after a page fault the instruction simply starts again.
static INLINE uint32_t drc_str_read(PhysPt address,unsigned int shift) {
	if (shift==0) return mem_readb_inline(address);
	if (shift==1) return mem_readw_inline(address);
	return mem_readd_inline(address);
}

static INLINE uint32_t drc_scas_cmps(uint32_t info,bool cmps,PhysPt si_base,PhysPt di_base) {
	const unsigned int shift=info&3u;
	const uint32_t add_mask=(info&4u) ? 0xffffffffu : 0xffffu;
	const bool rep=(info&8u)!=0;
	const bool rep_zero=(info&16u)!=0;
	const uint32_t add_index=(uint32_t)((int32_t)cpu.direction*(int32_t)(1u<<shift));
	uint32_t si_index=reg_esi&add_mask;
	uint32_t di_index=reg_edi&add_mask;
	uint32_t count=rep ? (reg_ecx&add_mask) : 1u;
	if (count==0) return 0;
	Bits budget=CPU_Cycles;
	if (budget<1) budget=1;
	uint32_t val1=(shift==0) ? reg_al : ((shift==1) ? reg_ax : reg_eax);
	uint32_t val2;
	bool out_of_cycles=false;
	for (;;) {
		if (cmps) {
			val1=drc_str_read(si_base+si_index,shift);
			si_index=(si_index+add_index)&add_mask;
		}
		val2=drc_str_read(di_base+di_index,shift);
		di_index=(di_index+add_index)&add_mask;
		count--;
		if (!rep || count==0) break;
		if ((val1==val2)!=rep_zero) break;
		if (--budget<=0) { out_of_cycles=true; break; }
	}
	if (out_of_cycles) CPU_Cycles=0;
	if (shift==0) { lf_var1b=(uint8_t)val1; lf_var2b=(uint8_t)val2; lf_resb=(uint8_t)(val1-val2); lflags.type=t_CMPb; }
	else if (shift==1) { lf_var1w=(uint16_t)val1; lf_var2w=(uint16_t)val2; lf_resw=(uint16_t)(val1-val2); lflags.type=t_CMPw; }
	else { lf_var1d=val1; lf_var2d=val2; lf_resd=val1-val2; lflags.type=t_CMPd; }
	if (cmps) reg_esi=(reg_esi&~add_mask)|si_index;
	reg_edi=(reg_edi&~add_mask)|di_index;
	if (rep) reg_ecx=(reg_ecx&~add_mask)|count;
	return out_of_cycles ? 1u : 0u;
}

static uint32_t DRC_CALL_CONV dynrec_scas(uint32_t info,uint32_t unused,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_scas(uint32_t info,uint32_t unused,PhysPt di_base) {
	(void)unused;
	return drc_scas_cmps(info,false,0,di_base);
}

static uint32_t DRC_CALL_CONV dynrec_cmps(uint32_t info,uint32_t unused,PhysPt si_base,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_cmps(uint32_t info,uint32_t unused,PhysPt si_base,PhysPt di_base) {
	(void)unused;
	return drc_scas_cmps(info,true,si_base,di_base);
}

static uint16_t DRC_CALL_CONV dynrec_lodsb_word(uint16_t count,int16_t add_index,PhysPt si_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_lodsb_word(uint16_t count,int16_t add_index,PhysPt si_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	for (;count>0;count--) {
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		reg_al=mem_readb_inline(si_base+reg_si);
		reg_si+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_lodsb_dword(uint32_t count,int32_t add_index,PhysPt si_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_lodsb_dword(uint32_t count,int32_t add_index,PhysPt si_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	for (;count>0;count--) {
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		reg_al=mem_readb_inline(si_base+reg_esi);
		reg_esi+=add_index;
	}
	return count_left;
}

static uint16_t DRC_CALL_CONV dynrec_lodsw_word(uint16_t count,int16_t add_index,PhysPt si_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_lodsw_word(uint16_t count,int16_t add_index,PhysPt si_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=1;
	for (;count>0;count--) {
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		reg_ax=mem_readw_inline(si_base+reg_si);
		reg_si+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_lodsw_dword(uint32_t count,int32_t add_index,PhysPt si_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_lodsw_dword(uint32_t count,int32_t add_index,PhysPt si_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=1;
	for (;count>0;count--) {
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		reg_ax=mem_readw_inline(si_base+reg_esi);
		reg_esi+=add_index;
	}
	return count_left;
}

static uint16_t DRC_CALL_CONV dynrec_lodsd_word(uint16_t count,int16_t add_index,PhysPt si_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_lodsd_word(uint16_t count,int16_t add_index,PhysPt si_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=2;
	for (;count>0;count--) {
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		reg_eax=mem_readd_inline(si_base+reg_si);
		reg_si+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_lodsd_dword(uint32_t count,int32_t add_index,PhysPt si_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_lodsd_dword(uint32_t count,int32_t add_index,PhysPt si_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=2;
	for (;count>0;count--) {
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		reg_eax=mem_readd_inline(si_base+reg_esi);
		reg_esi+=add_index;
	}
	return count_left;
}


static uint16_t DRC_CALL_CONV dynrec_stosb_word(uint16_t count,int16_t add_index,PhysPt di_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_stosb_word(uint16_t count,int16_t add_index,PhysPt di_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_stos_run(di_base+reg_di,drc_str_room16(reg_di,count,0),0,reg_al,fast);
			if (n) { reg_di+=n; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writeb_inline(di_base+reg_di,reg_al);
		reg_di+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_stosb_dword(uint32_t count,int32_t add_index,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_stosb_dword(uint32_t count,int32_t add_index,PhysPt di_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count= (uint32_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_stos_run(di_base+reg_edi,count,0,reg_al,fast);
			if (n) { reg_edi+=n; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writeb_inline(di_base+reg_edi,reg_al);
		reg_edi+=add_index;
	}
	return count_left;
}

static uint16_t DRC_CALL_CONV dynrec_stosw_word(uint16_t count,int16_t add_index,PhysPt di_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_stosw_word(uint16_t count,int16_t add_index,PhysPt di_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=1;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_stos_run(di_base+reg_di,drc_str_room16(reg_di,count,1),1,reg_ax,fast);
			if (n) { reg_di+=n<<1; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writew_inline(di_base+reg_di,reg_ax);
		reg_di+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_stosw_dword(uint32_t count,int32_t add_index,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_stosw_dword(uint32_t count,int32_t add_index,PhysPt di_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count=(uint32_t) CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=1;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_stos_run(di_base+reg_edi,count,1,reg_ax,fast);
			if (n) { reg_edi+=n<<1; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writew_inline(di_base+reg_edi,reg_ax);
		reg_edi+=add_index;
	}
	return count_left;
}

static uint16_t DRC_CALL_CONV dynrec_stosd_word(uint16_t count,int16_t add_index,PhysPt di_base) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_stosd_word(uint16_t count,int16_t add_index,PhysPt di_base) {
	uint16_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left=(uint16_t)(count-CPU_Cycles);
		count=(uint16_t)CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=2;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_stos_run(di_base+reg_di,drc_str_room16(reg_di,count,2),2,reg_eax,fast);
			if (n) { reg_di+=n<<2; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writed_inline(di_base+reg_di,reg_eax);
		reg_di+=add_index;
	}
	return count_left;
}

static uint32_t DRC_CALL_CONV dynrec_stosd_dword(uint32_t count,int32_t add_index,PhysPt di_base) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_stosd_dword(uint32_t count,int32_t add_index,PhysPt di_base) {
	uint32_t count_left;
	if (count<(Bitu)CPU_Cycles) {
		count_left=0;
	} else {
		count_left= (uint32_t)(count - CPU_Cycles);
		count=(uint32_t) CPU_Cycles;
		CPU_Cycles=0;
	}
	add_index<<=2;
	DrcStrFast fast={ 0xffffffffu, 0 };
	for (;count>0;count--) {
		if (add_index>0 && count>1) {
			const uint32_t n=drc_stos_run(di_base+reg_edi,count,2,reg_eax,fast);
			if (n) { reg_edi+=n<<2; count-=n-1; continue; }
		}
		drc_str_remaining=(uint32_t)(count_left+count);	// for a page fault in here
		mem_writed_inline(di_base+reg_edi,reg_eax);
		reg_edi+=add_index;
	}
	return count_left;
}


static void DRC_CALL_CONV dynrec_push_word(uint16_t value) DRC_FC;
static void DRC_CALL_CONV dynrec_push_word(uint16_t value) {
	uint32_t new_esp=(reg_esp&cpu.stack.notmask)|((reg_esp-2)&cpu.stack.mask);
	mem_writew_inline(SegPhys(ss) + (new_esp & cpu.stack.mask),value);
	reg_esp=new_esp;
}

static void DRC_CALL_CONV dynrec_push_dword(uint32_t value) DRC_FC;
static void DRC_CALL_CONV dynrec_push_dword(uint32_t value) {
	uint32_t new_esp=(reg_esp&cpu.stack.notmask)|((reg_esp-4)&cpu.stack.mask);
	mem_writed_inline(SegPhys(ss) + (new_esp & cpu.stack.mask) ,value);
	reg_esp=new_esp;
}

static uint16_t DRC_CALL_CONV dynrec_pop_word(void) DRC_FC;
static uint16_t DRC_CALL_CONV dynrec_pop_word(void) {
	uint16_t val=mem_readw_inline(SegPhys(ss) + (reg_esp & cpu.stack.mask));
	reg_esp=(reg_esp&cpu.stack.notmask)|((reg_esp+2)&cpu.stack.mask);
	return val;
}

static uint32_t DRC_CALL_CONV dynrec_pop_dword(void) DRC_FC;
static uint32_t DRC_CALL_CONV dynrec_pop_dword(void) {
	uint32_t val=mem_readd_inline(SegPhys(ss) + (reg_esp & cpu.stack.mask));
	reg_esp=(reg_esp&cpu.stack.notmask)|((reg_esp+4)&cpu.stack.mask);
	return val;
}

static bool DRC_CALL_CONV dynrec_io_writeB(Bitu port) DRC_FC;
static bool DRC_CALL_CONV dynrec_io_writeB(Bitu port) {
	bool ex = CPU_IO_Exception(port,1);
	if (!ex) IO_WriteB(port,reg_al);
	return ex;
}

static bool DRC_CALL_CONV dynrec_io_writeW(Bitu port) DRC_FC;
static bool DRC_CALL_CONV dynrec_io_writeW(Bitu port) {
	bool ex = CPU_IO_Exception(port,2);
	if (!ex) IO_WriteW(port,reg_ax);
	return ex;
}

static bool DRC_CALL_CONV dynrec_io_writeD(Bitu port) DRC_FC;
static bool DRC_CALL_CONV dynrec_io_writeD(Bitu port) {
	bool ex = CPU_IO_Exception(port,4);
	if (!ex) IO_WriteD(port,reg_eax);
	return ex;
}

static bool DRC_CALL_CONV dynrec_io_readB(Bitu port) DRC_FC;
static bool DRC_CALL_CONV dynrec_io_readB(Bitu port) {
	bool ex = CPU_IO_Exception(port,1);
	if (!ex) reg_al = (uint8_t)IO_ReadB(port);
	return ex;
}

static bool DRC_CALL_CONV dynrec_io_readW(Bitu port) DRC_FC;
static bool DRC_CALL_CONV dynrec_io_readW(Bitu port) {
	bool ex = CPU_IO_Exception(port,2);
	if (!ex) reg_ax = (uint16_t)IO_ReadW(port);
	return ex;
}

static bool DRC_CALL_CONV dynrec_io_readD(Bitu port) DRC_FC;
static bool DRC_CALL_CONV dynrec_io_readD(Bitu port) {
	bool ex = CPU_IO_Exception(port,4);
	if (!ex) reg_eax = (uint32_t)IO_ReadD(port);
	return ex;
}
