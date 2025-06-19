/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;

	public class CodeAttribute : AttributeInfo 
	{
		/* unsigned 2 bytes */
		private int attribute_length;
		/* Unsigned 2 bytes */
		private int max_stack;
		/* Unsigned 2 bytes */
		private int max_locals;
		/* Unsigned 4 bytes */
		private int code_length;
		/* byte array */
		private byte []code;
		/* Unsigned 2 bytes */
		private int exception_table_length;
		/* exception table */
		private ExceptionTableEntry []exceptionTable;
		/* Unsigned 2 bytes */
		private int attributes_count;
		/* Array of attributes */
		AttributeInfo []attributes;
	
		public CodeAttribute()
		{
			/* Skip attribute_length. No need to store.*/
			attribute_length = ClassFileParser.getInstance().parseInt32();
			if(attribute_length == 0) return;
			max_stack = ClassFileParser.getInstance().parseUint16();
			max_locals = ClassFileParser.getInstance().parseUint16();
			code_length = ClassFileParser.getInstance().parseInt32();
			code = new byte[code_length];
			ClassFileParser.getInstance().parseBytes(code, code_length);
			exception_table_length = ClassFileParser.getInstance().parseUint16();
			if(exception_table_length > 0)
			{
				exceptionTable = new ExceptionTableEntry[exception_table_length];
				for(int i = 0; i < exception_table_length; i++)
				{
					exceptionTable[i] = new ExceptionTableEntry();
				}
			}
			attributes_count = ClassFileParser.getInstance().parseUint16();
			if(attributes_count > 0)
			{
				this.attributes = new AttributeInfo[attributes_count];
				for(int i = 0; i < attributes_count; i++)
				{
					this.attributes[i] = AttributeInfo.createAttribute();
				}
			}
		}
		public override string ToString()
		{
			//Debug.printDebug("Code attribute count: "+attributes_count);
			for(int i = 0; i < attributes_count; i++)
			{
				//Debug.printDebug("Attribute " + i + ": " + this.attributes[i].ToString());
			}
			//new CodeParser().parse(code);
			return "\t\t[Code Attribute]\n";
		}
	}
}