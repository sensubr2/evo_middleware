/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class LocalVariableTableEntry 
	{
		/* unsigned 2 bytes */
		private int start_pc;
		/* unsigned 2 bytes */
		private int length;
		/* unsigned 2 bytes */
		private int name_index;
		/* unsigned 2 bytes */
		private int descriptor_index;
		/* unsigned 2 bytes */
		private int index;
	
		public LocalVariableTableEntry()
		{
			this.start_pc = ClassFileParser.getInstance().parseUint16();
			this.length = ClassFileParser.getInstance().parseUint16();
			this.name_index = ClassFileParser.getInstance().parseUint16();
			this.descriptor_index = ClassFileParser.getInstance().parseUint16();
			this.index = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			ConstantPoolInfo descInfo = classFile.constant_pool[this.descriptor_index];
			string descString = ClassFileParser.getInstance().interpretDescriptorString(descInfo.ToString());
			ConstantPoolInfo nameInfo = classFile.constant_pool[this.descriptor_index];
			return descString + " " + nameInfo.ToString();
		}
	}
}