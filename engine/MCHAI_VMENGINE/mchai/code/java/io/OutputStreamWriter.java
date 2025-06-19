/*
 (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

 The contents of this software are proprietary and confidential to
 the Hewlett-Packard Company. Use of this information is to be in
 accordance with the terms of the license agreement you entered
 into with Hewlett-Packard. Individuals having access to this
 software are responsible for maintaining the confidentiality of
 the content and for keeping the software secure when not in use.
 Transfer to any party is strictly forbidden other than as expressly
 permitted in writing by Hewlett-Packard Company.  Unauthorized
 transfer to or possession by any unauthorized party may be a
 criminal offense.

 HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
 INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
 SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
 OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

 HEWLETT-PACKARD COMPANY
 3000 Hanover St.
 Palo Alto, CA  94304
 */

package java.io;

/**
 * An OutputStreamWriter is a bridge from character streams to byte streams,
 * Characters written to it are encoded into bytes using a specified charset.
 */
public class OutputStreamWriter extends Writer {
	/**
	 * Constructs an OutputStreamWriter that uses the default character
	 * encoding.
	 * 
	 * @param out
	 *            An OutputStream
	 */
	public OutputStreamWriter(OutputStream out) {
		this.out = out;
	}

	/**
	 * Constructs an OutputStreamWriter that uses the given charset encoder.
	 * 
	 * @param out
	 *            An OutputStream
	 * @param enc
	 *            A charset encoder
	 * @throws UnsupportedEncodingException
	 *             When improper encoding is specified.
	 */
	public OutputStreamWriter(OutputStream out, String enc)
			throws UnsupportedEncodingException {
		this.out = out;
		if (!(enc.equals("ISO8859_1") || enc.equals("8859_1") || enc
				.equals("ASCII")))
			throw new UnsupportedEncodingException("Unsupported encoding "
					+ enc);
	}

	public void close() throws IOException {
		out.close();
	}

	public void flush() throws IOException {
		out.flush();
	}
 

	public void write(char[] buffer, int offset, int cnt) throws IOException {
		if (offset < 0 || cnt < 0 || cnt > buffer.length - offset)
			throw new IndexOutOfBoundsException();

		byte[] newBuf = new byte[cnt];
		boolean highHalfZone = false;
		synchronized (lock) {
			int i = 0;
			for (int j = 0; j < cnt; j++) {
				int c = buffer[offset + j] & 0x0000FFFF;

				if (c <= 0xff) {
					newBuf[i++] = (byte) (c & 0xff);
					highHalfZone = false;
				} else if (c < 0xd800 || c >= 0xe000) {
					newBuf[i++] = 0x3f;
					highHalfZone = false;
				} else if (c >= 0xd800 && c < 0xdc00) {
					newBuf[i++] = 0x3f;
					highHalfZone = true;
				} else {
					if (!highHalfZone && j < (cnt - 1))
						newBuf[i++] = 0x3f;
					highHalfZone = false;
				}
			}
			out.write(newBuf, 0, i);
		}
	}

	public void write(int oneChar) throws IOException {
		synchronized (lock) {
			if (oneChar <= 0xff)
				out.write(oneChar & 0xff);
			else if (oneChar < 0xdc00 || oneChar >= 0xe000)
				// valid unicode but not valid 8859-1 or ASCII
				// convert to ?
				out.write(0x3f);
		}
	}

	public void write(String str, int offset, int count) throws IOException {
		write(str.toCharArray(), offset, count);
	}

	// private variable declarations
	private OutputStream out; // output stream to be encoded
}
