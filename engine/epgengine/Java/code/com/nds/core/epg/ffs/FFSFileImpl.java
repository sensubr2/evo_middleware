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
 *  File Name           :  FFSFileImpl.java               						*
 *  Author              :  Latish G		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation of the FFSFile interface				*
 *   					   that performs file operations on FFS File 			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   LatishG  $$Date:   Jul 19 2007 18:06:20  $ 	*
 *                                                                             	*
 ****************************************************************************** */
 
//[FEATURE_FFS_START]//

package com.nds.core.epg.ffs;

import com.nds.epg.appbase.JNI;
import com.nds.epg.ffs.FFSException;
import com.nds.epg.ffs.FFSFile;
import com.nds.epg.ffs.FFSManager;

/**
 * This interface exposes API to access the file & file data from FFS
 */
public class FFSFileImpl implements FFSFile {
	private byte bMode;

	private int iOffset;

	private int iSize;

	private String fileName;

	FFSFileImpl() {
		this.bMode = JNI.ERROR;
		this.fileName = null;
		this.iOffset = 0;
		this.iSize = JNI.ERROR;
	}

	FFSFileImpl(final String fileName, final int iFileId, final byte bMode) {
		this.fileName = fileName;
		this.bMode = bMode;
		this.iOffset = 0;
		iSize = natGetSize(fileName);
	}

	FFSFileImpl(final String fileName, final int iFileId, final byte bMode, final int iSize) {
		this.fileName = fileName;
		this.bMode = bMode;
		this.iOffset = 0;
		this.iSize = iSize;
	}

	/**
	 * This method writes the data into the file.
	 * 
	 * @bData[] - byte array of the data to be written to the file
	 * @iOffset - int : Offset from which the data is to be written
	 * @iLength - int : Size to be written on to the file
	 * 
	 */
	public void write(final byte bData[], final int iLength, int iOffset)
			throws FFSException {
		if (bMode == FFSManager.FILE_MODE_READ) {
			throw new FFSException(FFSException.INVALID_FILE_MODE);
		}

		final int iStatus = natWrite(fileName, bData, iLength, iOffset);
		if (iStatus != JNI.OK) {
			throw new FFSException(iStatus);
		}
		iOffset += iLength; // Core API Change request.
	}

	/**
	 * This method writes the data into the file.
	 * 
	 * @bData[] - byte array of the data to be written to the file
	 * @iLength - int : Size to be written on to the file
	 * 
	 */
	public void write(final byte bData[], final int iLength) throws FFSException {
		write(bData, iLength, iOffset);
	}

	/**
	 * This method reads the data from the file.
	 * 
	 * @bData[] - byte array to which the data is to be copied
	 * @iOffset - int : Offset from which the data is to be read
	 * @iLength - int : Size to be read & copied
	 * 
	 */
	public int read(final byte bData[], final int iLength, int iOffset) throws FFSException {
		if (bMode == FFSManager.FILE_MODE_WRITE) {
			throw new FFSException(FFSException.INVALID_FILE_MODE);
		}

		final int iStatus = natRead(fileName, bData, iLength, iOffset);
		if (iStatus < JNI.OK) {
			throw new FFSException(iStatus);
		}
		iOffset += iStatus;
		return iStatus;
	}

	/**
	 * This method reads the data from the file.
	 * 
	 * @bData[] - byte array to which the data is to be copied
	 * @iLength - int : Size to be read & copied
	 * 
	 */
	public int read(final byte bData[], final int iLength) throws FFSException {
		return read(bData, iLength, iOffset);
	}

	/**
	 * This method moves the file pointer to offset passed as parameter
	 * 
	 * @iOffset - int : Offset to move.
	 * 
	 */
	public void seek(final int iOffset) throws FFSException {
		if (iOffset < 0 || iOffset > iSize) {
			throw new FFSException(FFSException.INVALID_FILE_OFFSET);
		}
		this.iOffset = iOffset;
	}

	/**
	 * This method returns the size of the file
	 * 
	 * @return int - size of the file.
	 */
	public int getSize() {
		return iSize;
	}

	/**
	 * This method deletes the current file from FFS
	 * 
	 */
	public void delete() throws FFSException {
		final int iStatus = natDelete(fileName);
		if (iStatus != JNI.OK) {
			throw new FFSException(iStatus, FFSException.getMsg(iStatus));
		}
		reset();
	}

	private void reset() {
		fileName = null;
		bMode = JNI.ERROR;
		iOffset = 0;
		iSize = JNI.ERROR;
	}

	private native static int natDelete(String fileName);

	private native static int natGetSize(String fileName);

	private native static int natWrite(String fileName, byte bData[],
			int iSize, int iOffset);

	private native static int natRead(String fileName, byte bdata[], int iSize,
			int iOffset);
}
//[FEATURE_FFS_END]//

