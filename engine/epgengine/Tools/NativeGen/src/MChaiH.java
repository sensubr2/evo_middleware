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


public class MChaiH {
	static char fsep = File.separatorChar;
	static String psep = File.pathSeparator;

	private static boolean isRef (String sig) {
		char c = sig.charAt (0);

		return (c == Signature.SIG_CLASS || c == Signature.SIG_ARRAY);
	}

	public static void generateField (FieldInfo f, PrintStream h)
			throws Exception {
		String typeStr;
		int extra = 0;

		Debug.preverifln ("Generating " + f.getName ());

		switch (f.getDescriptor ().charAt (0)) {
			case Signature.SIG_BOOLEAN:
				typeStr = "jboolean";
				extra = 3;
				break;

			case Signature.SIG_BYTE:
				typeStr = "u8";
				extra = 3;
				break;

			case Signature.SIG_CHAR:
				typeStr = "jchar";
				extra = 2;
				break;

			case Signature.SIG_SHORT:
				typeStr = "jshort";
				extra = 2;
				break;

			case Signature.SIG_INT:
				typeStr = "jint";
				break;

			case Signature.SIG_LONG:
				typeStr = "jlong";
				break;

			case Signature.SIG_CLASS:
			case Signature.SIG_ARRAY:
				typeStr = "jobject";
				break;

			default:
				throw new Exception ("Bad field type: " + f.getDescriptor ());
		}

		String fldname = f.getName ();

		Integer i = (Integer) flds.get (fldname);
		int j;

		if (i == null) {
			j = 0;
		} else {
			j = i.intValue () + 1;

			fldname = fldname + "_" + j;
		}

		flds.put (fldname, new Integer (j));

		h.println ("\t " + typeStr + " " + fldname +
				";\t/* " + f.getDescriptor () + " */");
		if (extra > 0) {
			h.println ("\t u8 dummy" + padding_id++ + "[" + extra + "];");
		}
	}

	public static void generateFields (ClassFile f, PrintStream h)
			throws Exception {
		String sup_name = f.getSuperClassName ();

		if (sup_name != null && sup_name.equals ("java/lang/Object") == false) {
			ClassFile sup = ClassDirectory.read (sup_name);
			generateFields (sup, h);
		}

		FieldInfo[] flds = f.getFieldArray();
		if (flds.length == 0) return;

		h.println ("\t/* Fields from " + f.getName ());

		for (int i=0; i<flds.length; i++) {
			if (flds [i].isStatic () == false &&
				isRef (flds [i].getDescriptor ())) {
					generateField (flds [i], h);
			}
		}

		for (int i=0; i<flds.length; i++) {
			if (flds [i].isStatic () == false &&
				isRef (flds [i].getDescriptor ()) == false) {
					generateField (flds [i], h);
			}
		}
	}

	public static PrintStream openStream (String fname) throws Exception {
		PrintStream h =
			new PrintStream (new FileOutputStream (fname));

		h.println ("/* Generated file, donot edit. */");
		h.println ();

		Debug.preverifln ("Created " + fname);

		return h;
	}

	public static void closeStream (PrintStream h) throws Exception {
		h.println ();

		h.close ();
	}

	public static void generateClass (ClassFile f)
			throws Exception {
		PrintStream h;

		flds = new Hashtable ();

		Debug.preverifln ("Generating " + f.getName());

		String cname = f.getName ().replace ('/', '_');

		if (hdr == null) {
			h = openStream (outdir + cname + ".h");
		} else
			h = hdr;

		h.println ("typedef struct _tag_" + cname + " {");

		padding_id = 0;
		generateFields (f, h);

		h.println ("} " + cname + ";");

		if (hdr == null)
			closeStream (h);
	}

	public static void generateClass (String cname) throws Exception {
		generateClass (ClassDirectory.read (cname));
	}

	public static void generateClass (InputStream in)
			throws Exception {
		generateClass (new ClassFile (in));
	}

	public static void generateClass_file (String fname)
			throws Exception {
		BufferedInputStream b =
			new BufferedInputStream (new FileInputStream (fname));

		generateClass (new ClassFile (b));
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
		file_args = false;
		outfile = null;

		while (i<args.length && args [i].startsWith ("-")) {
			if (args [i].equals ("-v")) {
				Debug.debug_preverif = true;
			} else if (args [i].equals ("-d")) {
				outdir = args [++i].replace ('/', File.separatorChar);;
			} else if (args [i].equals ("-h")) {
				usage ();
				return false;
			} else if (args [i].equals ("-cp")) {
				cpath = args [++i];
			} else if (args [i].equals ("-f")) {
				file_args = true;
			} else if (args [i].equals ("-o")) {
				outfile = args [++i].replace ('/', File.separatorChar);
			} else {
				usage ("Invalid option: " + args [i]);
				return false;
			}

			i++;
		}

		if (outfile != null && outdir != null) {
			if (outfile.startsWith (File.separator)) {
				System.err.println ("Warning: output file is an absolute " +
						"pathname. Ignoring output directory");
				outdir = null;
			}
		}

		if (outdir == null) {
			outdir = "";
		} else if (outdir.endsWith (File.separator) == false)
			outdir = outdir + File.separator;

		opts = i;

		return true;
    }

	private static void usage (String msg) {
		System.err.println (msg);
		usage ();
	}

	private static void usage () {
		System.err.println("Usage:");
		System.err.println("MChaiH [-v] [-i] [-o] [-cp classpath ] "
			+ "[-d dir] -o java-class ...");
		System.err.println(" -v:   enable debugging output");
		System.err.println(" -cp:  specify directories or jar/zip archives"
							+ " where classfiles may be found");
		System.err.println(" -i:   disable stackmap generation");
		System.err.println(" -d:   specify output directory");
		System.err.println(" -o:   specify output file name");
		System.err.println(" -f:   interpret arguments as filenames");
		System.err.println("MChaiH -h");
		System.err.println(" displays this message");
	}

    public static void main(String[] args) throws Exception {
		if (!parse_args(args)) {
			System.exit(1);
		}

		initialize_readers (cpath);

		if (outfile != null)
			hdr = openStream (outdir + outfile);
		else
			hdr = null;

		for (int i=opts; i<args.length; i++) {
			String arg = args [i];

			if (file_args) {
				generateClass_file (arg);
			} else {
				generateClass (arg);
			}

			if (hdr != null)
				hdr.println ();
		}

		if (outfile != null)
			closeStream (hdr);
    }

	// Fields set by parse_args
	private static String cpath, outdir, outfile;
	private static int opts;
	private static boolean file_args;
	private static int padding_id = 0;

	private static PrintStream hdr;
	private static Hashtable flds;
}


