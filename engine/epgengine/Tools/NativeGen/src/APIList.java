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

class APIList {
    // This number is a bit low, but it is safer to try an emit as
    // a smaller amount of code per init routine, so that we don't
    // overflow the maximum size of a Java method.
    public static final int INIT_INCREMENT = 100;

    public static void main(String[] args) throws IOException {
	APIList aList = new APIList();
	if (!aList.parse_args(args)) {
	    System.exit(1);
	}
	//aList.showList();
	if (aList.checkerStream != null) {
	    aList.dumpChecker();
	}
	if (aList.docStream != null) {
	    aList.dumpDoc();
	}
    }

    private void showList() {
	for (int i = 0; i < classes.size(); i++) {
	    System.out.println(((ClassFile)classes.elementAt(i)).getName());
	}
    }

    public void dumpChecker() throws IOException {
	int i;
	int len = classes.size();
	int init_index;
	int total_methods;

	short cFlags;
	short mFlags;
	ClassFile cf;
	boolean has_unsupported = false;
	boolean class_unsupported;
	ByteArrayOutputStream header_bytes = new ByteArrayOutputStream(1024);
	PrintStream headers = new PrintStream(header_bytes);

	checkerStream.println("import java.util.Hashtable;\n");
	checkerStream.println("public class " + checker_file + 
					    " extends ClassList {");
	headers.println(
		    "\tpublic void hashClasses(Hashtable classHash) {");

	init_index = 0;
	for (i = 0; i < len; i++) {
	    if ((i % INIT_INCREMENT) == 0) {
		if (i != 0) {
		    checkerStream.println("\t}");
		}
		checkerStream.println();
		checkerStream.println("\tpublic void hashClasses"
		    + init_index + "(Hashtable classHash) {");
		headers.println("\t\thashClasses" + init_index +
		    "(classHash);");
		++init_index;
	    }
	    cf = (ClassFile)classes.elementAt(i);
	    class_unsupported = false;

	    if (skip_unsupported) {
		has_unsupported = checkForUnsupported(cf);
		if (has_unsupported) {
		    MethodInfo def_init = cf.getMethod("<init>", "()V");
		    if (def_init != null) {
			class_unsupported = checkMethod(cf, def_init);
		    }
		}
	    }
	    if (class_unsupported) {
		continue;
	    }
	    cFlags = cf.getAccessFlags();
	    if ((cFlags & ClassFile.ACC_PUBLIC) == 0) {
		continue;
	    }
	    checkerStream.println(
		    "\t\tclassHash.put(\"" + cf.getName() + 
		    "\", \"" + cf.getName() + "\");");
	}
	checkerStream.println("\t}");
	headers.println("\t}");
	headers.println();

	headers.println(
		    "\tpublic void hashMethods(Hashtable methodHash) {");

	init_index = 0;
	total_methods = 0;
	for (i = 0; i < len; i++) {

	    cf = (ClassFile)classes.elementAt(i);
	    class_unsupported = false;

	    if (skip_unsupported) {
		has_unsupported = checkForUnsupported(cf);
		if (has_unsupported) {
		    MethodInfo def_init = cf.getMethod("<init>", "()V");
		    if (def_init != null) {
			class_unsupported = checkMethod(cf, def_init);
		    }
		}
	    }
	    if (class_unsupported) {
		continue;
	    }
	    cFlags = cf.getAccessFlags();
	    if ((cFlags & ClassFile.ACC_PUBLIC) == 0) {
		continue;
	    }

	    Enumeration me = cf.getMethods();
	    boolean is_unsupported;
	    while (me.hasMoreElements()) {
		MethodInfo mi = (MethodInfo)me.nextElement();
		is_unsupported = false;
		if (has_unsupported) {
		    is_unsupported = checkMethod(cf, mi);
		}
		if (is_unsupported) {
		    continue;
		}
		mFlags = mi.getAccessFlags();

		if ((mFlags & MethodInfo.ACC_PRIVATE) != 0) {
		    continue;
		} else if ((mFlags & MethodInfo.ACC_PROTECTED) != 0) {
		    if ((cFlags & ClassFile.ACC_FINAL) != 0) {
			continue;
		    }
		} else if ((mFlags & MethodInfo.ACC_PUBLIC) != 0) {
		} else {
		    continue;
		}

		if ((total_methods % INIT_INCREMENT) == 0) {
		    if (total_methods != 0) {
			checkerStream.println("\t}");
		    }
		    checkerStream.println();
		    checkerStream.println("\tpublic void hashMethods"
			+ init_index + "(Hashtable methodHash) {");
		    headers.println("\t\thashMethods" + init_index +
			"(methodHash);");
		    ++init_index;
		}

		checkerStream.println(
		    "\t\tmethodHash.put(new MethodEntry(" +
		    "\"" + cf.getName() + "\", \"" + 
		    mi.getName() +
		    "\", \"" + mi.getDescriptor() + 
		    "\"), new Boolean(true));");

		++total_methods;
	    }
	}
	checkerStream.println("\t}");
	headers.println("\t}");
	headers.println();


	checkerStream.println();

	checkerStream.println(header_bytes.toString());

	checkerStream.println("}");
    }

    public void dumpDoc() {
	int i;
	int len = classes.size();
	short cFlags;
	short mFlags;
	short fFlags;
	ClassFile cf;
	boolean has_unsupported = false;
	boolean class_unsupported;

	for (i = 0; i < len; i++) {
	    cf = (ClassFile)classes.elementAt(i);
	    class_unsupported = false;

	    if (skip_unsupported) {
		has_unsupported = checkForUnsupported(cf);
		if (has_unsupported) {
		    MethodInfo def_init = cf.getMethod("<init>", "()V");
		    if (def_init != null) {
			//System.out.println("Have def_init for " + cf.getName());
			class_unsupported = checkMethod(cf, def_init);
		    }
		}
	    }
	    if (class_unsupported) {
		//System.out.println("Skipping whole class " + cf.getName());
		continue;
	    }
	    // First dump information about the class or interface itself
	    if (cf.isInterface()) {
		docStream.print("I, ");
	    } else {
		docStream.print("C, ");
	    }
	    String fq_cname = cf.getName();
	    String pname = fq_cname.substring(0, fq_cname.lastIndexOf('/'));
	    String cname = fq_cname.substring(fq_cname.lastIndexOf('/') + 1);
	    docStream.print(pname + ", " + cname + ", ");
	    cFlags = cf.getAccessFlags();
	    if ((cFlags & ClassFile.ACC_PUBLIC) != 0) {
		docStream.print('P');
	    }
	    if ((cFlags & ClassFile.ACC_FINAL) != 0) {
		docStream.print('F');
	    }
	    if ((cFlags & ClassFile.ACC_ABSTRACT) != 0) {
		docStream.print('A');
	    }
	    docStream.println(", ");

	    // Next, dump info about all public (and possibly protected)
	    // fields

	    Enumeration fe = cf.getFields();
	    while (fe.hasMoreElements()) {
		FieldInfo fi = (FieldInfo)fe.nextElement();
		fFlags = fi.getAccessFlags();
		StringBuffer sb = new StringBuffer();
		sb.append("F, " + pname + ", " + cname + ", " 
		    + fi.getName() + ", " + fi.getDescriptor() + ", ");
		if ((fFlags & FieldInfo.ACC_PRIVATE) != 0) {
		    continue;
		} else if ((fFlags & FieldInfo.ACC_PROTECTED) != 0) {
		    if ((cFlags & ClassFile.ACC_FINAL) != 0) {
			continue;
		    }
		    sb.append('R');
		} else if ((fFlags & FieldInfo.ACC_PUBLIC) != 0) {
		    sb.append('P');
		} else {
		    continue;
		}
		if ((fFlags & FieldInfo.ACC_STATIC) != 0) {
		    sb.append('S');
		}
		if ((fFlags & FieldInfo.ACC_FINAL) != 0) {
		    sb.append('F');
		}
		if ((fFlags & FieldInfo.ACC_VOLATILE) != 0) {
		    sb.append('V');
		}
		if ((fFlags & FieldInfo.ACC_TRANSIENT) != 0) {
		    sb.append('T');
		}
		docStream.println(sb.toString());
	    }

	    // Lastly, dump info on all methods

	    Enumeration me = cf.getMethods();
	    boolean is_unsupported;
	    while (me.hasMoreElements()) {
		MethodInfo mi = (MethodInfo)me.nextElement();
		is_unsupported = false;
		if (has_unsupported) {
		    is_unsupported = checkMethod(cf, mi);
		}
		if (is_unsupported) {
		    continue;
		}
		mFlags = mi.getAccessFlags();
		StringBuffer sb = new StringBuffer();
		sb.append("M, " + pname + ", " + cname + ", " 
		    + mi.getName() + ", " + mi.getDescriptor() + ", ");

		if ((mFlags & MethodInfo.ACC_PRIVATE) != 0) {
		    continue;
		} else if ((mFlags & MethodInfo.ACC_PROTECTED) != 0) {
		    if ((cFlags & ClassFile.ACC_FINAL) != 0) {
			continue;
		    }
		    sb.append('R');
		} else if ((mFlags & MethodInfo.ACC_PUBLIC) != 0) {
		    sb.append('P');
		} else {
		    continue;
		}

		if ((mFlags & MethodInfo.ACC_STATIC) != 0) {
		    sb.append('S');
		}
		if ((mFlags & MethodInfo.ACC_FINAL) != 0) {
		    sb.append('F');
		}
		if ((mFlags & MethodInfo.ACC_ABSTRACT) != 0) {
		    sb.append('A');
		}
		if (((mFlags & MethodInfo.ACC_SYNCHRONIZED) != 0) &&
						(emit_synchronized)) {
		    sb.append('Z');
		}
		if (((mFlags & MethodInfo.ACC_NATIVE) != 0) &&
						(emit_native)) {
		    sb.append('N');
		}
		docStream.println(sb.toString());
	    }
	}
    }

    public boolean parse_args(String[] args) throws IOException {
	int i = 0;
	File f;
	try {
	    // Skip over any - options for now
	    while (args[i].startsWith("-")) {
		if (args[i].startsWith("-i")) {
		    inclList.addElement(args[i+1]);
		    i++;
		} else if (args[i].startsWith("-e")) {
		    exclList.addElement(args[i+1]);
		    i++;
		} else if (args[i].startsWith("-u")) {
		    skip_unsupported = true;
		} else if (args[i].startsWith("-s")) {
		    emit_synchronized = true;
		} else if (args[i].startsWith("-n")) {
		    emit_native = true;
		} else if (args[i].startsWith("-c")) {
		    checker_file = args[i+1];
		    i++;
		} else if (args[i].startsWith("-d")) {
		    doc_file = args[i+1];
		    i++;
		}
		i++;
	    }

	    if (checker_file != null) {
		checkerStream = new PrintStream(
				new FileOutputStream(checker_file + ".java"));
	    }
	    if (doc_file != null) {
		docStream = new PrintStream(
				new FileOutputStream(doc_file));
	    }

	    while (true) {
		f = new File(args[i]);
		if (!f.exists()) {
		    System.err.println("ERROR: " + args[i] + 
							" does not exist");
		    return false;
		}
		if (f.isDirectory()) {
		    addDirectory(f);
		} else if (args[i].endsWith(".zip")) {
		    addZipFile(f);
		} else if (args[i].endsWith(".class")) {
		    try {
			readClass(
			    new BufferedInputStream(new FileInputStream(f)));
		    } catch (FileNotFoundException fne) {
			return false;
		    }
		} else {
		    System.err.println("ERROR: " + args[i] + 
			    " is not a .class file, .zip file, or directory");
		    return false;
		}
		++i;
	    }
	} catch (ArrayIndexOutOfBoundsException ae) {
	}
	return true;
    }

    private boolean checkForUnsupported(ClassFile cf) {
	ConstantPool cp = cf.getConstantPool();
	int i = 0;
	int len = cp.getCount();
	for (i = 1; i < len; i++) {
	    if (cp.getTag(i) == CPInfo.CONSTANT_Class) {
		if (cp.getName(i).equals("java/lang/NoSuchMethodError")) {
		    return true;
		}
	    }
	}
	return false;
    }

    private boolean checkMethod(ClassFile cf, MethodInfo mi) {
	CodeAttribute code = mi.getCodeAttribute();
	if (code == null) {
	    return false;
	}
	byte[] bytes = code.getBytecodes();
	if ((bytes != null) && (bytes.length >= 3)) {
	    //System.out.println("checking " + mi.getName());
	    //if (mi.getName().equals("destroy")) {
	//	System.out.println("first byte = " + Integer.toHexString(bytes[0]));
	    //}
	    if ((bytes[0] & 0xFF) == opcodes.OP_NEW) {
		//System.out.println("First opcode is new");
		//System.out.println("bytes[1] = " + Integer.toHexString(bytes[1] & 0xff));
		//System.out.println("bytes[2] = " + Integer.toHexString(bytes[2] & 0xff));
		int index = (((bytes[1] & 0xff) << 8) | (bytes[2] & 0xff)) & 0xFFFF;
		//System.out.println("index = " + index);
		if (cf.getConstantPool().getName(index).equals(
					    "java/lang/NoSuchMethodError")) {
		    //System.out.println("got exeception: " + cf.getConstantPool().getName(index));
		    return true;
		}
	    }
	    if (mi.getName().equals("<init>")) {
		if ((bytes[4] & 0xFF) == opcodes.OP_NEW) {
		    int index = (((bytes[5] & 0xff) << 8) | 
				    (bytes[6] & 0xff)) & 0xFFFF;
		    if (cf.getConstantPool().getName(index).equals(
					"java/lang/NoSuchMethodError")) {
			return true;
		    }
		}
	    }
	}
	return false;
    }

    private void addDirectory(File dir) {
	String[] flist = dir.list(class_filter);
	File f;
	int i;
	for (i = 0; i < flist.length; i++) {
	    f = new File(dir, flist[i]);
	    if (f.isDirectory()) {
		addDirectory(f);
	    } else {
		try {
		    readClass(new BufferedInputStream(new FileInputStream(f)));
		} catch (FileNotFoundException fnfe) {
		}
	    }
	}
    }

    private void addZipFile(File f) throws IOException {
	ZipFile zf = new ZipFile(f);
	Enumeration clist = zf.entries();
	while (clist.hasMoreElements()) {
	    ZipEntry ze = (ZipEntry)clist.nextElement();
	    if (ze.getName().startsWith("java/")) {
		readClass(new BufferedInputStream(zf.getInputStream(ze)));
	    }
	}
    }

    private void readClass(InputStream is) {
	ClassFile cf = null;
	try {
	    cf = new ClassFile(is);
	    is.close();
	} catch (Exception e) {
	    return;
	}
	String cname = cf.getName();

	boolean in_incl = false;
	boolean in_excl = false;

	if (cname.startsWith("java")) {
	    if ((cf.getAccessFlags() & ClassFile.ACC_PUBLIC) != 0) {

		// Check the include/exclude lists
		int i;

		if (inclList.size() > 0) {
		    for (i = 0; i < inclList.size(); i++) {
			if (cname.startsWith((String)inclList.elementAt(i))) {
			    in_incl = true;
			}
		    }
		}
		if (exclList.size() > 0) {
		    for (i = 0; i < exclList.size(); i++) {
			if (cname.startsWith((String)exclList.elementAt(i))) {
			    in_excl = true;
			}
		    }
		}
		if (!in_excl && ((inclList.size() == 0) || in_incl)) {
		    classes.addElement(cf);
		}
	    }
	}
    }

    private Vector classes = new Vector();
    private Vector inclList = new Vector();
    private Vector exclList = new Vector();

    private PrintStream outStream = System.out;
    private boolean skip_unsupported = false;
    private boolean emit_synchronized = false;
    private boolean emit_native = false;

    private String checker_file = null;
    private String doc_file = null;
    private PrintStream checkerStream = null;
    private PrintStream docStream = null;

    private FilenameFilter class_filter = new FilenameFilter() {
	public boolean accept(File dir, String fname) {
	    if (new File(dir, fname).isDirectory()) {
		return true;
	    }
	    if (fname.endsWith(".class")) {
		return true;
	    } 
	    return false;
	}
    };
}
