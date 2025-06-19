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
 * A data input stream lets an application read primitive Java data types from
 * an underlying input stream in a machine-independent way.
 */
public class DataInputStream extends InputStream implements DataInput {

	protected InputStream in;

	/**
	 * private Instance variable
	 */
	private byte[] _buf = new byte[8]; // large enough for long

	/**
	 * Creates a DataInputStream that uses the specified underlying InputStream.
	 *
	 * @param in
	 *            Underlying InputStream to be assigned.
	 */
	public DataInputStream(InputStream in) {
		this.in = in;
	}

	public int available() throws IOException {
		return in.available();
	}

	public void close() throws IOException {
		in.close();
	}

	public synchronized void mark(int readlimit) {
		in.mark(readlimit);
	}

	public boolean markSupported() {
		return in.markSupported();
	}

	public int read() throws IOException {
		return in.read();
	}

	public final int read(byte[] b) throws IOException {
		return in.read(b, 0, b.length);
	}

	public final int read(byte[] b, int off, int len) throws IOException {
		return in.read(b, off, len);
	}

	public final boolean readBoolean() throws IOException {
		int b = in.read();
		if (b < 0)
			throw new EOFException();
		return b != 0;
	}

	public final byte readByte() throws IOException {
		return (byte) readUnsignedByte();
	}

	public final char readChar() throws IOException {
		return (char) readUnsignedShort();
	}

	public final void readFully(byte[] b) throws IOException {
		readFully(b, 0, b.length);
	}

	public final void readFully(byte[] b, int off, int len) throws IOException {
		int count = 0;

		synchronized (in) {
			while (len > 0) {
				count = in.read(b, off, len);
				if (count < 0)
					throw new EOFException();
				off += count;
				len -= count;
			}
		}
	}

	public final int readInt() throws IOException {
		synchronized (in) {
			// protection for buffer access
			readFully(_buf, 0, 4);
			int tmp = 0;
			for (int i = 0; i < 4; i++)
				tmp = (tmp << 8) + (((int) _buf[i]) & 0xFF);
			return tmp;
		}
	}

	public final long readLong() throws IOException {
		synchronized (in) {
			readFully(_buf, 0, 8);
			long tmp = 0;
			for (int i = 0; i < 8; i++)
				tmp = (tmp << 8L) + (((long) _buf[i]) & 0xFFL);
			return tmp;
		}
	}

	public final short readShort() throws IOException {
		return (short) readUnsignedShort();
	}

	public final int readUnsignedByte() throws IOException {
		int b = in.read();
		if (b < 0)
			throw new EOFException();

		return b;
	}

	public final int readUnsignedShort() throws IOException {
		synchronized (in) {
			readFully(_buf, 0, 2);
			return ((((int) _buf[0]) & 0xFF) << 8) + (((int) _buf[1]) & 0xFF);
		}
	}

	public final String readUTF() throws IOException {
		return readUTF(this);
	}

	/**
	 * Reads from the stream <code>in</code> a representation of a Unicode
	 * character string encoded in Java modified UTF-8 format; this string of
	 * characters is then returned as a <code>String.</code>
	 *
	 * @throw IOException  if any i/o error occurs.
	 */
	public final static String readUTF(DataInput din) throws IOException {

		int dataBytes = 0; // number of data bytes to be read
		StringBuffer str;
		synchronized (din) {
			int count = din.readUnsignedShort();
			str = new StringBuffer(count);

			int b;
			int tmp = 0;
			while (count-- > 0) {
				b = din.readUnsignedByte();

				if (dataBytes == 0) {
					// this is first byte not data byte
					if (((b ^ 0x00) & 0x80) == 0) {
						// 1 byte encoding
						str.append((char) b);
					} else if (((b ^ 0xC0) & 0xE0) == 0) {
						// 2 bytes encoding
						tmp = b & 0x1F;
						dataBytes = 1; // one more data to read
					} else if (((b ^ 0xE0) & 0xF0) == 0) {
						// 3 bytes encoding
						tmp = b & 0x0F;
						dataBytes = 2;
					} else {
						// invalid encoding
						throw new UTFDataFormatException();
					}
				} else { // if (dataBytes == 0)

					// this is a data byte
					dataBytes--;
					if (((b ^ 0x80) & 0xC0) != 0)
						throw new UTFDataFormatException();
					tmp = (tmp << 6) + (b & 0x3F);
					if (dataBytes == 0)
						// the last data byte, character is ready
						str.append((char) tmp);
				} // else (dataBytes == 0)

			} // while()
		}

		if (dataBytes != 0) {
			// encoding error, should have no unfinished data bytes
			throw new UTFDataFormatException();
		}

		return str.toString();
	}

	public synchronized void reset() throws IOException {
		in.reset();
	}

	public long skip(long n) throws IOException {
		return in.skip(n);
	}

	public final int skipBytes(int n) throws IOException {
		return (int) in.skip(n);
	}
}



