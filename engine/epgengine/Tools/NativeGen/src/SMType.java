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

public class SMType {
	public static final short ITEM_Bogus = 0;
	public static final short ITEM_Integer = 1;
	public static final short ITEM_Float = 2;
	public static final short ITEM_Double = 3;
	public static final short ITEM_Long = 4;
	public static final short ITEM_Null = 5;
	public static final short ITEM_InitObject = 6;
	public static final short ITEM_Object = 7;
	public static final short ITEM_NewObject = 8;

	// Constructors

	SMType (ConstantPool cp, DataInputStream di) throws IOException {
		type = di.readByte();

		if(type == ITEM_Object) {
				class_index = di.readShort();
				class_name = cp.getName(class_index);
		} else
		if(type == ITEM_NewObject) {
				new_jpc = di.readShort();
		}
	}

	SMType (short type) {
		this.type = type;
	}

	SMType (short type, int jpc) {
		this.type = type;
		this.new_jpc = jpc;
	}

	SMType (short type, String name, ConstantPool cp) throws AnnotateError {
		this.type = type;
		this.class_name = name;

		Debug.preverifln ("Class SM entry for " + name);

		this.class_index = cp.findClassIndex (name);
	}

	void dump(PrintStream out, String indent) {
		switch (type) {
			case ITEM_Bogus:
				out.println(indent + "Bogus");
				break;
			case ITEM_Integer:
				out.println(indent + "Integer");
				break;
			case ITEM_Float:
				out.println(indent + "Float");
				break;
			case ITEM_Double:
				out.println(indent + "Double");
				break;
			case ITEM_Long:
				out.println(indent + "Long");
				break;
			case ITEM_Null:
				out.println(indent + "Null");
				break;
			case ITEM_InitObject:
				out.println(indent + "InitObject");
				break;
			case ITEM_Object:
				out.println(indent + "Object " + class_name);
				break;
			case ITEM_NewObject:
				out.println(indent + "NewObject (jpc " + new_jpc + ")");
				break;
		}
	}

	int size () {
		return (type == ITEM_Object || type == ITEM_NewObject) ?
			3 : 1;
	}

	void writeOut (DataOutputStream o) throws Exception {
		o.writeByte (type);

		if(type == ITEM_Object) {
				o.writeShort (class_index);
		} else if(type == ITEM_NewObject) {
				o.writeShort (new_jpc);
		}
	}

	// Protected fields
	short type;
	int class_index;
	String class_name;		// for type ITEM_Object
	int new_jpc;			// for ITEM_NewObject
}

