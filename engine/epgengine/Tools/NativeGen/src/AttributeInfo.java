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

class AttributeInfo {
	// public fields

	public static final String SourceFile = "SourceFile";
	public static final String ConstantValue = "ConstantValue";
	public static final String Code = "Code";
	public static final String Exceptions = "Exceptions";
	public static final String LineNumberTable = "LineNumberTable";
	public static final String LocalVariableTable = "LocalVariableTable";
	public static final String StackMap = "StackMap";
	
	public static AttributeInfo read_attribute(ConstantPool cp, DataInputStream di) throws IOException {
		int attrib_name_index = di.readShort();
		int attribute_len = di.readInt();
		String attr_name = cp.getString(attrib_name_index);
		Debug.out("Reading attribute named " + attr_name);
		AttributeInfo new_attribute = null;
		
		if (attr_name.equals(Code)) {
			new_attribute = new CodeAttribute(cp, di);
		} else if (attr_name.equals(LineNumberTable)) {
			new_attribute = new LineNumberTableAttribute(di);
		} else if (attr_name.equals(ConstantValue)) {
			new_attribute = new ConstantValueAttribute(di);
		} else if (attr_name.equals(SourceFile)) {
			new_attribute = new SourceFileAttribute(cp, di);
		} else if (attr_name.equals(LocalVariableTable)) {
			new_attribute = new LocalVariableTableAttribute(cp, di);
		} else if (attr_name.equals(StackMap)) {
			new_attribute = new StackMapAttribute(cp, di);
		} else if (attr_name.equals(Exceptions)) {
			new_attribute = new ExceptionAttribute(di);
        } else {
			new_attribute = new AttributeInfo();
			if (attribute_len > 0) {
				new_attribute.info = new byte[(int)attribute_len];
			}
			for (int i = 0; i < attribute_len; i++) {
				new_attribute.info[i] = di.readByte();
			}
		}
		if (new_attribute != null) {
			new_attribute.attribute_name_index = attrib_name_index;
			new_attribute.attribute_length = attribute_len;
			new_attribute.name = attr_name;
		}
		return new_attribute;
	}

	String getName() {
		return name;
	}

	void dump(PrintStream out, String indent) {
		out.println(indent + "Attribute " + name + " size " + attribute_length);
	}

	/* overridden for all known attributes */
	void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (attribute_name_index);
		o.writeInt ((int)attribute_length);

		if (attribute_length > 0) {
			o.write (info, 0, info.length);
		}
	}

	// Protected fields

	protected int attribute_name_index;
	protected long attribute_length;
	protected String name;
	protected byte info[];
}

