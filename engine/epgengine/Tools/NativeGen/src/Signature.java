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

import java.util.*;

public class Signature {

	// public fields

	public static final char SIG_BYTE = 'B';
	public static final char SIG_CHAR = 'C';
	public static final char SIG_DOUBLE = 'D';
	public static final char SIG_FLOAT = 'F';
	public static final char SIG_INT = 'I';
	public static final char SIG_LONG = 'J';
	public static final char SIG_CLASS = 'L';
	public static final char SIG_SHORT = 'S';
	public static final char SIG_BOOLEAN = 'Z';
	public static final char SIG_ARRAY = '[';
	public static final char SIG_METHOD = '(';
	public static final char SIG_VOID = 'V';
	public static final char SIG_NULL = 'z';

	// Special ones used most by Mohawk
	public static final char SIG_SECOND_HALF = 'h';
	public static final char SIG_NO_MEMORY = 'm';
	public static final char SIG_DESTROYED = 'd';
	public static final char SIG_UNINITIALIZED_CLASS = 'k';
	public static final char SIG_JSR_RETURN_ADDR = 'r';
	public static final char SIG_DEST = 'g';
	public static final char SIG_UNKNOWN = 'u';

	// Constructors

	Signature() {
		the_data_type = SIG_NULL;
		elem_data_type = SIG_NULL;
		num_dims = 0;
		class_name = null;
	}

	Signature(String s) {
		char sig_chars[] = new char[s.length()];
		s.getChars(0, s.length(), sig_chars, 0);
		the_data_type = sig_chars[0];
		elem_data_type = SIG_NULL;
		num_dims = 0;
		class_name = null;
		switch (the_data_type) {
			case SIG_BYTE:
			case SIG_CHAR:
			case SIG_DOUBLE:
			case SIG_FLOAT:
			case SIG_INT:
			case SIG_LONG:
			case SIG_SHORT:
			case SIG_BOOLEAN:
			case SIG_VOID:
				break;
			case SIG_CLASS: {
				int i = 1;
				while (sig_chars[i] != ';') {
					++i;
				}
				class_name = new String(sig_chars, 1, i-1).intern();
				break;
			}
			case SIG_ARRAY: {
				num_dims = 1;
				while (sig_chars[num_dims] == '[') {
					++num_dims;
				}
				String elem_str = new String(
						sig_chars, num_dims, s.length() - num_dims).intern();
				Signature new_sig = new Signature(elem_str);
				elem_data_type = new_sig.the_data_type;
				class_name = new_sig.class_name;
				break;
			}
		}
	}

	// Public methods

	public String toString() {
		return null;
	}

	String toSigString() {
		return null;
	}

	public static Signature parse(String s) {
		return null;
	}

	public static Signature parse(StringIter s) {
		Signature ret_sig = new Signature();
		ret_sig.the_data_type = s.nextChar();
		ret_sig.elem_data_type = SIG_NULL;
		ret_sig.num_dims = 0;
		ret_sig.class_name = null;
		switch (ret_sig.the_data_type) {
			case SIG_BYTE:
			case SIG_CHAR:
			case SIG_DOUBLE:
			case SIG_FLOAT:
			case SIG_INT:
			case SIG_LONG:
			case SIG_SHORT:
			case SIG_BOOLEAN:
			case SIG_VOID:
				break;
			case SIG_CLASS: {
				int i = 1;
				char c;
				StringBuffer nameBuff = new StringBuffer();
				while ((c = s.nextChar()) != ';') {
					nameBuff.append(c);
					++i;
				}
				ret_sig.class_name = nameBuff.toString().intern();
				break;
			}
			case SIG_ARRAY: {
				ret_sig.num_dims = 1;
				char c;
				while ((c = s.nextChar()) == '[') {
					++ret_sig.num_dims;
				}
				s.ungetChar();
				Signature new_sig = Signature.parse(s);
				ret_sig.elem_data_type = new_sig.the_data_type;
				ret_sig.class_name = new_sig.class_name;
				break;
			}
		}
		return ret_sig;
	}

	public int getFieldSize() {
		if ((the_data_type == SIG_DOUBLE) || (the_data_type == SIG_LONG)) {
			return 8;
		} else {
			return 4;
		}
	}

	public boolean is(char dtype) {
		return (the_data_type == dtype);
	}

	public void link(Hashtable namespace) {
	    if ((class_name != null) && (the_class == null)) {
			the_class = (ClassFile)namespace.get(class_name);
	    }
	}

	// Accessors

	public char getDataType() {
		return the_data_type;
	}

	public short getNumDims() {
		return num_dims;
	}

	public String getClassName() {
		return class_name;
	}

	public ClassFile getJavaClass() {
	    return the_class;
	}

	public Signature getComponentSignature() {
		Signature comp_sig = new Signature();
		comp_sig.num_dims = (short)(num_dims - 1);
		if (comp_sig.num_dims == 0) {
			comp_sig.the_data_type = elem_data_type;
			comp_sig.elem_data_type = SIG_NULL;
		} else {
			comp_sig.the_data_type = SIG_ARRAY;
			comp_sig.elem_data_type = elem_data_type;
		}
		comp_sig.class_name = class_name;
		return comp_sig;
	}

	public Signature getElementSignature() {
		Signature elem_sig = new Signature();
		elem_sig.the_data_type = elem_data_type;
		elem_sig.class_name = class_name;
		elem_sig.the_class = the_class;
		elem_sig.num_dims = 0;
		elem_sig.elem_data_type = SIG_NULL;
		return elem_sig;
	}

	public int getSize() {
		switch (the_data_type) {
			case SIG_BYTE:
			case SIG_BOOLEAN:
				return 1;
			case SIG_CHAR:
			case SIG_SHORT:
				return 2;
			case SIG_FLOAT:
			case SIG_INT:
			case SIG_CLASS:
			case SIG_ARRAY:
				return 4;
			case SIG_LONG:
			case SIG_DOUBLE:
				return 8;
			default:
				return 0;
		}
	}
	
	// Protected fields

	protected char the_data_type;
	protected char elem_data_type;
	protected short num_dims;
	protected String class_name;

	protected ClassFile the_class;
}


/* vi:set tabstop=4 shiftwidth=4: */
