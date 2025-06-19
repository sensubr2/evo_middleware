/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using System;

	public class ConstantPoolInfo 
	{
		public const int TAG_CONSTANT_Class = 7;
		public const int CONSTANT_FieldRef = 9;
		public const int CONSTANT_MethodRef = 10;
		public const int CONSTANT_InterfaceMethodRef = 11;
		public const int CONSTANT_String = 8;
		public const int CONSTANT_Integer = 3;
		public const int CONSTANT_Float = 4;
		public const int CONSTANT_Long = 5;
		public const int CONSTANT_Double = 6;
		public const int CONSTANT_NameAndType = 12;
		public const int CONSTANT_UTF8 = 1;

		protected int tag;
		private static String []names = new string[]{"", "Utf8", "", "Integer", "Float", "Long", "Double", "Class", "String", "Fieldref", "Methodref", "InterfaceMethodref", "NameAndType"}; 

		public ConstantPoolInfo(int tag)
		{
			this.tag = tag;
		}
		public static ConstantPoolInfo createInstance(int index, int tag)
		{
			ConstantPoolInfo obj = null;
			Console.Out.WriteLine(index+ " new_tag = " + tag + " " + names[tag]); 
			switch(tag)
			{
				case TAG_CONSTANT_Class:
					obj = new ConstantClassInfo(tag);
					break;
				case CONSTANT_FieldRef:
					obj = new ConstantFieldRef(tag);
					break;
				case CONSTANT_MethodRef:
					obj = new ConstantMethodRef(tag);
					break;
				case CONSTANT_InterfaceMethodRef:
					obj = new ConstantInterfaceMethodRef(tag);
					break;
				case CONSTANT_String:
					obj = new ConstantString(tag);
					break;
				case CONSTANT_Integer:
					obj = new ConstantInteger(tag);
					break;
				case CONSTANT_Float:
					obj = new ConstantFloat(tag);
					break;
				case CONSTANT_Long:
					obj = new ConstantLong(tag);
					break;
				case CONSTANT_Double:
					obj = new ConstantDouble(tag);
					break;
				case CONSTANT_NameAndType:
					obj = new ConstantNameAndType(tag);
					break;
				case CONSTANT_UTF8:
					obj = new ConstantUTF8(tag);
					break;
				default:
					Debug.printDebug("Invalid Tag..."+tag);
					break;
			}
			return obj;
		}
	}
}