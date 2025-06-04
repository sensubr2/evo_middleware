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

class FileClassReader extends ClassReader {
	static String sep = File.separator;

	String base_dir;

	FileClassReader (String dir) {
		base_dir = dir;
	}

	ClassFile readClass (String classname) throws Exception {
		String filename;

		if (classname.startsWith (sep))
			/* absolute path */
			filename = classname;
		else
			/* prefix base dir */
			filename = base_dir + sep + classname;

		filename += ".class";

		ClassFile cf;
		try {
			InputStream f =
				new BufferedInputStream (new FileInputStream(filename));
			cf = new ClassFile(f);
			f.close ();
		}
		catch (FileNotFoundException e) {
			return null;
		}

		Debug.preverifln ("Read class " + classname + " from dir " + base_dir);

		return cf;
	}
}

