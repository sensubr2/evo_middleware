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
 *  File Name           :  VoiceRecognitionListener.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <p>
 * <code>VoiceRecognitionListener</code> interface is used to handle voice
 * recognition response that was triggered in response of
 * {@link VoiceToTextProvider#start()}
 * </p>
 *
 */
public interface VoiceRecognitionListener {

	/**
	 * Callback method through which engine notifies the application about the
	 * speech listening events.
	 *
	 * @param sTTProvider
	 *            <code>VoiceToTextProvider</code> object that the event belongs
	 *            to.
	 * @param events
	 *            event that will be notified using this method
	 *            {@link ResponseStatus#VOICE_DATA_EVENT_START}
	 *            {@link ResponseStatus#VOICE_DATA_EVENT_STOP}
	 *            {@link ResponseStatus#VOICE_DATA_EVENT_BEGIN_OF_SPEECH}
	 *            {@link ResponseStatus#VOICE_DATA_EVENT_CONFIRM_OF_SPEECH}
	 *            {@link ResponseStatus#VOICE_DATA_EVENT_END_OF_SPEECH}
	 *            {@link ResponseStatus#VOICE_DATA_EVENT_TRANSACTION_COMPLETED}
	 */
	public void onVoiceEvents(VoiceToTextProvider vTTProvider, byte events);

	/**
	 * Callback method through which engine notifies the application about the
	 * speech recognition response details.
	 *
	 * @param vTTProvider
	 *            <code>VoiceToTextProvider</code> object that the event belongs
	 *            to.
	 * @param result
	 *            <code>VoiceRecognitionResponse</code> object that holds
	 *            response details
	 */
	public void onVoiceResponse(VoiceToTextProvider vTTProvider, VoiceRecognitionResponse result);

	/**
	 * Callback method through which engine notifies the application about the
	 * voice command response details.
	 *
	 * @param vTTProvider
	 *            <code>VoiceToTextProvider</code> object that the event belongs
	 *            to. <br>
	 * @param response
	 *            <code>VoiceCommandResponse</code> object that holds voice
	 *            command details.<br>
	 *            The VoiceRecognitionResponse sent earlier via
	 *            onVoiceResponse(VoiceToTextProvider, VoiceRecognitionResponse)
	 *            can be retrieved via response.getVoiceRecognitionResponse()
	 */
	public void onVoiceCommand(VoiceToTextProvider vTTProvider, VoiceCommandResponse response);
}
