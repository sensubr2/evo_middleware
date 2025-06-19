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
 *  File Name           :  SubtitleLang.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *  Description         :  This class represents subtitle language string.	
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.ISO639Lang;

/**
 * <code>SubtitleLang</code> provides interface to application for accessing the
 * subtitle language associated with the content.
 * 
 * <p>
 * Application can get a list of <code>SubtitleLang</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_SUBTITLE_LANGUAGE_LIST}
 * </p>
 */
public interface SubtitleLang {

	/**
	 * Method returns the subtitle language string.
	 * 
	 * @return the subLang i.e. {@link ISO639Lang}
	 */
	public String getSubtitleLang();
}
//[FEATURE_RICH_METADATA_END]//
