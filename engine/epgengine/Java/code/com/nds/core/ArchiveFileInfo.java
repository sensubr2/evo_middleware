/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VM Engine
 *  Task/Module Name    :  com.nds.core.CoreFile Archive object Info implementation
 *  File Name           :  ArchiveFileInfo.java
 *  Author              :  ashishg
 *  Originated          :  ashishg
 *
 *
 ******************************************************************************/

package com.nds.core;

import java.io.IOException;

/**
 * An extension of com.nds.core.CoreFileInfo that allows applications to get
 * root directory and the members of the archive file. <br>
 * NDS Simple Archive Format is defined to package multiple files into an
 * archive file.
 *
 * @see com.nds.core.CoreFile#getInfo()
 */
public class ArchiveFileInfo extends CoreFileInfo {

	/**
	 * Constructor to create a new instance of a ArchiveFileInfo.
	 */
	ArchiveFileInfo(int tag) {
		super(tag);
		fileType = FILE_TYPE_ARCHIVE;
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Gets the root directory of the archive file. <br>
	 * If Application developer knows the file name, they can directly call this
	 * method to get the root, and append the file name to open it.
	 *
	 * @return Root directory for the archive file as a string.
	 *
	 * @throws IOException
	 *             when members of the archive file was not successfully
	 *             retrieved
	 */
	public String getRoot() throws IOException {
		final String archiveFileRoot = natGetArchiveFileRoot(this.fileTag);
		if (archiveFileRoot == null) {
			throw new IOException("Get root failed");
		}
		return archiveFileRoot;
	}

	/**
	 * Get the archive file members. <br>
	 * Application can directly open these files. As members will have the
	 * absolute path for the file.
	 *
	 * <code><pre>
	 * public class ImageArchiveLoader implements FileListener {
	 * 	private String archiveFileName = null;
	 *
	 * 	public ImageArchiveLoader(String fileName) {
	 * 		this.archiveFileName = fileName;
	 * 	}
	 *
	 * 	public void load() {
	 * 		loadArchive(this.archiveFileName);
	 * 	}
	 *
	 * 	//File status listener
	 * 	public void fileStateChanged(CoreFile theFile, int theState) {
	 * 		if (theState == FileListener.FILE_ACQUIRED) {
	 * 			//Getting the file information
	 * 			CoreFileInfo fileInfo = theFile.getInfo();
	 * 			if (fileInfo.getFileType() == CoreFileInfo.FILE_TYPE_ARCHIVE) {
	 * 				processArchiveFile(theFile, (ArchiveFileInfo) fileInfo);
	 * 			} else {
	 * 				processArchiveContent(theFile);
	 * 			}
	 *
	 * 		} else {
	 * 			// File not acquired!
	 * 			// Error Handling ...
	 * 		}
	 * 	}
	 *
	 * 	private void loadArchive(String fileName) {
	 * 		CoreFile archiveFile = null;
	 * 		try {
	 * 			archiveFile = new CoreFile(fileName, this,
	 * 					FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED
	 * 							| FileListener.FILE_UPDATED);
	 * 			//Requesting to acquire the archive file
	 * 			archiveFile.open();
	 * 		} catch (Exception e) {
	 * 			e.printStackTrace();
	 * 		}
	 * 	}
	 *
	 * 	private void processArchiveFile(CoreFile archiveFile,
	 * 			ArchiveFileInfo archiveFileInfo) {
	 * 		String[] members = null;
	 * 		CoreFile theFile = null;
	 *
	 * 		try {
	 * 			members = archiveFileInfo.getMembers();
	 * 			//Requesting for individual contents inside the archive
	 * 			for (int i = 0; i &lt; members.length; i++) {
	 * 				theFile = new CoreFile(members[i], this,
	 * 						FileListener.FILE_ACQUIRED
	 * 								| FileListener.FILE_NOT_ACQUIRED
	 * 								| FileListener.FILE_UPDATED);
	 * 				theFile.open();
	 * 			}
	 * 		} catch (Exception e) {
	 * 			e.printStackTrace();
	 * 		}
	 * 	}
	 *
	 * 	private void processArchiveContent(CoreFile theFile) {
	 * 		//Reading the data file
	 * 		byte[] fileData = new byte[(int) theFile.length()];
	 * 		theFile.read(fileData, 0, (int) theFile.length());
	 * 		//Process the data ...
	 * 	}
	 * }
	 * </pre></code>
	 *
	 * @return a string array of the members of the archive file path (Absolute)
	 *
	 * @throws IOException
	 *             when members of the archive file was not successfully
	 *             retrieved
	 */
	public String[] getMembers() throws IOException {
		int numOfFiles = -1;
		String[] archiveFileMembersArray = null;
		numOfFiles = natGetNumOfFilesInArchive(this.fileTag);
		if (numOfFiles < 0) {
			throw new IOException("Archive file Get num of files failed");
		}
		if (numOfFiles > 0) {
			archiveFileMembersArray = new String[numOfFiles];
			if (natGetArchiveFileMembers(this.fileTag, numOfFiles,
					archiveFileMembersArray) != 0) {
				throw new IOException("Archive file Get members failed");
			}
		}
		return archiveFileMembersArray;
	}

	/* Native call to Get the root directory of the archive file members. */
	private native String natGetArchiveFileRoot(int fileTag);

	/* Native call to Get the number of files in archive */
	private native int natGetNumOfFilesInArchive(int fileTag);

	/* Native call to get the Archive File members */
	private native int natGetArchiveFileMembers(int file_tag, int numOfFiles,
			String[] archiveFileMembersArray);

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}
