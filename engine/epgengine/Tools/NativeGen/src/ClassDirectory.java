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

public class ClassDirectory {
	static final String object = "java/lang/Object";

	static Vector readers = new Vector ();
	static Hashtable infomap = new Hashtable ();

	static ClassReader readerAt (int i) {
		return (ClassReader) readers.elementAt (i);
	}

	static void addReader (ClassReader r) {
		readers.addElement (r);
	}

	static String cannonical (String name) {
		// TODO: use system file separator char
		return name.replace ('.', '/');
	}

	static void add_super (ClassFile cf) throws Exception {
		if (cf.getName().equals (object))
			return;

		infomap.put (cf.getName (), cf.getSuperClassName ());

		return;
	}

	static ClassFile read (String name) throws Exception {
		name = cannonical (name);
		for (int i=0; i<readers.size (); i++) {
			ClassFile cf;
			try {
				cf = readerAt (i).readClass (name);
			} catch (Exception e) {
				throw new Exception ("Error loading class " +
						name + ": " + e);
			}

			if (cf != null) {
				if (name.equals (cf.getName ()) == false) {
					throw new Exception ("Error: class file for " + name
						+ " contains " + cf.getName () + " instead");
				}

				/* for later reference */
				add_super (cf);

				return cf;
			}
		}

		name = name.replace ('/', '.');
		throw new Exception ("Class not found " + name);
	}

	static String superclass (String name) throws Exception {
		if (name.equals (object))
			return null;

		String s = (String) infomap.get (name);

		if (s == null) {
			read (name);
			s = (String) infomap.get (name);
		}

		return s;
	}

	static boolean isSuper (String class1, String class2) throws Exception {
		if (class1.equals (object))
			return true;

		while (class2.equals (object) == false) {
			if (class1.equals (class2))
				return true;

			class2 = superclass (class2);
		}


		return false;
	}

	/*
	 * Computes the greatest common superclass
	 *
	 * Multiple inheritance (via superinterfaces), in general, allows
	 * two classes/interfaces to have more than a single gcs
	 * However the gcs is not relavant when either one is an interface
	 *
	 * TODO: simplify above code
	 */
	static String gcs (String class1, String class2) throws Exception {
		Debug.preverifln ("Computing gcs for " + class1 + " and " + class2);

		if (class1.equals (class2))
			return class1;

		/* handle array case */
		if (class1.startsWith ("[") || class2.startsWith ("[")) {
			Signature sig1 = new Signature (class1);
			Signature sig2 = new Signature (class2);

			if (sig1.getNumDims () != sig2.getNumDims ())
				/* arrays with differing dimensions */
				return object;

			class1 = sig1.getClassName ();
			class2 = sig2.getClassName ();

			if (class1 == null || class2 == null) {
				/* different arrays, with atleast one primitive */
				return object;
			}
		}

		while (class1.equals (object) == false &&
				isSuper (class1, class2) == false) {
			class1 = superclass (class1);
		}

		return class1;
	}
}


