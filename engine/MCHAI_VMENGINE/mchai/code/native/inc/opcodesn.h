/* $Header:   P:/MicrochaiPlatform2/iengine/mchai/code/opcodesN.h_v   1.0   03 Apr 2002 09:03:12   Couls  $ */
/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

typedef enum {
	opc_nop = 0,
	opc_aconst_null,	//	1
	opc_iconst_m1,		//	2
	opc_iconst_0,		//	3
	opc_iconst_1,		//	4
	opc_iconst_2,		//	5
	opc_iconst_3,		//	6
	opc_iconst_4,		//	7
	opc_iconst_5,		//	8
	opc_lconst_0,		//	9
	opc_lconst_1,		//	10
	opc_fconst_0,		//	11
	opc_fconst_1,		//	12
	opc_fconst_2,		//	13
	opc_dconst_0,		//	14
	opc_dconst_1,		//	15
	opc_bipush,			//	16
	opc_sipush,			//	17
	opc_ldc,			//	18
	opc_ldc_w,			//	19
	opc_ldc2_w,			//	20
	opc_iload,			//	21
	opc_lload,			//	22
	opc_fload,			//	23
	opc_dload,			//	24
	opc_aload,			//	25
	opc_iload_0,		//	26
	opc_iload_1,		//	27
	opc_iload_2,		//	28
	opc_iload_3,		//	29
	opc_lload_0,		//	30
	opc_lload_1,		//	31
	opc_lload_2,		//	32
	opc_lload_3,		//	33
	opc_fload_0,		//	34
	opc_fload_1,		//	35
	opc_fload_2,		//	36
	opc_fload_3,		//	37
	opc_dload_0,		//	38
	opc_dload_1,		//	39
	opc_dload_2,		//	40
	opc_dload_3,		//	41
	opc_aload_0,		//	42
	opc_aload_1,		//	43
	opc_aload_2,		//	44
	opc_aload_3,		//	45
	opc_iaload,			//	46
	opc_laload,			//	47
	opc_faload,			//	48
	opc_daload,			//	49
	opc_aaload,			//	50
	opc_baload,			//	51
	opc_caload,			//	52
	opc_saload,			//	53
	opc_istore,			//	54
	opc_lstore,			//	55
	opc_fstore,			//	56
	opc_dstore,			//	57
	opc_astore,			//	58
	opc_istore_0,		//	59
	opc_istore_1,		//	60
	opc_istore_2,		//	61
	opc_istore_3,		//	62
	opc_lstore_0,		//	63
	opc_lstore_1,		//	64
	opc_lstore_2,		//	65
	opc_lstore_3,		//	66
	opc_fstore_0,		//	67
	opc_fstore_1,		//	68
	opc_fstore_2,		//	69
	opc_fstore_3,		//	70
	opc_dstore_0,		//	71
	opc_dstore_1,		//	72
	opc_dstore_2,		//	73
	opc_dstore_3,		//	74
	opc_astore_0,		//	75
	opc_astore_1,		//	76
	opc_astore_2,		//	77
	opc_astore_3,		//	78
	opc_iastore,		//	79
	opc_lastore,		//	80
	opc_fastore,		//	81
	opc_dastore,		//	82
	opc_aastore,		//	83
	opc_bastore,		//	84
	opc_castore,		//	85
	opc_sastore,		//	86
	opc_pop,			//	87
	opc_pop2,			//	88
	opc_dup,			//	89
	opc_dup_x1,			//	90
	opc_dup_x2,			//	91
	opc_dup2,			//	92
	opc_dup2_x1,		//	93
	opc_dup2_x2,		//	94
	opc_swap,			//	95
	opc_iadd,			//	96
	opc_ladd,			//	97
	opc_fadd,			//	98
	opc_dadd,			//	99
	opc_isub,			//	100
	opc_lsub,			//	101
	opc_fsub,			//	102
	opc_dsub,			//	103
	opc_imul,			//	104
	opc_lmul,			//	105
	opc_fmul,			//	106
	opc_dmul,			//	107
	opc_idiv,			//	108
	opc_ldiv,			//	109
	opc_fdiv,			//	110
	opc_ddiv,			//	111
	opc_irem,			//	112
	opc_lrem,			//	113
	opc_frem,			//	114
	opc_drem,			//	115
	opc_ineg,			//	116
	opc_lneg,			//	117
	opc_fneg,			//	118
	opc_dneg,			//	119
	opc_ishl,			//	120
	opc_lshl,			//	121
	opc_ishr,			//	122
	opc_lshr,			//	123
	opc_iushr,			//	124
	opc_lushr,			//	125
	opc_iand,			//	126
	opc_land,			//	127
	opc_ior,			//	128
	opc_lor,			//	129
	opc_ixor,			//	130
	opc_lxor,			//	131
	opc_iinc,			//	132
	opc_i2l,			//	133
	opc_i2f,			//	134
	opc_i2d,			//	135
	opc_l2i,			//	136
	opc_l2f,			//	137
	opc_l2d,			//	138
	opc_f2i,			//	139
	opc_f2l,			//	140
	opc_f2d,			//	141
	opc_d2i,			//	142
	opc_d2l,			//	143
	opc_d2f,			//	144
	opc_int2byte,		//	145
	opc_int2char,		//	146
	opc_int2short,		//	147
	opc_lcmp,			//	148
	opc_fcmpl,			//	149
	opc_fcmpg,			//	150
	opc_dcmpl,			//	151
	opc_dcmpg,			//	152
	opc_ifeq,			//	153
	opc_ifne,			//	154
	opc_iflt,			//	155
	opc_ifge,			//	156
	opc_ifgt,			//	157
	opc_ifle,			//	158
	opc_if_icmpeq,		//	159
	opc_if_icmpne,		//	160
	opc_if_icmplt,		//	161
	opc_if_icmpge,		//	162
	opc_if_icmpgt,		//	163
	opc_if_icmple,		//	164
	opc_if_acmpeq,		//	165
	opc_if_acmpne,		//	166
	opc_goto,			//	167
	opc_jsr,			//	168
	opc_ret,			//	169
	opc_tableswitch,	//	170
	opc_lookupswitch,	//	171
	opc_ireturn,		//	172
	opc_lreturn,		//	173
	opc_freturn,		//	174
	opc_dreturn,		//	175
	opc_areturn,		//	176
	opc_return,			//	177
	
	opc_getstatic,		//	178
	opc_putstatic,		//	179
	opc_getfield,		//	180
	opc_putfield,		//	181
	
	opc_invokevirtual,		//	182
	opc_invokenonvirtual,	//	183
	opc_invokestatic,		//	184
	opc_invokeinterface,	//	185
	opc_invokevirtualobject,	//	186	//opc_xxxunusedxxx
	
	opc_new,			//	187
	opc_newarray,		//	188
	opc_anewarray,		//	189
	opc_arraylength,	//	190
	opc_athrow,			//	191
	opc_checkcast,		//	192
	opc_instanceof,		//	193
	opc_monitorenter,	//	194
	opc_monitorexit,	//	195
	opc_wide,			//	196
	opc_multianewarray,	//	197
	opc_ifnull,			//	198
	opc_ifnonnull,		//	199
	opc_goto_w,			//	200
	opc_jsr_w,			//	201
	opc_breakpoint,		//	202,
			
			//***standard stop here
	opc_ldc_String,		//	203
	opc_ldc_w_String,	//	204
	
						//future: no need to verify  loads
	opc205,				//	opc_ldc_V,			//	205
	opc206,				//	opc_ldc_w_V,		//	206
	opc207,				//	opc_ldc2_w_V,		//	207
	opc208,				//	opc_ldc_String_V,	//	208
	opc209,				//	opc_ldc_w_String_V,	//	209
		
			//verified other op, =	op + 32
	
	opc_getstatic_V,		//	210
	opc_putstatic_V,		//	211
	opc_getfield_V,			//	212
	opc_putfield_V,			//	213,

	opc_invokevirtual_V,	//	214
	opc_invokenonvirtual_V,	//	215
	opc_invokestatic_V,		//	216
	opc_invokeinterface_V,	//	217
	opc_invokevirtualobject_V,	//	218
	
	opc_new_V,				//	219: 					32 + 187
	opc220,					//	220: opc_newarray_V
	opc_anewarray_V,		//	221:					32 + 189
	opc222,					//	222:	opc_arraylength_V
	opc223, 				//	223:	opc_athrow_V
	opc_checkcast_V,		//							32 + 192
	opc_instanceof_V,		//							32 + 193
	opc226,					//	opc_monitorenter_V,		32 + 194
	opc227,					//	opc_monitorexit_V,		32 + 195
	opc228,					//	opc_wide_V,				32 + 196
	opc_multianewarray_V,	//							32 + 197,

	opc_MAX_USED = opc_multianewarray_V,
  	
	opc230,	//	230
	opc231,
	opc232,
	opc233,
	opc234,
	opc235,
	opc236,
	opc237,
	opc238,
	opc239,
	
	opc240,
	opc241,
	opc242,
	opc243,
	opc244,
	opc245,
	opc246,
	opc247,
	opc248,
	opc249,
	
	opc250,
	opc251,
	opc252,
	opc253,
	opc254,
	opc255
} opcode_type;
