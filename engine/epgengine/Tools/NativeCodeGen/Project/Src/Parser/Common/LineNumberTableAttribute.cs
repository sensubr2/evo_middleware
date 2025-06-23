/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;

	public class LineNumberTableAttribute : AttributeInfo 
	{
		/* unsigned 2 bytes */
		private int attribute_length;
		/* unsigned 2 bytes */
		private int line_number_table_length;
		private LineNumberTableEntry []line_number_table;
	
		public LineNumberTableAttribute()
		{
			/* Skip 4 bytes of attribute length */
			attribute_length = ClassFileParser.getInstance().parseInt32();
			if(attribute_length == 0) return;
			line_number_table_length = ClassFileParser.getInstance().parseUint16();
			if(this.line_number_table_length > 0)
			{
				line_number_table = new LineNumberTableEntry[line_number_table_length];
				for(int i = 0; i < line_number_table_length; i++)
				{
					line_number_table[i] = new LineNumberTableEntry();
				}
			}
		}
		public override string ToString()
		{
			for(int i = 0; i < line_number_table_length; i++)
			{
			}
			return "Line number table attribute";
		}
	}
}