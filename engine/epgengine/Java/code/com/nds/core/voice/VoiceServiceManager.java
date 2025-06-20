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
 *  File Name           :  VoiceServiceManager.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.core.voice.VoiceServiceManagerImpl;

/**
 * <code>VoiceServiceManager</code> class abstracts voice recognition related
 * functionalities
 *
 * <p>
 * <h4>Application need to follow below steps for performing voice Recognition
 * operations:</h4>
 * <ol>
 * <li>Application need to create {@link VoiceRecognitionRequestInfo} and and
 * fill it accordingly.</li> VoiceRecognitionRequestInfo requestInfo =
 * {@link VoiceRecognitionRequestInfo#getVoiceRecognitionRequestInfo()}
 * requestInfo.setAudioInputDevice(@link
 * {@link VoiceRecognitionRequestInfo#VOICE_DATA_DEVICE_RF4CE};
 * requestInfo.setPreferredDictationLanguage(ISO639Lang#English);
 * requestInfo.setClientId(id);
 * <li>Application has to get new <code>AppInfo</code> and use setter methods to
 * set proper application information</li> AppInfo info = new AppInfo();
 * info.setAppId(String Id) info.setAppKey(String key)
 * <li>application has to set this value with requestInfo</li>
 * requestInfo.setAppInfo(info object)
 * <li>Application has to set the catalog id with requestInfo</li>
 * requestInfo.setVODCatalogId(catalogId);
 * <li>application can set voice command flag if required.</li>
 * requestInfo.setVoiceCommandFlag(Action#ACTION_TYPE_VOICE_COMMAND);
 * <li>Application need to call
 * {@link #getVoiceToTextProvider(VoiceRecognitionRequestInfo, VoiceRecognitionListener)}
 * to get the <code>VoiceToTextProvider</code> object.</li>
 * <li>Application shall start voice recognition
 * i.e.{@link VoiceToTextProvider#start()}</li>
 *
 * <li>Engine will notify voice events to application
 * {@link VoiceRecognitionListener#onVoiceEvents(VoiceToTextProvider, byte)}
 * </li>
 * <li>Engine will notify voice response data to application
 * {@link VoiceRecognitionListener#onVoiceResponse(VoiceToTextProvider, VoiceRecognitionResponse)}.
 * If response status is {@link ResponseStatus#STATUS_SUCCESS} application shall
 * call {@link VoiceRecognitionResponse#getTranacriptionList())} method to
 * retrieve the result item list.</li>
 * <li>If {@link VoiceRecognitionResponse#isFinalResponse()} is true,
 * application has to call {@link VoiceRecognitionResponse#getAction()} which
 * returns <code>Action</code> object, and {@link Action#getActionType()} to get
 * action type. Based on action type application has to take action</li>
 * <li>Engine will notify voice command response to application via
 * {@link VoiceRecognitionListener#onVoiceCommand(VoiceToTextProvider,VoiceCommandResponse)}
 * if setVoiceCommandFlag(Action#ACTION_TYPE_VOICE_COMMAND); set</li>
 * </ol>
 * </p>
 *
 * <p>
 * <strong>Please Note:</strong> <br>
 * Application programmers should be aware that there are limited number of
 * session that can be kept opened. Hence they must use the provider objects in
 * an efficient way. </br>
 * </p>
 *
 * @see VoiceToTextProvider
 * @see VoiceRecognitionRequestInfo
 * @see VoiceRecognitionListener
 *
 */
public abstract class VoiceServiceManager {
	/*
	 * Instance of ASRManager
	 */
	private static VoiceServiceManager _Instance = null;

	/*
	 * Protected constructor
	 */
	protected VoiceServiceManager() {
		/* Default constructor */
	}

	/**
	 * <code>VoiceServiceManager</code> class is a singleton, so do not allow
	 * access to constructor but do offer a <code>getInstance()</code> method.
	 *
	 * <p>
	 * Application can get the instances of <code>VoiceToTextProvider</code>
	 * using
	 * {@link #getVoiceToTextProvider(VoiceRecognitionRequestInfo, VoiceRecognitionListener)}
	 * </p>
	 *
	 * @return The instance of <code>VoiceServiceManager</code>.
	 */

	public static VoiceServiceManager getInstance() {
		if (_Instance == null) {
			_Instance = new VoiceServiceManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to get the <code>VoiceToTextProvider</code> object. Each object of
	 * <code>VoiceToTextProvider</code> is an unique instance of Voice
	 * recognition session. In-order to have multiple global search session
	 * active at same time, application needs to get different object and needs
	 * to handle callback/further operations accordingly.
	 *
	 * @param requestObj
	 *            Request info object i.e. {@link VoiceRecognitionRequestInfo}
	 * @param listener
	 *            Listener object on which operation info will be returned back
	 *            i.e. {@link VoiceRecognitionListener}
	 *
	 * @throws IllegalArgumentException
	 *             If the input parameters are null or all mandatory parameters
	 *             not set.
	 *
	 * @return <code>VoiceToTextProvider</code> object.
	 */
	public abstract VoiceToTextProvider getVoiceToTextProvider(VoiceRecognitionRequestInfo requestObj,
			VoiceRecognitionListener listener);
}
