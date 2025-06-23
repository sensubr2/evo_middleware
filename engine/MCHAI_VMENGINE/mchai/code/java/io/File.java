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
*  Task/Module Name    :  java.io.File object implementation
*  File Name           :  File.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   WilsonJ  $$Date:   Jul 30 2002 10:00:52  $
*
******************************************************************************/
package java.io;

import java.net.URL;

/**
 * An abstract representation of file and directory pathnames.
 */
public class File {

	private String protocol; // "file:"
	private String path; // "/foo/"
	private String name; // "bar.txt"
	private String basePath = null;

	/**
	 * The system-dependent path-separator character, represented as a string
	 * for convenience.
	 */
	public final static String separator = "/";
	/**
	 * The system-dependent path-separator character.
	 */
	public final static char separatorChar = '/';
	/**
	 * The system-dependent default name-separator character, represented as a
	 * string for convenience.
	 */
	public final static String pathSeparator = ":";
	/**
	 * The system-dependent default name-separator character.
	 */
	public final static char pathSeparatorChar = ':';

	private static native int natGetCoreFileSemaphore();

	private static native void natSetCoreFileSemaphore(int value);

	private static native com.nds.core.CoreFile natGetCoreFileObject();

	private com.nds.core.CoreFile core_file;

	/**
	 * Constructs a new <code>File</code> instance from a parent abstract
	 * pathname and a child pathname string.
	 *
	 * @param parent
	 *            The parent abstract pathname
	 * @param child
	 *            The child pathname string
	 */
	public File(File parent, String child) {
		// check that we have been called from the CoreFile class.
		if (natGetCoreFileSemaphore() == 1) {
			natSetCoreFileSemaphore(0);
			// the CoreFile object is set in native code by
			// CoreFile.getFileInputStream()
			// calling natGetCoreFileObject will clear the native copy of this
			// object
			core_file = natGetCoreFileObject();
			protocol = core_file.getProtocol();
			path = core_file.getPath();
			name = core_file.getName();
		} else {
			// The only way to open a file is using the com.nds.core.CoreFile
			// object
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * Constructs a new <code>File</code> instance by converting the given
	 * pathname string into an abstract pathname.
	 *
	 * @param parent
	 *            The parent pathname string
	 * @param child
	 *            The child pathname string
	 */
	public File(String parent, String child) {
		// check that we have been called from the CoreFile class.
		if (natGetCoreFileSemaphore() == 1) {
			natSetCoreFileSemaphore(0);
			// the CoreFile object is set in native code by
			// CoreFile.getFileInputStream()
			// calling natGetCoreFileObject will clear the native copy of this
			// object
			core_file = natGetCoreFileObject();
			protocol = core_file.getProtocol();
			path = core_file.getPath();
			name = core_file.getName();
		} else {
			// The only way to open a file is using the com.nds.core.CoreFile
			// object
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * Constructs a new <code>File</code> instance from a parent pathname
	 * string and a child pathname string.
	 *
	 * @param pathname
	 *            The parent pathname string
	 * @throws UnsupportedOperationException
	 *             If the method is not called from <code>CoreFile.</code>
	 */
	public File(String pathname) {
		// check that we have been called from the CoreFile class.
		if (natGetCoreFileSemaphore() == 1) {
			natSetCoreFileSemaphore(0);
			// the CoreFile object is set in native code by
			// CoreFile.getFileInputStream()
			// calling natGetCoreFileObject will clear the native copy of this
			// object
			core_file = natGetCoreFileObject();
			protocol = core_file.getProtocol();
			path = core_file.getPath();
			name = core_file.getName();
		} else {
			// The only way to open a file is using the com.nds.core.CoreFile
			// object
			throw new UnsupportedOperationException();
		}
	}

	/**
	 * Tests whether the application can read the file denoted by this abstract
	 * pathname.
	 *
	 * @return <code>true</code> if file can be read; <code>false</code> otherwise.
	 */
	public boolean canRead() {
		// all OFS files are readable
		return true;
	}

	/**
	 * Tests whether the application can modify the file denoted by this
	 * abstract pathname.
	 *
	 * @return <code>true</code> if file can be written; <code>false</code> otherwise.
	 */
	public boolean canWrite() {
		// no OFS files are writable (currently)
		return false;
	}

	/**
	 * Compares two abstract pathnames lexicographically. The ordering defined
	 * by this method depends upon the underlying system.
	 *
	 * @param pathname
	 *            The abstract pathname to be compared to this abstract pathname
	 * @return Zero if the argument is equal to this abstract pathname, a value
	 *         less than zero if this abstract pathname is lexicographically
	 *         less than the argument, or a value greater than zero if this
	 *         abstract pathname is lexicographically greater than the argument
	 */
	public int compareTo(File pathname) {
		return name.compareTo(pathname.getName());
	}

	/**
	 * Compares this abstract pathname to another object. If the other object is
	 * an abstract pathname, then this function behaves like compareTo(File).
	 * Otherwise, it throws a ClassCastException, since abstract pathnames can
	 * only be compared to abstract pathnames.
	 *
	 * @param o
	 *            The <code>Object</code> to be compared to this abstract
	 *            pathname
	 * @return If the argument is an abstract pathname, returns zero if the
	 *         argument is equal to this abstract pathname, a value less than
	 *         zero if this abstract pathname is lexicographically less than the
	 *         argument, or a value greater than zero if this abstract pathname
	 *         is lexicographically greater than the argument
	 * @throws ClassCastException
	 *             if the argument is not an abstract pathname
	 */
	public int compareTo(Object o) {
		File f;
		int ret;
		if (o instanceof java.io.File) {
			f = (File) o;
			ret = name.compareTo(f.getName());
		} else {
			throw new ClassCastException();
		}
		return ret;
	}

	/**
	 * This functionality is not supported.
	 *
	 * @return always returns <code>false</code>.
	 * @throws IOException
	 *             If an I/O error occurs, which is possible because the
	 *             construction of the canonical pathname may require filesystem
	 *             queries
	 */
	public boolean createNewFile() throws IOException {
		// OFS does not support file creation/writing (currently)
		return false;
	}

	// returns 0 on success
	private static native int nativeDelete(String name);

	/**
	 * Deletes the file or directory denoted by this abstract pathname. If this
	 * pathname denotes a directory, then the directory must be empty in order
	 * to be deleted.
	 *
	 * @return <code>true</code> if and only if the file or directory is
	 *         successfully deleted; <code>false</code> otherwise
	 */
	public boolean delete() {
		int nat_ret;
		nat_ret = nativeDelete(this.getName());
		return (nat_ret == 0);
	}

	/**
	 * Tests this abstract pathname for equality with the given object. Returns
	 * true if and only if the argument is not null and is an abstract pathname
	 * that denotes the same file or directory as this abstract pathname.
	 * Whether or not two abstract pathnames are equal depends upon the
	 * underlying system.
	 *
	 * @param that
	 *            The object to be compared with this abstract pathname
	 * @return <code>true</code> if and only if the objects are the same;
	 *         <code>false</code> otherwise
	 * @throws ClassCastException
	 *             if the argument is not an abstract pathname
	 */
	public boolean equals(Object that) {
		File f;
		boolean ret = false;
		if (that instanceof java.io.File) {
			f = (File) that;
			if (name.compareTo(f.getName()) == 0) {
				ret = true;
			}
		} else {
			throw new ClassCastException();
		}
		return ret;
	}

	/**
	 * Tests whether the file or directory denoted by this abstract pathname
	 * exists.
	 *
	 * @return <code>true</code> if and only if the file or directory denoted
	 *         by this abstract pathname exists; <code>false</code> otherwise
	 */
	public boolean exists() {
		// if the core_file private object is not null then the
		// file must have been loaded
		return (core_file != null);
	}

	/**
	 * Returns the absolute form of this abstract pathname.
	 *
	 * @return The absolute abstract pathname denoting the same file or
	 *         directory as this abstract pathname.
	 */
	public File getAbsoluteFile() {
		return new File(this.getAbsolutePath());
	}

	/**
	 * Returns the absolute pathname string of this abstract pathname.
	 *
	 * @return The absolute pathname string denoting the same file or directory
	 *         as this abstract pathname
	 *
	 */
	public String getAbsolutePath() {
		return protocol + path + name;
	}

	/**
	 * Returns the canonical pathname string of this abstract pathname.
	 * <p>
	 * A canonical pathname is both absolute and unique. The precise definition
	 * of canonical form is system-dependent. This method first converts this
	 * pathname to absolute form if necessary, as if by invoking the
	 *  <code>getAbsolutePath()</code> method, and then maps it to its unique form in a
	 * system-dependent way.
	 *
	 * @return The canonical pathname string denoting the same file or directory
	 *         as this abstract pathname
	 * @throws IOException
	 *             If an I/O error occurs, which is possible because the
	 *             construction of the canonical pathname may require filesystem
	 *             queries
	 */
	public String getCanonicalPath() throws IOException {
		return this.getAbsolutePath();
	}

	/**
	 * Returns the canonical form of this abstract pathname.
	 *
	 * @return The canonical pathname string denoting the same file or directory
	 *         as this abstract pathname
	 * @throws IOException
	 *             If an I/O error occurs, which is possible because the
	 *             construction of the canonical pathname may require filesystem
	 *             queries
	 */
	public File getCanonicalFile() throws IOException {
		return new File(this.getCanonicalPath());
	}

	/**
	 * Returns the name of the file or directory denoted by this abstract
	 * pathname. This is just the last name in the pathname's name sequence. If
	 * the pathname's name sequence is empty, then the empty string is returned.
	 *
	 * @return The name of the file or directory denoted by this abstract
	 *         pathname, or the empty string if this pathname's name sequence is
	 *         empty
	 */
	public String getName() {
		return name;
	}

	/**
	 * Converts this abstract pathname into a pathname string.
	 *
	 * @return The string form of this abstract pathname
	 */
	public String getPath() {
		return path;
	}

	/**
	 * Computes a hash code for this abstract pathname. Because equality of
	 * abstract pathnames is inherently system-dependent, so is the computation
	 * of their hash codes.
	 *
	 * @return A hash code for this abstract pathname
	 */
	public int hashCode() {
		return this.getName().hashCode();
	}

	/**
	 * Tests whether this abstract pathname is absolute.
	 *
	 * @return <code>true</code> if the path name is absolute; <code>false</code> otherwise.
	 */
	public boolean isAbsolute() {
		return true;
	}

	/**
	 * If this abstract pathname is already absolute, then the pathname string
	 * is simply returned as if by the <code>getPath()</code> method.
	 *
	 * @return <code>true</code> if the path name is a directory; <code>false</code> otherwise.
	 */
	public boolean isDirectory() {
		return false;
	}

	/**
	 * Tests whether the file denoted by this abstract pathname is a normal
	 * file.
	 *
	 * @return <code>true</code> if the pathname is a file; false otherwise.
	 */
	public boolean isFile() {
		// OFS things are always files....
		return true;
	}

	/**
	 * Tests whether the file named by this abstract pathname is a hidden file.
	 *
	 * @return <code>true</code> if the file is hidden; false otherwise.
	 */
	public boolean isHidden() {
		// OFS things are never hidden
		return false;
	}

	/**
	 * Returns the length of the file denoted by this abstract pathname. The
	 * return value is unspecified if this pathname denotes a directory.
	 *
	 * @returns The length, in bytes, of the file denoted by this abstract
	 *          pathname; unspecified if the pathname denotes a directory.
	 */
	public long length() {
		return core_file.length();
	}

	/**
	 * Returns the pathname string of this abstract pathname. This is just the
	 * string returned by the <code>getPath()</code> method.
	 *
	 * @return The string form of this abstract pathname
	 */
	public String toString() {
		return this.getPath();
	}

}
