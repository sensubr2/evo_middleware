/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class SourceFileAttribute : AttributeInfo 
	{
		private int attributeNameIndex;
		private int attributeLength;
		private int constantValueIndex;

		public SourceFileAttribute()
		{
			ClassFileParser parser = ClassFileParser.getInstance();
			attributeNameIndex = parser.parseUint16();
			attributeLength = parser.parseInt32();
			constantValueIndex = parser.parseUint16();
		}
		public override string ToString()
		{
			// There can be only one SourceFile attribute.
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantUTF8 name = (ConstantUTF8)classFile.constant_pool[attributeNameIndex];
			ConstantPoolInfo info = classFile.constant_pool[constantValueIndex];
			if(attributeLength != 2) Debug.printDebug("Invalid const attribute in field.");
			if(name.ToString().CompareTo("SourceFile") == 0)
			{
				Debug.printDebug("Invalid source file attribute name!!." + name.ToString());
			}
			return info.ToString();
		}
	}
}