/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{

	using NativeCodeGen.Src.Parser;

	public class ConstantInteger : ConstantPoolInfo 
	{
		private int value; 
		public ConstantInteger(int tag) : base(tag)
		{
			value = ClassFileParser.getInstance().parseInt32();
		}
		public override string ToString()
		{
			return "" + value;
		}
	}
}
