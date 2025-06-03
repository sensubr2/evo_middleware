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

public class Debug {
	public static boolean debug = false;
	public static boolean debug_load = false;
	public static boolean debug_link = false;
	public static boolean debug_rom = false;
	public static boolean debug_inst = false;
	public static boolean debug_preverif = false;

	public static void out(Object o) {
		if (debug) {
			System.out.println(o.toString ());
		}
	}

	public static void out(String s) {
		if (debug) {
			System.out.println(s);
		}
	}
	public static void err(String s) {
		if (debug) {
			System.err.println(s);
		}
	}
	public static void load(String s) {
		if (debug_load) {
			System.err.println(s);
		}
	}
	public static void link(String s) {
		if (debug_link) {
			System.err.println(s);
		}
	}
	public static void rom(String s) {
		if (debug_rom) {
			System.err.println(s);
		}
	}
	public static void inst(String s) {
		if (debug_inst) {
			System.err.print(s);
		}
	}
	public static void instln(String s) {
		if (debug_inst) {
			System.err.println(s);
		}
	}

	public static void preverif (Object s) {
		if (debug_preverif) {
			System.err.print (s);
		}
	}

	public static void preverifln (Object s) {
		if (debug_preverif) {
			System.err.println (s);
		}
	}

	public static void assert(boolean assertion, String s) {
		if (!assertion) {
			throw new RuntimeException(s);
		}
	}
}

