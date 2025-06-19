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
 *  File Name           :  AppInfoImpl.java
 *  Author              :  Amit Bhakuni
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;
/**
 * Interface for application to set it's Id's, which will be used by Speech recognition server
 * for  authentication. If information passed are not valid then server will throw
 * {@link ResponseStatus#STATUS_UNAUTHORIZED} error via {@link VoiceRecognitionListener } on {@link VoiceToTextProvider#start()}
 *
 */
public class AppInfo {
	/**
	 * Application specific key
	 */
	private String key;

	/**
	 * Application specific id
	 */
	private String id;

	/**
	 * Method to set unique application id required by remote server for authentication
	 *
	 * @param id
	 */
	public void setAppId(String id) {
		if (id == null) {
			throw new IllegalArgumentException();
		}
		this.id = id;
	}

	/**
	 * Method to set unique application key required by remote server for authentication
	 *
	 * @param key
	 */
	public void setAppKey(String key) {
		if (key == null) {
			throw new IllegalArgumentException();
		}
		this.key = key;
	}

	/**
	 *
	 * Method to get application id string set previously using {@link #setAppId(String)}
	 *
	 * @return app id
	 */
	public String getAppId() {
		return id;
	}

	/**
	 * Method to get application key string, set previously {@link #setAppKey(String)}
	 *
	 * @return app key
	 */
	public String getAppKey() {
		return key;
	}
}
