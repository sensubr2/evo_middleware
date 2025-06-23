//[FEATURE_ENABLE_VOICE_INJECTION_START]//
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
 *  File Name           :  InjectVoiceDataManager.java
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 *<p>
 *<code>InjectVoiceDataManager</code> interface holds simulation for injecting the voice data.
 *</p>
 *
 */
public class InjectVoiceDataManager {
	private native static int natStart(String fileName);

	/*
	 * Instance of InjectVoiceDataManager
	 */
	private static InjectVoiceDataManager instance = null;

	/*
	 * Protected constructor
	 */
	protected InjectVoiceDataManager() {
		/* Default constructor */
	}

	/**
	 * <code>InjectVoiceDataManager</code> class is a singleton, so do not allow
	 * access to constructor but do offer a <code>getInstance()</code> method.
	 *
	 * @return The instance of <code>InjectVoiceDataManager</code>.
	 */

	public static InjectVoiceDataManager getInstance() {
		if (instance == null) {
			instance = new InjectVoiceDataManager();
		}
		return instance;
	}

	/**
	 * Method to start injecting the default file.
	 * File should be placed in the NDS/Config folder
	 */
	public void start() {
		natStart(null);
	}

	/**
	 * Method to start injecting the file specified by the user.
	 * File should be placed in the NDS/Config folder
	 */
	public void start(String fileName) {
		if(fileName == null) {
			 throw new IllegalArgumentException();
		}
		natStart(fileName);
	}
}
//[FEATURE_ENABLE_VOICE_INJECTION_END]//

