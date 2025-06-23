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

public class StackMap {

	// Constructors

	StackMap(ConstantPool cp, DataInputStream di) throws IOException {
		jpc = di.readShort();
		int lcount = di.readShort();
		int i;

		lTypes = new SMType[lcount];
		for(i=0; i<lcount; i++)
			lTypes[i] = new SMType(cp, di);

		int ocount = di.readShort();
		oTypes = new SMType[ocount];
		for(i=0; i<ocount; i++)
			oTypes[i] = new SMType(cp, di);
	}

	StackMap(int j, SMType [] larr, int lcnt, SMType[] oarr, int ocnt) {
		jpc = j;

		lTypes = new SMType [lcnt];
		System.arraycopy (larr, 0, lTypes, 0, lTypes.length);

		oTypes = new SMType [ocnt];
		System.arraycopy (oarr, 0, oTypes, 0, oTypes.length);
	}

	void dump(PrintStream out, String indent) {
		out.println(indent + "StackMap jpc = " + jpc);
		out.println(indent + "Locals:");
		for(int i=0; i<lTypes.length; i++) {
			out.print(indent + "  " + i + ": ");
			lTypes[i].dump(out, "");
		}
		out.println(indent + "Opstack:");
		for(int i=0; i<oTypes.length; i++) {
			out.print(indent + "  " + i + ": ");
			oTypes[i].dump(out, "");
		}
	}

	int size () {
		int len;

		len = 6;		/* jpc and 2 length fields */

		for (int i=0; i<lTypes.length; i++)
			len += lTypes [i].size ();

		for (int i=0; i<oTypes.length; i++)
			len += oTypes [i].size ();

		Debug.preverifln ("stack map (" + jpc + ") size is " + len);

		return len;
	}

	void writeOut (DataOutputStream o) throws Exception {
		int i;

		o.writeShort ((int) jpc);

		o.writeShort (lTypes.length);
		for (i=0; i<lTypes.length; i++) {
			lTypes[i].writeOut (o);
		}

		o.writeShort (oTypes.length);
		for (i=0; i<oTypes.length; i++) {
			oTypes[i].writeOut (o);
		}
	}

	// Protected fields
	long jpc;
	SMType lTypes[];
	SMType oTypes[];
}

