/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using System.Text;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class ClassFile 
	{
		/* Magic number */
		public byte[] magic = new byte[4];
		/* unsigned 2 bytes for minor version */
		public int minor_version;
		/* unsigned 2 bytes for major version */
		public int major_version;
		/* unsigned 2 bytes for number of constant pool entries. */
		public int constant_pool_count;
		/* ConstantPoolInfo */
		public ConstantPoolInfo []constant_pool;
		/* unsigned 2 bytes for major version */
		public int access_flags;
		/* unsigned 2 bytes for */
		public int this_class;
		/* unsigned 2 bytes for */
		public int super_class;
		/* unsigned 2 bytes for */
		public int interfaces_count;
		/* unsigned 2 bytes for */
		public int []interfaces;
		/* unsigned 2 bytes for */
		public int fields_count;
		/* unsigned 2 bytes for */
		public FieldInfo []fields;
		/* unsigned 2 bytes for */
		public int methods_count;
		/* unsigned 2 bytes for */
		public MethodInfo []methods;
		/* unsigned 2 bytes for */
		public int attributes_count;
		/* unsigned 2 bytes for */
		public AttributeInfo []attributes;
	
		private const int ACC_PUBLIC = 0x0001; // Is public; may be accessed from outside its package.  Class, interface  
		private const int ACC_const = 0x0010;  //Is const; no subclasses allowed.  Class  
		// private const int ACC_SUPER = 0x0020;  //Treat superclass methods specially in invokespecial.  Class, interface  
		private const int ACC_INTERFACE = 0x0200;  //Is an interface.  Interface  
		private const int ACC_ABSTRACT = 0x0400;  //Is abstract; may not be instantiated.  Class, interface  

		private bool isPublic()
		{
			return (this.access_flags & ACC_PUBLIC ) != 0;
		}
		private bool isconst()
		{
			return (this.access_flags & ACC_const) != 0;
		}
		private bool isInterface()
		{
			return (this.access_flags & ACC_INTERFACE) != 0;
		}
		private bool isAbstract()
		{
			return (this.access_flags & ACC_ABSTRACT) != 0;
		}
		public string getName()
		{
			ConstantPoolInfo cp = this.constant_pool[this.this_class];
			return cp.ToString();
		}
		public override string ToString()
		{
			/* Display class metadata */
			//Debug.printDebug("Compiler info: Major version - "+major_version + ", Minor version - " +minor_version);
		
			StringBuilder buffer = new StringBuilder();
			buffer.Append("\n\n");
			/* Class/Interface header */
			if(isPublic())buffer.Append("public ");
			if(isconst())buffer.Append("final ");
			else if(isAbstract())buffer.Append("abstract ");
			if(isInterface())buffer.Append("interface ");
			else buffer.Append("class ");
			ConstantPoolInfo classNameInfo = (ConstantPoolInfo)this.constant_pool[this_class];
			buffer.Append(classNameInfo.ToString().Replace("/","."));
			ConstantPoolInfo superClassNameInfo = (ConstantPoolInfo)this.constant_pool[super_class];
			buffer.Append(" extends " + superClassNameInfo.ToString().Replace("/", "."));
			if(this.interfaces_count > 0)
			{
				buffer.Append(" implements ");
				for(int i = 0; i < this.interfaces_count; i++)
				{
					ConstantClassInfo classInfo = (ConstantClassInfo)constant_pool[this.interfaces[i]];
					buffer.Append(classInfo.ToString());
					if((i+1) < this.interfaces_count)
					{
						buffer.Append(", ");
					}
				}
			}
			buffer.Append("\n{\n");
			/* Fields start here. */
			for(int i = 0; i < fields_count; i++)
			{
				buffer.Append("\t" + fields[i].ToString() + ";\n");
			}
			/* Methods start here. */
			for(int i = 0; i < methods_count; i++)
			{
				buffer.Append(methods[i].ToString() + "\n");
			}
			/* Show file attribute */
			for(int i = 0; i < this.attributes_count; i++)
			{
				//Debug.printDebug("File Name: " + this.attributes[i].ToString());
			}
			/* End of class/Interface */
			buffer.Append("}\n");
			return buffer.ToString();
		}
	}
}

