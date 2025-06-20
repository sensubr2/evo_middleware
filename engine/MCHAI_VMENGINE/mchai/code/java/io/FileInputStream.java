/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Krakatoa 2
 *  Task/Module Name    :  java.io.FileInputStream object implementation
 *  File Name           :  FileInputStream.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.10  $$Author:   sreenathr  $$Date:   Nov 09 2006 16:33:14  $
 *
 ******************************************************************************/

package java.io;

import java.lang.String;

/**
 * A subclass of InputStream that provides methods to read bytes from a file.
 */

public class FileInputStream extends InputStream {

	private String file_name;

	private static native int natGetCoreFileSemaphore();

	private static native void natSetCoreFileSemaphore(int value);

	private static native com.nds.core.CoreFile natGetCoreFileObject();

	private com.nds.core.CoreFile core_file;

	/**
	 * This method cannot be invoked directly by a Core application. Instead, an
	 * application can obtain an instance of a FileInputStream by using
	 * <code>CoreFile.getFileInputStream</code>
	 * 
	 * @param file
	 *            the file to be opened for reading.
	 * @throws FileNotFoundException
	 *             if the file does not exist, is a directory rather than a
	 *             regular file, or for some other reason cannot be opened for
	 *             reading.
	 * @throws UnsupportedOperationException
	 *             if this method is invoked by an application
	 * @see com.nds.core.CoreFile#getFileInputStream
	 */
	public FileInputStream(File file) throws FileNotFoundException {
		// check that we have been called from the CoreFile class.
		if (natGetCoreFileSemaphore() == 1) {
			natSetCoreFileSemaphore(0);
			file_name = file.getAbsolutePath();
		} else {
			// The only way to open a file is using the com.nds.core.CoreFile
			// object
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * This method cannot be invoked directly by a Core application. Instead, an
	 * application can obtain an instance of a FileInputStream by using
	 * <code>CoreFile.getFileInputStream</code>
	 * 
	 * @param fdObj
	 * @throws UnsupportedOperationException
	 *             if this method is invoked by an application
	 * @see com.nds.core.CoreFile#getFileInputStream
	 */
	public FileInputStream(FileDescriptor fdObj) {
		// check that we have been called from the CoreFile class.
		if (natGetCoreFileSemaphore() == 1) {
			natSetCoreFileSemaphore(0);
		} else {
			// The only way to open a file is using the com.nds.core.CoreFile
			// object
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * This method cannot be invoked directly by a Core application. Instead, an
	 * application can obtain an instance of a FileInputStream by using
	 * <code>CoreFile.getFileInputStream</code>
	 * 
	 * @param name
	 * @throws FileNotFoundException
	 *             if the file does not exist, is a directory rather than a
	 *             regular file, or for some other reason cannot be opened for
	 *             reading.
	 * @throws UnsupportedOperationException
	 *             if this method is invoked by an application
	 * @see com.nds.core.CoreFile#getFileInputStream
	 */
	public FileInputStream(String name) throws FileNotFoundException {
		// check that we have been called from the CoreFile class.
		if (natGetCoreFileSemaphore() == 1) {
			file_name = name;
			natSetCoreFileSemaphore(0);
			// the CoreFile object is set in native code by
			// CoreFile.getFileInputStream()
			// calling natGetCoreFileObject will clear the native copy of this
			// object
			core_file = natGetCoreFileObject();
		} else {
			// The only way to open a file is using the com.nds.core.CoreFile
			// object
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * Ensures that the <code>close</code> method of this file input stream is
	 * called when there are no more references to it.
	 */
	protected void finalize() throws IOException {
	}

	/**
	 * Obtain a file descriptor for this FileInputStream object. Core
	 * applications do not support file descriptors and so this method just
	 * throws an IOException.
	 * 
	 * @throws IOException
	 *             Throws <code>IOException</code> always.
	 */
	final public FileDescriptor getFD() throws IOException {
		// CORE does not support file descriptors
		throw new IOException();
	}

	/**
	 * Reads the next byte of data from the file. The byte is returned as an int
	 * in the range 0 to 255. If the file is at EOF (end of file) then -1 is
	 * returned.
	 * 
	 * @return the next byte of data, or -1 if the file is at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int read() throws IOException {
		byte buf[] = new byte[1];
		int ret = -1;
		ret = core_file.read(buf, 0, 1);
		if (ret >= 0) /* CQ#55573 - FileInputStream doesn't return EOF! */
		{
			if (buf[0] < 0)
				return (int) (((int) buf[0]) + 256);
			return (int) buf[0];
		} else
			return ret;
	}

	/**
	 * Reads a number of bytes from the file and stores them into a buffer. The
	 * number of bytes to read is dictated by the length of the buffer, i.e
	 * <code>b.length</code>. The number of bytes read from the file is
	 * returned.
	 * <P>
	 * If the file is already at EOF, the value -1 is returned; otherwise, at
	 * least one byte is read and stored into <code>b</code>.
	 * 
	 * <p>
	 * The bytes are stored into b starting at index 0.
	 * 
	 * <p>
	 * If the read fails for any reason other than EOF, then an IOException is
	 * thrown.
	 * 
	 * @param b
	 *            the buffer into which the data is read.
	 * @return the total number of bytes read from the stream, or -1 if the
	 *         stream is at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 * @see java.io.InputStream#read(byte[], int, int)
	 */
	public int read(byte b[]) throws IOException {
		return core_file.read(b, 0, b.length);
	}

	/**
	 * Reads up to <code>length</code> bytes of data from the file into a
	 * buffer. The maximum number of bytes to read is specified by
	 * <code>length</code>. The bytes read are stored into <code>b</code>,
	 * starting at <code>b[offset]</code>.
	 * 
	 * <p>
	 * If <code>offset</code> is negative, or <code>length</code> is
	 * negative, or <code>offset+length</code> is greater than
	 * <code>b.length</code> then an IndexOutOfBoundsException is thrown.
	 * 
	 * <P>
	 * If no byte is available because the file is already at EOF then -1 is
	 * returned.
	 * 
	 * <p>
	 * If the read fails for any reason other than file at EOF, then an
	 * IOException is thrown.
	 * 
	 * @param b
	 *            the buffer into which the data is read.
	 * @param offset
	 *            the start offset in array b at which the data is stored.
	 * @param length
	 *            the maximum number of bytes to read.
	 * @return the total number of bytes read into the buffer, or -1 if the file
	 *         is already at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int read(byte b[], int offset, int length) throws IOException {
		return core_file.read(b, offset, length);
	}

	/**
	 * Returns the number of bytes that can be read from this file.
	 * 
	 * @return the number of bytes that can be read from this input stream.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int available() throws IOException {
		return core_file.available();
	}

	/**
	 * Skips over the specified number of bytes in the file. The actual number
	 * of bytes skipped is returned. If <code>n</code> is negative, no bytes
	 * are skipped.
	 * 
	 * @param n
	 *            the number of bytes to be skipped.
	 * @return the actual number of bytes skipped.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public long skip(long n) throws IOException {
		return core_file.skip(n);
	}

	/**
	 * Closes this file and releases any system resources associated with the
	 * file.
	 * 
	 * <p>
	 * This method does nothing and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
		core_file.close();
	}

} // class FileInputStream