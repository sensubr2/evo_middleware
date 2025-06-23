/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{

	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class AttributeInfo 
	{
		public AttributeInfo()
		{
		}
		public static AttributeInfo createAttribute()
		{
			AttributeInfo attribute = null;
			int attributeNameIndex;
			ClassFileParser parser = ClassFileParser.getInstance();
			attributeNameIndex = parser.parseUint16();
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantPoolInfo info = classFile.constant_pool[attributeNameIndex];
			if(info.ToString().CompareTo("Code") == 0)
			{
				attribute = new CodeAttribute();
			}
			else if(info.ToString().CompareTo("Exceptions") == 0)
			{
				attribute = new ExceptionAttribute();
			}
			else if(info.ToString().CompareTo("LineNumberTable") == 0)
			{
				attribute = new LineNumberTableAttribute();
			}
			else if(info.ToString().CompareTo("LocalVariableTable") == 0)
			{
				Debug.printDebug("Local variable...");
				attribute = new LocalVariableTableAttribute();
			}
			else if(info.ToString().CompareTo("Synthetic") == 0)
			{
				Debug.printDebug("Local variable...");
				attribute = new SyntheticAttribute();
			}
			else if(info.ToString().CompareTo("Deprecated") == 0)
			{
				Debug.printDebug("Local variable...");
				attribute = new DeprecatedAttribute();
			}
			else
			{
				Debug.printDebug("Invalid method attribute." + info.ToString());
			}
			return attribute;
		}
	}
}