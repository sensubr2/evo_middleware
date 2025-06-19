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
 *  File Name           :  VoiceRecognitionStatusInfoImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public class VoiceRecognitionStatusInfoImpl implements VoiceRecognitionStatusInfo {

	private byte responseStatus;

	private byte errorCode;

	protected VoiceRecognitionStatusInfoImpl(byte status, byte errorCode2) {
		this.responseStatus = status;
		this.errorCode = errorCode2;
	}

	public byte getResponseStatus() {
		return responseStatus;
	}

	public byte getErrorCode() {
		return errorCode;
	}
}
