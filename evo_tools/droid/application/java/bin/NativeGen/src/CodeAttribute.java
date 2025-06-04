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

import java.io.*;

class CodeAttribute extends AttributeInfo {

	// Constructors

	CodeAttribute(ConstantPool cp, DataInputStream di) throws IOException {
		this.cp = cp;
		max_stack = di.readShort();
		max_locals = di.readShort();
		code_length = di.readInt();
		Debug.out("max_stack = " + max_stack);
		Debug.out("max_locals = " + max_locals);
		Debug.out("code_length = " + code_length);
		if (code_length > 0) {
			code = new byte[(int)code_length];
			for (int i = 0; i < code_length; i++) {
				code[i] = di.readByte();
			}
		} else {
			code = null;
		}
		exception_table_length = di.readShort();
		Debug.out("reading " + exception_table_length + " exceptions");
		if (exception_table_length > 0) {
			exceptions = new ExceptionTable[exception_table_length];
			for (int i = 0; i < exception_table_length; i++) {
				exceptions[i] = new ExceptionTable(cp, di);
			}
		} else {
			exceptions = null;
		}
		attributes_count = di.readShort();
		Debug.out("Reading " + attributes_count + " method attributes");
		attributes = new AttributeInfo[attributes_count];
		for (int i = 0; i < attributes_count; i++) {
			attributes[i] = AttributeInfo.read_attribute(cp, di);
		}
	}
	
	// Public methods

	public void expandBytecodes() {
		instructions = new Instruction[(int)code_length];
		for (int jpc = 0; jpc < code_length; ) {
			instructions[jpc] = Instruction.parse_instruction(code, jpc);
			Debug.instln("");
			jpc = Instruction.next_instruction(code, jpc);
		}
	}

	public void linkFastOpcodes() {
		int len = (code == null) ? 0 : code.length;
		int jpc = 0;
		short the_op;

		while (jpc < len) {
			the_op = (short)(code[jpc] & 0x00FF);
			switch (the_op) {
			case opcodes.OP_GETFIELD: {
				int index = Instruction.read_u2(code, jpc+1);
				FieldInfo fi = cp.getField(index);
				int offset = fi.getOffset();
				int size = fi.getSignature().getFieldSize();
				boolean bad_field = fi.isStatic();

				if ((!bad_field) && (offset <= 255) && (size <= 4)) {
					code[jpc] = (byte)opcodes.OP_GETFIELD_FAST;
					code[jpc+1] = (byte)offset;
					code[jpc+2] = 0;
				} else if ((!bad_field) && (offset <= 255) && (size == 8)) {
					code[jpc] = (byte)opcodes.OP_GETFIELD2_FAST;
					code[jpc+1] = (byte)offset;
					code[jpc+2] = 0;
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_PUTFIELD: {
				int index = Instruction.read_u2(code, jpc+1);
				FieldInfo fi = cp.getField(index);
				int offset = fi.getOffset();
				int size = fi.getSignature().getFieldSize();
				boolean bad_field = fi.isStatic();

				if ((!bad_field) && (offset <= 255) && (size <= 4)) {
					code[jpc] = (byte)opcodes.OP_PUTFIELD_FAST;
					code[jpc+1] = (byte)offset;
					code[jpc+2] = 0;
				} else if ((!bad_field) && (offset <= 255) && (size == 8)) {
					code[jpc] = (byte)opcodes.OP_PUTFIELD2_FAST;
					code[jpc+1] = (byte)offset;
					code[jpc+2] = 0;
				}
				jpc += 3;

				break;
			}
			case opcodes.OP_GETSTATIC: {
				int index = Instruction.read_u2(code, jpc+1);
				FieldInfo fi = cp.getField(index);
				int offset = fi.getOffset();
				int size = fi.getSignature().getFieldSize();
				boolean bad_field = !(fi.isStatic());

				if (!bad_field) {
					if (size <= 4) {
						code[jpc] = (byte)opcodes.OP_GETSTATIC_FAST;
					} else if (size == 8) {
						code[jpc] = (byte)opcodes.OP_GETSTATIC2_FAST;
					}
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_PUTSTATIC: {
				int index = Instruction.read_u2(code, jpc+1);
				FieldInfo fi = cp.getField(index);
				int offset = fi.getOffset();
				int size = fi.getSignature().getFieldSize();
				boolean bad_field = !(fi.isStatic());

				if (!bad_field) {
					if (size <= 4) {
						code[jpc] = (byte)opcodes.OP_PUTSTATIC_FAST;
					} else if (size == 8) {
						code[jpc] = (byte)opcodes.OP_PUTSTATIC2_FAST;
					}
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_INVOKEVIRTUAL: {
				int index = Instruction.read_u2(code, jpc+1);
				MethodInfo mi = cp.getMethod(index);
				int omt_index = mi.getOmtIndex();
				int num_args = mi.getNumArgWords();
				if (omt_index <= 255) {
					code[jpc] = (byte)opcodes.OP_INVOKESPECIAL_FAST;
					code[jpc+1] = (byte)omt_index;
					code[jpc+2] = (byte)num_args;
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_TABLESWITCH: {
				int npairs;
				int defval;
				int low;
				int high;

				jpc = jpc + (4 - (jpc % 4));
				defval = Instruction.read_i4(code, jpc); jpc += 4;
				low = Instruction.read_i4(code, jpc); jpc += 4;
				high = Instruction.read_i4(code, jpc); jpc += 4;
				jpc += ((high - low + 1) * 4);
				break;
			}
			case opcodes.OP_LOOKUPSWITCH: {
				int npairs;
				int offset;

				jpc = jpc + (4 - (jpc % 4));
				offset = Instruction.read_i4(code, jpc); jpc += 4;
				npairs = Instruction.read_i4(code, jpc); jpc += 4;
				jpc += (npairs * 8);
				break;
			}
			case opcodes.OP_WIDE:
				++jpc;
				the_op = code[jpc];
				if (the_op == opcodes.OP_IINC) {
					jpc += 5;
				} else {
					jpc += 3;
				}
				break;
			case opcodes.OP_LDC: {
				int index = Instruction.read_u1(code, jpc+1);
				if (cp.getTag(index) == CPInfo.CONSTANT_String) {
					code[jpc] = (byte)opcodes.OP_LDC_STRING;
				}
				jpc += 2;
				break;
			}
			case opcodes.OP_LDC_W: {
				int index = Instruction.read_u2(code, jpc+1);
				if (cp.getTag(index) == CPInfo.CONSTANT_String) {
					code[jpc] = (byte)opcodes.OP_LDC_W_STRING;
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_ANEWARRAY: {
				int index = Instruction.read_u2(code, jpc+1);
                                if (cp.getTag(index) == CPInfo.CONSTANT_Class) {
                                  if(((CPClassInfo)cp.getEntry(index)).isArrayClass())
					code[jpc] = (byte)opcodes.OP_ANEWARRAY_ARRAY;
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_CHECKCAST: {
				int index = Instruction.read_u2(code, jpc+1);
                                if (cp.getTag(index) == CPInfo.CONSTANT_Class) {
                                  if(((CPClassInfo)cp.getEntry(index)).isArrayClass())
					code[jpc] = (byte)opcodes.OP_CHECKCAST_ARRAY;
				}
				jpc += 3;
				break;
			}
			case opcodes.OP_INSTANCEOF: {
				int index = Instruction.read_u2(code, jpc+1);
                                if (cp.getTag(index) == CPInfo.CONSTANT_Class) {
                                  if(((CPClassInfo)cp.getEntry(index)).isArrayClass())
					code[jpc] = (byte)opcodes.OP_INSTANCEOF_ARRAY;
				}
				jpc += 3;
				break;
			}
			default:
				jpc += Instruction.instruction_length[the_op];
				break;

			}
		}
	}

	public void markReferenced(ConstantPool cp) {
	/*
		if (code != null) {
			for (int jpc = 0; jpc < code_length;) {
				instructions[jpc].mark_cp_entry(cp);
				jpc = Instruction.next_instruction(code, jpc);
			}
		}
	*/
	}

	// Accessors 

	public void setBytecodes (byte[] bc) {
		if (code != bc) {
			attribute_length += (bc.length - code_length);
			code_length = bc.length;
			code = bc;
		}
	}

	public byte[] getBytecodes() {
		return code;
	}

	public Instruction[] getInstructions() {
		return instructions;
	}

	public int getMaxStack() {
		return max_stack;
	}

	public int getMaxLocals() {
		return max_locals;
	}

	public int getNumHandlers() {
		return exception_table_length; 
	}

	public ExceptionTable[] getExceptionHandlers () {
		return exceptions;
	}

	public void setExceptionHandlers (ExceptionTable[] e) {
		int diff = e.length - exception_table_length;

		exception_table_length = e.length;
		exceptions = e;

		attribute_length += 8*diff;
	}

	public LocalVariableTableAttribute getLocalVariableAttribute() {
	    if (attributes_count > 0) {
			for (int i = 0; i < attributes_count; i++) {
				if (attributes[i].getName().equals(
										AttributeInfo.LocalVariableTable)) {
					return (LocalVariableTableAttribute)attributes[i];
				}
			}
	    }
	    return null;
	}

	public LineNumberTableAttribute getLineNumberAttribute() {
	    if (attributes_count > 0) {
			for (int i = 0; i < attributes_count; i++) {
				if (attributes[i].getName().equals(
										AttributeInfo.LineNumberTable)) {
					return (LineNumberTableAttribute)attributes[i];
				}
			}
	    }
	    return null;
	}

	public void setStackMapAttribute(StackMapAttribute s, ConstantPool cp) {
		int i;

		for (i=0; i<attributes_count; i++) {
			if (attributes [i].getName ().equals (AttributeInfo.StackMap)) {
				break;
			}
		}

		s.attribute_name_index = cp.getUtf8Index (AttributeInfo.StackMap);
		if (i < attributes_count) {
			/* prior stackmap attribute found */
			Debug.preverifln ("Found prior attribute of size "
					+ attributes [i].attribute_length);

			attribute_length -= (attributes [i].attribute_length + 6);
		} else {
			/* search for and if necessary, insert 'StackMap' UTF8 string */
			/* into the constant pool */
			Debug.preverifln ("No prior map");

			AttributeInfo[] new_attributes = new AttributeInfo [i+1];
			System.arraycopy (attributes, 0, new_attributes, 0, i);
			attributes = new_attributes;
			attributes_count++;
		}

		attributes [i] = s;
		attribute_length += (s.attribute_length + 6);
	}

	void dump(PrintStream out, String indent) {
		super.dump(out, indent);
		for(int i=0; i<attributes.length; i++)
			attributes[i].dump(out, indent + "  ");
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (attribute_name_index);
		o.writeInt ((int)attribute_length);

		o.writeShort (max_stack);
		o.writeShort (max_locals);
		o.writeInt ((int) code_length);
		if (code_length > 0)
			o.write (code, 0, code.length);

		o.writeShort (exception_table_length);
		if (exception_table_length > 0) {
			for (int i = 0; i < exception_table_length; i++) {
				exceptions[i].writeOut (o);
			}
		}

		o.writeShort (attributes_count);
		for (int i = 0; i < attributes_count; i++) {
			attributes[i].writeOut(o);
		}
	}

	// Protected fields

	protected int max_stack;
	protected int max_locals;
	protected long code_length;
	protected byte code[];
	protected int exception_table_length;
	protected ExceptionTable exceptions[];
	protected int attributes_count;
	protected AttributeInfo attributes[];

	protected ConstantPool cp;

	protected Instruction instructions[];

	private static int global_exception_index = 0;
}

