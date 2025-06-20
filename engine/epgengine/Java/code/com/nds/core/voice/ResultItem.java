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
 *  File Name           :  ResultItem.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <code>ResultItem</code> provides interface to application for getting the
 * transcription retrieved through {@link VoiceToTextProvider}.
 *
 * @see TranscriptionList
 */
public interface ResultItem {

	/**
	 * Method to get session id for Naunce server .
	 *
	 * @return string
	 */
	public String getSessionId();

	/**
	 * Method to get confidence score of transcription string.
	 * Confidence score is measured in percentage
	 *
	 *<p>
	 *<strong>NOTE: </strong> It will be three digit number. Application has to place
	 * decimal separator before last digit. For example if {@link #getConfidenceScore()}
	 * returns value 948, it means 94.8%
	 *</p>
	 * @return
	 */
	public int getConfidenceScore();

	/**
	 * Method returns the string matching the input speech.
	 *
	 * @return string
	 */
	public String getTranscription();

}
