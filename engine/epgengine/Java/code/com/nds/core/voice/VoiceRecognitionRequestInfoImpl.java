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
 *  File Name           :  VoiceRecognitionRequestInfoImpl.java
 *  Author              :  Amit Bhakuni
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.core.FeatureNotSupportedException;

public class VoiceRecognitionRequestInfoImpl extends
		VoiceRecognitionRequestInfo {

	/* AppInfo instance */
	private AppInfo appInfo;

	/* Unique client id */
	private String clientId;

	/* identify appName */
	private String appName;

	/* identify appName */
	private String appVersion;

	/* ISO639Lang */
	private String langCode;

	/* Holds mask for all parameter are set by application. */
	long paramMask;

	/* identify audio device */
	private int inputDevice;
	
	private int voiceCommandFlag;
	
	private int vodCatalogId;

	/* default constructor */
	protected VoiceRecognitionRequestInfoImpl() {
		this.inputDevice = VOICE_DATA_DEVICE_INVALID;
		this.appInfo = null;
		this.langCode = null;
		this.clientId = null;
		this.appName = null;
		this.appVersion = null;
		this.paramMask = VoiceRecognitionRequestInfo.VR_PARAM_MASK_NONE;
		this.voiceCommandFlag = 0;
		this.vodCatalogId = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.voice.VoiceRecognitionRequestInfo#setAudioInputDevice(byte
	 * inputDevice)
	 */
	public void setAudioInputDevice(int inputDevice) {
		if (inputDevice != VOICE_DATA_DEVICE_RF4CE) {
			throw new IllegalArgumentException();
		}
		this.inputDevice = inputDevice;
		this.paramMask |= VoiceRecognitionRequestInfo.VR_PARAM_MASK_AUDIO_INPUT_DEVICE;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.voice.VoiceRecognitionRequestInfo#setPreferredDictationLanguage
	 * (String languageCode)
	 */
	public void setPreferredDictationLanguage(String languageCode) {
		if (languageCode == null) {
			throw new IllegalArgumentException();
		}

		this.langCode = languageCode;
		this.paramMask |= VoiceRecognitionRequestInfo.VR_PARAM_MASK_DICTATION_LANG;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#setClientId(String
	 * clientId)
	 */
	public void setClientId(String clientId) {
		if (clientId == null) {
			throw new IllegalArgumentException();
		}
		this.clientId = clientId;
		this.paramMask |= VoiceRecognitionRequestInfo.VR_PARAM_MASK_CLIENT_ID;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#setAppInfo(AppInfo
	 * appInfo)
	 */
	public void setAppInfo(AppInfo appInfo) {
		if (appInfo == null) {
			throw new IllegalArgumentException();
		}
		this.appInfo = appInfo;
		this.paramMask |= VoiceRecognitionRequestInfo.VR_PARAM_MASK_APP_INFO;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#setAppName(String
	 * appName)
	 */
	public void setAppName(String appName) {
		if ((appName == null) || (appName.length() == 0)) {
			throw new IllegalArgumentException();
		}
		this.appName = appName;
		this.paramMask |= VoiceRecognitionRequestInfo.VR_PARAM_MASK_APP_NAME;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#setAppVersion(String
	 * appName)
	 */
	public void setAppVersion(String appVersion) {
		if ((appVersion == null) || (appVersion.length() == 0)) {
			throw new IllegalArgumentException();
		}
		this.appVersion = appVersion;
		this.paramMask |= VoiceRecognitionRequestInfo.VR_PARAM_MASK_APP_VERSION;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#getAudioInputDevice()
	 */
	public int getAudioInputDevice() {
		return inputDevice;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.voice.VoiceRecognitionRequestInfo#getPreferredDictationLanguage
	 * ()
	 */
	public String getPreferredDictationLanguage() {
		return langCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#getClientId()
	 */
	public String getClientId() {
		return clientId;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#getAppInfo()
	 */
	public AppInfo getAppInfo() {
		return appInfo;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#getAppName()
	 */
	public String getAppName() {
		return appName;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.voice.VoiceRecognitionRequestInfo#getAppVersion()
	 */
	public String getAppVersion() {
		return appVersion;
	}

	public void setVoiceCommandFlag(int flag) {
//[FEATURE_VOICE_COMMAND_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if ((flag < Action.ACTION_TYPE_SEARCH) || (flag > Action.ACTION_TYPE_VOICE_COMMAND)) {
				throw new IllegalArgumentException();
			}
		} else
//[FEATURE_VOICE_COMMAND_END]//
		if (flag != Action.ACTION_TYPE_SEARCH) {
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_VOICE_COMMAND);
		}
		voiceCommandFlag = flag;
	}

	public int getVoiceCommandFlag() {
		return voiceCommandFlag;
	}

	public void setVODCatalogId(int catalogId) {
		vodCatalogId = catalogId;
	}

	public int getVODCatalogId() {
		return vodCatalogId;
	}
}
