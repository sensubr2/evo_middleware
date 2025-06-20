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

class StackMapAttribute extends AttributeInfo {

	// Constructors

	StackMapAttribute(ConstantPool cp, DataInputStream di) throws IOException {
		int count = di.readShort();

		entries = new StackMap[count];

		for( int i=0; i<entries.length; i++)
			entries[i] = new StackMap(cp, di);
	}

	StackMapAttribute (StackMap[] new_entries) {
		entries = new_entries;
		attribute_length = size ();
		name = AttributeInfo.StackMap;
	}

	int size () {
		int len = 2;
		for (int i=0; i<entries.length; i++)
			len += entries [i].size ();

		return len;
	}

	public int getCount() {
		return entries.length;
	}

	public StackMap[] getEntries() {
		return entries;
	}

	void dump(PrintStream out, String indent) {
		super.dump(out, indent);
		for(int i=0; i<entries.length; i++) {
			entries[i].dump(out, indent + "  ");
		}
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (attribute_name_index);
		o.writeInt ((int) attribute_length);

		o.writeShort (entries.length);
		for( int i=0; i<entries.length; i++)
			entries[i].writeOut (o);
	}

	// Protected fields
	StackMap entries[];
}

