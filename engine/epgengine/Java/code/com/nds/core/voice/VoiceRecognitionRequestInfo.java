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
 *  File Name           :  VoiceRecognitionRequestInfo.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.core.voice.VoiceRecognitionRequestInfoImpl;

/**
 * <code>VoiceRecognitionRequestInfo</code> provides an interface to the
 * application to set mandatory and optional parameter required for
 * <cod>VoiceToTextProvider</code>;
 */
public abstract class VoiceRecognitionRequestInfo {

	/**
	 * Invalid voice device
	 */
	public static final byte VOICE_DATA_DEVICE_INVALID = 0;

	/**
	 * RF4CE voice device
	 */
	public static final byte VOICE_DATA_DEVICE_RF4CE = 1;

	/** Voice data paramter type mask **/
	public static final long VR_PARAM_MASK_NONE = 0x000000;

	public static final long VR_PARAM_MASK_AUDIO_INPUT_DEVICE = 0x000001;

	public static final long VR_PARAM_MASK_DICTATION_LANG = 0x000002;

	public static final long VR_PARAM_MASK_CLIENT_ID = 0x000004;

	public static final long VR_PARAM_MASK_APP_INFO = 0x000008;

	public static final long VR_PARAM_MASK_APP_NAME = 0x0000010;

	public static final long VR_PARAM_MASK_APP_VERSION = 0x0000020;

	/**
	 * Method to get the <code>VoiceRecognitionRequestInfo</code> object with
	 * default values.
	 *
	 * @return <code>VoiceRecognitionRequestInfo</code> object.
	 *
	 */
	public static VoiceRecognitionRequestInfo getVoiceRecognitionRequestInfo() {
		return new VoiceRecognitionRequestInfoImpl();
	}

	/**
	 * Method to set audio input device
	 *
	 * <p>
	 * <br>
	 * <b>NOTE:</b> This is a <b>optional</b> field. T This field indicates
	 * which device is providing audio </br>
	 * The supported values are {@link #VOICE_DATA_DEVICE_RF4CE}
	 * </p>
	 *
	 * @param inputDevice
	 *            identify audio device
	 *
	 * @throws IllegalArgumentException
	 *             If the invalid input device passed.
	 *
	 */
	public abstract void setAudioInputDevice(int inputDevice);

	/**
	 * This method set the dictation language.
	 *
	 * <p>
	 * <br>
	 * <b>NOTE:</b> This is a <b>mandatory</b> field that shall be provided by
	 * application. If this value is not set
	 * {@link VoiceServiceManager#getVoiceToTextProvider (VoiceRecognitionRequestInfo, VoiceRecognitionListener)}
	 * method will throw VoiceRecognitionException.
	 * </p>
	 *
	 * @param languageCode
	 *            To identify the search language {@link #ISO639Lang}.
	 *
	 * @throws IllegalArgumentException
	 *             If the passed string is null.
	 */
	public abstract void setPreferredDictationLanguage(String languageCode);

	/**
	 * This method set box unique ID, it can be smart card id / house hold ID /
	 * UUID
	 *
	 * <p>
	 * <br>
	 * <b>NOTE:</b> This is a <b>optional</b> field </br>
	 * </p>
	 *
	 * @throws IllegalArgumentException
	 *             If the passed object is null.
	 * @param clientId
	 *            string
	 */
	public abstract void setClientId(String clientId);

	/**
	 * This method set Application information.
	 *
	 * <p>
	 * <br>
	 * <b>NOTE:</b> This is a <b>optional</b> field Application can get AppInfo
	 * object using {@link VoiceServiceManager#getAppInfo()}</br>
	 * </p>
	 *
	 * @param appInfo
	 *
	 * @throws IllegalArgumentException
	 *             If the passed object is null.
	 */
	public abstract void setAppInfo(AppInfo appInfo);

	/**
	 * Method to set Appname
	 *
	 * @throws IllegalArgumentException
	 *             If the passed string is null or empty.
	 */
	public abstract void setAppName(String appName);

	/**
	 * Method to set version of the application
	 *
	 * @throws IllegalArgumentException
	 *             If the passed string is null or empty.
	 */
	public abstract void setAppVersion(String appVersion);

	/**
	 * Method to set the voice command flag if application needs voice
	 * command.<br>
	 * 
	 * Possible values are {@link Action#ACTION_TYPE_VOICE_COMMAND} or
	 * {@link Action#ACTION_TYPE_SEARCH}
	 * 
	 * If flag set to {@link Action#ACTION_TYPE_VOICE_COMMAND} then the Voice
	 * response will be passed to <br>
	 * VCPWS (Voice Command Parsing Web Server) and the response will <br>
	 * be notified via
	 * {@link #VoiceRecognitionListener.onVoiceCommand(VoiceToTextProvider vTTProvider, VoiceCommandResponse response)}
	 * 
	 * default value will be {@link Action#ACTION_TYPE_SEARCH} if not set by
	 * application.
	 * 
	 * @param flag
	 * 
	 * @throws IllegalArgumentException
	 *             if flag passed other than
	 *             {@link Action#ACTION_TYPE_VOICE_COMMAND} or
	 *             {@link Action#ACTION_TYPE_SEARCH}.
	 * @throws FeatureNotSupportedException
	 *             when FEATURE_VOICE_COMMAND is not enabled
	 */
	public abstract void setVoiceCommandFlag(int flag);

	/**
	 * Method to set the VOD catalog id by Application.
	 * 
	 * This value will be used in server to access CMDC content.
	 * 
	 * @param catalogId
	 */
	public abstract void setVODCatalogId(int catalogId);

	/**
	 * Method to get the audio input device set by application
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by
	 * {@link #setAudioInputDevice(int)}, then default value of
	 * {@link #VOICE_DATA_DEVICE_INVALID} will be returned.
	 * </p>
	 *
	 * @return input device type
	 */
	public abstract int getAudioInputDevice();

	/**
	 * Method to get preferred detection language set by application.
	 * <p>
	 * <B>NOTE:</B> If not set by application using
	 * {@link #setPreferredDictationLanguage(String)}, then null will be
	 * returned.
	 * </p>
	 *
	 * @return ISO language string {@link #ISO639Lang}
	 */
	public abstract String getPreferredDictationLanguage();

	/**
	 * Method to get the client ID set by application
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setClientId(String)},
	 * then default value of null will be returned.
	 * </p>
	 *
	 * @return client ID
	 */
	public abstract String getClientId();

	/**
	 * Method to get the application info set by application
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setAppInfo()}, then
	 * null will be returned.
	 * </p>
	 *
	 * @return app info object
	 */
	public abstract AppInfo getAppInfo();

	/**
	 * Method to get the App Name set by application.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setAppName(String)},
	 * then default value of null will be returned.
	 * </p>
	 *
	 * @return appName
	 */
	public abstract String getAppName();

	/**
	 * Method to get the version of the application set by application
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setAppVersion(String)},
	 * then default value of null will be returned.
	 * </p>
	 *
	 * @return appVersion
	 */
	public abstract String getAppVersion();

	/**
	 * Method to get the voice command flag set by the application.
	 * 
	 * <p>
	 * <B>NOTE:</B> If not set by application via
	 * {@link #setVoiceCommandFlag(int)}, then default value of
	 * {@link Action#ACTION_TYPE_SEARCH} will be returned.
	 * </p>
	 * 
	 * @return voiceCommandFlag
	 */
	public abstract int getVoiceCommandFlag();

	/**
	 * Method to get the VOD catalog id set by the application.
	 * 
	 * @return vodCatalogId
	 */
	public abstract int getVODCatalogId();
}
