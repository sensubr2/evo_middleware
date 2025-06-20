/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser;

	public class ConstantString : ConstantPoolInfo 
	{
		private int stringIndex;
		public ConstantString(int tag) : base(tag)
		{
			this.stringIndex = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantUTF8 info = (ConstantUTF8)classFile.constant_pool[stringIndex];
			return info.ToString();
		}
	}
}