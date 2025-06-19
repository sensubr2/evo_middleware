/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;

	public class ExceptionTableEntry 
	{
		/* Unsigned 2 bytes */
		private int start_pc;
		/* Unsigned 2 bytes */
		private int end_pc;
		/* Unsigned 2 bytes */
		private int handler_pc;
		/* Unsigned 2 bytes */
		private int catch_type;
		public ExceptionTableEntry()
		{
			start_pc = ClassFileParser.getInstance().parseUint16();
			end_pc = ClassFileParser.getInstance().parseUint16();
			handler_pc = ClassFileParser.getInstance().parseUint16();
			catch_type = ClassFileParser.getInstance().parseUint16();
		}
	}
}