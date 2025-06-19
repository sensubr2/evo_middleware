/*
   (c) Copyright 1997-2000  Hewlett-Packard Company. All rights reserved.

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

public class opcodes {
	public static final short OP_NOP = 0;
	public static final short OP_ACONST_NULL = 1;
	public static final short OP_ICONST_M1 = 2;
	public static final short OP_ICONST_0 = 3;
	public static final short OP_ICONST_1 = 4;
	public static final short OP_ICONST_2 = 5;
	public static final short OP_ICONST_3 = 6;
	public static final short OP_ICONST_4 = 7;
	public static final short OP_ICONST_5 = 8;
	public static final short OP_LCONST_0 = 9;
	public static final short OP_LCONST_1 = 10;
	public static final short OP_FCONST_0 = 11;
	public static final short OP_FCONST_1 = 12;
	public static final short OP_FCONST_2 = 13;
	public static final short OP_DCONST_0 = 14;
	public static final short OP_DCONST_1 = 15;
	public static final short OP_BIPUSH = 16;
	public static final short OP_SIPUSH = 17;
	public static final short OP_LDC = 18;
	public static final short OP_LDC_W = 19;
	public static final short OP_LDC2_W = 20;
	public static final short OP_ILOAD = 21;
	public static final short OP_LLOAD = 22;
	public static final short OP_FLOAD = 23;
	public static final short OP_DLOAD = 24;
	public static final short OP_ALOAD = 25;
	public static final short OP_ILOAD_0 = 26;
	public static final short OP_ILOAD_1 = 27;
	public static final short OP_ILOAD_2 = 28;
	public static final short OP_ILOAD_3 = 29;
	public static final short OP_LLOAD_0 = 30;
	public static final short OP_LLOAD_1 = 31;
	public static final short OP_LLOAD_2 = 32;
	public static final short OP_LLOAD_3 = 33;
	public static final short OP_FLOAD_0 = 34;
	public static final short OP_FLOAD_1 = 35;
	public static final short OP_FLOAD_2 = 36;
	public static final short OP_FLOAD_3 = 37;
	public static final short OP_DLOAD_0 = 38;
	public static final short OP_DLOAD_1 = 39;
	public static final short OP_DLOAD_2 = 40;
	public static final short OP_DLOAD_3 = 41;
	public static final short OP_ALOAD_0 = 42;
	public static final short OP_ALOAD_1 = 43;
	public static final short OP_ALOAD_2 = 44;
	public static final short OP_ALOAD_3 = 45;
	public static final short OP_IALOAD = 46;
	public static final short OP_LALOAD = 47;
	public static final short OP_FALOAD = 48;
	public static final short OP_DALOAD = 49;
	public static final short OP_AALOAD = 50;
	public static final short OP_BALOAD = 51;
	public static final short OP_CALOAD = 52;
	public static final short OP_SALOAD = 53;
	public static final short OP_ISTORE = 54;
	public static final short OP_LSTORE = 55;
	public static final short OP_FSTORE = 56;
	public static final short OP_DSTORE = 57;
	public static final short OP_ASTORE = 58;
	public static final short OP_ISTORE_0 = 59;
	public static final short OP_ISTORE_1 = 60;
	public static final short OP_ISTORE_2 = 61;
	public static final short OP_ISTORE_3 = 62;
	public static final short OP_LSTORE_0 = 63;
	public static final short OP_LSTORE_1 = 64;
	public static final short OP_LSTORE_2 = 65;
	public static final short OP_LSTORE_3 = 66;
	public static final short OP_FSTORE_0 = 67;
	public static final short OP_FSTORE_1 = 68;
	public static final short OP_FSTORE_2 = 69;
	public static final short OP_FSTORE_3 = 70;
	public static final short OP_DSTORE_0 = 71;
	public static final short OP_DSTORE_1 = 72;
	public static final short OP_DSTORE_2 = 73;
	public static final short OP_DSTORE_3 = 74;
	public static final short OP_ASTORE_0 = 75;
	public static final short OP_ASTORE_1 = 76;
	public static final short OP_ASTORE_2 = 77;
	public static final short OP_ASTORE_3 = 78;
	public static final short OP_IASTORE = 79;
	public static final short OP_LASTORE = 80;
	public static final short OP_FASTORE = 81;
	public static final short OP_DASTORE = 82;
	public static final short OP_AASTORE = 83;
	public static final short OP_BASTORE = 84;
	public static final short OP_CASTORE = 85;
	public static final short OP_SASTORE = 86;
	public static final short OP_POP = 87;
	public static final short OP_POP2 = 88;
	public static final short OP_DUP = 89;
	public static final short OP_DUP_X1 = 90;
	public static final short OP_DUP_X2 = 91;
	public static final short OP_DUP2 = 92;
	public static final short OP_DUP2_X1 = 93;
	public static final short OP_DUP2_X2 = 94;
	public static final short OP_SWAP = 95;
	public static final short OP_IADD = 96;
	public static final short OP_LADD = 97;
	public static final short OP_FADD = 98;
	public static final short OP_DADD = 99;
	public static final short OP_ISUB = 100;
	public static final short OP_LSUB = 101;
	public static final short OP_FSUB = 102;
	public static final short OP_DSUB = 103;
	public static final short OP_IMUL = 104;
	public static final short OP_LMUL = 105;
	public static final short OP_FMUL = 106;
	public static final short OP_DMUL = 107;
	public static final short OP_IDIV = 108;
	public static final short OP_LDIV = 109;
	public static final short OP_FDIV = 110;
	public static final short OP_DDIV = 111;
	public static final short OP_IREM = 112;
	public static final short OP_LREM = 113;
	public static final short OP_FREM = 114;
	public static final short OP_DREM = 115;
	public static final short OP_INEG = 116;
	public static final short OP_LNEG = 117;
	public static final short OP_FNEG = 118;
	public static final short OP_DNEG = 119;
	public static final short OP_ISHL = 120;
	public static final short OP_LSHL = 121;
	public static final short OP_ISHR = 122;
	public static final short OP_LSHR = 123;
	public static final short OP_IUSHR = 124;
	public static final short OP_LUSHR = 125;
	public static final short OP_IAND = 126;
	public static final short OP_LAND = 127;
	public static final short OP_IOR = 128;
	public static final short OP_LOR = 129;
	public static final short OP_IXOR = 130;
	public static final short OP_LXOR = 131;
	public static final short OP_IINC = 132;
	public static final short OP_I2L = 133;
	public static final short OP_I2F = 134;
	public static final short OP_I2D = 135;
	public static final short OP_L2I = 136;
	public static final short OP_L2F = 137;
	public static final short OP_L2D = 138;
	public static final short OP_F2I = 139;
	public static final short OP_F2L = 140;
	public static final short OP_F2D = 141;
	public static final short OP_D2I = 142;
	public static final short OP_D2L = 143;
	public static final short OP_D2F = 144;
	public static final short OP_I2B = 145;
	public static final short OP_I2C = 146;
	public static final short OP_I2S = 147;
	public static final short OP_LCMP = 148;
	public static final short OP_FCMPL = 149;
	public static final short OP_FCMPG = 150;
	public static final short OP_DCMPL = 151;
	public static final short OP_DCMPG = 152;
	public static final short OP_IFEQ = 153;
	public static final short OP_IFNE = 154;
	public static final short OP_IFLT = 155;
	public static final short OP_IFGE = 156;
	public static final short OP_IFGT = 157;
	public static final short OP_IFLE = 158;
	public static final short OP_IF_ICMPEQ = 159;
	public static final short OP_IF_ICMPNE = 160;
	public static final short OP_IF_ICMPLT = 161;
	public static final short OP_IF_ICMPGE = 162;
	public static final short OP_IF_ICMPGT = 163;
	public static final short OP_IF_ICMPLE = 164;
	public static final short OP_IF_ACMPEQ = 165;
	public static final short OP_IF_ACMPNE = 166;
	public static final short OP_GOTO = 167;
	public static final short OP_JSR = 168;
	public static final short OP_RET = 169;
	public static final short OP_TABLESWITCH = 170;
	public static final short OP_LOOKUPSWITCH = 171;
	public static final short OP_IRETURN = 172;
	public static final short OP_LRETURN = 173;
	public static final short OP_FRETURN = 174;
	public static final short OP_DRETURN = 175;
	public static final short OP_ARETURN = 176;
	public static final short OP_RETURN = 177;
	public static final short OP_GETSTATIC = 178;
	public static final short OP_PUTSTATIC = 179;
	public static final short OP_GETFIELD = 180;
	public static final short OP_PUTFIELD = 181;
	public static final short OP_INVOKEVIRTUAL = 182;
	public static final short OP_INVOKESPECIAL = 183;
	public static final short OP_INVOKESTATIC = 184;
	public static final short OP_INVOKEINTERFACE = 185;
	public static final short BYTECODE186 = 186;
	public static final short OP_NEW = 187;
	public static final short OP_NEWARRAY = 188;
	public static final short OP_ANEWARRAY = 189;
	public static final short OP_ARRAYLENGTH = 190;
	public static final short OP_ATHROW = 191;
	public static final short OP_CHECKCAST = 192;
	public static final short OP_INSTANCEOF = 193;
	public static final short OP_MONITORENTER = 194;
	public static final short OP_MONITOREXIT = 195;
	public static final short OP_WIDE = 196;
	public static final short OP_MULTIANEWARRAY = 197;
	public static final short OP_IFNULL = 198;
	public static final short OP_IFNONNULL = 199;
	public static final short OP_GOTO_W = 200;
	public static final short OP_JSR_W = 201;
	public static final short OP_BREAKPOINT = 202;
	public static final short BYTECODE203 = 203;
	public static final short BYTECODE204 = 204;
	public static final short BYTECODE205 = 205;
	public static final short BYTECODE206 = 206;
	public static final short BYTECODE207 = 207;
	public static final short BYTECODE208 = 208;
	public static final short BYTECODE209 = 209;
	public static final short OP_GETFIELD_FAST = 210;
	public static final short OP_GETFIELD2_FAST = 211;
	public static final short OP_PUTFIELD_FAST = 212;
	public static final short OP_PUTFIELD2_FAST = 213;
	public static final short OP_GETSTATIC_FAST = 214;
	public static final short OP_GETSTATIC2_FAST = 215;
	public static final short OP_PUTSTATIC_FAST = 216;
	public static final short OP_PUTSTATIC2_FAST = 217;
	public static final short OP_INVOKESPECIAL_FAST = 218;
	public static final short OP_LDC_STRING = 219;
	public static final short OP_LDC_W_STRING = 220;
	public static final short OP_ANEWARRAY_ARRAY = 221;
	public static final short OP_CHECKCAST_ARRAY = 222;
	public static final short OP_INSTANCEOF_ARRAY = 223;
	public static final short BYTECODE224 = 224;
	public static final short BYTECODE225 = 225;
	public static final short BYTECODE226 = 226;
	public static final short BYTECODE227 = 227;
	public static final short BYTECODE228 = 228;
	public static final short BYTECODE229 = 229;
	public static final short BYTECODE230 = 230;
	public static final short BYTECODE231 = 231;
	public static final short BYTECODE232 = 232;
	public static final short BYTECODE233 = 233;
	public static final short BYTECODE234 = 234;
	public static final short BYTECODE235 = 235;
	public static final short BYTECODE236 = 236;
	public static final short BYTECODE237 = 237;
	public static final short BYTECODE238 = 238;
	public static final short BYTECODE239 = 239;
	public static final short BYTECODE240 = 240;
	public static final short BYTECODE241 = 241;
	public static final short BYTECODE242 = 242;
	public static final short BYTECODE243 = 243;
	public static final short BYTECODE244 = 244;
	public static final short BYTECODE245 = 245;
	public static final short BYTECODE246 = 246;
	public static final short BYTECODE247 = 247;
	public static final short BYTECODE248 = 248;
	public static final short BYTECODE249 = 249;
	public static final short BYTECODE250 = 250;
	public static final short BYTECODE251 = 251;
	public static final short BYTECODE252 = 252;
	public static final short BYTECODE253 = 253;
	public static final short BYTECODE254 = 254;
	public static final short BYTECODE255 = 255;

	public static String opcode_names[] = {
		"nop",
		"aconst_null",
		"iconst_m1",
		"iconst_0",
		"iconst_1",
		"iconst_2",
		"iconst_3",
		"iconst_4",
		"iconst_5",
		"lconst_0",
		"lconst_1",
		"fconst_0",
		"fconst_1",
		"fconst_2",
		"dconst_0",
		"dconst_1",
		"bipush",
		"sipush",
		"ldc",
		"ldc_w",
		"ldc2_w",
		"iload",
		"lload",
		"fload",
		"dload",
		"aload",
		"iload_0",
		"iload_1",
		"iload_2",
		"iload_3",
		"lload_0",
		"lload_1",
		"lload_2",
		"lload_3",
		"fload_0",
		"fload_1",
		"fload_2",
		"fload_3",
		"dload_0",
		"dload_1",
		"dload_2",
		"dload_3",
		"aload_0",
		"aload_1",
		"aload_2",
		"aload_3",
		"iaload",
		"laload",
		"faload",
		"daload",
		"aaload",
		"baload",
		"caload",
		"saload",
		"istore",
		"lstore",
		"fstore",
		"dstore",
		"astore",
		"istore_0",
		"istore_1",
		"istore_2",
		"istore_3",
		"lstore_0",
		"lstore_1",
		"lstore_2",
		"lstore_3",
		"fstore_0",
		"fstore_1",
		"fstore_2",
		"fstore_3",
		"dstore_0",
		"dstore_1",
		"dstore_2",
		"dstore_3",
		"astore_0",
		"astore_1",
		"astore_2",
		"astore_3",
		"iastore",
		"lastore",
		"fastore",
		"dastore",
		"aastore",
		"bastore",
		"castore",
		"sastore",
		"pop",
		"pop2",
		"dup",
		"dup_x1",
		"dup_x2",
		"dup2",
		"dup2_x1",
		"dup2_x2",
		"swap",
		"iadd",
		"ladd",
		"fadd",
		"dadd",
		"isub",
		"lsub",
		"fsub",
		"dsub",
		"imul",
		"lmul",
		"fmul",
		"dmul",
		"idiv",
		"ldiv",
		"fdiv",
		"ddiv",
		"irem",
		"lrem",
		"frem",
		"drem",
		"ineg",
		"lneg",
		"fneg",
		"dneg",
		"ishl",
		"lshl",
		"ishr",
		"lshr",
		"iushr",
		"lushr",
		"iand",
		"land",
		"ior",
		"lor",
		"ixor",
		"lxor",
		"iinc",
		"i2l",
		"i2f",
		"i2d",
		"l2i",
		"l2f",
		"l2d",
		"f2i",
		"f2l",
		"f2d",
		"d2i",
		"d2l",
		"d2f",
		"i2b",
		"i2c",
		"i2s",
		"lcmp",
		"fcmpl",
		"fcmpg",
		"dcmpl",
		"dcmpg",
		"ifeq",
		"ifne",
		"iflt",
		"ifge",
		"ifgt",
		"ifle",
		"if_icmpeq",
		"if_icmpne",
		"if_icmplt",
		"if_icmpge",
		"if_icmpgt",
		"if_icmple",
		"if_acmpeq",
		"if_acmpne",
		"goto",
		"jsr",
		"ret",
		"tableswitch",
		"lookupswitch",
		"ireturn",
		"lreturn",
		"freturn",
		"dreturn",
		"areturn",
		"return",
		"getstatic",
		"putstatic",
		"getfield",
		"putfield",
		"invokevirtual",
		"invokespecial",
		"invokestatic",
		"invokeinterface",
		"bytecode186",
		"new",
		"newarray",
		"anewarray",
		"arraylength",
		"athrow",
		"checkcast",
		"instanceof",
		"monitorenter",
		"monitorexit",
		"wide",
		"multianewarray",
		"ifnull",
		"ifnonnull",
		"goto_w",
		"jsr_w",
		"breakpoint",
		"bytecode203",
		"bytecode204",
		"bytecode205",
		"bytecode206",
		"bytecode207",
		"bytecode208",
		"bytecode209",
		"bytecode210",
		"bytecode211",
		"bytecode212",
		"bytecode213",
		"bytecode214",
		"bytecode215",
		"bytecode216",
		"invokestatic_now",
		"invokespecial_now",
		"invokevirtual_now",
		"bytecode220",
		"bytecode221",
		"bytecode222",
		"bytecode223",
		"bytecode224",
		"bytecode225",
		"bytecode226",
		"bytecode227",
		"bytecode228",
		"bytecode229",
		"bytecode230",
		"bytecode231",
		"bytecode232",
		"bytecode233",
		"bytecode234",
		"bytecode235",
		"bytecode236",
		"bytecode237",
		"bytecode238",
		"bytecode239",
		"bytecode240",
		"bytecode241",
		"bytecode242",
		"bytecode243",
		"bytecode244",
		"bytecode245",
		"bytecode246",
		"bytecode247",
		"bytecode248",
		"bytecode249",
		"bytecode250",
		"bytecode251",
		"bytecode252",
		"bytecode253",
		"bytecode254",
		"bytecode255",
	};
}

