/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser
{
	using System.IO;
	
	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class ClassFileParser 
	{
		private FileStream sourceStream;
		private ClassFile parsedFile;
		private static ClassFileParser obj = new ClassFileParser();

		public void parseFile(string fileName)
		{
			try 
			{
				ClassFile classFile = new ClassFile();
				FileStream fis = File.OpenRead(fileName);
				Debug.printDebug("");
				ClassFileParser.getInstance().parse(fis, classFile);
				parsedFile = classFile;
				fis.Close();
			}
			catch(System.Exception e)
			{
				Debug.printDebug(e.Message);
			}
		}
		public static ClassFileParser getInstance()
		{
			return obj;
		}
		public ClassFile getClassFile()
		{
			return parsedFile;
		}
		private void parse(FileStream stream, ClassFile cf)
		{
			this.sourceStream = stream;
			this.parsedFile = cf;
			parse();
		}
		private void parse()
		{
			parseMagicNumber();
			parseMinorVersion();
			parseMajorVersion();
			parseConstantPool();
			parseAccessFlags();
			parseThisClass();
			parseSuperClass();
			parseInterfaces();
			parseFields();
			parseMethods();
			parseAttributes();
		}
		private void parseMagicNumber()
		{
			parseBytes(this.parsedFile.magic, 4);
		}
		private void parseMinorVersion()
		{
			this.parsedFile.minor_version = parseUint16();
		}
		private void parseMajorVersion()
		{
			this.parsedFile.major_version = parseUint16();
		}
		private void parseConstantPool()
		{
			this.parsedFile.constant_pool_count = parseUint16();
			this.parsedFile.constant_pool = new ConstantPoolInfo[this.parsedFile.constant_pool_count];
			/* 
			 * SPECIAL CASE: constant_pool entry at index zero is included
			 * in the count but is not present in the constant_pool table 
			 * of the class file.
			 */
			for(int i = 1; i < this.parsedFile.constant_pool_count; i++)
			{
				int tag = parseUint8();
				this.parsedFile.constant_pool[i] = ConstantPoolInfo.createInstance(i, tag);
				if(tag == ConstantPoolInfo.CONSTANT_Long || tag == ConstantPoolInfo.CONSTANT_Double)
				{
					i++; /* For double and long next constant pool entry is empty */
				}
			}
		}
		private void parseAccessFlags()
		{
			this.parsedFile.access_flags = parseUint16();
		}
		private void parseThisClass()
		{
			this.parsedFile.this_class = parseUint16();
		}
		private void parseSuperClass()
		{
			this.parsedFile.super_class = parseUint16();
		}
		private void parseInterfaces()
		{
			this.parsedFile.interfaces_count = parseUint16();
			this.parsedFile.interfaces = new int[this.parsedFile.interfaces_count];
			for(int i = 0; i < this.parsedFile.interfaces_count; i++)
			{
				this.parsedFile.interfaces[i] = this.parseUint16();
			}
		}
		private void parseFields()
		{
			this.parsedFile.fields_count = parseUint16();
			this.parsedFile.fields = new FieldInfo[this.parsedFile.fields_count];
			for(int i = 0; i < this.parsedFile.fields_count; i++)
			{
				this.parsedFile.fields[i] = new FieldInfo();
			}
		}
		private void parseMethods()
		{
			this.parsedFile.methods_count = parseUint16();
			if(this.parsedFile.methods_count > 0)
			{
				this.parsedFile.methods = new MethodInfo[parsedFile.methods_count];
				for(int i = 0; i < this.parsedFile.methods_count; i++)
				{
					this.parsedFile.methods[i] = new MethodInfo(parsedFile);
				}
			}
		}
		private void parseAttributes()
		{
			this.parsedFile.attributes_count = parseUint16();
			if(this.parsedFile.attributes_count != 1)
			{
				Debug.printDebug("Invalid source file attribute");
			}
			else
			{
				this.parsedFile.attributes = new AttributeInfo[1];
				this.parsedFile.attributes[0] = new SourceFileAttribute();
			}
		}
		/*
		 * Utility methods.
		 */
		/*
		 * Utility methods.
		 */
		public int parseUint8()
		{
			return (int)sourceStream.ReadByte();
		}
		public int parseUint16()
		{
			int n = sourceStream.ReadByte();
			n = (n * 256) + sourceStream.ReadByte();
			return (n & 0xFFFF);
		}
		public int parseInt32()
		{
			int value = 0;
			for(int i = 0; i < 4; i++)
			{
				value <<= 8;
				value |= sourceStream.ReadByte();
			}
			return value;
		}
		public long parseInt64()
		{
			long value = 0;
			for(int i = 0; i < 8; i++)
			{
				value <<= 8;
				byte b = (byte)sourceStream.ReadByte();
				value |= b;
			}
			return value;
		}
		public void parseBytes(byte []buffer, int length)
		{
			sourceStream.Read(buffer, 0, length);
		}
		public string interpretDescriptorString(string desc)
		{
			string str = "";
			char []descriptor = desc.ToCharArray();
			switch(descriptor[0])
			{
				case 'B': // byte   signed byte 
					str = "byte";
					break;
				case 'C': // char   character 
					str = "char";
					break;
				case 'D': // double   double-precision IEEE 754 float 
					str = "double";
					break;
				case 'F': // float   single-precision IEEE 754 float 
					str = "float";
					break;
				case 'I': // int   integer
					str = "int";
					break;
				case 'J': // long   long integer
					str = "long";
					break;
				case 'L': // L<classname>; ...   an instance of the class
					str = desc.Substring(1, descriptor.Length-1);
					str = str.Replace("/", ".");
					str = str.Replace(";", "");
					/* Check if private class reference */
					char []delim = {'$'};
					string []parts = str.Split(delim);
					if(parts.Length > 1)
					{
						str = parts[1];
					}
					break;
				case 'S': // short   signed short 
					str = "short";
					break;
				case 'V': // bool   true or false
					str = "void";
					break;
				case 'Z': // bool   true or false
					str = "bool";
					break;
				case '[': // Array
					int arrayDim = 0;
					while(true)
					{
						if(descriptor[arrayDim] != '[') break;
						str += "[]";
						arrayDim++;
					}
					str = this.interpretDescriptorString(""+descriptor[arrayDim]) + str;
					break;
			}
			return str;
		}
	}
}