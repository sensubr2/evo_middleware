/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class DeprecatedAttribute : AttributeInfo 
	{
		private int attributeNameIndex;
		private int attributeLength;

		public DeprecatedAttribute()
		{
			ClassFileParser parser = ClassFileParser.getInstance();
			attributeLength = parser.parseInt32();
		}
		public override string ToString()
		{
			return "deprecated";
		}
	}
}