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
 *  Task/Module Name    :  java.io.FilterOutputStream object implementation
 *  File Name           :  FilterOutputStream.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   WILSONJ  $$Date:   Apr 05 2002 09:58:54  $
 *
 ******************************************************************************/

package java.io;

/**
 * 
 * Superclass of all classes that filter output streams.
 * 
 */

public class FilterOutputStream extends OutputStream {

	protected OutputStream out;

	/**
	 * Constructs an output stream filter built on top of the specified
	 * underlying output stream.
	 * 
	 * @param out
	 *            the underlying output stream.
	 */
	public FilterOutputStream(OutputStream out) {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void flush() throws IOException {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @param b
	 *            Array of characters to be written
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(byte b[]) throws IOException {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(byte b[], int off, int len) throws IOException {
	}

	/**
	 * This function is not supported and should be overridden by subclasses.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void write(int b) throws IOException {
	}
}
