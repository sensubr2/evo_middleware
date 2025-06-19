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
 *  File Name           :  VoiceCommandResponseImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public class VoiceCommandResponseImpl implements VoiceCommandResponse {
	VoiceCommandAction action;
	VoiceRecognitionStatusInfo status;
	VoiceRecognitionResponse voiceResponse;

	protected VoiceCommandResponseImpl(VoiceCommandAction action, VoiceRecognitionStatusInfo status,
			VoiceRecognitionResponse response) {
		this.action = action;
		this.status = status;
		this.voiceResponse = response;
	}

	public VoiceRecognitionStatusInfo getResponseStatus() {
		return status;
	}

	public VoiceRecognitionResponse getVoiceRecognitionResponse() throws VoiceRecognitionException {
		return voiceResponse;
	}

	public Action getAction() {
		return action;
	}
}
