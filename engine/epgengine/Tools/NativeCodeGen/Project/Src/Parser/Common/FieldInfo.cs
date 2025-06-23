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

	public class FieldInfo 
	{
		public int accessFlags;
		public int nameIndex;
		public int descriptorIndex;
		public int attributesCount;
		public AttributeInfo []attributes;
	
		private const int ACC_PUBLIC = 0x0001;  // Is public; may be accessed from outside its package.  Any field  
		private const int ACC_PRIVATE = 0x0002;  // Is private; usable only within the defining class.  Class field  
		private const int ACC_PROTECTED = 0x0004;  // Is protected; may be accessed within subclasses.  Class field  
		private const int ACC_STATIC = 0x0008;  // Is static.  Any field  
		private const int ACC_const = 0x0010;  // Is const; no further overriding or assignment after initialization.  Any field  
		private const int ACC_VOLATILE = 0x0040;  // Is volatile; cannot be cached.  Class field  
		private const int ACC_TRANSIENT = 0x0080;  // Is transient; not written or read by a persistent object manager.  Class field  

		private string str = null; // To be returned for ToString()
	
		public FieldInfo()
		{
			accessFlags = ClassFileParser.getInstance().parseUint16();
			nameIndex = ClassFileParser.getInstance().parseUint16();
			descriptorIndex = ClassFileParser.getInstance().parseUint16();
			attributesCount = ClassFileParser.getInstance().parseUint16();
			if(attributesCount > 0)
			{
				attributes = new AttributeInfo[attributesCount];
				for(int i = 0; i < attributesCount; i++)
				{
					attributes[i] = new ConstantValueAttribute();
				}
			}
		}
		public bool isPublic()
		{
			return (accessFlags & ACC_PUBLIC) != 0;
		}
		public bool isPrivate()
		{
			return (accessFlags & ACC_PRIVATE) != 0;
		}
		public bool isProtected()
		{
			return (accessFlags & ACC_PROTECTED) != 0;
		}
		public bool isStatic()
		{
			return (accessFlags & ACC_STATIC) != 0;
		}
		public bool isconst()
		{
			return (accessFlags & ACC_const) != 0;
		}
		public bool isVolatile()
		{
			return (accessFlags & ACC_VOLATILE) != 0;
		}
		public bool isTransient()
		{
			return (accessFlags & ACC_TRANSIENT) != 0;
		}
		public override string ToString()
		{
			if(str == null)
			{
				StringBuilder ret = new StringBuilder();
				if(isPrivate())ret.Append("private ");
				else if(isProtected())ret.Append("protected ");
				else if(isPublic())ret.Append("public ");
				if(isStatic())ret.Append("static ");
				if(isconst())ret.Append("const ");
				if(isVolatile())ret.Append("volatile ");
				if(isTransient())ret.Append("transient ");
				ClassFile classFile = ClassFileParser.getInstance().getClassFile();
				ConstantUTF8 descriptor = (ConstantUTF8)classFile.constant_pool[descriptorIndex];
				ConstantUTF8 name = (ConstantUTF8)classFile.constant_pool[nameIndex];
				ret.Append(ClassFileParser.getInstance().interpretDescriptorString(descriptor.ToString()) + " ");
				ret.Append(name.ToString());
				if(this.attributesCount > 0)
				{
					ret.Append(" = " + this.attributes[0].ToString());
				}
				str = ret.ToString();
			}
			return str;
		}
	}
}