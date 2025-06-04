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

class opstrings {
	static String tab[] = {
		"nop", "aconst_null", "iconst_m1", "iconst_0",
		"iconst_1", "iconst_2", "iconst_3", "iconst_4",
		"iconst_5", "lconst_0", "lconst_1", "fconst_0",
		"fconst_1", "fconst_2", "dconst_0", "dconst_1",
		"bipush", "sipush", "ldc", "ldc_w", "ldc2_w",
		"iload", "lload", "fload", "dload", "aload",
		"iload_0", "iload_1", "iload_2", "iload_3",
		"lload_0", "lload_1", "lload_2", "lload_3",
		"fload_0", "fload_1", "fload_2", "fload_3",
		"dload_0", "dload_1", "dload_2", "dload_3",
		"aload_0", "aload_1", "aload_2", "aload_3",
		"iaload", "laload", "faload", "daload",
		"aaload", "baload", "caload", "saload",
		"istore", "lstore", "fstore", "dstore",
		"astore", "istore_0", "istore_1", "istore_2",
		"istore_3", "lstore_0", "lstore_1", "lstore_2",
		"lstore_3", "fstore_0", "fstore_1", "fstore_2",
		"fstore_3", "dstore_0", "dstore_1", "dstore_2",
		"dstore_3", "astore_0", "astore_1", "astore_2",
		"astore_3", "iastore", "lastore", "fastore",
		"dastore", "aastore", "bastore", "castore",
		"sastore", "pop", "pop2", "dup", "dup_x1",
		"dup_x2", "dup2", "dup2_x1", "dup2_x2",
		"swap", "iadd", "ladd", "fadd", "dadd",
		"isub", "lsub", "fsub", "dsub", "imul",
	"lmul", "fmul", "dmul", "idiv", "ldiv",
	"fdiv", "ddiv", "irem", "lrem", "frem",
	"drem", "ineg", "lneg", "fneg", "dneg",
	"ishl", "lshl", "ishr", "lshr", "iushr",
	"lushr", "iand", "land", "ior", "lor",
	"ixor", "lxor", "iinc", "i2l", "i2f",
	"i2d", "l2i", "l2f", "l2d", "f2i",
	"f2l", "f2d", "d2i", "d2l", "d2f",
	"int2byte", "int2char", "int2short", "lcmp",
	"fcmpl", "fcmpg", "dcmpl", "dcmpg", "ifeq",
	"ifne", "iflt", "ifge", "ifgt", "ifle",
	"if_icmpeq", "if_icmpne", "if_icmplt", "if_icmpge",
	"if_icmpgt", "if_icmple", "if_acmpeq", "if_acmpne",
	"goto", "jsr", "ret", "tableswitch", "lookupswitch",
	"ireturn", "lreturn", "freturn", "dreturn",
	"areturn", "return", "getstatic", "putstatic",
	"getfield", "putfield", "invokevirtual",
	"invokenonvirtual", "invokestatic", "invokeinterface",
	"invokevirtualobject", "new", "newarray",
	"anewarray", "arraylength", "athrow", "checkcast",
	"instanceof", "monitorenter", "monitorexit", "wide",
	"multianewarray", "ifnull", "ifnonnull",
	"goto_w", "jsr_w", "breakpoint", "ldc_String",
	"ldc_w_String", "opc205", "opc206", "opc207", "opc208",
	"opc209", "getstatic_V", "putstatic_V", "getfield_V",
	"putfield_V", "invokevirtual_V", "invokenonvirtual_V",
	"invokestatic_V", "invokeinterface_V",
	"invokevirtualobject_V", "new_V", "opc220", "anewarray_V",
	"opc222", "opc223", "checkcast_V", "instanceof_V",
	"opc226", "opc227", "opc228", "multianewarray_V",
	"opc230", "opc231", "opc232", "opc233", "opc234", "opc235",
	"opc236", "opc237", "opc238", "opc239", "opc240", "opc241",
	"opc242", "opc243", "opc244", "opc245", "opc246", "opc247",
	"opc248", "opc249", "opc250", "opc251", "opc252", "opc253",
	"opc254"
	};

	public static String opstring (short op) {
		return tab [op];
	}
}

