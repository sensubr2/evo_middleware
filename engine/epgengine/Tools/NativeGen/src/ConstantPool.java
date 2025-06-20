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

public class ConstantPool {
	
	// Constructors

	ConstantPool(DataInputStream di) throws IOException {
		my_class = null;

		constant_pool_count = di.readShort();
		constant_pool = new CPInfo[constant_pool_count];
		for (int i = 1; i < constant_pool_count; i++) {
			constant_pool[i] = CPInfo.read_cp_entry(di, i, constant_pool[i-1]);
		}

		for (int i = 1; i < constant_pool_count; i++) {
			if (constant_pool[i] != null) {
				constant_pool[i].resolve(constant_pool);
			}
		}

		// don't count trailing Utf8 and NameAndType
/*
		byte tag;
		do {
			tag = getTag(--constant_pool_count);
		} while ((tag == CPInfo.CONSTANT_Utf8)|| (tag == CPInfo.CONSTANT_NameAndType));
		++constant_pool_count;
*/
	}

	// Public methods

	public void link(int i, Hashtable namespace) {
	    try {
		constant_pool[i].link(namespace);
	    } catch (RuntimeException e) {
		System.out.println("Exception linking constant pool of class "
		    + ((my_class == null) ? "unknown" : my_class.getName()));
		throw e;
	    }
	}

	public void markReferenced(int i) {
		constant_pool[i].markReferenced();
	}

	// Public accessors

	public ClassFile getJavaClass() {
		return my_class;
	}

	public void setClass(ClassFile c) {
		my_class = c;
		constant_pool[0] = new CPClassInfo(my_class.getName());
	}

	public int getCount() {
		return constant_pool_count;
	}

	public String getName(int i) {
		return constant_pool[i].getName();
	}

	public String getString(int i) {
		return constant_pool[i].getString();
	}

	public MethodInfo getMethod(int i) {
		return constant_pool[i].getMethod();
	}

	public FieldInfo getField(int i) {
		return constant_pool[i].getField();
	}

	public CPInfo getEntry(int i) {
		return constant_pool[i];
	}

	public byte getTag(int i) {
		return constant_pool[i].getTag();
	}

	public boolean isReferenced(int i) {
		return constant_pool[i].isReferenced();
	}

	private void expand (int slots) {
		CPInfo[] new_pool = new CPInfo [constant_pool.length + slots];
		System.arraycopy (constant_pool, 0, new_pool, 0, constant_pool.length);

		constant_pool = new_pool;
		constant_pool_count += slots;
	}

	public short findClassIndex (String s) {
		short i;

		for (i = 1; i < constant_pool_count; i++) {
			CPInfo cp = constant_pool [i];

			if (cp.tag == CPInfo.CONSTANT_Class && s.equals (cp.getName())) {
				Debug.preverifln ("Found class " + s + " at " + i);
				return i;
			}
		}

		short utf8_idx = getUtf8Index (s);
		expand (1);

		i = (short) (constant_pool_count-1);
		constant_pool [i] = new CPClassInfo (utf8_idx, s);

		Debug.preverifln ("Adding class entry " +
			s + " (" + (constant_pool_count-1) + ")");

		return i;
	}

	public short getUtf8Index (String s) {
		short i;

		for (i = 1; i < constant_pool_count; i++) {
			CPInfo cp = constant_pool [i];

			if (cp.tag == CPInfo.CONSTANT_Utf8 && s.equals (cp.getString())) {
				Debug.preverifln ("Found utf8 " + s + " at " + i);
				return i;
			}
		}

		expand (1);
		constant_pool [i] = CPInfo.newUtf8 (s);

		Debug.preverifln ("Adding utf8 entry " + s + " ("
					+ (i) + ")");

		return i;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (constant_pool_count);

		for (int i = 1; i < constant_pool_count; i++) {
			constant_pool[i].writeOut (o);
		}

		// don't count trailing Utf8 and NameAndType
	}

	// Private fields

	private ClassFile my_class;
	private CPInfo	constant_pool[];
	private int constant_pool_count;
}

