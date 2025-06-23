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

class CPClassInfo extends CPInfo {
	
	// Constructors

	CPClassInfo(DataInputStream di) throws IOException {
		tag = CONSTANT_Class;
		name_index = di.readShort();
		Debug.out("Creating Class_info " + name_index);
	}

	CPClassInfo(String n) {
		tag = CONSTANT_Class;
		name_index = 0;
		name = n;
		Debug.out("Creating Class_info " + n);
	}

	CPClassInfo(short index, String s) {
		tag = CONSTANT_Class;
		name_index = index;
		name = s;
	}

	// Public methods

	public void resolve(CPInfo cp[]) {
		name = cp[name_index].getString();
		Debug.out("Resolve Class_info to " + name);
	}

	public void dump(PrintStream out) {
		out.println("\tName=\""+name+"\"(#"+name_index+")");
	}

	public boolean isArrayClass() {
		if (name.charAt(0) == '[') {
			return true;
		} else {
			return false;
		}
	}

	public ClassFile getJavaClass() {
		return my_class;
	}

	public void link(Hashtable namespace) {
		// If this CONSTANT_Class represents an array, then 
		// there won't be a ClassFile entry for it.
		if (isArrayClass()) {
			// TODO
			my_class = null;
			my_signature = new Signature(name);
			Debug.link("need to link array class " + name);
		} else {
			my_class = (ClassFile)namespace.get(name);
		}
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeShort (name_index);
	}

	// Accessor methods
	public String getName() {
		return name;
	}

	public Signature getSignature() {
		return my_signature;
	}

	// protected fields

	protected short name_index;
	protected String name;
	protected ClassFile my_class;
	protected Signature my_signature;
}

