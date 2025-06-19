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
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  AudioLangImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.AudioLang;

public class AudioLangImpl implements AudioLang {

	private String audioLang;

	/*
	 * Default constructor.
	 */
	protected AudioLangImpl() {
		this.audioLang = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.AudioLang#getAudioLang()
	 */
	public String getAudioLang() {
		return this.audioLang;
	}
}
//[FEATURE_RICH_METADATA_END]//
