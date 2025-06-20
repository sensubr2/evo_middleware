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

public class Annotate {
	static char fsep = File.separatorChar;
	static String psep = File.pathSeparator;

	public static ClassFile annotate (ClassFile f)
			throws InlineError, AnnotateError {
		int i;
		ComputeMaps a;
		Enumeration e;

		Debug.preverifln ("Annotating class " + f.getName());

		e = f.getMethods ();
		while (e.hasMoreElements()) {
			MethodInfo m = (MethodInfo) e.nextElement();

			if (m.getCode () != null) {
				InlineProcs.inline (m);

				if (inline_only == false) {
					a = new ComputeMaps (m, f);
					StackMap[] smaps = a.compute ();

					Debug.preverifln ("Stackmaps for " + m.getName ());
					Debug.preverifln (a.jpc2info);

					if (smaps.length > 0) {
						CodeAttribute ca = m.getCodeAttribute ();
						ca.setStackMapAttribute (new StackMapAttribute (smaps),
									f.getConstantPool ());
					}
				}
			}
		}

		return f;
	}

	public static ClassFile annotate (String cname)
			throws InlineError, AnnotateError, Exception {
		return annotate (ClassDirectory.read (cname));
	}

	public static ClassFile annotate (InputStream in)
			throws InlineError, AnnotateError, Exception {
		return annotate (new ClassFile (in));
	}

	public static ClassFile annotate_file (String fname)
			throws InlineError, AnnotateError, Exception {
		BufferedInputStream b =
			new BufferedInputStream (new FileInputStream (fname));

		return annotate (new ClassFile (b));
	}

	public static void annotate_into (String cname, OutputStream o)
			throws InlineError, AnnotateError, Exception {
		annotate (cname).writeOut (new DataOutputStream (o));
	}

	public static void annotate_into (InputStream in, OutputStream o)
			throws InlineError, AnnotateError, Exception {
		annotate (in).writeOut (new DataOutputStream (o));
	}

	private static void writeOut (ClassFile cf) throws AnnotateError {
		String ofile = cf.getName ();

		ofile = ofile.replace ('.', fsep);
		if (fsep != '/')
			ofile = ofile.replace ('/', fsep);
		ofile = outdir + fsep + ofile + ".class";

		File file = new File (ofile);
		String dir = file.getParent ();

		file = new File (dir);
		if (!file.exists () && !file.mkdirs ())
			throw new AnnotateError ("Can't create directory " + dir);

		try {
			OutputStream f = new BufferedOutputStream
					(new FileOutputStream (ofile));
			DataOutputStream d = new DataOutputStream (f);
			cf.writeOut (d);
			d.close ();
		}
		catch (Exception e) {
			throw new AnnotateError ("Can't create file " +
					file.getAbsolutePath () + ": " + e);
		}

	}

	public static void addClassReader (String s)
				throws Exception {
		ClassDirectory.addReader (ClassReader.newInstance (s));
	}

	private static void initialize_readers (String list) throws Exception {
		StringTokenizer t =
			new StringTokenizer (list, psep);

		while (t.hasMoreElements ()) {
			// why does nextElement return Object??
			String tok = (String) t.nextElement ();

			ClassDirectory.addReader (ClassReader.newInstance (tok));
		}
	}

    private static boolean parse_args(String[] args) {
		int i=0;

		cpath = ".";
		outdir = null;
		inline_only = false;
		file_args = false;

		while (i<args.length && args [i].startsWith ("-")) {
			if (args [i].equals ("-v")) {
				Debug.debug_preverif = true;
			} else if (args [i].equals ("-d")) {
				outdir = args [++i];
			} else if (args [i].equals ("-i")) {
				inline_only = true;
			} else if (args [i].equals ("-h")) {
				usage ();
				return false;
			} else if (args [i].equals ("-cp")) {
				cpath = args [++i];
			} else if (args [i].equals ("-f")) {
				file_args = true;
			} else {
				usage ("Invalid option: " + args [i]);
				return false;
			}

			i++;
		}

		if (outdir == null) {
			System.err.println ("Error: no -d option specified");
			usage ();
			return false;
		}

		opts = i;

		return true;
    }

	private static void usage (String msg) {
		System.err.println (msg);
		usage ();
	}

	private static void usage () {
		System.err.println("Usage:");
		System.err.println("Annotate [-v] [-i] [-cp classpath ] "
			+ "-d dir java-class ...");
		System.err.println(" -v:   enable debugging output");
		System.err.println(" -cp:  specify directories or jar/zip archives"
							+ " where classfiles may be found");
		System.err.println(" -i:   disable stackmap generation");
		System.err.println(" -d:   specify output directory");
		System.err.println(" -f:   interpret arguments as filenames");
		System.err.println("Annotate -h");
		System.err.println(" displays this message");
	}

    public static void main(String[] args) throws Exception {
		if (!parse_args(args)) {
			System.exit(1);
		}

		initialize_readers (cpath);

		int errors = 0;
		for (int i=opts; i<args.length; i++) {
			String arg = args [i];

			try {
				errors++;
				if (file_args) {
					writeOut (annotate_file (arg));
				} else {
					writeOut (annotate (arg));
				}
				errors--;
			}
			catch (InlineError e) {
				System.err.println ("Error inlining procedures for " + arg);
				e.printStackTrace ();
			}
			catch (AnnotateError e) {
				System.err.println ("Error inserting stackmaps for " + arg);
				e.printStackTrace ();
			}
		}

		if (errors > 0) {
			System.err.println (errors + " errors");
			System.exit (1);
		}
    }

	// Fields set by parse_args
	private static String cpath, outdir;
	private static int opts;
	private static boolean inline_only, file_args;
}


