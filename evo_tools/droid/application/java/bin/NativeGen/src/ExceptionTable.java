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

public class ExceptionTable {

	// Constructors

	ExceptionTable (ExceptionTable e) {
		start_pc = e.start_pc;
		end_pc = e.end_pc;
		handler_pc = e.handler_pc;
		catch_type = e.catch_type;
		catch_class = e.catch_class;
	}

	ExceptionTable(ConstantPool cp, DataInputStream di) throws IOException {
		start_pc = di.readShort();
		end_pc = di.readShort();
		handler_pc = di.readShort();
		catch_type = di.readShort();
		if (catch_type != 0) {
			catch_class = cp.getName(catch_type);
		}
	}

	int getStartPC() {
		return start_pc;
	}

	int getEndPC() {
		return end_pc;
	}

	int getHandlerPC() {
		return handler_pc;
	}

	int getCatchType() {
		return catch_type;
	}

	public void writeOut (DataOutputStream o) throws Exception {
		o.writeShort (start_pc);
		o.writeShort (end_pc);
		o.writeShort (handler_pc);
		o.writeShort (catch_type);
	}

	public String toString () {
		return start_pc + "-" + end_pc + " -> " + handler_pc +
					" (" + catch_class + ")";
	}

	// Protected fields

	protected int start_pc;
	protected int end_pc;
	protected int handler_pc;
	protected int catch_type;
	protected String catch_class;
}

