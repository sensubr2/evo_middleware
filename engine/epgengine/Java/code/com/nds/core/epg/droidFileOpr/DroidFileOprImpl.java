/****************************************************************************
 *  Copyright (c) 2014  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.file
 *  File Name           :  DroidFileOprImpl.java
 *  Author              :  Sunil H
 *  Originated          :
 *
 ******************************************************************************/
  //[FEATURE_GENIE_SUPPORT_START]//
package com.nds.core.epg.droidFileOpr;

import java.io.IOException;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droidFileOpr.DroidFileOpr;

public class DroidFileOprImpl extends DroidFileOpr {

	private String pathName;
	private String fileMode;

	/*
	 * (non- javadoc)
	 */
	public int open(String pathName, String mode)
			throws InvalidParameterException, IOException {
		this.pathName = pathName;
		int retVal = -1; 
		if (pathName != null && mode != null) {
			if (mode.equals("r") || mode.equals("r+") || mode.equals("w")
					|| mode.equals("w+") || mode.equals("a")
					|| mode.equals("a+")) {
				fileMode = mode;
			} else {
				throw new InvalidParameterException(2, "Fiel mode is no proper");
			}

			retVal  = natfopen(pathName, mode);

            if (retVal < 0) {
                throw new IOException("file creation failed");
			}

		} else {
			throw new InvalidParameterException(1, "Path name or mode is null");
		}
		return retVal;
	}

	/*
	 * (non- javadoc)
	 */
	public int read(byte bData[], int size, int nmemb)
			throws InvalidParameterException {
		int retVal = -1;
		retVal = natfread(bData, size, nmemb);
		return retVal;
	}

	/*
	 * (non- javadoc)
	 */
	public int write(byte[] bData, int iLength, int iOffset)
			throws InvalidParameterException, IOException {
		int retval;
		if (!this.fileMode.equals("r")) {
			retval = natfwrite(bData, iLength, iOffset);
		} else {
			retval = -1;
			throw new IOException("file cant be writt, opend in read mode");
		}
		return retval;

	}

	/*
	 * (non- javadoc)
	 */
	public int close() throws InvalidParameterException {
		System.out.println("close start");
		int retVal = natfclose();
		System.out.println("close end");
		return retVal;
	}

	
	/*
	 * (non- javadoc)
	 */
	public int delete() throws InvalidParameterException {
		System.out.println("delete start");
		int status = natremove(this.pathName);
		System.out.println("delete end");
		return status;
	}

	/*
	 * (non- javadoc)
	 */

	public int seek(int offset, int whence) throws InvalidParameterException {

		int status = natfseek(offset, whence);
		return status;

	}

	private native int natfopen(String pathName, String mode);

	private native int natfread(byte bData[], int iLength,
			int iOffset);

	private native int natfwrite(byte bData[], int iLength,
			int iOffset);

	private native int natfclose();


	private native int natremove(String pathName);

	private native int natfseek(long offset, int whence);

}
 //[FEATURE_GENIE_SUPPORT_END]//