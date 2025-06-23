/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.voice
 *  File Name           :  VoiceServiceManagerImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public class VoiceServiceManagerImpl extends VoiceServiceManager {

	/*
	 * Constant for indicating the INVALID Handler.
	 */
	protected static final int INVALID_HANDLER = 0;

	/*
	 * (non-Javadoc)
	 *
	 * @see  com.nds.core.voice.VoiceServiceManager#getVoiceToTextProvider(com.nds.core.voice.VoiceRecognitionRequestInfo,
	 * com.nds.core.voice.VoiceRecognitionListener)
	 */
	public VoiceToTextProvider getVoiceToTextProvider(
			VoiceRecognitionRequestInfo requestObj,
			VoiceRecognitionListener listener) {

		if ((requestObj == null) || (listener == null)) {
			throw new IllegalArgumentException();
		}

		return new VoiceToTextProviderImpl(requestObj, listener);
	}
}
