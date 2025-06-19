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
import java.util.*;

public class FieldInfo {

	// Public fields

	public static final short ACC_PUBLIC = 0x0001;
	public static final short ACC_PRIVATE = 0x0002;
	public static final short ACC_PROTECTED = 0x0004;
	public static final short ACC_STATIC = 0x0008;
	public static final short ACC_FINAL = 0x0010;
	public static final short ACC_VOLATILE = 0x0040;
	public static final short ACC_TRANSIENT = 0x0080;

	// Constructors

	FieldInfo(ConstantPool cp, int index, DataInputStream di) 
													throws IOException {
		this.index = index;
		access_flags = di.readShort();
		name_index = di.readShort();
		name = cp.getString(name_index);
		descriptor_index = di.readShort();
		sig_string = cp.getString(descriptor_index);
		sig = new Signature(sig_string);
		attributes_count = di.readShort();
		int i;
		Debug.out("Read in field " + name);
		if (attributes_count > 0) {
			attributes = new AttributeInfo[attributes_count];
			for (i = 0; i < attributes_count; i++) {
				attributes[i] = AttributeInfo.read_attribute(	
												cp, di);
				if (attributes[i].getName().equals(
								AttributeInfo.ConstantValue)) {

					constant_value_index = 
							((ConstantValueAttribute)attributes[i]).getIndex();
				}
			}
		}
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (access_flags);
		o.writeShort (name_index);
		o.writeShort (descriptor_index);

		o.writeShort (attributes_count);
		int i;
		if (attributes_count > 0) {
			for (i = 0; i < attributes_count; i++) {
				attributes[i].writeOut (o);
			}
		}
	}

	// Public methods

	public boolean isStatic() {
		return ((access_flags & ACC_STATIC) != 0);
	}

	public boolean isFinal() {
		return ((access_flags & ACC_FINAL) != 0);
	}

	public int computeSize(int current_offset) {
		int size = sig.getFieldSize();
		int pad;
		pad = size - (current_offset % size);
		if (pad == size) {
			pad = 0;
		} else {
			current_offset += pad;
		}

		offset = current_offset;
		current_offset += size;
		return current_offset;
	}

	public void link(Hashtable namespace) {
		sig.link(namespace);
	}

	// Accessors

	public String getName() {
		return name;
	}

	public String getDescriptor() {
		return sig_string;
	}

	public Signature getSignature() {
		return sig;
	}

	public short getAccessFlags() {
		return access_flags;
	}

	public int getGlobalIndex() {
		return global_index;
	}

	public void setGlobalIndex(ClassFile cf, int i) {
		defining_class = cf;
		global_index = i;
	}

	public ClassFile getDefiningClass() {
		return defining_class;
	}

	public short getConstantValueIndex() {
		return constant_value_index;
	}

	public int getOffset() {
		return offset;
	}

        public int getAttributesCount() {
                return attributes_count;
        }

        public AttributeInfo getAttributeInfo(int i) {
                return attributes[i];
        }

	// Protected fields

	protected int index;
	protected short access_flags;
	protected int name_index;
	protected int descriptor_index;
	protected int attributes_count;
	protected AttributeInfo attributes[];
	protected String name;
	protected String sig_string;
	protected Signature sig;

	protected int offset;

	protected ClassFile defining_class;
	protected int global_index;

	protected short constant_value_index = 0;
}
