/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using System;
	using NativeCodeGen.Src.Parser;

	public class ConstantFloat : ConstantPoolInfo 
	{
		private double floatVal;
		public ConstantFloat(int tag) : base(tag)
		{
			int intVal = ClassFileParser.getInstance().parseInt32();
			floatVal = BitConverter.Int64BitsToDouble(intVal);
		}
		public override string ToString()
		{
			return this.floatVal + "F";
		}
	}
}