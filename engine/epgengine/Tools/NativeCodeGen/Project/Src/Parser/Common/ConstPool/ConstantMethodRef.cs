/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{

	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser;

	public class ConstantMethodRef : ConstantPoolInfo 
	{
		private int classIndex;
		private int nameAndTypeIndex;

		public ConstantMethodRef(int tag) : base(tag)
		{
			this.classIndex = ClassFileParser.getInstance().parseUint16();
			this.nameAndTypeIndex = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantPoolInfo classInfo = (ConstantPoolInfo)classFile.constant_pool[this.classIndex];
			ConstantPoolInfo nameNType = (ConstantPoolInfo)classFile.constant_pool[this.nameAndTypeIndex];
			return classInfo.ToString() + " " + nameNType.ToString();
		}
	}
}