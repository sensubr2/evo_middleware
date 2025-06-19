/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{

	using NativeCodeGen.Src.Parser.Common;
	using NativeCodeGen.Src.Parser;

	public class ConstantNameAndType : ConstantPoolInfo 
	{
		private int nameIndex;
		private int descriptorIndex;

		public ConstantNameAndType(int tag) : base(tag)
		{
			nameIndex = ClassFileParser.getInstance().parseUint16();
			descriptorIndex = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantUTF8 name = (ConstantUTF8)classFile.constant_pool[nameIndex];
			ConstantUTF8 descriptor = (ConstantUTF8)classFile.constant_pool[descriptorIndex];
			Debug.printDebug(">>>>" + name.ToString() + ">>>>" +descriptor.ToString());
			return name.ToString() + " " + descriptor.ToString();
		}
	}
}