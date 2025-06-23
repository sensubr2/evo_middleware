/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EpgEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.ffs									*
 *  File Name           :  FFSManagerImpl.java               					*
 *  Author              :  Latish G		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation of FFSManager interface 				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Jul 19 2007 18:06:20  $ *
 *                                                                             	*
 ****************************************************************************** */

//[FEATURE_FFS_START]//

package com.nds.core.epg.ffs;

import com.nds.epg.appbase.JNI;
import com.nds.epg.ffs.FFSException;
import com.nds.epg.ffs.FFSFile;
import com.nds.epg.ffs.FFSManager;

public class FFSManagerImpl extends FFSManager {
	/**
	 * This method creates and returns the FFSFile object for the FileName
	 * passed as parameter.
	 *
	 * @param strFileName
	 *            - String : Name of the File with absolute path
	 * @param bFileMode
	 *            - byte : FILE_MODE_READ to get existing File and
	 *            FILE_MODE_WRITE or FILE_MODE_READ_WRITE will create new file
	 *            if not exist
	 *
	 * @param iSize
	 *            - int : Size of the file when bFileMode is FILE_MODE_WRITE or
	 *            FILE_MODE_READ_WRITE, Else always 0.
	 *
	 * @return FFSFile Object if successfull else exception
	 */
	public FFSFile getFile(final String strFileName, final byte bFileMode, final int iSize)
			throws FFSException, IllegalArgumentException {

		if ((strFileName == null)
				|| ((bFileMode < FFSManager.FILE_MODE_READ) || (bFileMode > FFSManager.FILE_MODE_READ_WRITE))
				|| (iSize < 0)) {
			throw new IllegalArgumentException("Illegal Argument");
		}

		final int iFileId = natGetFile(strFileName, bFileMode, iSize);

		if (iFileId < JNI.OK) {
			throw new FFSException(iFileId);
		}

		FFSFileImpl objFFSFile = null;

		if (bFileMode == FILE_MODE_READ) {
			objFFSFile = new FFSFileImpl(strFileName, iFileId, bFileMode);
		} else {
			objFFSFile = new FFSFileImpl(strFileName, iFileId, bFileMode, iSize);
		}
		return objFFSFile;
	}

	/**
	 * This method creates new directory in FFS
	 *
	 * @param dirName
	 *            Directory Name with absolute path
	 *
	 * @throws NullPointerException
	 *             throw NullPointerException If argument is null.
	 *
	 * @throws FFSException
	 *             throw FFSException if not able to create directory
	 */
	public void createDirectory(final String dirName) throws FFSException,
			NullPointerException {

		if (dirName == null) {
			throw new NullPointerException();
		}

		final int retValue = natCreateDirectory(dirName);

		if (retValue < JNI.OK) {
			throw new FFSException(retValue);
		}
	}

	/**
	 * This method deletes existing directory in FFS
	 *
	 * @param dirName
	 *            Directory Name with absolute path
	 *
	 * @throws NullPointerException
	 *             throw NullPointerException If argument is null.
	 *
	 * @throws FFSException
	 *             throw FFSException if not able to delete directory
	 */
	public void deleteDirectory(final String dirName) throws FFSException,
			NullPointerException {

		if (dirName == null) {
			throw new NullPointerException();
		}

		final int retValue = natDeleteDirectory(dirName);

		if (retValue < JNI.OK) {
			throw new FFSException(retValue);
		}
	}

	/**
	 * This method returns list of file names in given directory and within a
	 * subdirectory.
	 *
	 * @param dirName
	 *            Directory Name with absolute path
	 *
	 * @throws NullPointerException
	 *             throw NullPointerException If argument is null.
	 *
	 * @throws FFSException
	 *             throw FFSException if not able to get information
	 */
	public String[] getFileNames(final String dirName) throws FFSException,
			NullPointerException {

		if (dirName == null) {
			throw new NullPointerException();
		}

		String[] fileNameArray = null;
		final int numOfFiles = natGetNumOfFiles(dirName);

		if (numOfFiles > 0) {
			fileNameArray = new String[numOfFiles];
			final int retValue = natGetFileNames(dirName, numOfFiles,
					fileNameArray);

			if (retValue < JNI.OK) {
				throw new FFSException(retValue);
			}
		} else {
			throw new FFSException(FFSException.FILE_NOT_FOUND);
		}

		return fileNameArray;
	}

	private native static int natGetFile(String strFileName, byte bFileMode,
			int iSize);

	private native static int natCreateDirectory(String dirName);

	private native static int natDeleteDirectory(String dirName);

	private native static int natGetNumOfFiles(String dirName);

	private native static int natGetFileNames(String dirName, int numOfFiles,
			String[] fileNameArray);

}
//[FEATURE_FFS_END]//

