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
 *  Task/Module Name    :  com.nds.core.CoreFile object info implementation
 *  File Name           :  CoreFileInfo.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  SHIV KEDIA
 *
 *
 ******************************************************************************/

package com.nds.core;

import java.io.IOException;

/**
 * CoreFileInfo allows applications to get file type of file and get MIME type
 * of a file. <br>
 *
 * @see com.nds.core.CoreFile#getInfo()
 * @see com.nds.core.ArchiveFileInfo
 */
public class CoreFileInfo {

	/* Type of file */
	int fileType = FILE_TYPE_REGULAR;
	/* File Tag */
	int fileTag = 0;

	/**
	 * File type Regular.
	 */
	public static final int FILE_TYPE_REGULAR = 0;
	/**
	 * File type Archive.
	 */
	public static final int FILE_TYPE_ARCHIVE = 1;

	/**
	 * constructor to create a new instance of a CoreFileInfo using file tag.
	 */
	protected CoreFileInfo(int tag) {
		this.fileTag = tag;
		this.fileType = FILE_TYPE_REGULAR;
	}

	/**
	 * Get the core file Type. <br>
	 * API may be invoked if application intends to know if the file is an
	 * archive file or not.As on now only two basic types are supported that are
	 * archive file and regular file.
	 *
	 * @return -{@link CoreFileInfo#FILE_TYPE_REGULAR} If requested file is of
	 *         type corefile , {@link CoreFileInfo#FILE_TYPE_ARCHIVE} If
	 *         requested file is of type archive file.
	 */
	public int getFileType() {
		return fileType;
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Get the MIME Type of a file. <br>
	 * MIME stands for Multi purpose Internet mail extensions. Application
	 * should call this method only in case of HTTP source. </br>
	 *
	 * @return a String denoting MIME type.
	 */
	public String getMIMEType() throws IOException {
		String mimeType = null;
		mimeType = natgetMIMEType(this.fileTag);
		if (mimeType == null) {
			throw new IOException("CoreFileInfo getMimeType failed");
		}
		return mimeType;
	}

	/* Native call to Get the MIME Type. */
	private native String natgetMIMEType(int file_tag);
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}
