/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;
	
	public class ConstantValueAttribute : AttributeInfo 
	{
		private int attributeNameIndex;
		private int attributeLength;
		private int constantValueIndex;

		public ConstantValueAttribute()
		{
			ClassFileParser parser = ClassFileParser.getInstance();
			attributeNameIndex = parser.parseUint16();
			attributeLength = parser.parseInt32();
			constantValueIndex = parser.parseUint16();
		}
		public override string ToString()
		{
			// ConstantValue has only one attribute.
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantUTF8 name = (ConstantUTF8)classFile.constant_pool[attributeNameIndex];
			ConstantPoolInfo info = classFile.constant_pool[constantValueIndex];
			if(attributeLength != 2) Debug.printDebug("Invalid const.. attribute in field." + attributeLength);
			if(name.ToString().CompareTo("ConstantValue") == 0)
			{
				return info.ToString();				 
			}
			else
			{
				Debug.printDebug("Invalid ConstantValue attribute");
				return "Unavailable";
			}
		}
	}
}