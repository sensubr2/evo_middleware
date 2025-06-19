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
 * A data output stream lets an application write primitive Java data types to
 * an output stream in a portable way.
 */
public class DataOutputStream extends OutputStream implements DataOutput {
	private byte[] _buf = new byte[8]; // large enough for long

	protected OutputStream out;

	/**
	 * Constructs a new data output stream to write data to the specified
	 * underlying output stream.
	 * 
	 * @param out
	 *            Underlying OutputStream to be assigned.
	 */
	public DataOutputStream(OutputStream out) {
		this.out = out;
	}

	/**
	 * Closes this data output stream.
	 */
	public void close() throws IOException {
		out.flush();
		out.close();
	}

	/**
	 * Flushes this data output stream.
	 */
	public void flush() throws IOException {
		out.flush();
	}

	public synchronized void write(byte[] b, int off, int len)
			throws IOException {
		out.write(b, off, len);
	}

	public synchronized void write(int b) throws IOException {
		out.write(b);
	}

	public final void writeBoolean(boolean v) throws IOException {
		out.write(v ? 1 : 0);
	}

	public final void writeByte(int v) throws IOException {
		out.write(v);
	}

	public final synchronized void writeChar(int v) throws IOException {
		_buf[0] = (byte) (v >> 8);
		_buf[1] = (byte) v;
		out.write(_buf, 0, 2);
	}

	public final void writeChars(String s) throws IOException {
		int len = s.length();
		for (int i = 0; i < len; i++)
			synchronized (this) {
				char v = s.charAt(i);
				_buf[0] = (byte) (v >> 8);
				_buf[1] = (byte) v;
				out.write(_buf, 0, 2);
			}
	}

	public final void writeInt(int v) throws IOException {
		synchronized (this) {
			for (int i = 3; i >= 0; i--) {
				_buf[i] = (byte) v;
				v >>>= 8;
			}
			out.write(_buf, 0, 4);
		}
	}

	public final void writeLong(long v) throws IOException {
		synchronized (this) {
			for (int i = 7; i >= 0; i--) {
				_buf[i] = (byte) v;
				v >>>= 8;
			}
			out.write(_buf, 0, 8);
		}
	}

	public final void writeShort(int v) throws IOException {
		synchronized (this) {
			_buf[0] = (byte) (v >>> 8);
			_buf[1] = (byte) v;
			out.write(_buf, 0, 2);
		}
	}

	public final void writeUTF(String s) throws IOException {
		// go over the string and find how many bytes it need
		int count = 0;
		int strlen = s.length();
		int c = 0;
		for (int i = 0; i < strlen; i++) {
			c = (int) s.charAt(i);
			if (c >= 0x0001 && c <= 0x007f)
				count++;
			else if (c <= 0x07ff)
				count += 2;
			else
				count += 3;
		}
		if (count > 0xFFFF)
			throw new UTFDataFormatException();

		synchronized (this) {
			_buf[0] = (byte) (count >>> 8);
			_buf[1] = (byte) count;
			out.write(_buf, 0, 2);
			for (int i = 0; i < strlen; i++) {
				c = (int) s.charAt(i);
				if (c >= 0x0001 && c <= 0x007f) {
					out.write(c);
				} else if (c <= 0x07ff) {
					out.write(0xC0 | (c >>> 6));
					out.write(0x80 | (c & 0x3F));
				} else {
					out.write(0xE0 | (c >>> 12));
					out.write(0x80 | ((c >>> 6) & 0x3F));
					out.write(0x80 | (c & 0x3F));
				}
			}
		}
	}
}
