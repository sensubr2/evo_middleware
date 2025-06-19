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
 *  Task/Module Name    :  java.io.FileOutputStream object implementation
 *  File Name           :  FileOutputStream.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   WILSONJ  $$Date:   Apr 22 2002 11:09:32  $
 *
 ******************************************************************************/

package java.io;

import java.lang.String;
import java.io.File;

/**
 * A subclass of Output Stream that provides methods to write data to a file.
 */
public class FileOutputStream extends OutputStream {

	/**
	 * Creates a file output stream to write to the file represented by the
	 * specified <code>File</code> object.
	 * 
	 * @param file
	 *            the file to be opened for writing.
	 * @throws IOException
	 *             Throw exception always
	 */
	public FileOutputStream(File file) throws IOException {
		throw new IOException();
	}

	/**
	 * Creates a file output stream to write to the file represented by the
	 * specified <code>File</code> object.
	 * 
	 * @param file
	 *            the file to be opened for writing.
	 * @param append
	 *            whether the bytes will be written to the end of the file or at
	 *            the beginning
	 * @throws IOException
	 *             Throw exception always.
	 */
	public FileOutputStream(File file, boolean append) throws IOException {
		throw new IOException();
	}

	/**
	 * Constructs an output file stream to write to the specified file
	 * descriptor, which represents an existing connection to an actual file in
	 * the file system.
	 * 
	 * @param fdObj
	 *            the file descriptor to be opened for writing
	 */
	public FileOutputStream(FileDescriptor fdObj) {
	}

	/**
	 * Creates an output file stream to write to the file with the specified
	 * name.
	 * 
	 * @param name
	 *            the filename
	 * @throws FileNotFoundException
	 *             Throws exception always.
	 */
	public FileOutputStream(String name) throws FileNotFoundException {
		throw new FileNotFoundException();
	}

	/**
	 * Creates an output file stream to write to the file with the specified
	 * name.
	 * 
	 * @param name
	 *            the file to be opened for writing.
	 * @param append
	 *            flag to control whether to start writing at the end of the
	 *            file or at the beginning.
	 * @throws FileNotFoundException
	 *             Throws exception always.
	 */
	public FileOutputStream(String name, boolean append)
			throws FileNotFoundException {
		throw new FileNotFoundException();
	}

	/**
	 * Cleans up the connection to the file, and ensures that the
	 * <code>close</code> method of this file output stream is called when
	 * there are no more references to this stream.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	protected void finalize() throws IOException {
	}

	/**
	 * Returns the file descriptor associated with this stream.
	 * 
	 * @throws IOException
	 *             Throws exception always.
	 */
	final public FileDescriptor getFD() throws IOException {
		throw new IOException();
	}

	/**
	 * Writes to this output stream.
	 * 
	 * @param b
	 *            int specifying a character to be written.
	 * @throws IOException
	 *             Throws exception always.
	 */
	public void write(int b) throws IOException {
		throw new IOException();
	}

	/**
	 * Writes to this output stream.
	 * 
	 * @param b
	 *            Array of characters to be written.
	 * @throws IOException
	 *             Throws exception always.
	 */
	public void write(byte b[]) throws IOException {
		throw new IOException();
	}

	/**
	 * Writes to this output stream.
	 * 
	 * @param b
	 *            Array of characters to be written.
	 * @param off
	 *            Offset from which to start writing characters
	 * @param len
	 *            Number of characters to write
	 * @throws IOException
	 *             Throws exception always.
	 */
	public void write(byte b[], int off, int len) throws IOException {
		throw new IOException();
	}

	public void close() {
	}

}
