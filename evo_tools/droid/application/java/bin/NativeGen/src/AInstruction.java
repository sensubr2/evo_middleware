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

public class AInstruction extends Instruction {
	SignatureOp oper;

	AInstruction (short op, SignatureOp o) {
		oper = o;
		opcode = op;
	}

	public static AInstruction parse (byte[] bc, int jpc, ComputeMaps a) 
				throws AnnotateError {
		SignatureOp o;
		short op = (short)(bc[jpc] & 0x000000FF);
		int index;
		Debug.inst("\t[" + jpc + "] " + opcodes.opcode_names [op]);

		switch (op) {
			case opcodes.OP_INEG:
			case opcodes.OP_LNEG:
			case opcodes.OP_FNEG:
			case opcodes.OP_DNEG:
			case opcodes.OP_I2B:
			case opcodes.OP_I2C:
			case opcodes.OP_I2S:
			case opcodes.OP_IINC:
			case opcodes.OP_NOP:
				return new AInstruction (op, NoOp.noOp ());

			case opcodes.OP_CHECKCAST:
				return new a_cast_inst (op, bc, jpc, a.classfile ());

			case opcodes.OP_GOTO:
			case opcodes.OP_GOTO_W:
				return new a_transfer_inst (op, bc, jpc, NoOp.noOp ());

			case opcodes.OP_RETURN:
				return new a_terminal_inst (op, NoOp.noOp ());

			case opcodes.OP_IRETURN:
			case opcodes.OP_LRETURN:
			case opcodes.OP_FRETURN:
			case opcodes.OP_DRETURN:
			case opcodes.OP_ARETURN:
			case opcodes.OP_ATHROW:
				return new a_terminal_inst (op, UnaryOp.voidOp ());

			case opcodes.OP_AASTORE:
			case opcodes.OP_BASTORE:
			case opcodes.OP_CASTORE:
			case opcodes.OP_SASTORE:
			case opcodes.OP_FASTORE:
			case opcodes.OP_DASTORE:
			case opcodes.OP_IASTORE:
			case opcodes.OP_LASTORE:
				return new AInstruction (op, TernaryOp.voidOp ());

			case opcodes.OP_LOOKUPSWITCH:
				return new a_lookup_switch_inst (op, bc, jpc,
								UnaryOp.voidOp ());

			case opcodes.OP_TABLESWITCH:
				return new a_table_switch_inst (op, bc, jpc,
								UnaryOp.voidOp ());


			case opcodes.OP_POP:
			case opcodes.OP_MONITORENTER:
			case opcodes.OP_MONITOREXIT:
			case opcodes.OP_PUTSTATIC:
				return new AInstruction (op, UnaryOp.voidOp ());

			case opcodes.OP_IFEQ:
			case opcodes.OP_IFNE:
			case opcodes.OP_IFLT:
			case opcodes.OP_IFGE:
			case opcodes.OP_IFGT:
			case opcodes.OP_IFLE:
			case opcodes.OP_IFNULL:
			case opcodes.OP_IFNONNULL:
				return new a_transfer_inst (op, bc,jpc, UnaryOp.voidOp());

			case opcodes.OP_IF_ICMPEQ:
			case opcodes.OP_IF_ICMPNE:
			case opcodes.OP_IF_ICMPLT:
			case opcodes.OP_IF_ICMPGE:
			case opcodes.OP_IF_ICMPGT:
			case opcodes.OP_IF_ICMPLE:
			case opcodes.OP_IF_ACMPEQ:
			case opcodes.OP_IF_ACMPNE:
				return new a_transfer_inst (op, bc,jpc,BinaryOp.voidOp());

			case opcodes.OP_PUTFIELD:
				return new AInstruction (op, BinaryOp.voidOp ());

			case opcodes.OP_ARRAYLENGTH:
			case opcodes.OP_INSTANCEOF:
			case opcodes.OP_L2I:
			case opcodes.OP_F2I:
			case opcodes.OP_D2I:
				return new AInstruction (op, UnaryOp.intOp ());

			case opcodes.OP_I2L:
			case opcodes.OP_F2L:
			case opcodes.OP_D2L:
				return new AInstruction (op, UnaryOp.longOp ());

			case opcodes.OP_I2F:
			case opcodes.OP_L2F:
			case opcodes.OP_D2F:
				return new AInstruction (op, UnaryOp.floatOp ());

			case opcodes.OP_I2D:
			case opcodes.OP_L2D:
			case opcodes.OP_F2D:
				return new AInstruction (op, UnaryOp.doubleOp ());

			case opcodes.OP_BALOAD:
			case opcodes.OP_CALOAD:
			case opcodes.OP_SALOAD:
			case opcodes.OP_IALOAD:
			case opcodes.OP_FCMPL:
			case opcodes.OP_FCMPG:
			case opcodes.OP_DCMPL:
			case opcodes.OP_DCMPG:
			case opcodes.OP_IADD:
			case opcodes.OP_ISUB:
			case opcodes.OP_IMUL:
			case opcodes.OP_IDIV:
			case opcodes.OP_IREM:
			case opcodes.OP_IOR:
			case opcodes.OP_IXOR:
			case opcodes.OP_IAND:
			case opcodes.OP_ISHL:
			case opcodes.OP_ISHR:
			case opcodes.OP_IUSHR:
			case opcodes.OP_LCMP:
				return new AInstruction (op, BinaryOp.intOp ());

			case opcodes.OP_LADD:
			case opcodes.OP_LSUB:
			case opcodes.OP_LDIV:
			case opcodes.OP_LMUL:
			case opcodes.OP_LREM:
			case opcodes.OP_LOR:
			case opcodes.OP_LXOR:
			case opcodes.OP_LAND:
			case opcodes.OP_LSHL:
			case opcodes.OP_LSHR:
			case opcodes.OP_LUSHR:
			case opcodes.OP_LALOAD:
				return new AInstruction (op, BinaryOp.longOp ());

			case opcodes.OP_DADD:
			case opcodes.OP_DSUB:
			case opcodes.OP_DMUL:
			case opcodes.OP_DDIV:
			case opcodes.OP_DREM:
			case opcodes.OP_DALOAD:
				return new AInstruction (op, BinaryOp.doubleOp ());

			case opcodes.OP_FADD:
			case opcodes.OP_FSUB:
			case opcodes.OP_FMUL:
			case opcodes.OP_FDIV:
			case opcodes.OP_FREM:
			case opcodes.OP_FALOAD:
				return new AInstruction (op, BinaryOp.floatOp ());

			case opcodes.OP_ACONST_NULL:
				return new AInstruction (op, ConstantOp.nullOp ());

			case opcodes.OP_ICONST_M1:
			case opcodes.OP_ICONST_0:
			case opcodes.OP_ICONST_1:
			case opcodes.OP_ICONST_2:
			case opcodes.OP_ICONST_3:
			case opcodes.OP_ICONST_4:
			case opcodes.OP_ICONST_5:
			case opcodes.OP_BIPUSH:
			case opcodes.OP_SIPUSH:
			case opcodes.OP_ILOAD:
			case opcodes.OP_ILOAD_0:
			case opcodes.OP_ILOAD_1:
			case opcodes.OP_ILOAD_2:
			case opcodes.OP_ILOAD_3:
				return new AInstruction (op, ConstantOp.intOp ());

			case opcodes.OP_LCONST_0:
			case opcodes.OP_LCONST_1:
			case opcodes.OP_LLOAD:
			case opcodes.OP_LLOAD_0:
			case opcodes.OP_LLOAD_1:
			case opcodes.OP_LLOAD_2:
			case opcodes.OP_LLOAD_3:
				return new AInstruction (op, ConstantOp.longOp ());

			case opcodes.OP_DCONST_0:
			case opcodes.OP_DCONST_1:
			case opcodes.OP_DLOAD:
			case opcodes.OP_DLOAD_0:
			case opcodes.OP_DLOAD_1:
			case opcodes.OP_DLOAD_2:
			case opcodes.OP_DLOAD_3:
				return new AInstruction (op, ConstantOp.doubleOp ());

			case opcodes.OP_FCONST_0:
			case opcodes.OP_FCONST_1:
			case opcodes.OP_FCONST_2:
			case opcodes.OP_FLOAD:
			case opcodes.OP_FLOAD_0:
			case opcodes.OP_FLOAD_1:
			case opcodes.OP_FLOAD_2:
			case opcodes.OP_FLOAD_3:
				return new AInstruction (op, ConstantOp.floatOp ());

			case opcodes.OP_ASTORE:
			case opcodes.OP_DSTORE:
			case opcodes.OP_FSTORE:
			case opcodes.OP_ISTORE:
			case opcodes.OP_LSTORE:
				index = (short) (bc [jpc+1] & 0x000000FF);
				return new AInstruction (op, new SetLocalOp (a, index));

			case opcodes.OP_ASTORE_0:
			case opcodes.OP_ASTORE_1:
			case opcodes.OP_ASTORE_2:
			case opcodes.OP_ASTORE_3:
				index = (op - opcodes.OP_ASTORE_0);
				return new AInstruction (op, new SetLocalOp (a, index));

			case opcodes.OP_DSTORE_0:
			case opcodes.OP_DSTORE_1:
			case opcodes.OP_DSTORE_2:
			case opcodes.OP_DSTORE_3:
				index = (op - opcodes.OP_DSTORE_0);
				return new AInstruction (op, new SetLocalOp (a, index));

			case opcodes.OP_FSTORE_0:
			case opcodes.OP_FSTORE_1:
			case opcodes.OP_FSTORE_2:
			case opcodes.OP_FSTORE_3:
				index = (op - opcodes.OP_FSTORE_0);
				return new AInstruction (op, new SetLocalOp (a, index));

			case opcodes.OP_ISTORE_0:
			case opcodes.OP_ISTORE_1:
			case opcodes.OP_ISTORE_2:
			case opcodes.OP_ISTORE_3:
				index = (op - opcodes.OP_ISTORE_0);
				return new AInstruction (op, new SetLocalOp (a, index));

			case opcodes.OP_LSTORE_0:
			case opcodes.OP_LSTORE_1:
			case opcodes.OP_LSTORE_2:
			case opcodes.OP_LSTORE_3:
				index = (op - opcodes.OP_LSTORE_0);
				return new AInstruction (op, new SetLocalOp (a, index));

			case opcodes.OP_ALOAD_0:
			case opcodes.OP_ALOAD_1:
			case opcodes.OP_ALOAD_2:
			case opcodes.OP_ALOAD_3:
				index = (op - opcodes.OP_ALOAD_0);
				return new AInstruction (op, new GetLocalOp (a, index));

			case opcodes.OP_ALOAD:
				index = (short) (bc [jpc+1] & 0x000000FF);
				return new AInstruction (op, new GetLocalOp (a, index));

			case opcodes.OP_NEW:
				return new a_new_inst (op, bc, jpc, a.classfile ());

			case opcodes.OP_ANEWARRAY:
				return new a_anewarr_inst (op, bc, jpc, a.classfile());

			case opcodes.OP_NEWARRAY:
				o = new UnaryOp (TypeClass.primArray (bc [jpc+1]));
				return new AInstruction (op, o);

			case opcodes.OP_MULTIANEWARRAY:
				return new a_multiarr_inst (op, bc, jpc, a.classfile ());

			case opcodes.OP_POP2:
				return new AInstruction (op, Pop2Op.pop2Op);

			case opcodes.OP_DUP:
				return new AInstruction (op, DupOp.dupOp);

			case opcodes.OP_DUP_X1:
				return new AInstruction (op, DupX1Op.dupx1Op);

			case opcodes.OP_DUP_X2:
				return new AInstruction (op, DupX2Op.dupx2Op);

			case opcodes.OP_DUP2:
				return new AInstruction (op, Dup2Op.dup2Op);

			case opcodes.OP_DUP2_X1:
				return new AInstruction (op, Dup2X1Op.dup2x1Op);

			case opcodes.OP_DUP2_X2:
				return new AInstruction (op, Dup2X2Op.dup2x2Op);

			case opcodes.OP_SWAP:
				return new AInstruction (op, SwapOp.swapOp);

			case opcodes.OP_LDC:
			case opcodes.OP_LDC_W:
			case opcodes.OP_LDC2_W:
				return new a_ldc_inst (op, bc, jpc, a.classfile ());

			case opcodes.OP_INVOKEVIRTUAL:
			case opcodes.OP_INVOKESPECIAL:
			case opcodes.OP_INVOKESTATIC:
			case opcodes.OP_INVOKEINTERFACE:
				return new a_invoke_inst (op, bc, jpc, a);

			case opcodes.OP_GETSTATIC:
			case opcodes.OP_GETFIELD:
				return new a_getfld_inst (op, bc, jpc, a.classfile ());

			case opcodes.OP_AALOAD:
				return new AInstruction (op, new ArrayLoadOp ());

			case opcodes.OP_WIDE:
				op = (short) ((short) bc [jpc+1] & 0x00FF);
				switch (op) {
					case opcodes.OP_IINC:
						return new AInstruction (op, NoOp.noOp ());

					case opcodes.OP_ILOAD:
						return new AInstruction (op, ConstantOp.intOp ());

					case opcodes.OP_FLOAD:
						return new AInstruction (op, ConstantOp.floatOp ());

					case opcodes.OP_LLOAD:
						return new AInstruction (op, ConstantOp.longOp ());

					case opcodes.OP_DLOAD:
						return new AInstruction (op, ConstantOp.doubleOp ());

					case opcodes.OP_ALOAD:
						index = read_i2 (bc, jpc+2);
						return new AInstruction (op, new GetLocalOp (a, index));

					case opcodes.OP_ISTORE:
					case opcodes.OP_FSTORE:
					case opcodes.OP_ASTORE:
					case opcodes.OP_LSTORE:
					case opcodes.OP_DSTORE:
						index = read_i2 (bc, jpc+2);
						return new AInstruction (op, new SetLocalOp (a, index));

					default:
						/* fall through */
				}

			case opcodes.OP_JSR:
			case opcodes.OP_JSR_W:
			case opcodes.OP_RET:
			default:
				throw new AnnotateError ("Invalid opcode: " + 
					opcodes.opcode_names [op]);
		}
	}

	SignatureOp operator () { return oper; }
}

class a_terminal_inst extends AInstruction {
	a_terminal_inst (short op, SignatureOp o) {
		super (op, o);
	}

	public boolean endsflow() {
		return true;
	}
}

class a_branch_inst extends AInstruction {
	protected int[] followers;

	a_branch_inst (short op, SignatureOp o) {
		super (op, o);
	}

	public int[] followers() {
		return followers;
	}

	public String toString () {
		String s = super.toString ();

		for (int i=0; i<followers.length; i++)
			s += " " + followers [i];

		return s;
	}
}

class a_table_switch_inst extends a_branch_inst {
	a_table_switch_inst (short op, byte[] bc, int jpc, SignatureOp o) {
		super (op, o);

		int low, high;
		int pc = jpc + (4 - (jpc % 4));

		int target = jpc + Instruction.read_i4(bc, pc);
		pc += 4;

		low = Instruction.read_i4(bc, pc);
		pc += 4;
		high = Instruction.read_i4(bc, pc);
		pc += 4;

		followers = new int[(high - low) + 2];
		followers [0] = target;

		for (int i=low; i<= high; i++) {
			target = jpc + Instruction.read_i4(bc, pc);
			pc += 4;
			followers [i - low + 1] = target;
		}
	}

	public boolean endsflow() {
		return true;
	}
}

class a_lookup_switch_inst extends a_branch_inst {
	a_lookup_switch_inst (short op, byte[] bc, int jpc, SignatureOp o) {
		super (op, o);

		int pc = jpc + (4 - (jpc % 4));
		int target = jpc + Instruction.read_i4(bc, pc);
		pc += 4;

		int npairs = Instruction.read_i4(bc, pc);
		pc += 4;

		followers = new int [npairs + 1];

		followers [0] = target;

		for (int i=1; i<=npairs; i++) {
			pc += 4;
			followers [i] = jpc + Instruction.read_i4(bc, pc);
			pc += 4;
		}
	}

	public boolean endsflow() {
		return true;
	} 
}

class a_transfer_inst extends a_branch_inst {
	private boolean endsflow;

	a_transfer_inst (short op, byte[] bc, int jpc, SignatureOp o) {
		super (op, o);

		followers = new int [1];

		if (op == opcodes.OP_GOTO_W) {
			followers [0] = jpc + Instruction.read_i4 (bc, jpc + 1);
		} else {
			followers [0] = jpc + Instruction.read_i2 (bc, jpc + 1);
		}

		endsflow = (op == opcodes.OP_GOTO || op == opcodes.OP_GOTO_W);
	}

	public boolean endsflow () {
		return endsflow;
	}
}

class a_new_inst extends AInstruction {
	String cname;

	a_new_inst (short op, byte[] bc, int jpc, ClassFile c) {
		super (op, null);

		int clsid = Instruction.read_i2 (bc, jpc + 1);
		cname = c.getConstantPool ().getEntry (clsid).getName ();

		oper = new ConstantOp (new TypeNewClass (cname, jpc));
	}

	public String toString () {
		return super.toString () + " " + cname;
	}
}

class a_anewarr_inst extends AInstruction {
	a_anewarr_inst (short op, byte[] bc, int jpc, ClassFile c) {
		super (op, null);

		int clsid = Instruction.read_i2 (bc, jpc + 1);
		String cname = "[";
		String comp = c.getConstantPool ().getEntry (clsid).getName ();

		if (comp.charAt (0) == Signature.SIG_ARRAY) {
			cname = "[" + comp;
		} else {
			cname = "[L" + comp + ";";
		}

		oper = new UnaryOp (new TypeClass (cname));
	}
}

class a_multiarr_inst extends AInstruction {
	a_multiarr_inst (short op, byte[] bc, int jpc, ClassFile c) {
		super (op, null);

		int clsid = Instruction.read_i2 (bc, jpc+1);
		int dim = (int) bc [jpc+3] & 0x00FF;

		String cname = c.getConstantPool ().getEntry (clsid).getName ();
		oper = new GenericOp (new TypeClass (cname), dim);
	}
}

class a_ldc_inst extends AInstruction {
	a_ldc_inst (short op, byte[] bc, int jpc, ClassFile c) {
		super (op, null);

		int index = (op == opcodes.OP_LDC) ?
				0x00FF & (int) bc [jpc+1] :
				read_u2 (bc, jpc + 1);

		CPInfo info = c.getConstantPool ().getEntry (index);

		Type t;

		switch (info.getTag ()) {
			case CPInfo.CONSTANT_String:
				t = TypeClass.stringType ();
				break;
			case CPInfo.CONSTANT_Integer:
				t = TypeInt.intType ();
				break;
			case CPInfo.CONSTANT_Long:
				t = TypeLong.longType ();
				break;
			case CPInfo.CONSTANT_Float:
				t = TypeFloat.floatType ();
				break;
			default:
				t = TypeDouble.doubleType ();
		}

		oper = new ConstantOp (t);
	}
}

class a_invoke_inst extends AInstruction {
	String method_name;
	String method_sig;

	a_invoke_inst (short op, byte[] bc, int jpc, ComputeMaps a) 
							throws AnnotateError {
		super (op, null);

		ClassFile c = a.classfile ();
		int index = read_i2 (bc, jpc + 1);

		CPMemberInfo info =
			(CPMemberInfo) c.getConstantPool ().getEntry (index);

		method_name = info.member_name;
		method_sig = info.member_sig;

		MethodSignature sig = new MethodSignature (method_sig);

		int nargs = sig.getNumArgs ();
		if (op != opcodes.OP_INVOKESTATIC) nargs++;

		if (op == opcodes.OP_INVOKESPECIAL && method_name.equals("<init>")) {
			oper = new InitOp (nargs, a);
		} else {
			oper = new GenericOp (Type.getType (sig.getReturnSig ()), nargs);
		}
	}

	public String toString () {
		return super.toString () + " " + method_name + method_sig;
	}
}

class a_getfld_inst extends AInstruction {
	String field_name;
	String field_sig;

	a_getfld_inst (short op, byte[] bc, int jpc, ClassFile c)
							throws AnnotateError {
		super (op, null);

		int index = read_i2 (bc, jpc + 1);

		CPFieldrefInfo info =
			(CPFieldrefInfo) c.getConstantPool ().getEntry (index);

		field_name = info.member_name;
		field_sig = info.member_sig;

		int nargs = (op == opcodes.OP_GETSTATIC) ? 0 : 1;

		oper = new GenericOp (Type.getType (field_sig), nargs);
	}

	public String toString () {
		return super.toString () + " " + field_name + " " + field_sig;
	}
}

class a_cast_inst extends AInstruction {
	String cname;

	a_cast_inst (short op, byte[] bc, int jpc, ClassFile c)
							throws AnnotateError {
		super (op, null);

		int clsid = read_i2 (bc, jpc + 1);
		cname = c.getConstantPool ().getEntry (clsid).getName ();

		oper = new UnaryOp (new TypeClass (cname));
	}

	public String toString () {
		return super.toString () + " " + cname;
	}
}

