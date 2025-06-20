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
 *  File Name           :  ResultItemImpl.java
 *  Author              :  Amit Bhakuni
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

public class ResultItemImpl implements ResultItem {

	/* session id for Naunce server */
	private String sessionId;

	/* String transcription for matching input speech */
	private String transcription;

	/* Integer confidenceScore to measure percentage */
	private int confidenceScore;

	/*
	 * (non-Javadoc)
	 * @see com.nds.core.voice.ResultItem#getConfidenceScore()
	 */
	public int getConfidenceScore() {
		return confidenceScore;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.core.voice.ResultItem#getTranscription()
	 */
	public String getTranscription() {
		return transcription;
	}

	public String getSessionId() {
		return sessionId;
	}
}
