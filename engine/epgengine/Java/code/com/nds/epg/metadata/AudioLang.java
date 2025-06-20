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
 *  File Name           :  AudioLang.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *  Description         :  This class represents audio language string.	
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.ISO639Lang;

/**
 * <code>AudioLang</code> provides interface to application for accessing the
 * audio language associated with the content.
 * 
 * <p>
 * Application can get a list of <code>AudioLang</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_AUDIO_LANG_LIST}
 * </p>
 */
public interface AudioLang {

	/**
	 * Method returns the audio language string.
	 * 
	 * @return the audioLang i.e. {@link ISO639Lang}
	 */
	public String getAudioLang();
}
//[FEATURE_RICH_METADATA_END]//
