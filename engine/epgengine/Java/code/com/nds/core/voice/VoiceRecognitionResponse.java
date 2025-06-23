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
 *  File Name           :  VoiceRecognitionResponse.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 *<p>
 *<code>VoiceRecognitionResponse</code> interface holds Voice to text transcription
 * response.
 *</p>
 *
 */
public interface VoiceRecognitionResponse {

	/**
	 * Method which get <code>VoiceRecognitionStatusInfo</code> object
	 *
	 * @return status info object
	 * 				<code>VoiceRecognitionStatusInfo</code> which holds
	 * 					Voice to text conversion status and error codes.
	 */
	public VoiceRecognitionStatusInfo getResponseStatus();

	/**
	 * Method to know response is final or interim
	 *
	 * @return true/false
	 */
	public boolean isFinalResponse();

	/**
	 * Method to get action object, This method should be called only  if {@link #isFinalResponse} is true
	 *
	 * @return {@link Action}
	 *
	 */
	public Action getAction();

	/**
	 * Method to get transcription language used by remote server.
	 *
	 * @return string {@link ISO639Lang} Language.
	 */
	public String getTranscriptionLanguage();

	/**
	 * This method get the transcription list.
	 *
	 * @return {@link TranscriptionList}
	 *
	 */
	public TranscriptionList getTranscriptionList();
}
