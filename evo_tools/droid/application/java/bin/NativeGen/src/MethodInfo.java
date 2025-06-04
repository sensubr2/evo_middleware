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

public class MethodInfo {
	// public fields

	public static final short ACC_PUBLIC = 0x0001;
	public static final short ACC_PRIVATE = 0x0002;
	public static final short ACC_PROTECTED = 0x0004;
	public static final short ACC_STATIC = 0x0008;
	public static final short ACC_FINAL = 0x0010;
	public static final short ACC_SYNCHRONIZED = 0x0020;
	public static final short ACC_NATIVE = 0x0100;
	public static final short ACC_ABSTRACT = 0x0400;
	public static final short ACC_AOT_COMPILED = 0x0800;

		// OMT has not been set
	public static final int OMT_UNINIT = 0xfffe;
		// Method is not in an OMT
	public static final int OMT_NULL = 0xffff;

	// Constructors

	MethodInfo(ConstantPool cp, int index, DataInputStream di) 
													throws IOException {
		this.index = index;
		this.cp = cp;
		Debug.out("reading MethodInfo #" + index);
		access_flags = di.readShort();
		name_index = di.readShort();
		Debug.out("name_index = " + name_index);
		name = cp.getString(name_index);
		descriptor_index = di.readShort();
		sig_string = cp.getString(descriptor_index);
		attributes_count = di.readShort();
		Debug.out("About to read " + attributes_count + " method attributes for " + name);
		String cname = cp.getJavaClass().getName();
		Debug.instln(cname + "." + name + "." + sig_string);
		if (attributes_count > 0) {
			attributes = new AttributeInfo[attributes_count];
			for (int i = 0; i < attributes_count; i++) {
				attributes[i] = AttributeInfo.read_attribute(cp, di);
			}
		}
		method_sig = new MethodSignature(sig_string);
		main_omt_index = OMT_UNINIT;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (access_flags);
		o.writeShort (name_index);
		o.writeShort (descriptor_index);
		o.writeShort (attributes_count);

		if (attributes_count > 0) {
			for (int i = 0; i < attributes_count; i++) {
				attributes[i].writeOut (o);
			}
		}
	}

	// Public methods

	public boolean isOverridable() {
		if (((access_flags & MethodInfo.ACC_PRIVATE) == 0) &&
			((access_flags & MethodInfo.ACC_STATIC) == 0) &&
			(name.charAt(0) != '<')) {
			return true;
		}
		return false;
	}

	public boolean isInitializer () {
		return !isStatic () && name.equals ("<init>");
	}

	public boolean isNative() {
		if ((access_flags & MethodInfo.ACC_NATIVE) != 0) {
			return true;
		}
		return false;
	}

	public boolean isStatic() {
		if ((access_flags & MethodInfo.ACC_STATIC) != 0) {
			return true;
		}
		return false;
	}

	public boolean isPrivate() {
		if ((access_flags & MethodInfo.ACC_PRIVATE) != 0) {
			return true;
		}
		return false;
	}

	public boolean isAbstract() {
		if ((access_flags & MethodInfo.ACC_ABSTRACT) != 0) {
			return true;
		}
		return false;
	}

	public void setAccessFlag(short flag) {
		access_flags = flag;
        }

	public boolean isClinit() {

	       if (name.endsWith("<clinit>")) {
		    return true;
               }
	       return false;
        }

	public void link(Hashtable namespace) {
		
	}

	public void linkToOMT() {
		main_omt_index = defining_class.getOMTIndex(name, sig_string);
	}

	// Public accesesors

	CodeAttribute getCodeAttribute() {
	    if (attributes_count > 0) {
			for (int i = 0; i < attributes_count; i++) {
				if (attributes[i].getName().equals(AttributeInfo.Code)) {
					return (CodeAttribute)attributes[i];
				}
			}
	    }
	    return null;
	}

	byte[] getCode () {
		CodeAttribute ca = getCodeAttribute();

		return (ca == null) ? null : ca.getBytecodes ();
	}

	ExceptionAttribute getExceptionAttribute() {
	    if (attributes_count > 0) {
			for (int i = 0; i < attributes_count; i++) {
				if (attributes[i].getName().equals(AttributeInfo.Exceptions)) {
					return (ExceptionAttribute)attributes[i];
				}
			}
	    }
	    return null;
	}

	LocalVariableTableAttribute getLocalVariableAttribute() {
		if (getCodeAttribute() != null) {
			return getCodeAttribute().getLocalVariableAttribute();
		}
		return null;
	}

	LineNumberTableAttribute getLineNumberAttribute() {
		if (getCodeAttribute() != null) {
			return getCodeAttribute().getLineNumberAttribute();
		}
		return null;
	}

	String getName() {
	    return name;
	}

	String getDescriptor() {
	    return sig_string;
	}

	public MethodSignature getSignature() {
		return method_sig;
	}

	public ClassFile getDefiningClass() {
		return defining_class;
	}

	public int getNumArgs() {
		return method_sig.getNumArgs();
	}

	public int getNumArgWords() {
		return method_sig.getNumArgWords();
	}

	public short getAccessFlags() {
		return access_flags;
	}

	public int getOmtIndex() {
		return main_omt_index;
	}

	public void setOmtIndex(int i) {
		main_omt_index = i;
	}

	public int getGlobalIndex() {
		return global_index;
	}

	public void setGlobalIndex(ClassFile cf, int i) {
		global_index = i;
		defining_class = cf;
	}

	void dump(PrintStream out, String indent) {
		out.println(indent + "Method: " + name);

		if (attributes == null)
			return;

		for(int i=0; i<attributes.length; i++)
			attributes[i].dump(out, indent + "  ");
	}

	// Protected/private fields

	protected int index;
	protected short access_flags;
	protected int name_index;
	protected int descriptor_index;
	protected int attributes_count;
	protected AttributeInfo attributes[];
	protected String name;
	protected String sig_string;
	protected MethodSignature method_sig;
	protected ConstantPool cp;

	protected ClassFile defining_class;

	protected int main_omt_index;

	protected int global_index;
}

