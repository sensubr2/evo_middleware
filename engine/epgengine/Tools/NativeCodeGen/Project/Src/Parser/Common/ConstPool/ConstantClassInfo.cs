/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser;

	public class ConstantClassInfo : ConstantPoolInfo 
	{
		private int nameIndex;
		public ConstantClassInfo(int tag) : base(tag)
		{
			//base(tag);
			nameIndex = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			string str;
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantPoolInfo classInfo = (ConstantPoolInfo)classFile.constant_pool[this.nameIndex];
			str = classInfo.ToString().Replace("/", ".");
			str = classInfo.ToString().Replace(";", "");
			return str;
		}
	}
}
