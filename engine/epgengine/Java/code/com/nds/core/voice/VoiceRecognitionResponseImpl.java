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
 *  File Name           :  VoiceRecognitionResponseImpl.java
 *  Author              :  Amit Bhakuni
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public class VoiceRecognitionResponseImpl implements VoiceRecognitionResponse {

	private TranscriptionList transcriptionList;

	private VoiceRecognitionStatusInfo voiceRecognitionStatusInfo;

	private String transcriptLanguage;

	private boolean isFinalResponse;

	protected VoiceRecognitionResponseImpl(TranscriptionList transcriptionList,
			VoiceRecognitionStatusInfo voiceRecognitionStatusInfo,
			String transcriptLanguage, boolean isFinalResponse) {
		this.transcriptionList = transcriptionList;
		this.voiceRecognitionStatusInfo = voiceRecognitionStatusInfo;
		this.transcriptLanguage = transcriptLanguage;
		this.isFinalResponse = isFinalResponse;
	}

	protected VoiceRecognitionResponseImpl(VoiceRecognitionStatusInfoImpl voiceRecognitionStatusInfo){
		this.voiceRecognitionStatusInfo = voiceRecognitionStatusInfo;
		transcriptionList = null;
		transcriptLanguage = null;
		isFinalResponse = false;
	}

	public VoiceRecognitionStatusInfo getResponseStatus() {
		return voiceRecognitionStatusInfo;
	}

	public boolean isFinalResponse() {
		return isFinalResponse;
	}

	public String getTranscriptionLanguage() {
		return transcriptLanguage;
	}

	public TranscriptionList getTranscriptionList(){
		return transcriptionList;
	}

	public Action getAction() {
		return null;
	}
}
