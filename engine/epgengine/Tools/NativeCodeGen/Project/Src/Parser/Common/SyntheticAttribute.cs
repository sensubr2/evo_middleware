/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class SyntheticAttribute : AttributeInfo 
	{
		private int attributeLength;

		public SyntheticAttribute()
		{
			ClassFileParser parser = ClassFileParser.getInstance();
			attributeLength = parser.parseInt32();
		}
		public override string ToString()
		{
			return "Synthetic";
		}
	}
}