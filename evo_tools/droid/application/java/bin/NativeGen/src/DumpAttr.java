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
import java.util.zip.*;

class DumpAttr {
	
	// Public static fields

	// Main

    public static void main(String[] args) {
		DumpAttr dump = new DumpAttr();
		dump.execute(args);
	}

	// Public methods

	public void execute(String[] args) {
		if (!parse_args(args)) {
			System.exit(1);
		}

		ClassFile cf = null;
		try {
			cf = readClassFile(fname);
		}
		catch (IOException e) {
			System.err.println("Error reading file: " + fname);
			System.err.println("Caught exception: " + e);

			System.exit(1);
		}

		cf.dump(System.out, "");
    }

    public boolean parse_args(String[] args) {
		int i;

		if(args.length != 1) {
			System.err.println("Usage: DumpAttr <file name>");
			return false;
		}

		fname = args[0];

		return true;
    }

	public ClassFile readClassFile(String fname) throws IOException {

		InputStream f = new BufferedInputStream(new FileInputStream(fname));
		ClassFile cf = new ClassFile(f);

		cf.setFileName(fname);

		f.close();

		return cf;
	}

	// Various fields used for romster'izing
	static final short ACC_PUBLIC = 0x0001;
	static final short ACC_PRIVATE = 0x0002;
	static final short ACC_PROTECTED = 0x0004;
	static final short ACC_STATIC = 0x0008;
	static final short ACC_FINAL = 0x0010;
	static final short ACC_SYNCHRONIZED = 0x0020;
	static final short ACC_SUPER = 0x0020;
	static final short ACC_VOLATILE = 0x0040;
	static final short ACC_TRANSIENT = 0x0080;
	static final short ACC_NATIVE = 0x0100;
	static final short ACC_INTERFACE = 0x0200;
	static final short ACC_ABSTRACT = 0x0400;
	static final short ACC_AOT_COMPILED = 0x0800;

	// Fields set by parse_args
	private String fname;

	private boolean debug = false;
}


