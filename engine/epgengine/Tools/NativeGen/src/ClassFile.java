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

public class ClassFile {
    
	// Public fields

	public static final short ACC_PUBLIC = 0x0001;
	public static final short ACC_FINAL = 0x0010;
	public static final short ACC_SUPER = 0x0020;
	public static final short ACC_INTERFACE = 0x0200;
	public static final short ACC_ABSTRACT = 0x0400;

    // Constructors
	ClassFile(InputStream is) throws IOException {
		int i;
		DataInputStream di = new DataInputStream(is);
		Debug.out("In ClassFile InputStream constructor");

		magic = di.readInt();
		minor_version = di.readShort();
		major_version = di.readShort();
		constant_pool = readConstantPool(di);

		access_flags = di.readShort();
		this_class_index = di.readShort();
		super_class_index = di.readShort();
		name = constant_pool.getName(this_class_index);
		if (super_class_index == 0) {
			super_class_name = null;
		} else {
			super_class_name = constant_pool.getName(super_class_index);
		}
		constant_pool.setClass(this);

		interfaces_count = di.readShort();
		interface_names = new String[interfaces_count];
		interface_indexes = new int[interfaces_count];
		for (i = 0; i < interfaces_count; i++) {
			interface_indexes[i] = di.readShort();
			interface_names[i] = 
					constant_pool.getName(interface_indexes[i]);
			Debug.out(name + " resolving interface name " + 
					interface_names[i]);
		}

		fields_count = di.readShort();
		Debug.out("reading " + fields_count + " fields");
		fields = readFields(di);

		methods_count = di.readShort();
		Debug.out("reading " + methods_count + "methods");
		methods = readMethods(di);

		attributes_count = di.readShort();
		if (attributes_count > 0) {
			attributes = readAttributes(di);
		}
	}

    // Public Methods

	public void intializeDependencies() {
		// Add dependencies 
		// May not want to do this all the time.
		// Put in a method that could be called from the outside?

		int i;
		class_deps = new Vector();
		class_children = new Vector();

		if (super_class_name != null) {
			addClassDependency(super_class_name);
		}
		for (i = 0; i < interfaces_count; i++) {
			addClassDependency(interface_names[i]);
		}
		for (i = 1; i < constant_pool.getCount(); i++) {
			if (constant_pool.getEntry(i) != null) {
				if (constant_pool.getTag(i) == CPInfo.CONSTANT_Class) {
					CPClassInfo cci = (CPClassInfo)constant_pool.getEntry(i);
					if (!cci.isArrayClass()) {
						addClassDependency(constant_pool.getName(i));
					}
				}
			}
		}

		for (i = 0; i < methods_count; i++) {
		}

	}

	public void addSubclass(ClassFile child) {
		if (class_children.indexOf(child) == -1) {
			class_children.addElement(child);
		}
	}

	public void findOverriddenMethod(String name, String sig, Vector v) {
		for (int i = 0; i < class_children.size(); i++) {
			ClassFile c = (ClassFile)class_children.elementAt(i);
			c.findOverriddenMethod(name, sig, v);
		}
		MethodInfo m = getMethod(name, sig);
		if (m != null) {
			v.addElement(m);
		}
	}

	public boolean hasSuperClass() {
		if (super_class_index == 0) {
			return false;
		}
		// Interfaces don't really have superclasses.  They all inherit
		// from Object, but don't inherit any functionality because of it
		/*
		if ((access_flags & ACC_INTERFACE) != 0) {
			return false;
		}
		*/
		return true;
	}

	public boolean isInterface() {
		return ((access_flags & ACC_INTERFACE) != 0);
	}

	public boolean doesImplement(ClassFile intf) {
		ClassFile it = this;
		for (; it != null; it = (ClassFile)it.getSuperClass()) {
			for (int i = 0; i < interfaces_count; i++) {
				if (intf == interfaces[i]) {
					return true;
				}
			}
		}
		return false;
	}

	public void computeSize(int inst_size, int stat_size) {
		if (size_computed) {
			return;
		}
		size_computed = true;
		instance_size = inst_size;
		static_size = stat_size;
	}

	public void link(Hashtable namespace) {
		if (is_linked) {
			return;
		}
		is_linked = true;
		Debug.link("Linking class " + name);

		if (super_class_name != null) {
			super_class = (ClassFile)namespace.get(super_class_name);
			super_class.link(namespace);
			//super_class.addSubclass(this);
		} else { 
			super_class = null;
		}

		int i;
		for (i = 0; i < constant_pool.getCount(); i++) {
			if (constant_pool.getEntry(i) != null) {
				constant_pool.link(i, namespace);
			}
		}

		interfaces = new ClassFile[interfaces_count];
		for (i = 0; i < interfaces_count; i++) {
			interfaces[i] = (ClassFile)namespace.get(interface_names[i]);
			interfaces[i].link(namespace);
			//interfaces[i].addSubclass(this);
		}

		// TODO: Also link the fields, and the methods
		for (i = 0; i < fields_count; i++) {
			fields[i].link(namespace);
		}

		for (i = 0; i < methods_count; i++) {
			methods[i].link(namespace);
		}

		computeSize();
		buildOMT();

		for (i = 0; i < constant_pool.getCount(); i++) {
			CPInfo e = constant_pool.getEntry(i);
			if ((e != null) && 
					(e.getTag() == CPInfo.CONSTANT_InterfaceMethodref)) {
				((CPInterfaceMethodrefInfo)e).linkToOMT();
			}
		}
	}

	public void buildOMT() {
		int i;
		if (omt_built) {
			return;
		}
		omt_built = true;
				// This code is the same as the code in linker.cc
				// It may not be the most efficient code, but it needs
				// to be exactly the same as the SmallVM algorithm
		int omt_alloc = methods_count;
		int intf_alloc = interfaces_count;
		if (super_class != null) {
			if (isInterface() && (super_class.super_class == null)) {
				// Interfaces inherit nothing from Object
				; 
			} else {
				omt_alloc += super_class.num_omt;
				intf_alloc += super_class.num_intfs;
			}
		}
		
		for (i = 0; i < interfaces_count; i++) {
			ClassFile cf = interfaces[i];
			omt_alloc += cf.num_omt;
			intf_alloc += cf.num_intfs;
		}
		omt_vec = new Vector(omt_alloc);
		intf_vec = new Vector(intf_alloc);

		if (super_class != null) {
			if (isInterface()) {
				if (super_class.super_class != null) {
					importIntoOMT(super_class);
				}
			} else {
				importIntoOMT(super_class);
			}
		}

		for (i = 0; i < interfaces_count; i++) {
			ClassFile intf = interfaces[i];
			importIntoOMT(intf);
		}

		for (i = 0; i < methods_count; i++) {
			addMethodToOMT(methods[i]);
			if (!isInterface()) {
				methods[i].linkToOMT();
			}
		}
		omt = new MethodInfo[omt_vec.size()];
		interface_segments = new OmtSegment[intf_vec.size()];
		omt_vec.copyInto(omt);
		intf_vec.copyInto(interface_segments);
		num_omt = omt_vec.size();
		num_intfs = intf_vec.size();
	}

	void dump(PrintStream out, String indent) {
		out.println(indent + "Class " + getName());

		out.print(indent + "  Magic=0x"+Integer.toHexString(magic));
		out.print("\t");
		out.print("Version="+major_version+"."+minor_version);
		out.print("\t");
		out.println("Access=0x"+Integer.toHexString(access_flags));

		out.println(indent + "  Class=(#"+this_class_index+")\t\""
								+name+"\"");

		out.println(indent + "  SuperClass=(#"+super_class_index+")\t\""+
				super_class_name+"\"");
		out.println();

		for(int i=0; i<methods.length; i++)
			methods[i].dump(out, indent + "  ");
	}

	void dumpHeader(PrintStream out) {
		out.print("Magic=0x"+Integer.toHexString(magic));
		out.print("\t");
		out.print("Version="+major_version+"."+minor_version);
		out.print("\t");
		out.println("Access=0x"+Integer.toHexString(access_flags));
		// TODO - print string versions of access flags
		out.println("\tClass=(#"+this_class_index+")\t\""
								+name+"\"");
		// TODO - have a way to get the utf8 index from a CLASS info
		//out.print("\"(#");
		out.println("\tSuperClass=(#"+super_class_index+")\t\""+
				super_class_name+"\"");
		out.println();
	}

	void dumpHeader() {
		dumpHeader(System.out);
	}

	void dumpConstantPool(PrintStream out) {
		out.println("Constant Pool Entries="+constant_pool.getCount());
		out.println();
		for (int i = 0; i < constant_pool.getCount(); i++) {
			if (constant_pool.getEntry(i) == null) {
				continue;
			}
			/*
			out.println("["+i+"]\tKind=CONSTANT_"+
				CPInfo.CPEntryNames[constant_pool[i].getTag()]+"("+
				constant_pool[i].getTag()+")");
			constant_pool[i].dump(out);
			*/
			out.println();
		}
	}

	void dumpConstantPool() {
		dumpConstantPool(System.out);
	}

	String getSourceFileName() {
		if (attributes_count == 0) {
			return null;
		}
		for (int i = 0; i < attributes_count; i++) {
			if (attributes == null) {
				throw new RuntimeException("attributes null");
			}
			if (attributes[i] == null) {
				throw new RuntimeException("attribute null " + i);
			}
			if (attributes[i].getName() == null) {
				throw new RuntimeException("attribute name null " + i);
			}
			if (attributes[i].getName().equals(AttributeInfo.SourceFile)) {
				return ((SourceFileAttribute)attributes[i]).getSourceFile();
			}
		}
		return null;
	}

	boolean isNative() {
		for (int i = 0; i < methods_count; i++) {
			if (methods[i].isNative()) {
				return true;
			}
		}
		return false;
	}

	boolean isInterludeClass() {

	  return is_interlude_class;
	}

    // Public Accessors

	public Enumeration getDependencies() {
		if (class_deps != null) {
			return class_deps.elements();
		} 
		return null;
	}

	public short getMinorVersion() {
		return minor_version;
	}

	public short getMajorVersion() {
		return major_version;
	}

	public short getAccessFlags() {
		return access_flags;
	}

	public String getName() {
		return name;
	}

	public String getSuperClassName() {
		return super_class_name;
	}

	public ConstantPool getConstantPool() {
		return constant_pool;
	}

	public FieldInfo getField(String name) {
		for (int i = 0; i < fields_count; i++) {
			if (fields[i].getName().equals(name)) {
				return fields[i];
			}
		}
		return null;
	}

	public FieldInfo getField(int i) {
		return fields[i];
	}

	public FieldInfo findField(String name) {
		return null;
	}

	public MethodInfo getMethod(int i) {
		return methods[i];
	}

	public MethodInfo getMethod(String name, String sig) {
		for (int i = 0; i < methods_count; i++) {
			if ((methods[i].getName().equals(name)) &&
					(methods[i].getDescriptor().equals(sig))) {
				return methods[i];
			}
		}
		return null;
	}

	public int getNumMethods() {
		return methods_count;
	}

	public Enumeration getMethods() {
		return new MemberEnumerator(methods, methods_count);
	}

	public MethodInfo[] getMethodArray() {
		return methods;
	}

	public int getNumFields() {
		return fields_count;
	}

	public Enumeration getFields() {
		return new MemberEnumerator(fields, fields_count);
	}

	public FieldInfo[] getFieldArray() {
		return fields;
	}

	public MethodInfo getClinit() {
		MethodInfo clinit;
		clinit = getMethod("<clinit>", "()V"); return clinit;
	}

	public ClassFile getSuperClass() {
		return super_class;
	}

	public int getInterfacesCount() {
		return interfaces_count;
	}

	public String[] getInterfaceNames() {
		return interface_names;
	}

	public int getInstanceSize() {
		computeSize();
		return instance_size;
	}

	public MethodInfo[] getOMT() {
		return omt;
	}

	public OmtSegment[] getOMTSegments() {
		return interface_segments;
	}

	public int getStaticSize() {
		computeSize();
		return static_size;
	}

	public MethodInfo findMethod(String name, String sig) {
		ClassFile it = this;
		for (; it != null; it = (ClassFile)it.getSuperClass()) {
			MethodInfo m = it.getMethod(name, sig);
			if (m != null) {
				return m;
			}
		}
		if (isInterface()) {
			int i;
			for (i = 0; i < interfaces_count; i++) {
				MethodInfo m = interfaces[i].findMethod(name, sig);
				if (m != null) {
					return m;
				}
			}
		}

		return null;
	}

	public void setGlobalIndex(int i) {
		global_index = i;
	}

	public int getGlobalIndex() {
		return global_index;
	}
	
	//file from which the class file was read
	public void setFileName(String f) {
		filename = f;
	}

	public String getFileName() {
		return filename;
	}

	public String getPackageName() {
		return PackageName(getName());
	}

	public static String PackageName(String s) {
		int cindex = s.lastIndexOf('/');
		String pkg_name = s.substring(0, cindex);
		return pkg_name;
	}
	public void setInterludeClass(boolean b) {
		is_interlude_class = b;
	}

	public int getOMTIndex(String name, String sig) {
		int i;
		int len = omt_vec.size();
		for (i = 0; i < len; i++) {
			MethodInfo m = (MethodInfo)omt_vec.elementAt(i);
			if (m.getName().equals(name) && m.getDescriptor().equals(sig)) {
				//System.out.println("getOMTIndex found: " + name + " : " + sig);
				return i;
			}
		}
		return MethodInfo.OMT_NULL;
	}

    // Protected Methods

	protected ConstantPool readConstantPool(DataInputStream di) 
													throws IOException {
		return new ConstantPool(di);
	}

	protected FieldInfo[] readFields(DataInputStream di) 
													throws IOException {
		FieldInfo[] f = new FieldInfo[fields_count];
		for (int i = 0; i < fields_count; i++) {
			f[i] = new FieldInfo(constant_pool, i, di);
		}
		return f;
	}
	
	protected MethodInfo[] readMethods(DataInputStream di) 
													throws IOException {
		MethodInfo[] m = new MethodInfo[methods_count];
		for (int i = 0; i < methods_count; i++) {
			m[i] = new MethodInfo(constant_pool, i, di);
		}
		return m;
	}
	
	protected AttributeInfo[] readAttributes(DataInputStream di) 
													throws IOException {
		AttributeInfo[] a = new AttributeInfo[attributes_count];
		for (int i = 0; i < attributes_count; i++) {
			a[i] = AttributeInfo.read_attribute(constant_pool, di);
		}
		return a;
	}

	protected void addClassDependency(String c) {
		if (class_deps != null) {
			if (class_deps.indexOf(c) == -1) {
				class_deps.addElement(c);
			}
		}
	}
	
    // Private Methods

	private void importIntoOMT(ClassFile from) {
		int segment_start = omt_vec.size();
		int i;

		for (i = 0; i < from.num_omt; i++) {
			MethodInfo inherited_method = from.omt[i];
			MethodInfo new_method = findMethod(inherited_method.getName(),
										inherited_method.getDescriptor());
			if (new_method != null) {
				omt_vec.addElement(new_method);
			}
		}

		if (from.isInterface()) {
			addInterfaceToOMT(from, segment_start, from.num_omt);
		}

		for (i = 0; i < from.num_intfs; i++) {
			OmtSegment seg = from.interface_segments[i];
			addInterfaceToOMT(seg.getInterface(),
								seg.getStart() + segment_start,
								seg.getLength());
		}
	}

	private void addMethodToOMT(MethodInfo m) {
		if (!m.isOverridable()) {
			return;
		}
		if (getOMTIndex(m.getName(), m.getDescriptor()) 
											!= MethodInfo.OMT_NULL) {
			return;
		}
		//System.out.println("Adding " + m.getName() + "." + 
		//			m.getDescriptor() + " to OMT at " + omt_vec.size());
		omt_vec.addElement(m);
	}
	
	private void addInterfaceToOMT(ClassFile from, int start, int size) {
		intf_vec.addElement(new OmtSegment(from, start, size));
	}

	private void computeSize() {
		if (size_computed) {
			return;
		}
		size_computed = true;
		if (super_class != null) {
			instance_size = super_class.getInstanceSize();
		} else {
			// TODO - whatever overhead the VM requires for each Java object
			// should be listed here.
			instance_size = 0;
		}
		int i;
		for (i = 0; i < fields_count; i++) {
			if (fields[i].isStatic()) {
				static_size = fields[i].computeSize(static_size);
			} else {
				instance_size = fields[i].computeSize(instance_size);
			}
		}
	}

    // Inner Classes

    private class MemberEnumerator implements Enumeration {
	    Object[] data;
	    int elementCount;
	    int pos;

	    // the constructor takes two enumerations
	    MemberEnumerator(Object[] data, int elementCount) {
		    this.data = data;
		    this.elementCount = elementCount;
		    pos = 0;
	    }

	    public boolean hasMoreElements() {
		    return (pos != elementCount);
	    }

	    public Object nextElement() {
		    if (pos == elementCount) {
			    throw new NoSuchElementException();
		    }
		    return data[pos++];
	    }
    }

	public void writeOut (DataOutputStream o) throws Exception {
		int i;

		o.writeInt (magic);
		o.writeShort (minor_version);
		o.writeShort (major_version);
		constant_pool.writeOut (o);

		o.writeShort (access_flags);
		o.writeShort (this_class_index);
		o.writeShort (super_class_index);

		o.writeShort (interfaces_count);
		for (i = 0; i < interfaces_count; i++) {
			o.writeShort (interface_indexes [i]);
		}

		o.writeShort (fields_count);
		if (fields_count > 0) {
			for (i=0; i<fields_count; i++)
				fields[i].writeOut (o);
		}

		o.writeShort (methods_count);
		if (methods_count > 0) {
			for (i=0; i<methods_count; i++)
				methods[i].writeOut (o);
		}

		o.writeShort (attributes_count);
		if (attributes_count > 0) {
			for (i=0; i<attributes_count; i++)
				attributes[i].writeOut (o);
		}
	}

    // Fields

	/** 
	  * Basic fields that can be read from the .class file
	  */
    protected int magic;
    protected short minor_version;
    protected short major_version;
    protected ConstantPool constant_pool;
    protected short access_flags;
    protected int this_class_index;
    protected int super_class_index;
    protected int interfaces_count;
    protected int interface_indexes[];
    protected String interface_names[];
    protected int fields_count;
    protected FieldInfo fields[];
    protected int methods_count;
    protected MethodInfo methods[];
    protected int attributes_count;
    protected AttributeInfo attributes[];

	/**
	  * Fields set by resolving class file information
	  */
    protected String name;
    protected String super_class_name;
    
	/**
	  * Fields set by linking class file information
	  */
	protected boolean is_linked = false;
	protected int instance_size = 0;
	protected int static_size = 0;
	protected boolean size_computed = false;
	protected ClassFile super_class;
	protected ClassFile interfaces[];
	protected boolean omt_built = false;
	protected Vector omt_vec;
	protected MethodInfo omt[];
	protected int num_omt;
	protected Vector intf_vec;
	protected OmtSegment[] interface_segments;
	protected int num_intfs;

	/**
	 * Fields used to track other information about class files
	 */
    protected Vector class_deps = null;
    protected Vector class_children = null;

	/**
	  * Fields used by the ROMizer
	  */ 
  protected int global_index;
  protected boolean is_interlude_class = false; //set if class is turboChai generated interlude
  protected String filename = null; //filename associated with this class if any
  private static String zero = "0";
}

/* vi:set tabstop=4 shiftwidth=4: */



