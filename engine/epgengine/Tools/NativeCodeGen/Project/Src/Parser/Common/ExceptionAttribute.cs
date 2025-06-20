/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using System.Text;
	using NativeCodeGen.Src.Parser;
	using NativeCodeGen.Src.Parser.Common.ConstPool;

	public class ExceptionAttribute : AttributeInfo 
	{
		/* unsigned 2 bytes */
		private int attribute_length;
		/* unsigned 2 bytes */
		private int number_of_exceptions;
		/* Array of indexes pointing to Class info in constant pool. */
		private int []exception_index_table;
		public ExceptionAttribute()
		{
			/* Skip 4 bytes of attribute length */
			attribute_length = ClassFileParser.getInstance().parseInt32();
			if(attribute_length == 0) return;
			number_of_exceptions = ClassFileParser.getInstance().parseUint16();
			if(number_of_exceptions > 0)
			{
				exception_index_table = new int[number_of_exceptions];
				for(int i = 0; i < number_of_exceptions; i++)
				{
					exception_index_table[i] = ClassFileParser.getInstance().parseUint16();
				}
			}
		}
		public override string ToString()
		{
			StringBuilder stringBuffer = new StringBuilder();
			ClassFile classFile = ClassFileParser.getInstance().getClassFile();
			for(int i = 0; i < number_of_exceptions; i ++)
			{
				if(i != 0)stringBuffer.Append(", ");
				ConstantPoolInfo info = classFile.constant_pool[exception_index_table[i]];
				stringBuffer.Append(info.ToString());
			}
			return stringBuffer.ToString();
		}
	}
}