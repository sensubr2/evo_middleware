/*
 * Amitava Mudi - NDS: All rights reserved.
 * 
 * Year : 2009
 */
namespace NativeCodeGen.Src.Parser.Common.ConstPool
{
	using System.Text;
	using NativeCodeGen.Src.Parser;

	public class ConstantUTF8 : ConstantPoolInfo 
	{
		private int length;
		private string str;
		public ConstantUTF8(int tag) : base(tag)
		{
			this.length = ClassFileParser.getInstance().parseUint16();
			byte []buffer = new byte[length];
			ClassFileParser.getInstance().parseBytes(buffer, length);
			/* Decoding UTF8 encoded string. */
			StringBuilder sb = new StringBuilder();
			for(int i = 0; i < length; i++)
			{
				if(buffer[i] <= 0x7F)
				{
					sb.Append((char)buffer[i]);
				}
				else if((buffer[i] & 0xE0) == 0xC0)
				{
					int ch = ((buffer[i] & 0x1f) << 6) + (buffer[i+1] & 0x3f);
					sb.Append((char)ch);
					i++; /* Skip second byte */
				}
				else if((buffer[i] & 0xF0) == 0xE0)
				{
					int ch = ((buffer[i] & 0xf) << 12) + ((buffer[i+1] & 0x3f) << 6) + (buffer[i+2] & 0x3f);
					sb.Append((char)ch);
					i += 2; /* Skip second and third bytes. */
				}
				else
				{
					Debug.printDebug("UTF 8 Error."); /* Doesn't support characters more than 16 bits. */
				}
			}
			this.str = sb.ToString();
		}
		public override string ToString()
		{
			return str;
		}
	}
}