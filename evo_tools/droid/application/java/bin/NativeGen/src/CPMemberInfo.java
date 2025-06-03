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

class CPMemberInfo extends CPInfo {
	protected int class_index;
	protected int name_and_type_index;
	protected String class_name;
	protected String member_name;
	protected String member_sig;
	protected ClassFile my_class;
	
	CPMemberInfo(DataInputStream di) throws IOException {
		class_index = di.readShort();
		name_and_type_index = di.readShort();
	}
	
	public String getClassName() {
	    return class_name;
	}

	public String getMemberName() {
	    return member_name;
	}

	public String getMemberSig() {
	    return member_sig;
	}

	public void resolve(CPInfo cp[]) {
		cp[class_index].resolve(cp);
		cp[name_and_type_index].resolve(cp);
		class_name = cp[class_index].getName();
		member_name = cp[name_and_type_index].getName();
		member_sig = cp[name_and_type_index].getDescriptor();
		Debug.out("resolved member " + class_name + "." + member_name + " " + member_sig);
	}

	public void dump(PrintStream out) {
		out.println("\tClass=(#"+class_index+")\t\""+class_name+"\"");
		out.println("\tNameAndType=(#"+name_and_type_index+")\t\""+member_name+"\"");
		out.println("\t\t\""+member_sig+"\"");
	}

	public void link(Hashtable namespace) {
		my_class = (ClassFile)namespace.get(class_name);
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (tag);
		o.writeShort (class_index);
		o.writeShort (name_and_type_index);
	}
}

