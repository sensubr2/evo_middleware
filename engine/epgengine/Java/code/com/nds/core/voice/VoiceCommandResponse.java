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
 *  File Name           :  VoiceCommandResponse.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <p>
 * <code>VoiceCommandResponse</code> interface holds Voice command response.
 * </p>
 *
 */
public interface VoiceCommandResponse {
	/**
	 * Method which get <code>VoiceRecognitionStatusInfo</code> object
	 *
	 * @return status info object <code>VoiceRecognitionStatusInfo</code> which
	 *         holds Voice command response status and error codes.
	 */
	public VoiceRecognitionStatusInfo getResponseStatus();

	/**
	 * Method to get the VoiceRecognitionResponse received on
	 * VoiceEventListener#onVoiceResponse(VoiceToTextProvider vTTProvider,
	 * VoiceRecognitionResponse result);
	 * 
	 * @return VoiceRecognitionResponse
	 * 
	 * @throws VoiceRecognitionException
	 *             {@link VoiceRecognitionException#VR_OPERATION_FAILED} if the
	 *             voice recognition response not available.
	 */
	public abstract VoiceRecognitionResponse getVoiceRecognitionResponse() throws VoiceRecognitionException;

	/**
	 * Method to get the Action object to perform the requested action.
	 * 
	 * @return <code>Action</code> object, If Action.getActionType() is
	 *         {@link #ACTION_TYPE_VOICE_COMMAND} then
	 *         {@link VoiceCommandAction} will be returned.
	 */
	public Action getAction();
}
