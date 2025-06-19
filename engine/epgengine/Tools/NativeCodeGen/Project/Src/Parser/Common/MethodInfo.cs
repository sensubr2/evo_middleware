/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using System.Text;
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class MethodInfo 
	{
		/* 2 bytes unsigned value.*/
		private int access_flags;
		/* 2 bytes unsigned index to constant pool.*/
		private int name_index;
		/* 2 bytes unsigned index to constant pool.*/
		private int descriptor_index;
		/* 2 bytes unsigned index to constant pool.*/
		private int attributes_count;
		/* 2 bytes unsigned index to constant pool.*/
		AttributeInfo []attributes;

		private const int ACC_PUBLIC = 0x0001;  // Is public; may be accessed from outside its package.  Any method  
		private const int ACC_PRIVATE = 0x0002;  // Is private; usable only within the defining class.  Class/instance method  
		private const int ACC_PROTECTED = 0x0004;  // Is protected; may be accessed within subclasses.  Class/instance method  
		private const int ACC_STATIC = 0x0008;  // Is static.  Class/instance method  
		private const int ACC_const = 0x0010;  // Is const; no overriding is allowed.  Class/instance method  
		private const int ACC_SYNCHRONIZED = 0x0020;  // Is synchronized; wrap use in monitor lock.  Class/instance method  
		private const int ACC_NATIVE = 0x0100;  // Is native; implemented in a language other than Java.  Class/instance method  
		private const int ACC_ABSTRACT = 0x0400;  // Is abstract; no implementation is provided.  Any method  

		public bool isPubic(){return (access_flags & ACC_PUBLIC) != 0; }
		public bool isPrivate(){return (access_flags & ACC_PRIVATE) != 0; }
		public bool isProtected(){return (access_flags & ACC_PROTECTED) != 0; }
		public bool isStatic(){return (access_flags & ACC_STATIC) != 0; }
		public bool isconst(){return (access_flags & ACC_const) != 0; }
		public bool isSynchronized(){return (access_flags & ACC_SYNCHRONIZED) != 0; }
		public bool isNative(){return (access_flags & ACC_NATIVE) != 0; }
		public bool isAbstract(){return (access_flags & ACC_ABSTRACT) != 0; }
	
		private string returnType;
		private string parameters;
		private ClassFile parentClass;

		public MethodInfo(ClassFile parentClass)
		{
			this.access_flags = ClassFileParser.getInstance().parseUint16();
			this.name_index = ClassFileParser.getInstance().parseUint16();
			this.descriptor_index = ClassFileParser.getInstance().parseUint16();
			this.attributes_count = ClassFileParser.getInstance().parseUint16();
			if(this.attributes_count > 0)
			{
				this.attributes = new AttributeInfo[this.attributes_count];
				for(int i = 0; i < this.attributes_count; i++)
				{
					this.attributes[i] = AttributeInfo.createAttribute();
				}
			}
			this.parentClass = parentClass;
			this.parseNameAndDescriptor();
			this.parameters = this.parameters.Replace(";", "_2");
			this.parameters = this.parameters.Replace("[", "_3");
			this.parameters = this.parameters.Replace("/", "_");
			this.parameters = this.parameters.Replace("$", "_00024");
			this.parameters = this.parameters.Replace(")", "");
		}
		private string parseNameAndDescriptor()
		{
			StringBuilder stringBuffer = new StringBuilder();
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantPoolInfo descInfo = classFile.constant_pool[this.descriptor_index];
			ConstantPoolInfo nameInfo = classFile.constant_pool[this.name_index];
			string descStr = descInfo.ToString();
			parameters = descStr.Substring(1, descStr.LastIndexOf(")"));
			returnType = descStr.Substring(descStr.LastIndexOf(")") + 1);
			returnType = ClassFileParser.getInstance().interpretDescriptorString(returnType);
			string methodName = nameInfo.ToString();
			/* Check if it's a constructor. */
			if(methodName.CompareTo("<init>") == 0)
			{
				methodName = classFile.constant_pool[classFile.this_class].ToString();
				stringBuffer.Append(methodName + "(");
			}
			else
			{
				stringBuffer.Append(returnType + " " + methodName + "(");
			}
			char []delim = {';'};
			string []st = parameters.Split(delim);
			bool firstTime = true;
			for(int i = 0; i < st.Length; i++)
			{
				if(firstTime)
				{
					firstTime = false;
				}
				else
				{
					stringBuffer.Append(", ");
				}
				string temp = st[i];
				if(temp[0] == 'L')
				{
					temp += ";";
				}
				temp = ClassFileParser.getInstance().interpretDescriptorString(temp);
				stringBuffer.Append(temp);
			}
			stringBuffer.Append(")");
			return stringBuffer.ToString();
		}
		public override string ToString()
		{
			StringBuilder stringBuffer = new StringBuilder();
			stringBuffer.Append("\t");
			if(isPubic())stringBuffer.Append("public ");
			else if(isProtected())stringBuffer.Append("protected ");
			else if(isPrivate())stringBuffer.Append("private ");
			if(isNative())stringBuffer.Append("native ");
			if(isStatic())stringBuffer.Append("static ");
			if(isAbstract())stringBuffer.Append("abstract ");
			if(isconst())stringBuffer.Append("const ");
			if(isSynchronized())stringBuffer.Append("synchronized ");
			stringBuffer.Append(this.parseNameAndDescriptor());
		
			ConstantPoolInfo nameInfo = ClassFileParser.getInstance().getClassFile().constant_pool[this.name_index];
			string methodName = nameInfo.ToString();
		
			for(int i = 0; i < this.attributes_count; i++)
			{
				//Debug.printDebug("Method attribute::" + i + ": " +this.attributes[i].ToString());
			}
		
			stringBuffer.Append("\n\t{\n\t}");

			return stringBuffer.ToString();
		}
		public string getName()
		{
			ConstantPoolInfo nameInfo = ClassFileParser.getInstance().getClassFile().constant_pool[this.name_index];
			return nameInfo.ToString();
		}
		public string getNativeName(bool overloaded)
		{
			StringBuilder name = new StringBuilder();
			name.Append(getNativeName());
			if(overloaded)
			{
				name.Append("__");
				name.Append(this.parameters);
			}
			return name.ToString();
		}
		public string getNativeName()
		{
			ConstantPoolInfo nameInfo = ClassFileParser.getInstance().getClassFile().constant_pool[this.name_index];
			string methodName = nameInfo.ToString().Replace("_", "_1");

			StringBuilder sb = new StringBuilder();
			sb.Append("Java_");
			sb.Append(parentClass.getName().Replace("/","_").Replace("$", "_00024"));
			sb.Append("_"+methodName);
			return sb.ToString();
		}
	}
}