/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using System.Text;
	using NativeCodeGen.Src.Parser;

	public class LocalVariableTableAttribute : AttributeInfo 
	{
		/* already parsed u2 attribute_name_index */
	
		/* unsigned 2 bytes */
		private int attribute_length;
		/* unsigned 2 bytes */
		private int local_variable_table_length;
		/* Locan variable table */
		private LocalVariableTableEntry []local_variable_table;
		public LocalVariableTableAttribute()
		{
			/* Skip 4 bytes of attribute length */
			attribute_length = ClassFileParser.getInstance().parseInt32();
			if(attribute_length == 0) return;
			this.local_variable_table_length = ClassFileParser.getInstance().parseUint16();
			if(this.local_variable_table_length > 0)
			{
				local_variable_table = new LocalVariableTableEntry[local_variable_table_length];
				for(int i = 0; i < local_variable_table_length; i++)
				{
					local_variable_table[i] = new LocalVariableTableEntry();
				}
			}
		}
		public override string ToString()
		{
			Debug.printDebug("<--------" + local_variable_table_length + "---------->");
			StringBuilder stringBuffer = new StringBuilder();
			for(int i = 0; i < local_variable_table_length; i++)
			{
				Debug.printDebug("Local variable attr " + i + ": "+  local_variable_table[i].ToString());
			}
			return stringBuffer.ToString();
		}
	}
}