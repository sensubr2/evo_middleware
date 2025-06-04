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

class CovList {

	public static void main(String[] args) {
		if (args.length != 1) {
			System.err.println("usage: CovList classes.zip");
			System.exit(1);
		}
		archive = args[0];
		add_zip_file(archive);
		emit_method_list();
	}

	public static void emit_method_list() {
		ClassFile cf;
		MethodInfo mi;
		Enumeration clist;
		Enumeration mlist;

		clist = classes.elements();
		while (clist.hasMoreElements()) {
			cf = (ClassFile)clist.nextElement();
			mlist = cf.getMethods();
			while (mlist.hasMoreElements()) {
				mi = (MethodInfo)mlist.nextElement();
				if (!mi.isAbstract()) {
					System.out.println(cf.getName() + " " + mi.getName() + 
						mi.getDescriptor());
				}
			}
		}
	}

	public static void add_zip_file(String archive) {
		File f;
		ZipFile zf;
		Enumeration clist;

		try {
			f =  new File(archive);
			if (!f.isFile() || !f.exists()) {
				System.err.println("Bad archive file " + archive);
				System.exit(1);
			}
			zf = new ZipFile(f);
			clist = zf.entries();
			while (clist.hasMoreElements()) {
				ZipEntry ze = (ZipEntry)clist.nextElement();
				if (ze.getName().toLowerCase().endsWith(".class")) {
					add_class(new BufferedInputStream(zf.getInputStream(ze)));
				}
			}
		} catch (IOException ioe) {
			System.err.println("Error loading archive " + archive);
			System.exit(1);
		}
	}

	static void add_class(InputStream is) {
		ClassFile cf = null;

		try {
			cf = new ClassFile(is);
			is.close();
		} catch (Exception e) {
			System.err.println("Error reading class #" + num_classes);
		}
		++num_classes;
		classes.addElement(cf);
	}

	/**
	 * Name of archive file being read in.  Should be a zip or jar file 
	 * containing the system classes.
	 */
	static String archive = null;

	/**
	 * Number of classes read in  
	 */
	static int num_classes = 0;

	/**
	 * Vector to contain all classes read in 
	 */
	static Vector classes = new Vector();

}

