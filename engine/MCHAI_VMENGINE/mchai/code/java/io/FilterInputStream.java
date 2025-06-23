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
*  Task/Module Name    :  java.io.FilterInputStream object implementation
*  File Name           :  FilterInputStream.java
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
 * A FilterInputStream contains some other input stream, which it uses as its
 * basic source of data, possibly transforming the data along the way or
 * providing additional functionality.
 */
public class FilterInputStream extends InputStream {

	protected InputStream in;

	/**
	 * Creates a <code>FilterInputStream</code>
	 * 
	 * @param in
	 *            the underlying input stream
	 */
	protected FilterInputStream(InputStream in) {
	}

	public int available() throws IOException {
		return 0;
	}

	public void close() throws IOException {
	}

	public synchronized void mark(int readlimit) {
	}

	public boolean markSupported() {
		return false;
	}

	public int read() throws IOException {
		return 0;
	}

	public int read(byte b[]) throws IOException {
		return 0;
	}

	public int read(byte b[], int off, int len) throws IOException {
		return 0;
	}

	public synchronized void reset() throws IOException {
	}

	public long skip(long n) throws IOException {
		return 0;
	}
}
