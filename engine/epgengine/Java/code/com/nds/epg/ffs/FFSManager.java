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
 *  Project Name        :  EpgEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.ffs										*
 *  File Name           :  FFSManager.java               						*
 *  Author              :  Latish G                                       		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  This manager interface is used to access the FFS file*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   latishg  $$Date:   Jul 19 2007 18:06:20  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.ffs;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_FFS_START]//
import com.nds.core.epg.ffs.FFSManagerImpl;
//[FEATURE_FFS_END]//
/**
 * <p>
 * <code>FFSManager</code> is the singleton class for managing the FFS
 * operation. File/Directory name should be full path
 * example:"dir1/Version.bin"
 * </p>
 */
public abstract class FFSManager {

    /**
     * Open file in Read mode.
     */
	public static final byte FILE_MODE_READ = 0;

    /**
     * Open file in Write mode.
     */
	public static final byte FILE_MODE_WRITE = 1;

    /**
     * Open file in Read and Write mode.
     */
	public static final byte FILE_MODE_READ_WRITE = 2;

	private static FFSManager instance = null;

	/**
	 * This method [creates and] returns an singleton instance of the FFS
	 * Manager
	 *
	 * @return an Singleton instance of FFSManager
	 */
	public static FFSManager getInstance() {
		//[FEATURE_FFS_START]//
		if (FeatureNotSupportedException.featureEnabled) {

			if (instance == null) {
				instance = new FFSManagerImpl();
			}
			return instance;
		} else
		//[FEATURE_FFS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_FFS);
		}
	}

	/**
	 * This method creates and returns the FFSFile object for the FileName
	 * passed as parameter.
	 *
	 * @param strFileName
	 *            - String : Name of the File with full path.
	 *            example:"dir1/Version.bin"
	 * @param bFileMode
	 *            - byte : FILE_MODE_READ to get existing File and
	 *            FILE_MODE_WRITE or FILE_MODE_READ_WRITE will create new file
	 *            if file not exist
	 *
	 * @param iSize
	 *            - int : Size of the file when bFileMode is FILE_MODE_WRITE or
	 *            FILE_MODE_READ_WRITE, Else always 0.
	 *
	 * @return FFSFile Object if successfull else exception
	 */
	public abstract FFSFile getFile(String strFileName, byte bFileMode,
			int iSize) throws FFSException, IllegalArgumentException;

	/**
	 * This method creates new directory in FFS. Recursive directory creation is
	 * not supported.
	 *
	 * @param dirName
	 *            Directory Name with full path. example:"dir1/dir2/"
	 *
	 * @throws NullPointerException
	 *             throw NullPointerException If argument is null.
	 *
	 * @throws FFSException
	 *             throw FFSException if not able to create directory
	 */
	public abstract void createDirectory(String dirName) throws FFSException,
			NullPointerException;

	/**
	 * This method deletes existing directory in FFS along with sub directories
	 * without warning. Example : Input full path as "dir1/" which has
	 * "dir1/dir2/dir3/" as sub directory then including sub directories
	 * "dir1/dir2/dir3/" and files will be deleted
	 *
	 * @param dirName
	 *            Directory Name with full path. example:"dir1/dir2/"
	 *
	 * @throws NullPointerException
	 *             throw NullPointerException If argument is null.
	 *
	 * @throws FFSException
	 *             throw FFSException if not able to delete directory
	 */
	public abstract void deleteDirectory(String dirName) throws FFSException,
			NullPointerException;

	/**
	 * This method returns list of file names in given directory and within a
	 * sub directory with complete path for each file names. Example : Input
	 * full path as "dir1/" then API returns all sub directory as
	 * "dir1/dir2/Version.bin" "dir1/Catalog.bin"
	 *
	 * @param dirName
	 *            Directory Name with full path.
	 *
	 * @throws NullPointerException
	 *             throw NullPointerException If argument is null.
	 *
	 * @throws FFSException
	 *             throw FFSException if not able to get information
	 */
	public abstract String[] getFileNames(String dirName) throws FFSException,
			NullPointerException;
}
