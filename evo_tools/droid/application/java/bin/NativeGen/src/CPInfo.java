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

public abstract class CPInfo {

	// Public fields

	public static final byte CONSTANT_Class = 7;
	public static final byte CONSTANT_Fieldref = 9;
	public static final byte CONSTANT_Methodref = 10;
	public static final byte CONSTANT_InterfaceMethodref = 11;
	public static final byte CONSTANT_String = 8;
	public static final byte CONSTANT_Integer = 3;
	public static final byte CONSTANT_Float = 4;
	public static final byte CONSTANT_Long = 5;
	public static final byte CONSTANT_Double = 6;
	public static final byte CONSTANT_NameAndType = 12;
	public static final byte CONSTANT_Utf8 = 1;
	public static final byte CONSTANT_SecondSlot = 14;
	public static final byte CONSTANT_ArraySig = 13;
	public static final byte CONSTANT_Invalid = 15;

	// Public methods

	public static CPInfo read_cp_entry(DataInputStream di, int index, CPInfo last_entry) {
		byte new_tag;
		byte last_tag;
		if (last_entry != null) {
			last_tag = last_entry.tag;
		} else {
			last_tag = 0;
		}
		if ((last_tag == CONSTANT_Double) || (last_tag == CONSTANT_Long)) {
			return new CPSecondSlot(index-1);
		}
		try {
			CPInfo cp = null;
			new_tag = di.readByte();
			Debug.out("new_tag = " + new_tag + " " + CPEntryNames[new_tag]);
			switch (new_tag) {
			case CONSTANT_Class:
				cp = new CPClassInfo(di);
				break;
			case CONSTANT_Fieldref:
				cp = new CPFieldrefInfo(di);
				break;
			case CONSTANT_Methodref:
				cp = new CPMethodrefInfo(di);
				break;
			case CONSTANT_InterfaceMethodref:
				cp = new CPInterfaceMethodrefInfo(di);
				break;
			case CONSTANT_String:
				cp = new CPStringInfo(di);
				break;
			case CONSTANT_NameAndType:
				cp = new CPNameAndTypeInfo(di);
				break;
			case CONSTANT_Integer:
				cp = new CPIntegerInfo(di);
				break;
			case CONSTANT_Float:
				cp = new CPFloatInfo(di);
				break;
			case CONSTANT_Double:
				cp = new CPDoubleInfo(di);
				break;
			case CONSTANT_Long:
				cp = new CPLongInfo(di);
				break;
			case CONSTANT_Utf8:
				cp = new CPUtf8Info(di);
				break;
			}
			if (cp != null) {
				cp.index = index;
			}
			return cp;
		} catch (IOException e) {
			return null;
		}
	}
	
	public void resolve(CPInfo cp[]) {
	}

	public void dump(PrintStream out) {
	}

	public void link(Hashtable namespace) {
	}

	public void markReferenced() {
		referenced = true;
	}

	public boolean isReferenced() {
		return referenced;
	}

	public void setROMIndex(int i) {
		rom_index = i;
	}

	public int getROMIndex() {
		return rom_index;
	}

	// Accessor methods

	public byte getTag() {
		return tag;
	}
	
	public String getString() {
		return null;
	}
	public String getName() {
		return null;
	}
	public String getDescriptor() {
		return null;
	}

	public ClassFile getJavaClass() {
		return null;
	}

	public MethodInfo getMethod() {
		return null;
	}

	public FieldInfo getField() {
		return null;
	}

	public int getInteger() {
		return 0;
	}

	public float getFloat() {
		return 0.0f;
	}

	public long getLong() {
		return 0;
	}

	public double getDouble() {
		return 0.0;
	}

	public int getOMTIndex() {
		return MethodInfo.OMT_NULL;
	}

	public static CPInfo newUtf8 (String s) {
		return new CPUtf8Info (s);
	}

	public abstract void writeOut (DataOutputStream o) throws Exception;

	// Protected fields

	protected byte tag;
	protected int index;
	protected int rom_index;
	
	protected boolean referenced = false;

	// Private fields

	private static final String CPEntryNames[] = {
		"",
		"Utf8",
		"",
		"Integer",
		"Float",
		"Long",
		"Double",
		"Class",
		"String",
		"Fieldref",
		"Methodref",
		"InterfaceMethodref",
		"NameAndType"
	};
	
}

class CPMethodrefInfo extends CPMemberInfo {

	private MethodInfo my_method;

	CPMethodrefInfo(DataInputStream di) throws IOException {
		super(di);
		tag = CONSTANT_Methodref;
	}	
	public void link(Hashtable namespace) {
		super.link(namespace);
		if (my_class == null) {
		    System.out.println("CPMethodRef my_class is null!");
		    System.out.println("Class name = " + class_name);
		    System.out.println("Member name = " + member_name);
		    System.out.println("Member sig = " + member_sig);
		}
		my_method = my_class.getMethod(member_name, member_sig);
		Debug.assert(my_method != null, "didn't find method " + getClassName() + "." + member_name  + member_sig);
	}

	public MethodInfo getMethod() {
		return my_method;
	}

	public int getOMTIndex() {
		return my_method.getOmtIndex();
	}
}

class CPStringInfo extends CPInfo {
	private int string_index;
	private String string;
	CPStringInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_String;
		string_index = di.readShort();
		Debug.out("Creating String_info " + string_index);
	}
	public void resolve(CPInfo cp[]) {
		string = cp[string_index].getString();
	}
	public void dump(PrintStream out) {
		out.println("\tName=\""+string+"\"(#"+string_index+")");
	}
	public String getString() {
		return string;
	}
	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeShort (string_index);
	}
}

class CPIntegerInfo extends CPInfo {
	private int data;
	CPIntegerInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_Integer;
		data = di.readInt();
	}

	public int getInteger() {
		return data;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeInt (data);
	}
}

class CPFloatInfo extends CPInfo {
	private float data;
	CPFloatInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_Float;
		data = di.readFloat();
	}

	public float getFloat() {
		return data;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeFloat (data);
	}
}

class CPLongInfo extends CPInfo {
	private long data;
	CPLongInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_Long;
		data = di.readLong();
	}

	public long getLong() {
		return data;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeLong (data);
	}
}

class CPDoubleInfo extends CPInfo {
	private double data;
	CPDoubleInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_Double;
		data = di.readDouble();
	}

	public double getDouble() {
		return data;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeDouble (data);
	}
}

class CPNameAndTypeInfo extends CPInfo {
	private int name_index;
	private int descriptor_index;
	private String name;
	private String descriptor;
	
	CPNameAndTypeInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_NameAndType;
		name_index = di.readShort();
		descriptor_index = di.readShort();
	}
	
	public void resolve(CPInfo[] cp) {
		name = cp[name_index].getString();
		descriptor = cp[descriptor_index].getString();
	}
	
	public String getName() {
		return name;
	}
	
	public String getDescriptor() {
		return descriptor;
	}

	public int getNameIndex() {
		return name_index;
	}
	
	public int getDescriptorIndex() {
		return descriptor_index;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeShort (name_index);
		o.writeShort (descriptor_index);
	}
}

class CPUtf8Info extends CPInfo {
	private String str;
	
	CPUtf8Info(DataInputStream di) throws IOException {
		tag = CONSTANT_Utf8;
		str = di.readUTF().intern();
	}

	CPUtf8Info(String s) {
		tag = CONSTANT_Utf8;
		str = s.intern ();
	}
	
	public boolean isMultibyte() {
		return false;
	}

	public String getString() {
		return str;
	}
	public void dump(PrintStream out) {
		out.print("\tLength="+str.length());
		out.println("\tValue=\""+str+"\"");
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeUTF(str);
	}
}

class CPSecondSlot extends CPInfo {
	
	CPSecondSlot(int i) {
		tag = CONSTANT_SecondSlot;
		prev_index = i;
	}
	private int prev_index;

	public void writeOut (DataOutputStream o) throws Exception {
	}
}

