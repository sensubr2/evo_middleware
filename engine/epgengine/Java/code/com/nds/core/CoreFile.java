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
 *  Task/Module Name    :  com.nds.core.CoreFile object implementation
 *  File Name           :  CoreFile.java
 *  Author              :  James Wilson
 *  Originated          :  James Wilson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.18  $$Author:   waglet  $$Date:   Sep 15 2005 16:39:14  $
 *
 ******************************************************************************/

package com.nds.core;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.net.MalformedURLException;
import java.net.URL;

/**
 * An extension to java.io.File that allows applications to cope with the
 * asynchronous nature of broadcast file systems, such as DSMCC. CoreFile can
 * also be used to read web-pages from return-path web-servers using HTTP URLs
 * as the pathname of the file (see {@link java.net.URL}).
 *
 * <P>
 * Applications cannot directly create instances of java.io.File or
 * java.io.FileInputStream. Instead they must create an instance of this class
 * and request that a file is opened. The application must also provide a
 * listener that will be notified by the system with the status of the file acquisition.
 * The application should check for the FILE_ACQUIRED status before performing any operation on the file.
 * Any open() call should be matched with a close() call, even if the file has not been acquired.
 *
 * <h3>File Update Notifications</h3>
 * <P>
 * The application can also mark interest in file update notifications, any open
 * file whose contents appear to change will receive a
 * <code>FileListener.FILE_UPDATED</code> event via it's registered file
 * listener.
 * <p>
 * N.B. Only successfully <code>open()</code>'ed files can receive update
 * notifications, <code>close()</code>'ing a file will unregister interest in
 * updates.
 * <p>
 * Receiving an update notification, does not mean the new data has been loaded.
 * The correct response is to <code>close()</code> the file object and
 * <code>open()</code> it again.
 */

public class CoreFile {
	private URL url = null;

	private PrivateFileListener pfl;

	/* fileTag will indicate the OFS object TAG */
	private int fileTag = 0;

	/* file priority */
	private int filePriority = -1;

	private int numOfRedirection = 0;

	// set to true once the file has been acquired by the private listener
	private boolean loaded = false;

	private boolean alreadyOpened = false;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_NO_ERROR}
	 * 
	 *             No error code
	 */
	public static final int ERR_CODE_NO_ERROR = 0;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_UNKNOWN}
	 * 
	 *             Unknown error code
	 */
	public static final int ERR_CODE_UNKNOWN = 1;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_HTTP_BAD_REQUEST}
	 * 
	 *             HTTP status code 400: Bad Request. The request could not be
	 *             understood by the server due to malformed syntax.
	 */
	public static final int ERR_CODE_HTTP_BAD_REQUEST = 2;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_HTTP_ACCESS_FORBIDDEN}
	 * 
	 *             HTTP status code 403: Forbidden. The server understood the
	 *             request, but is refusing to fulfill it.
	 */
	public static final int ERR_CODE_HTTP_ACCESS_FORBIDDEN = 3;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_HTTP_CONTENT_NOT_FOUND}
	 * 
	 *             HTTP status code 404: Not Found. The server has not found
	 *             anything matching the Request-URI.
	 */
	public static final int ERR_CODE_HTTP_CONTENT_NOT_FOUND = 4;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_HTTP_CONTENT_GONE}
	 * 
	 *             HTTP status code 410: Gone. The requested resource is no
	 *             longer available at the server and no forwarding address is
	 *             known.
	 */
	public static final int ERR_CODE_HTTP_CONTENT_GONE = 5;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_HTTP_SERVER_ERROR}
	 * 
	 *             HTTP status code 5XX: Server Error. The server is unable to
	 *             perform the request.
	 */
	public static final int ERR_CODE_HTTP_SERVER_ERROR = 6;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_FILE_DATA_INVALID}
	 * 
	 *             Requested file data is not valid with respect to hashfile.
	 * 
	 */
	public static final int ERR_FILE_DATA_INVALID = 7;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_CODE_HTTP_ACK_NO_REPLY}
	 * 
	 *             HTTP status code 204: ACK_NO_REPLY no content is returned
	 *             from the server.
	 */
	public static final int ERR_CODE_HTTP_ACK_NO_REPLY = 8;

	/**
	 * @deprecated Use {@link CoreFileErrorInfo#ERR_FFS_FILE_ERROR}
	 * 
	 *             Error in accessing file from FFS.
	 * 
	 */
	public static final int ERR_FFS_FILE_ERROR = 9;
	/**
	 * For flash source
	 */
	public static final byte SOURCE_TYPE_FILE = 0;

	/**
	 * For HTTP source
	 */
	public static final byte SOURCE_TYPE_HTTP = 1;

	/**
	 * For DSMCC source
	 */
	public static final byte SOURCE_TYPE_DSMCC = 2;

	/**
	 * For USBFS source
	 */
	public static final byte SOURCE_TYPE_USBFS = 3;

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Constant that need to be used by application to set the core file
	 * priority as normal.
	 */
	public static final int CORE_FILE_PRIORITY_NORMAL = 0x00;

	/**
	 * Constant need to be used by application to set the core file priority as
	 * high. If application open any file with high priority the file will not
	 * be deleted during auto clean up based on least recently used.
	 */
	public static final int CORE_FILE_PRIORITY_HIGH = 0x0F;
	/**
	 * Constant to indicate the maximum number of retries allowed.
	 *
	 * <p>
	 * <strong>NOTE:</strong> If application passes the number of retries more
	 * than this value, then this value will be set with the HTTP client.
	 * </p>
	 */
	public static final int CORE_FILE_MAX_NUMBER_OF_RETRIES = 5;
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    private static final String LEGACY_FFS_SCHEMA   = "file:/STB_FFS/";
    private static final String FFS_SCHEMA          = "ffs://";

	private native void natCoreFileFinalizer(CoreFile app_file);
	private class PrivateFileListener {
		private FileListener app_listener;
		private CoreFile app_file;
		private int app_flags;
		private boolean listenerRegistered = false;

		/*
		 * Called "magically" by native code. This method must be the first
		 * method defined in this class
		 */
		private void FileAction(int tag, int change_flags) {
			if ((change_flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
				loaded = true;
			}

			// call the event listener with the key event object
			app_listener.fileStateChanged(app_file, change_flags);
		}

		PrivateFileListener(CoreFile f, FileListener listener, int flags) {
			// prevent the FileAction() method from being pruned
			if (this == null) {
				FileAction(0, 0);
			}
			app_listener = listener;
			app_file = f;
			app_flags = flags;
		}

		protected void install() {
			/* Add listener only once for this object. */
			if (listenerRegistered)
				return;
			listenerRegistered = true;
			natAddListener(this, app_flags);
			com.nds.lang.Persistent.setPersistent(pfl);

		}

		protected void uninstall() {
			com.nds.lang.Persistent.clearPersistent(this);
			listenerRegistered = false;
		}

		protected void finalize() {
			natCoreFileFinalizer(app_file);
		}
	}

	private boolean isFfsUrl(URL url) {
		boolean ret_val = false;
		if (url != null) {
			if (url.toString().length() > FFS_SCHEMA.length()) {
				String URLString = url.toString().substring(0,
						FFS_SCHEMA.length());
				if (URLString.equals(FFS_SCHEMA)) {
					ret_val = true;
				} else if (url.toString().length() > LEGACY_FFS_SCHEMA.length()) {
					URLString = url.toString().substring(0,
							LEGACY_FFS_SCHEMA.length());
					if (URLString.equals(LEGACY_FFS_SCHEMA)) {
						ret_val = true;
					}
				}
			}
		}
		return ret_val;
	}

	private native void natAddListener(PrivateFileListener listener, int flags);

	/**
	 * Create a new instance of a CoreFile. Following an open request, the
	 * specified listener is notified with the outcome (acquired or not
	 * acquired). If update notification has also been requested the listener
	 * will also be notified on file updates.
	 * 
	 * @param parent
	 *            The parent abstract path name of the file to open In case of
	 *            ffs files, parent must include "file:/STB_FFS" before the
	 *            directory path.
	 * @param child
	 *            The file name of the file to open
	 * @param listener
	 *            The file listener
	 * @param listenerFlags
	 *            A bit field of the status changes to listen for. The values
	 *            are defined in FileListener and should be bit-wise OR'd
	 *            together.
	 * @see FileListener#FILE_ACQUIRED
	 * @see FileListener#FILE_NOT_ACQUIRED
	 * @see FileListener#FILE_UPDATED
	 * @throws NullPointerException
	 *             If parent, child or listener is null
	 */
	public CoreFile(File parent, String child, FileListener listener,
			int listenerFlags) {
		this(parent.getPath(), child, listener, listenerFlags);
	}

	/**
	 * Create a new instance of a CoreFile. Following an open request, the
	 * specified listener is notified with the outcome (acquired or not
	 * acquired). If update notification has also been requested the listener
	 * will also be notified on file updates.
	 * 
	 * @param parent
	 *            The parent path-name (or {@link java.net.URL}) of the file to
	 *            open. In case of ffs files, parent must include
	 *            "file:/STB_FFS" before the directory path.
	 * @param child
	 *            The file name of the file to open
	 * @param listener
	 *            The file listener
	 * @param listenerFlags
	 *            A bit field of the status changes to listen for. The values
	 *            are defined in FileListener and should be bit-wise OR'd
	 *            together. FileListener.FILE_UPDATED is not supported for ffs
	 *            files.
	 * @see FileListener#FILE_ACQUIRED
	 * @see FileListener#FILE_NOT_ACQUIRED
	 * @see FileListener#FILE_UPDATED
	 * @throws NullPointerException
	 *             If child or listener is null
	 * @throws IllegalArgumentException
	 *             FileListener.FILE_UPDATED is used for FFS files.
	 */
	public CoreFile(String parent, String child, FileListener listener,
			int listenerFlags) {
		URL base = null;

		if (parent == null) {
			base = Environment.getDocumentBase();
		} else {
			try {
				base = new URL(parent);
			} catch (MalformedURLException e) {
				base = null;
			}
		}

		if (base != null) {
			try {
				url = new URL(base, child);
			} catch (MalformedURLException e) {
				url = null;
			}
		} else {
			url = null;
		}

		if ((isFfsUrl(url))
				&& ((listenerFlags & FileListener.FILE_UPDATED) == FileListener.FILE_UPDATED)) {
			throw new IllegalArgumentException(
					"FileListener.FILE_UPDATED flag not supported for FFS files");
		}

		if ((child != null) && (listener != null)) {
			pfl = new PrivateFileListener(this, listener, listenerFlags);
		} else {
			throw new NullPointerException();
		}
	}

	/**
	 * Create a new instance of a CoreFile. Following an open request, the
	 * specified listener is notified with the outcome (acquired or not
	 * acquired). If update notification has also been requested the listener
	 * will also be notified on file updates.In case of ffs files, full path
	 * should be passed as a pathname - Ex - "file:/STB_FFS/1.2.3.txt" Schema
	 * for ffs file is "file:/STB_FFS"
	 * 
	 * @param pathname
	 *            The complete path-name (or {@link java.net.URL}) of the file
	 *            to open
	 * @param listener
	 *            The file listener
	 * @param listenerFlags
	 *            A bit field of the status changes to listen for. The values
	 *            are defined in FileListener and should be bit-wise OR'd
	 *            together.
	 * @see FileListener#FILE_ACQUIRED
	 * @see FileListener#FILE_NOT_ACQUIRED
	 * @see FileListener#FILE_UPDATED
	 * @throws NullPointerException
	 *             If pathname or listener is null
	 */
	public CoreFile(String pathname, FileListener listener, int listenerFlags) {
		this((String) null, pathname, listener, listenerFlags);
	}

	// natOpen returns 0 on success
	private native int natOpen(String name);

	private native int natOpenWithData(String name, byte[] data, int offset,
			int length);

	private native int natOpenWithData(String name, byte[] header, byte[] data,
			int offset, int length);

	private native int natSetHTTPHeaderField(byte[] headerFieldName,
			byte[] headerFieldValue);

	/**
	 * Request that an attempt is made to open this file.
	 *
	 * <br>
	 * <b>WARNING:</b> Every open() call <b>MUST</b> be matched with a
	 * corresponding {@link #close()} call to free resources.
	 *
	 * @throws IOException
	 *             if the open call could not complete
	 */
	public void open() throws IOException {
		if (url == null) {
			throw new IOException();
		} else {
			pfl.install();

			if (alreadyOpened == false) {
				alreadyOpened = true;
				if (natOpen(url.toExternalForm()) != 0) {
					throw new IOException();
				}
			} else {
				throw new IOException();
			}
		}
	}

	/**
	 * Set the Header Field Name & Value in the HTTP Header request. This method is available
	 * for Fusion and Evolution(Greater than or equal to CORE_40).
	 * 
	 * @see Environment.CORE_31
	 * @see Environment.CORE_40
	 * @param headerFieldName
	 *            HeaderField name (ex: Content-Type, Host ..)
	 * @param headerFieldValue
	 *            HeaderField Value corresponding to the HeaderField Name (ex:
	 *            application/x-www-form-urlencoded ..)
	 * @throws IOException
	 *             if the call could not be completed.
	 * @throws UnsupportedOperationException
	 *             if api is tried with ffs files.
	 */
	public void setHTTPHeaderField(String headerFieldName,
			String headerFieldValue) throws IOException {
		if (url == null) {
			throw new IOException();
		} else {
			if (isFfsUrl(url)) {
				throw new UnsupportedOperationException(
						"Method not available for FFS files");
			}
			pfl.install();
			if (alreadyOpened == false) {
				if (natSetHTTPHeaderField(headerFieldName.getBytes(),
						headerFieldValue.getBytes()) != 0) {
					throw new IOException();
				}
			} else {
				throw new IOException();
			}
		}
	}

	/**
	 * Request that an attempt is made to open this file with posted data. This method is available
	 * for Fusion and Evolution(Greater than or equal to CORE_40).
	 * This api is not supported for FFS files.
	 *
	 * @see Environment.CORE_31
	 * @see Environment.CORE_40
	 * @param header
	 *            Complete Header information for a POST operation.
	 * @param data
	 *            Data buffer for POST.
	 * @param offset
	 *            Offset to 1st byte of data to send.
	 * @param length
	 *            Number of bytes to POST.
	 * @throws IOException
	 *             if the open call could not complete
	 * @throws UnsupportedOperationException
	 *             if api is tried with ffs files.
	 */
	public void openWithData(String header, byte[] data, int offset, int length)
			throws IOException {
		if (url == null) {
			throw new IOException();
		} else {
			if (isFfsUrl(url)) {
				throw new UnsupportedOperationException(
						"Method not available for FFS files");
			}
			pfl.install();

			if (alreadyOpened == false) {
				alreadyOpened = true;

				if (natOpenWithData(url.toExternalForm(), header.getBytes(),
						data, offset, length) != 0) {
					throw new IOException();
				}
			} else {
				throw new IOException();
			}
		}
	}

	/**
	 * Request that an attempt is made to open this file with posted data. This
	 * api is not supported for FFS files.
	 * 
	 * @param data
	 *            Data buffer for POST.
	 * @param offset
	 *            Offset to 1st byte of data to send.
	 * @param length
	 *            Number of bytes to POST.
	 * @throws IOException
	 *             if the open call could not complete
	 * @throws UnsupportedOperationException
	 *             if api is tried with ffs files.
	 */
	public void openWithData(byte[] data, int offset, int length)
			throws IOException {
		if (url == null) {
			throw new IOException();
		} else {
			if (isFfsUrl(url)) {
				throw new UnsupportedOperationException(
						"Method not available for FFS files");
			}
			pfl.install();

			if (alreadyOpened == false) {
				alreadyOpened = true;
				if (natOpenWithData(url.toExternalForm(), data, offset, length) != 0) {
					throw new IOException();
				}
			} else {
				throw new IOException();
			}
		}
	}

	// natPreload returns 0 on success
	private static native int natPreload(String name);

	/**
	 * Request that an attempt is made to preload this file into cache. This api
	 * is not supported for FFS files.
	 * 
	 * @throws IOException
	 *             if the preload call could not complete
	 * @throws UnsupportedOperationException
	 *             if api is tried with ffs files.
	 */
	public void preload() throws IOException {
		if (url == null) {
			throw new IOException();
		} else {
			if (isFfsUrl(url)) {
				throw new UnsupportedOperationException(
						"Method not available for FFS files");
			}
			pfl.install();
			if (natPreload(url.toExternalForm()) != 0) {
				throw new IOException();
			}
		}
	}

	private static native void natSetCoreFileSemaphore(int value);

	private native void natSetCoreFileObject();

	/**
	 * Once this file has been acquired a java.io.File object may be obtained.
	 * This method should be called from a file listener when the
	 * <code>FileListener.FILE_ACQUIRED</code> bit of the <code>flags</code>
	 * parameter of the <code>fileStateChanged</code> in the applications file
	 * listener is set (i.e. the file has been successfully acquired).
	 * 
	 * @throws FileNotAcquiredException
	 *             if the file has not yet been acquired
	 */
	public File getFile() throws FileNotAcquiredException {
		if (loaded) {
			// set flag to indicate that java.io.File constructor is being
			// called from the
			// CoreFile class. these methods must be native to hide this
			// implementation
			// detail from apps. Flag is reset by java.io.File constructor
			natSetCoreFileSemaphore(1);
			// inform the native code what this CoreFile object is. This value
			// is
			// picked up in the File constructor.
			natSetCoreFileObject();
			return new File(url.toExternalForm());
		} else {
			// file not loaded
			throw new FileNotAcquiredException();
		}
	}

	/**
	 * Once this file has been acquired a java.io.FileInputStream object may be
	 * obtained. This method should be called from a file listener when the
	 * <code>FileListener.FILE_ACQUIRED</code> bit of the <code>flags</code>
	 * parameter of the <code>fileStateChanged</code> in the applications file
	 * listener is set (i.e. the file has been successfully acquired).
	 * 
	 * @throws FileNotAcquiredException
	 *             if the file has not yet been acquired
	 */
	public FileInputStream getFileInputStream() throws FileNotAcquiredException {
		if (loaded) {
			try {
				// set flag to indicate that java.io.FileInputStream constructor
				// is being
				// called from the CoreFile class. these methods must be native
				// to hide
				// this implementation detail from apps.
				// Flag is reset by java.io.FileInputStream constructor
				natSetCoreFileSemaphore(1);
				// inform the native code what this CoreFile object is. This
				// value is
				// picked up in the FileInputStream constructor.
				natSetCoreFileObject();
				// create the FileInputStream object
				return new FileInputStream(url.toExternalForm());
			} catch (FileNotFoundException e) {
				throw new FileNotAcquiredException();
			}
		} else {
			// file not loaded
			throw new FileNotAcquiredException();
		}
	}

	/* return -1 when EOF reached, -2 on I/O error */
	private native int natRead(byte b[], int off, int len);

	/**
	 * Reads up to <code>length</code> bytes of data from the file into a
	 * buffer. The maximum number of bytes to read is specified by
	 * <code>length</code>. The bytes read are stored into <code>b</code>,
	 * starting at <code>b[offset]</code>.
	 * 
	 * <p>
	 * If <code>offset</code> is negative, or <code>length</code> is negative,
	 * or <code>offset+length</code> is greater than <code>b.length</code> then
	 * an IndexOutOfBoundsException is thrown.
	 * 
	 * <P>
	 * If no byte is available because the input stream is already at EOF then
	 * -1 is returned.
	 * 
	 * <p>
	 * If the read fails for any reason other than stream at EOF, then an
	 * IOException is thrown.
	 * 
	 * @param b
	 *            the buffer into which the data is read.
	 * @param offset
	 *            the start offset in array b at which the data is stored.
	 * @param length
	 *            the maximum number of bytes to read.
	 * @return the total number of bytes read into the buffer, or -1 if the
	 *         stream is already at EOF.
	 * @throws IOException
	 *             if an I/O error occurs.
	 * @see java.io.InputStream#read()
	 */
	public int read(byte b[], int offset, int length) throws IOException {
		int ret_value = -1; /* default to EOF */
		int i;
		if (offset + length > b.length) {
			throw new IndexOutOfBoundsException();
		} else if ((offset < 0) || (length < 0)) {
			throw new IndexOutOfBoundsException();
		} else {
			i = natRead(b, offset, length);
			if (i == -2) {
				throw new IOException();
			} else {
				ret_value = i;
			}
		}
		return ret_value;
	}

	private native long natLength();

	/**
	 * Obtain the length in bytes of the file
	 * 
	 * @return the file size
	 */
	public long length() {
		return natLength();
	}

	private native int natAvailable();

	/**
	 * Returns the number of bytes that can be read from this file.
	 * 
	 * @return the number of bytes that can be read from this file.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public int available() throws IOException {
		return natAvailable();
	}

	// returns -1 on error
	private native long natSkip(long n);

	/**
	 * Skips over the specified number of bytes in the file. The actual number
	 * of bytes skipped is returned. If <code>n</code> is negative, no bytes are
	 * skipped.
	 * 
	 * @param n
	 *            the number of bytes to be skipped.
	 * @return the actual number of bytes skipped.
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public long skip(long n) throws IOException {
		long ret = 0;
		if (n > 0) {
			ret = natSkip(n);
			if (ret == -1) {
				throw new IOException();
			}
		}
		return ret;
	}

	// return 0 on OK
	private native int natClose();

	/**
	 * Closes this file and releases any system resources associated with the
	 * file.
	 * 
	 * @throws IOException
	 *             if an I/O error occurs.
	 */
	public void close() throws IOException {
		final int stat = natClose();

		// Allow the next setHTTPHeaderField() or open() or openWithData()
		// request.
		alreadyOpened = false;

		// clear the persistent flag to allow this listener to be GC'd.
		pfl.uninstall();
		if (stat != 0) {
			throw new IOException();
		}
	}

	/**
	 * Obtain the protocol ( such as "file:" or "http:" ) used for this file
	 * object as a string.
	 * 
	 * @return Java string.
	 */
	public String getProtocol() {
		String rc = "";
		if (url != null) {
			rc = url.getProtocol();
		}
		return rc;
	}

	/**
	 * Obtain the file path.
	 * 
	 * @return Java string.
	 */
	public String getPath() {
		String rc = "";
		if (url != null) {
			rc = url.toExternalForm();
		}
		return rc;
	}

	/**
	 * Obtain the name component of the CoreFile URL.
	 * 
	 * @return Java string.
	 */
	public String getName() {
		String rc = getPath();
		if (url != null) {
			int i1 = rc.lastIndexOf('/');
			final int i2 = rc.lastIndexOf('\\');
			if (i2 > i1)
				i1 = i2;
			if (i1 != -1)
				rc = rc.substring(i1 + 1);
		}
		return rc;
	}

	// returns 0 in success
	private native int natReset();

	/**
	 * Reset the current file pointer to the start of the file. Any subsequent
	 * read operations will read from the start of the file.
	 * 
	 * @throws IOException
	 */
	public void reset() throws IOException {
		if (natReset() != 0) {
			throw new IOException();
		}
	}

	/**
	 * Get URL of core file.
	 * 
	 * @return URL object or <code>null</code>.
	 */
	public URL getURL() {
		return url;
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//

	/***************************************************************************
	 * Generic native interface for acquiring a particular piece of information
	 * relating to a CoreFile object.
	 * 
	 * Arguments: infoId - Information ID that identifies the information
	 * required
	 * 
	 * Returns: The requested information
	 * 
	 * The following information IDs and values are supported:
	 * 
	 * Info ID |Description |Supported Values Returned
	 * ---------------------------------------------------------------- 0 |Error
	 * Code |0 (No Error) | |1 (Unknown Error) | |2 (HTTP 400 - Bad Request) |
	 * |3 (HTTP 403 - Access Forbidden) | |4 (HTTP 404 - Content Not Found) | |5
	 * (HTTP 410 - Content Gone) | |6 (HTTP 5XX - Service Error) | |8 (HTTP 204
	 * - ACK no reply) |
	 * 
	 **************************************************************************/
	private native int natGetInfo(int infoId);

	/**
	 * @deprecated use {@link CoreFileErrorInfo#getInfo()} by getting from
	 *             {@link CoreFile#getErrorInfo()}<br>
	 * 
	 *             Get the error code that was set for this object after its
	 *             state was changed to
	 *             {@link com.nds.core.FileListener#FILE_NOT_ACQUIRED}. <br>
	 *             This error code will be reset to {@link #ERR_CODE_NO_ERROR}
	 *             after its state is changed to
	 *             {@link com.nds.core.FileListener#FILE_ACQUIRED}.
	 * 
	 * @return An extended error code constant. The following values are
	 *         supported: <br>{@link #ERR_CODE_NO_ERROR},<br> {@link #ERR_CODE_UNKNOWN},<br>
	 *         {@link #ERR_CODE_HTTP_BAD_REQUEST},<br>
	 *         {@link #ERR_CODE_HTTP_ACCESS_FORBIDDEN},<br>
	 *         {@link #ERR_CODE_HTTP_CONTENT_NOT_FOUND},<br>
	 *         {@link #ERR_CODE_HTTP_CONTENT_GONE},<br>
	 *         {@link #ERR_CODE_HTTP_SERVER_ERROR},<br>
	 *         {@link #ERR_CODE_HTTP_ACK_NO_REPLY}
	 */
	public int getErrorCode() {
		return natGetInfo(0);
	}

	private static native boolean natClearUnusedObjects(byte objSourceType);

	/**
	 * Attempts to purge unused files from requested source. As of now, this api
	 * supports only HTTP source.
	 * 
	 * @param sourceType
	 *            :SOURCE_TYPE_FILE :SOURCE_TYPE_HTTP :SOURCE_TYPE_DSMCC
	 *            :SOURCE_TYPE_USBFS
	 * 
	 * @throws STBException
	 *             with ID as ILLEGAL_ARGUMENT. If sourceType is invalid.
	 * 
	 * @return <CODE>true</CODE> if clear operation was succesfull.
	 */
	public static boolean clearUnusedFiles(byte sourceType) throws STBException {
		if (sourceType < SOURCE_TYPE_FILE || sourceType > SOURCE_TYPE_USBFS) {
			throw new STBException(STBException.ILLEGAL_ARGUMENT);
		}
		return natClearUnusedObjects(sourceType);
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/* Native call to create the object TAG */
	private native int natCreateObjectTag();

	/* Native call to set the object property */
	private native int natSetPriority(int priority);

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/* Native call to set the object property for redirection*/
	private native int natSetRedirection(int numOfRedirection);
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/* Native call to get the object of corefile property */
	private static native int natIsArchiveFile(CoreFile fileobject);

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Set the file priority info. <br>
	 * If application open any file, that file gets deleted in two cases when
	 * there are maximum number of files are opened and when there is not enough
	 * memory. If application open any file with high priority the file will not
	 * be deleted during clean up based on least recently used.
	 * 
	 * @param priority
	 *            Core file priority value.<br>
	 *            Presently priority supported are
	 *            {@link #CORE_FILE_PRIORITY_NORMAL },
	 *            {@link #CORE_FILE_PRIORITY_HIGH }
	 * @throws IllegalArgumentException
	 *             if input parameters is other the expected one.
	 * @throws IOException
	 *             If file property set failed or file object creation failed.
	 */
	public void setPriority(int priority) throws IllegalArgumentException,
			IOException {
		if ((priority != CORE_FILE_PRIORITY_NORMAL)
				&& (priority != CORE_FILE_PRIORITY_HIGH)) {
			throw new IllegalArgumentException("Invalid input parameter");
		}
		if (this.fileTag == 0) /* Create object Tag only once */
		{
			pfl.install(); /* Add the corefile object and listener with native */
			if ((this.fileTag = natCreateObjectTag()) <= 0) {
				throw new IOException("Object TAG creation failed");
			}
		}
		if (natSetPriority(priority) != 0) {
			throw new IOException("Set Priority failed");
		} else {
			this.filePriority = priority;
		}
	}

	/**
	 * Get the file priority info. <br>
	 * Application can call this method to get the Priority of file.
	 * 
	 * @return priority Core file priority value.<br>
	 *         Presently priority supported are
	 *         {@link #CORE_FILE_PRIORITY_NORMAL },
	 *         {@link #CORE_FILE_PRIORITY_HIGH }
	 */
	public int getPriority() {
		return this.filePriority;
	}

	/**
	 * Set the number of retries, in case there is a redirection.
	 * 
	 * <p>
	 * If application open any file, there is possibility that file may be moved
	 * or redirected to a new location. To handle those scenarios, application
	 * need to set the number of retries.<br>
	 * <strong>NOTE:</strong> <i>This method is valid only for corefile requests
	 * with HTTP schema.</i> <br>
	 * If <code>noOfRetries</code> is zero, then http client will not do the
	 * redirect attempt. <br>
	 * If <code>noOfRetries</code> is greater than
	 * {@link #CORE_FILE_MAX_NUMBER_OF_RETRIES}, then a maximum value of retries
	 * i.e. {@link #CORE_FILE_MAX_NUMBER_OF_RETRIES} will be set.
	 * </p>
	 * 
	 * @param noOfRetries
	 *			  Num of retries in case the object is redirected or moved to a
	 *			  new location.
	 * @throws IllegalArgumentException
	 *			   if number of retries passed is less than 0.
	 * @throws IOException
	 *			   if file redirection property set failed or file object
	 *			   creation failed.
	 */
	public void setRedirectionRetries(int noOfRetries)
			throws IllegalArgumentException, IOException {
		if (noOfRetries < 0) {
			throw new IllegalArgumentException("Invalid input parameter");
		}
		if (this.fileTag == 0) /* Create object Tag only once */
		{
			pfl.install(); /* Add the corefile object and listener with native */
			if ((this.fileTag = natCreateObjectTag()) <= 0) {
				throw new IOException("Object TAG creation failed");
			}
		}

		if (noOfRetries > CORE_FILE_MAX_NUMBER_OF_RETRIES)
			noOfRetries = CORE_FILE_MAX_NUMBER_OF_RETRIES;
		
		if (natSetRedirection(noOfRetries) != 0) {
			throw new IOException("Set Redirection Property failed");
		} else {
			this.numOfRedirection = noOfRetries;
		}
	}

	/**
	 * Get the no of retries set for this file object. <br>
	 * <strong>NOTE:</strong> <i>This method is valid only for corefile requests
	 * with HTTP schema.</i> <br>
	 * 
	 * <p>
	 * Applcation can call this method to get the number of retries set.
	 * </p>
	 * 
	 * @return noOfRetries retiries value set.
	 */
	public int getRedirectionRetries() {
		return this.numOfRedirection;
	}

	/**
	 * Get the core file Info. <br>
	 * This API can be used to get a core file information like file and MIME
	 * type etc. Invocation of this API may not be required if application knows
	 * that this file is not an archive file. If the file is of type archive
	 * file then the ArchiveFileInfo object will be returned. ArchiveFileInfo
	 * object contains additional information like list of files present in the
	 * archive etc. See documentation for ArchiveFileInfo class for more
	 * information.This api is not supported for FFS files.
	 * 
	 * @throws IOException
	 *             when object of the core file info was not successfully
	 *             retrieved.
	 * @throws UnsupportedOperationException
	 *             if api is tried with ffs files.
	 * @return {@link com.nds.core.CoreFileInfo},
	 *         {@link com.nds.core.ArchiveFileInfo}
	 */
	public CoreFileInfo getInfo() throws IOException {
		if (isFfsUrl(url)) {
			throw new UnsupportedOperationException(
					"Method not available for FFS files");
		} else {
			int isArchiveFile = -1;
			CoreFileInfo file;
			isArchiveFile = natIsArchiveFile(this);
			if (isArchiveFile < 0) {
				throw new IOException("getproperty failed");
			}
			if (isArchiveFile == CoreFileInfo.FILE_TYPE_ARCHIVE) {
				file = new ArchiveFileInfo(this.fileTag);
			} else {
				file = new CoreFileInfo(this.fileTag);
			}
			return file;
		}
	}

	/*
	 * Get the Error information associated with the CoreFile.
	 */
	native int natGetErrorInfo(CoreFileErrorInfo errInfo);

	/**
	 * Get the error information that was set for this object.
	 * 
	 * @return an object of CoreFileErrorInfo
	 */
	public CoreFileErrorInfo getErrorInfo() throws IOException {
		final CoreFileErrorInfo errInfo = new CoreFileErrorInfo();

		final int jRet = natGetErrorInfo(errInfo);
		if (jRet < 0) {
			throw new IOException();
		}
		return errInfo;
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//

	private native short natReadShort();
	private native String natReadString();
	private native int natReadInt();
	private native char natReadChar();

	/**
	 *Gets short values from a Binary file.
	 *
	 * @return short values from Binary file.
	 */

	public short readShort() {

		return natReadShort();
	}

	/**
	 *Gets string from Binary file.
	 *
	 * @return string values from Binary file. There is a limitation that max length of string that can be read is 4k-1. The string read will be returned when it encounters a zero "0" or when the 4k-1 limit is reached.
	 * @throws IOException
	 *             if an I/O error occurs
	 */


	public String readString()  throws IOException {


		return natReadString();
	}

	/**
	 *Gets int values from a Binary file.
	 *
	 * @return int values from Binary file.
	 */


	public int readInt() {
		return natReadInt();

	}

	/**
	 *Gets char values from a Binary file.
	 *
	 * @return char values from Binary file.
	 */

	public char readChar(){
		return natReadChar();
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

}
