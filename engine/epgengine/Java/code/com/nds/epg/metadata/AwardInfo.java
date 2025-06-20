//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  AwardInfo.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *  Description         :  This class represents award info string.	
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>AwardInfo</code> provides interface to application for accessing the
 * award related information for the selected content.
 * 
 * <p>
 * <strong>NOTE:</strong> Award information is represented as plain text stored
 * in the server with no manipulation performed at the STB end.
 * </p>
 * 
 * <p>
 * Application can get a list of <code>AwardInfo</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_AWARD_INFO_LIST}
 * </p>
 */
public interface AwardInfo {

	/**
	 * Method returns the award info string.
	 * 
	 * @return the awardInfo
	 */
	public String getAwardInfo();
}
//[FEATURE_RICH_METADATA_END]//
