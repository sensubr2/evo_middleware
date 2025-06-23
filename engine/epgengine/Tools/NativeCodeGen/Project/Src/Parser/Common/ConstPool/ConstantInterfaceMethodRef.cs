/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{

	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser;

	public class ConstantInterfaceMethodRef : ConstantPoolInfo 
	{
		private int classIndex;
		private int nameAndTypeIndex;

		public ConstantInterfaceMethodRef(int tag) : base(tag)
		{
			this.classIndex = ClassFileParser.getInstance().parseUint16();
			this.nameAndTypeIndex = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantClassInfo classInfo = (ConstantClassInfo)classFile.constant_pool[this.classIndex];
			ConstantNameAndType nameNType = (ConstantNameAndType)classFile.constant_pool[this.nameAndTypeIndex];
			return classInfo.ToString() + " " + nameNType.ToString();
		}
	}
}