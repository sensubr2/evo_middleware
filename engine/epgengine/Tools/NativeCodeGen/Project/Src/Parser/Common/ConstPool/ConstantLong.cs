/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using NativeCodeGen.Src.Parser;

	public class ConstantLong : ConstantPoolInfo 
	{
		private long value;
		public ConstantLong(int tag) : base(tag)
		{
			value = ClassFileParser.getInstance().parseInt64();
		}
		public override string ToString()
		{
			return value + "L";
		}
	}
}
