/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using System;
	using NativeCodeGen.Src.Parser;

	public class ConstantDouble : ConstantPoolInfo 
	{
		private double doubleVal;
		public ConstantDouble(int tag) : base(tag)
		{
			long longVal = ClassFileParser.getInstance().parseInt32();
			doubleVal = BitConverter.Int64BitsToDouble(longVal);
		}
		public override string ToString()
		{
			return "" + this.doubleVal;
		}
	}
}
