/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common
{
	using NativeCodeGen.Src.Parser;

	public class LineNumberTableEntry 
	{
		/* unsigned 2 bytes */
		private int start_pc;	     
		/* unsigned 2 bytes */
		private int line_number;
		public LineNumberTableEntry()
		{
			start_pc = ClassFileParser.getInstance().parseUint16();
			line_number = ClassFileParser.getInstance().parseUint16();
		}
		public override string ToString()
		{
			Debug.printDebug("Line Number: "+line_number);
			return null;
		}
	}
}