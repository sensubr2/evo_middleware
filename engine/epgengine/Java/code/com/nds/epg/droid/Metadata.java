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
 *  Task/Module Name    :  com.nds.epg.droid
 *  File Name           :  Metadata.java
 *  Author              :  Basawaraj B
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.droid;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.epg.droid.MetadataImpl;
import com.nds.core.epg.droid.MetadataProperties;

public abstract class Metadata {

	public static Metadata getInstance() {
		return new MetadataImpl();
	}

	public abstract int eventMetadata(String filePath, String eventName,
			int startTime, int duration, int rating, int type)
			throws InvalidParameterException;

	public abstract int writeReminderMetadataToFile(String filePath,
			MetadataProperties reminderMetadata)
			throws InvalidParameterException;

	public abstract int readReminderMetadataFromFile(String filePath,
			MetadataProperties outReminderMetadata)
			throws InvalidParameterException;

	public abstract int writePdlMetadataToFile(String filePath,
			MetadataProperties inPdlMetadata)
			throws InvalidParameterException;

	public abstract int readPdlMetadataFromFile(String filePath,
			MetadataProperties outPdlMetadata)
			throws InvalidParameterException;
}