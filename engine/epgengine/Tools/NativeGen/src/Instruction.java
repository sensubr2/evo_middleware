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

public class Instruction implements Cloneable {
	static int[] nofollowers = {};
	static int[] nocallees = {};
	static byte[] pushnull_bc = { (byte) (opcodes.OP_ACONST_NULL & 0x00FF) };

	static final byte instruction_length[] = {
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		2, 3, 2, 3, 3, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 
		3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 0, 0, 1, 1, 1, 1, 
		1, 1, 3, 3, 3, 3, 3, 3, 3, 5, 1, 3, 2, 3, 1, 1, 
		3, 3, 1, 1, 1, 4, 3, 3, 5, 5, 1, 1, 1, 1, 3, 3, 
		3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 
		3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 
	};

	protected short opcode;
	protected int orig_jpc;
	protected int length;
	protected byte[] data;		/* includes the opcode */
	protected int index;

	public static int read_u1(byte[] bytes, int jpc) {
		return (bytes[jpc] & 0x000000FF);
	}

	public static int read_u2(byte[] bytes, int jpc) {
		return ((bytes[jpc] << 8) | (bytes[jpc+1] & 0x000000FF)) & 0x0000FFFF;
	}

	public static short read_i2(byte[] bytes, int jpc) {
		return (short)((bytes[jpc] << 8) | (bytes[jpc+1] & 0x0000000FF));
	}

	public static int read_i4(byte[] bytes, int jpc) {
		return ((read_i2(bytes, jpc) << 16) | read_u2(bytes, jpc+2));
	}

	public static int write_i2(int val, byte[] bytes, int jpc) {
		bytes [jpc++] = (byte) (val >>> 8);
		bytes [jpc++] = (byte) (val & 0x00FF);

		return jpc;
	}

	public static int write_i4(int val, byte[] bytes, int jpc) {
		jpc = write_i2 (val >> 16, bytes, jpc);
		jpc = write_i2 (val, bytes, jpc);
		return jpc;
	}

	public static int next_instruction(byte[] bytecodes, int jpc) {
		short op = (short)(bytecodes[jpc] & 0x000000FF);
		int defval;
		int low;
		int high;
		int npairs;
		int offset;

		switch (op) {
		case opcodes.OP_TABLESWITCH:
			jpc = jpc + (4 - (jpc % 4));
			defval = read_i4(bytecodes, jpc); jpc += 4;
			low = read_i4(bytecodes, jpc); jpc += 4;
			high = read_i4(bytecodes, jpc); jpc += 4;
			jpc += ((high - low + 1) * 4);
			return jpc;		
		case opcodes.OP_LOOKUPSWITCH:
			jpc = jpc + (4 - (jpc % 4));
			offset = read_i4(bytecodes, jpc); jpc += 4;
			npairs = read_i4(bytecodes, jpc); jpc += 4;
			jpc += (npairs * 8);
			offset += 8;
			return jpc;		
		case opcodes.OP_WIDE:
			++jpc;
			op = (short)(bytecodes[jpc] & 0x000000FF);
			if (op == opcodes.OP_IINC) {
				jpc += 5;
			} else {
				jpc += 3;
			}
			return jpc;
		default:
			return jpc + instruction_length [op];
		}
	}

	public static Instruction parse_instruction(
							byte[] bytecodes, int jpc) {
		short op = (short)(bytecodes[jpc] & 0x000000FF);
		Debug.inst("\t[" + jpc + "] " + opcodes.opcode_names [op]);

		switch (op) {
		/**
			Switch instructions
		  */
		case opcodes.OP_TABLESWITCH:
			return new table_switch_inst(op, bytecodes, jpc);

		case opcodes.OP_LOOKUPSWITCH:
			return new lookup_switch_inst(op, bytecodes, jpc);

		case opcodes.OP_IFEQ:
		case opcodes.OP_IFNE:
		case opcodes.OP_IFLT:
		case opcodes.OP_IFGE:
		case opcodes.OP_IFGT:
		case opcodes.OP_IFLE:
		case opcodes.OP_IF_ICMPEQ:
		case opcodes.OP_IF_ICMPNE:
		case opcodes.OP_IF_ICMPLT:
		case opcodes.OP_IF_ICMPGE:
		case opcodes.OP_IF_ICMPGT:
		case opcodes.OP_IF_ICMPLE:
		case opcodes.OP_IF_ACMPEQ:
		case opcodes.OP_IF_ACMPNE:
		case opcodes.OP_IFNULL:
		case opcodes.OP_IFNONNULL:
		case opcodes.OP_GOTO:
		case opcodes.OP_GOTO_W:
			return new transfer_inst (op, bytecodes, jpc);

		case opcodes.OP_IRETURN:
		case opcodes.OP_LRETURN:
		case opcodes.OP_FRETURN:
		case opcodes.OP_DRETURN:
		case opcodes.OP_ARETURN:
		case opcodes.OP_RETURN:
		case opcodes.OP_ATHROW:
			return new terminal_inst (op, bytecodes, jpc);

		case opcodes.OP_JSR:
			return new call_inst (op, bytecodes, jpc, false);

		case opcodes.OP_JSR_W:
			return new call_inst (op, bytecodes, jpc, true);

		case opcodes.OP_RET:
			return new ret_inst (op, bytecodes, jpc, false);

		case opcodes.OP_WIDE:
			op = (short)(bytecodes[jpc+1] & 0x000000FF);
			if (op == opcodes.OP_IINC) {
				return new Instruction (opcodes.OP_WIDE, 6, bytecodes, jpc);
			} else if (op == opcodes.OP_RET) {
				jpc += 3;
				return new ret_inst (opcodes.OP_RET, bytecodes, jpc, true);
			} else
				return new Instruction (opcodes.OP_WIDE, 4, bytecodes, jpc);

		default:	
			return new Instruction (op, instruction_length [op], bytecodes, jpc);
		}
	}

	public Instruction() {
	}

	public Instruction(short op, int len, byte[] bytecodes, int jpc) {
		orig_jpc = jpc;
		opcode = op;
		length = len;
		if (len > 0) {
			data = new byte [len];
			System.arraycopy (bytecodes, jpc, data, 0, len);
		}
	}

	public Object clone () {
	/*
		Instruction i = new Instruction ();
		i.opcode = opcode;
		i.length = length;
		if (length > 0) {
			i.data = new byte [length];
			System.arraycopy (data, 0, i.data, 0, length);
		}

		return i;
	*/

		return this;
	}

	public String toString() {
		return opstrings.opstring (opcode);
	}

	public String toString_full () {
		return toString () + "   originally at " + orig_jpc;
	}

	public int[] followers () {
		return nofollowers;
	}

	public int[] callees () {
		return nocallees;
	}

	public int length () {
		return length;
	}

	public boolean endsflow() {
		return false;
	}

	public boolean exits () {
		return false;
	}

	/* recomputes instruction size based on start jpc */
	/* overridden by tableswitch and lookupswitch instructions */
	public int resize (int jpc) {
		return length;
	}

	public void index (int i) { this.index = i; }
	public int index () { return index; }

	public static Instruction goto_instruction (int target, int index) {
		byte[] codes = { (byte) (opcodes.OP_GOTO & 0x00FF), 0, 0 };
		codes [1] = (byte) ((target & 0x00FFFF) >>> 8);
		codes [2] = (byte) (target & 0x00FF);

		Instruction i = new transfer_inst (opcodes.OP_GOTO, codes, 0);
		i.index = index;

		return i;
	}

	public static Instruction pushnull_instruction (int index) {
		Instruction i =
			new Instruction (opcodes.OP_ACONST_NULL, 1, pushnull_bc, 0);
		i.index = index;

		return i;
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		System.arraycopy (data, 0, bc, jpc, length);
		return (jpc + length);
	}
}

class branch_inst extends Instruction {
	protected int[] followers;

	public int[] followers() {
		return followers;
	}

	public String toString() {
		String s = super.toString() + " ";
		for (int i=0; i<followers.length; i++)
			s = s + followers [i] + " ";

		return s;
	}
}

class table_switch_inst extends branch_inst {
	int low, high;

	private table_switch_inst () {
	}

	table_switch_inst (short op, byte[] bytecodes, int jpc) {
		orig_jpc = jpc;
		opcode = op;
		int pc = jpc + (4 - (jpc % 4));

		int target = jpc + Instruction.read_i4(bytecodes, pc);
		pc += 4;

		low = Instruction.read_i4(bytecodes, pc);
		pc += 4;
		high = Instruction.read_i4(bytecodes, pc);
		pc += 4;

		followers = new int[(high - low) + 2];
		followers [0] = target;

		for (int i=low; i<= high; i++) {
			target = jpc + Instruction.read_i4(bytecodes, pc);
			pc += 4;
			followers [i - low + 1] = target;
		}

		length = pc - jpc;
	}

	public Object clone () {
		table_switch_inst i = new table_switch_inst ();

		i.orig_jpc = orig_jpc;
		i.opcode = opcode;
		i.length = length;
		i.low = low;
		i.high = high;
		i.index = index;

		i.followers = new int [followers.length];

		System.arraycopy (followers, 0, i.followers, 0, followers.length);
		return i;
	}

	public boolean endsflow() {
		return true;
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		bc [jpc] = (byte) opcode;
		jpc = jpc + (4 - (jpc % 4));

		jpc = write_i4 (followers [0], bc, jpc);

		jpc = write_i4 (low, bc, jpc);
		jpc = write_i4 (high, bc, jpc);

		for (int i=1; i< followers.length; i++) {
			jpc = write_i4 (followers [i], bc, jpc);
		}

		return jpc;
	}

	public int resize (int jpc) {
		int pc = jpc + (4 - (jpc % 4));

		pc += 4*(high - low + 4);

		Debug.preverifln ("tableswitch: lengths " + length + " -> " +
					(pc - jpc));

		return (length = pc - jpc);
	}
}

class lookup_switch_inst extends branch_inst {
	int[] cases;

	private lookup_switch_inst () {
	}

	lookup_switch_inst (short op, byte[] bytecodes, int jpc) {
		orig_jpc = jpc;
		opcode = op;
		int pc = jpc + (4 - (jpc % 4));

		int target = jpc + Instruction.read_i4(bytecodes, pc);
		pc += 4;

		int npairs = Instruction.read_i4(bytecodes, pc);
		pc += 4;

		followers = new int [npairs + 1];
		cases = new int [npairs];

		followers [0] = target;

		for (int i=0; i<npairs; i++) {
			cases [i] = Instruction.read_i4(bytecodes, pc);
			pc += 4;
			target = jpc + Instruction.read_i4(bytecodes, pc);
			pc += 4;
			followers [i+1] = target;
		}
		
		length = pc - jpc;
	}

	public Object clone () {
		lookup_switch_inst i = new lookup_switch_inst ();

		i.orig_jpc = orig_jpc;
		i.opcode = opcode;
		i.length = length;
		i.index = index;

		i.followers = new int [followers.length];
		i.cases = new int [cases.length];

		System.arraycopy (followers, 0, i.followers, 0, followers.length);
		System.arraycopy (cases, 0, i.cases, 0, cases.length);

		return i;
	}

	public boolean endsflow() {
		return true;
	} 

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		bc [jpc] = (byte) opcode;
		jpc = jpc + (4 - (jpc % 4));

		jpc = write_i4 (followers [0], bc, jpc);

		jpc = write_i4 (cases.length, bc, jpc);

		for (int i=0; i<cases.length; i++) {
			jpc = write_i4 (cases [i], bc, jpc);

			jpc = write_i4 (followers [i+1], bc, jpc);
		}

		return jpc;
	}

	public int resize (int jpc) {
		int pc = jpc + (4 - (jpc % 4));

		pc += 8*(cases.length + 1);

		Debug.preverifln ("tableswitch: lengths " + length + " -> " +
					(pc - jpc));

		return (length = pc - jpc);
	}
}

class transfer_inst extends branch_inst {
	private boolean endsflow;

	private transfer_inst () {
	}

	transfer_inst (short op, byte[] bytecodes, int jpc) {
		orig_jpc = jpc;
		opcode = op;
		followers = new int [1];

		if (op == opcodes.OP_GOTO_W) {
			length = 5;
			followers [0] = jpc + Instruction.read_i4 (bytecodes, jpc + 1);
		} else {
			length = 3;
			followers [0] = jpc + Instruction.read_i2 (bytecodes, jpc + 1);
		}

		endsflow = (op == opcodes.OP_GOTO || op == opcodes.OP_GOTO_W);
	}

	public boolean endsflow () {
		return endsflow;
	}

	public Object clone () {
		transfer_inst i = new transfer_inst ();

		i.orig_jpc = orig_jpc;
		i.opcode = opcode;
		i.length = length;
		i.endsflow = endsflow;
		i.index = index;
		i.followers = new int [followers.length];

		System.arraycopy (followers, 0, i.followers, 0, followers.length);

		return i;
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		bc [jpc++] = (byte) opcode;

		if (opcode == opcodes.OP_GOTO_W) {
			jpc = write_i4 (followers [0], bc, jpc);
		} else {
			if (followers [0] > Short.MAX_VALUE || followers [0] < Short.MIN_VALUE) {
				throw new InlineError ("jump offset too large!");
			}
			jpc = write_i2 (followers [0], bc, jpc);
		}

		return jpc;
	}

}

class terminal_inst extends Instruction {
	terminal_inst () {
	}

	terminal_inst (short op, byte[] bytecodes, int jpc) {
		super (op, instruction_length [op], bytecodes, jpc);
	}

	public boolean endsflow() {
		return true;
	}
}

class ret_inst extends terminal_inst {
	boolean wide;
	int index;

	ret_inst (short op, byte[] bytecodes, int jpc, boolean wide) {
		orig_jpc = jpc;
		opcode = op;
		this.wide = wide;

		jpc++;
		if (wide) {
			index = Instruction.read_u2 (bytecodes, jpc);
			length = 4;
		} else {
			index = (short) bytecodes [jpc];
			length = 2;
		}
	}

	public boolean exits () {
		return true;
	}

	public String toString() {
		String s = wide ? "wide ret " : "ret ";
		return s + index;
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		if (wide) {
			bc [jpc++] = (byte) opcodes.OP_WIDE;
			bc [jpc++] = (byte) opcode;
			jpc = write_i2 (index, bc, jpc);
		} else {
			bc [jpc++] = (byte) opcode;
			bc [jpc++] = (byte) index;
			/* jpc = write_i2 (index, bc, jpc); */
		}

		return jpc;
	}
}

class call_inst extends Instruction {
	boolean wide;
	int[] callees;

	private call_inst () {
	}

	call_inst (short op, byte[] bytecodes, int jpc, boolean wide) {
		int target;

		orig_jpc = jpc;
		opcode = op;
		this.wide = wide;

		callees = new int [1];
		if (wide) {
			length = 5;
			target = jpc + Instruction.read_i4 (bytecodes, jpc+1);
		} else {
			length = 3;
			target = jpc + Instruction.read_i2 (bytecodes, jpc+1);
		}

		callees [0] = target;
	}

	public String toString() {
		String s = wide ? "wide " : "";
		return s + "jsr " + callees [0];
	}

	public int[] callees () {
		return callees;
	}

	public Object clone () {
		call_inst c = new call_inst ();

		c.orig_jpc = orig_jpc;
		c.opcode = opcode;
		c.wide = wide;
		c.length = length;

		c.callees = new int [1];
		c.callees [0] = callees [0];

		return c;
	}

	public int writeOut (byte[] bc, int jpc) throws InlineError {
		int target = callees [0];
		bc [jpc++] = (byte) opcode;

		if (wide) {
			jpc = write_i4 (target, bc, jpc);
		} else {
			if (target > Short.MAX_VALUE || target < Short.MIN_VALUE) {
				throw new InlineError ("procedure offset too large!");
			}

			jpc = write_i2 (target, bc, jpc);
		}

		return jpc;
	}
}

