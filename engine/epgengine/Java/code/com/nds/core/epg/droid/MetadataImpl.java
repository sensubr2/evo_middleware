/*****************************************************************************
 *  
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.droid
 *  File Name           :  MetadataImpl.java
 *  Author              :  Basawaraj B
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.droid;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.Metadata;

public class MetadataImpl extends Metadata {

	public int eventMetadata(String filePath, String eventName, int startTime,
			int duration, int rating, int type)
			throws InvalidParameterException {
		int status = -1;

		if ((filePath != null) && (eventName != null) && (startTime != 0)
				&& (duration != 0)) {
			status = nateventMetadata(filePath, eventName, startTime, duration,
					rating, type);
		} else {
			throw new InvalidParameterException(1, "one of the param is wrong");
		}

		return status;
	}

	public int writeReminderMetadataToFile(String filePath,
			MetadataProperties reminderMetadata)
			throws InvalidParameterException {
		int status = -1;

		if ((filePath != null) && (reminderMetadata != null)) {
			status = natwriteReminderMetadataToFile(filePath, reminderMetadata);
		} else {
			throw new InvalidParameterException(1, "one of the param is wrong");
		}

		return status;
	}

	public int readReminderMetadataFromFile(String filePath,
			MetadataProperties outReminderMetadata)
			throws InvalidParameterException {
		int status = -1;

		if ((filePath != null) && (outReminderMetadata != null)) {
			status = natreadReminderMetadataFromFile(filePath,
					outReminderMetadata);
		} else {
			throw new InvalidParameterException(1, "one of the param is wrong");
		}

		return status;
	}

	public int writePdlMetadataToFile(String filePath,
			MetadataProperties inPdlMetadata) throws InvalidParameterException {
		int status = -1;

		if ((filePath != null) && (inPdlMetadata != null)) {
			status = natwritePdlMetadataToFile(filePath, inPdlMetadata);
		} else {
			throw new InvalidParameterException(1, "one of the param is wrong");
		}

		return status;
	}

	public int readPdlMetadataFromFile(String filePath,
			MetadataProperties outPdlMetadata) throws InvalidParameterException {
		int status = -1;

		if ((filePath != null) && (outPdlMetadata != null)) {
			status = natreadPdlMetadataFromFile(filePath, outPdlMetadata);
		} else {
			throw new InvalidParameterException(1, "one of the param is wrong");
		}

		return status;
	}

	private static native int nateventMetadata(String filePath,
			String eventName, int startTime, int duration, int rating, int type);

	private static native int natwriteReminderMetadataToFile(String filePath,
			MetadataProperties reminderMetadata);

	private static native int natreadReminderMetadataFromFile(String filePath,
			MetadataProperties outReminderMetadata);

	private static native int natwritePdlMetadataToFile(String filePath,
			MetadataProperties inPdlMetadata);

	private static native int natreadPdlMetadataFromFile(String filePath,
			MetadataProperties outPdlMetadata);

}
