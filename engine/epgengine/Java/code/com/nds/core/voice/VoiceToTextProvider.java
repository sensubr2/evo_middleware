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
 *  File Name           :  VoiceToTextProvider.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

/**
 * <p>
 * <code>VoiceToTextProvider</code> abstracts all the Voice to text conversion
 * related functionality.
 * </p>
 *
 * <p>
 * <ol>
 * <li>Application can start/stop or close the Voice to text provider by calling
 * {@link #start()}/{@link #stop()} or {@link #dispose()}</li>
 * <li>Response <code> VoiceRecognitionResponse <code> will be notified to
 * Application using the <code>VoiceRecognitionListener</code></li>
 * <li>Application can get the <code>TranscriptionList</code> by calling
 * {@link VoiceRecognitionResponse#getTranscriptionList()}</li>
 * </ol>
 * </p>
 *
 * <p>
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 *
 * <pre>
 * //may be on mike key event EPG has to follow below code flow
 * VoiceRecognitionRequestInfo requestInfo = {@link VoiceRecognitionRequestInfo#getVoiceRecognitionRequestInfo()};
 * requestInfo.setAudioInputDevice({@link VoiceRecognitionRequestInfo#VOICE_DATA_DEVICE_RF4CE};
 * requestInfo.setPreferredDictationLanguage({@link ISO639Lang#English};
 * requestInfo.setClientId(id);
 * requestInfo.setAppInfo(info object);
 * requestInfo.setVODCatalogId(catalogId);
 * requestInfo.setVoiceCommandFlag(Action#ACTION_TYPE_VOICE_COMMAND); //application can set voice command flag if required.
 *
 * //Get the Voice to text provider object.
 * VoiceToTextProvider sttProvider = VoiceServiceManager.getInstance()
 * 		.getVoiceToTextProvider(requestInfo, VoiceRecognitionListener listener);
 *
 * // EPG start Voice recognition, on this call middleware start listening to Voice
 * sttProvider.start();
 *
 * // Engine start the Voice session with middleware and then wait for notification.
 * // progressive Voice events will be notified when STB start getting Voice input, like
 *  listener.notifyVoiceEvents(sttProvider, ResponseStatus.VOICE_DATA_EVENT_START);
 * // Voice to text response object will be notified via
 *  listener.notifyVoiceResponse(sttProvider, VoiceRecognitionResponse result);
 * // on notifyVoiceResponse notification application should call
 * // result.VoiceRecognitionStatusInfo API to fetch the transcription status.
 * listener.onVoiceCommand(sttProvider,voiceCommandResponse);
 * // This will be called if application set voice command flag earlier.
 * VoiceRecognitionStatusInfo statusInfo = result.getResponseStatus();
 * // On statusInfo.getResponseStatus == ResponseStatus.STATUS_SUCCESS EPG has to get result list
 * TranscriptionList list = result.getTranacriptionList();
 * // The list is an iteration and hence EPG can iterate through the list fetching
 * // the elements.
 * // on result.isFinalResponse is true, application has to get action object
 * Action action = result.getAction
 * // based on action.getActionType application has to take the corresponding action.
 * // on statusInfo.getResponseStatus == ResponseStatus.STATUS_SERVER_ERROR
 * // EPG can get specific error codes using
 *  byte errodId = statusInfo.getErrorCode();
 *
 * //If at any instant of time, if EPG want to stop the on going session
 * //may be because mike key  release event or time out.
 * sttProvider.stop();
 *
 * //When the Voice to text provider  object is no more in use, then
 * //Application should dispose() the provider object to make sure that the
 * //session is destroyed and all resources are freed properly.
 * sttProvider.dispose();
 * </pre>
 *
 * </p>
 */
public interface VoiceToTextProvider {

	/**
	 * Method to get the request info set earlier to get this
	 * VoiceToTextProvider object;
	 * 
	 * @return VoiceRecognitionRequestInfo object
	 */
	public abstract VoiceRecognitionRequestInfo VoiceRecognitionRequestInfo();

	/**
	 * Call to this API results into start listening to Voice data and
	 * transcript the Voice data, by creating new session.
	 *
	 * <p>
	 * The application needs to wait for the notification from the engine once
	 * the start is called. Application will be notified Voice status events via
	 * VoiceRecognitionListener.notifyVoiceEvents() and transcription info via
	 * VoiceRecognitionListener.notifyVoiceResponse()
	 * </p>
	 *
	 * @throws VoiceRecognitionException
	 *             {@link VoiceRecognitionException#VR_PREVIOUS_SESSION_ACTIVE}
	 *             If already a session is in progress
	 *             {@link VoiceRecognitionException#VR_OPERATION_FAILED} If the
	 *             start operation fails.<br>
	 */
	public abstract void start() throws VoiceRecognitionException;

	/**
	 * Call to this API results into stop receiving/listening Voice input from
	 * user.
	 *
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * After this call application will not receive notification
	 * VoiceRecognitionListener.notifyVoiceEvents() but may continue receiving
	 * VoiceRecognitionListener.notifyVoiceResponse();
	 * </ol>
	 * </p>
	 * 
	 * @throws VoiceRecognitionException
	 *             {@link VoiceRecognitionException#VR_SESSION_NOT_STARTED_PREVIOUSLY}
	 *             If the session was not initiated previously <br>
	 *             {@link VoiceRecognitionException#VR_OPERATION_FAILED If the
	 *             stop operation fails.<br>
	 */
	public abstract void stop() throws VoiceRecognitionException;

	/**
	 * Method to destroy the provider session.
	 * <p>
	 * <b>[Note]:</b> This is the must to call method after Voice recognition
	 * over. This will free up the resources which was allocated for this
	 * session.
	 * </p>
	 *
	 * @throws VoiceRecognitionException
	 *
	 *             {@link VoiceRecognitionException#VR_SESSION_NOT_STARTED_PREVIOUSLY}
	 *             If the session was not initiated previously <br>
	 *             {@link VoiceRecognitionException#VR_OPERATION_FAILED If the
	 *             stop operation fails.<br>
	 */
	public abstract void dispose() throws VoiceRecognitionException;
}
