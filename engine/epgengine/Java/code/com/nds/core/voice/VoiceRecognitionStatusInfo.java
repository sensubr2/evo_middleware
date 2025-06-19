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
 *  File Name           :  VoiceRecognitionStatusInfo.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/

package com.nds.core.voice;

public interface VoiceRecognitionStatusInfo {

	/**
	 * Method to get
	 * {@link ResponseStatus#STATUS_SUCCESS} or {@link ResponseStatus#STATUS_FAILED} or
	 * {@link ResponseStatus#STATUS_RETRY} or {@link ResponseStatus#STATUS_BAD_REQUEST} or
	 * {@link ResponseStatus#STATUS_SERVER_ERROR} or
	 * {@link ResponseStatus#STATUS_EMPTY_FINAL_RESPONSE} or
	 * {@link ResponseStatus#STATUS_RESPONSE_ERROR}
	 *
	 * Note : If status is {@link ResponseStatus#STATUS_SERVER_ERROR} then application can
	 * further get specific error code using {@link #getErrorCode()}
	 *
	 * @return
	 */
	public byte getResponseStatus();

	/**
	 * Method to get Error code. Error code will be valid if response status is
	 * {@link ResponseStatus#STATUS_SERVER_ERROR}
	 * {@link ResponseStatus#VOICE_ERROR_RESP_ID_INVALID} or {@link ResponseStatus#VOICE_ERROR_RESP_ID_GENERAL}
	 * @return
	 */
	public byte getErrorCode();
}
