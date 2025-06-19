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
 *  File Name           :  VoiceCommandParam.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <p>
 * <code>VoiceCommandParam</code> interface holds the voice command parameter
 * received.
 * </p>
 *
 */
public interface VoiceCommandParam {

	/**
	 * Name of the parameter received.
	 * 
	 * @return parameter name as String
	 */
	public String getParamName();

	/**
	 * Type of the parameter.
	 * 
	 * Possible values are "LCN", "CNAME", "NAME", "SERVICE_ID", "EVENT_ID",
	 * "VOD_ID", "RECORD_ID", "SCREEN_NAME", "CLASSIF_NAME", "CLASSIF_KEY"
	 * 
	 * @return parameter type as String
	 */
	public String getParamType();

	/**
	 * Method to get the parameter value.
	 * 
	 * {@link Locator} object will be returned when {@link #getParamType()} is
	 * "SERVICE_ID" or "EVENT_ID" or "VOD_ID" or "RECORD_ID"
	 * 
	 * @return Locator object or String object.
	 */
	public Object getParamValue();
}
