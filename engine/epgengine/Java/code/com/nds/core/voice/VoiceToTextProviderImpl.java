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
 *  File Name           :  VoiceToTextProviderImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.epg.appbase.JNI;

public class VoiceToTextProviderImpl implements VoiceToTextProvider {

	/*
	* Instance of VoiceRecognitionRequestInfo class
	*/
	private VoiceRecognitionRequestInfo vrRequestInfo = null;

	/*
	* Private class instance to handle the notification.
	*/
	private VRResponseHandler voiceResponseHandler = null;

	/*
	* session handler.
	*/
	private long sessionHandler;

	/*
	* Constant for indicating the INVALID Handler.
	*/
	private static final long INVALID_HANDLER = 0;

	/*
	* Constant for indicating the response type
	*/
	private static final byte VOICE_EVENTS = 1;

	/*
	* Constant for indicating the voice response type
	*/
	private static final byte VOICE_RESPONSE = 2;
	
	/*
	* Constant for indicating the voice command response type
	*/
	private static final byte VOICE_COMMAND = 3;

	protected VoiceToTextProviderImpl(VoiceRecognitionRequestInfo VRRequestInfo,
			VoiceRecognitionListener listener) {
		ValidateRequestInfo(VRRequestInfo);
		this.vrRequestInfo = VRRequestInfo;
		this.voiceResponseHandler = new VRResponseHandler(listener);
		this.sessionHandler = INVALID_HANDLER;
	}

	/*
	 * Method to verify all mandatory parameter are set
	 */
	private void ValidateRequestInfo(VoiceRecognitionRequestInfo VRRequestInfo) {
		long parameterMask = ((VoiceRecognitionRequestInfoImpl)VRRequestInfo).paramMask;
		if ((parameterMask & VoiceRecognitionRequestInfo.VR_PARAM_MASK_DICTATION_LANG) !=
				VoiceRecognitionRequestInfo.VR_PARAM_MASK_DICTATION_LANG) {
			throw new IllegalArgumentException();
		}
	}

	/*
	* Private globalSearchHandler class to handle the notifications.
	*
	*/
	private class VRResponseHandler {
		/*
		 * Listener for notifying application of the global search status
		 */
		private VoiceRecognitionListener listener = null;

		private VoiceRecognitionResponse vrResponse = null;

		public void response(final byte responseType, VoiceToTextProvider provider, final byte event, final byte status,
				final byte errorCode) {
			if (null != listener) {
				if (responseType == VOICE_EVENTS) {

					listener.onVoiceEvents(provider, event);

				} else if (responseType == VOICE_RESPONSE) {
					if (status == ResponseStatus.STATUS_SUCCESS) {
						vrResponse = getVRResponseData(status, ResponseStatus.VOICE_ERROR_RESP_ID_INVALID);
					} else {
						vrResponse = new VoiceRecognitionResponseImpl(
								new VoiceRecognitionStatusInfoImpl(status, errorCode));
					}
					listener.onVoiceResponse(provider, vrResponse);
				}
//[FEATURE_VOICE_COMMAND_START]//
				else if (responseType == VOICE_COMMAND) {

					VoiceCommandResponse response = null;
					VoiceRecognitionStatusInfo statusInfo = null;
					VoiceCommandAction action = null;

					if (status == ResponseStatus.STATUS_SUCCESS) {

						/* Create the VoiceCommandParam object and initialize */
						VoiceCommandParam[] param = new VoiceCommandParam[0];
						final int numParam = natGetNumVoiceCommandListParam();
						if (numParam > 0) {
							param = new VoiceCommandParam[numParam];
							for (int i = 0; i < numParam; i++) {
								param[i] = new VoiceCommandParamImpl();
							}
						}

						/* Fill the VoiceCommandAction object */
						action = new VoiceCommandActionImpl(param);
						final int ret = natFillVoiceCommandActionInfo(action);
						if (ret == JNI.OK) {
							statusInfo = new VoiceRecognitionStatusInfoImpl(status, errorCode);
						} else {
							/*
							 * Return failure if failed to fill
							 * VoiceCommandAction object
							 */
							action = null;
							statusInfo = new VoiceRecognitionStatusInfoImpl(ResponseStatus.STATUS_FAILED,
									ResponseStatus.VOICE_ERROR_RESP_ID_INVALID);
						}
					} else {
						statusInfo = new VoiceRecognitionStatusInfoImpl(status, errorCode);
					}
					response = new VoiceCommandResponseImpl(action, statusInfo, vrResponse);
					listener.onVoiceCommand(provider, response);
				}
//[FEATURE_VOICE_COMMAND_END]//
			}
		}

		/**
		 * protected constructor
		 *
		 * @param listner
		 *            VoiceRecognitionListener
		 */
		protected VRResponseHandler(
				final VoiceRecognitionListener listener) {
			this.listener = listener;
		}

		private VoiceRecognitionResponseImpl getVRResponseData(byte status, byte errorCode) {
			VoiceRecognitionResponseImpl response = null;
//[FEATURE_VOICE_RECOGNITION_START]//
			boolean isFinal = natGetFinalResponseFlag();
			String responseLang = natGetLanguage();
			response = new VoiceRecognitionResponseImpl(
								new TranscriptionListImpl(sessionHandler),
								new VoiceRecognitionStatusInfoImpl(status, errorCode),
								responseLang, isFinal);
//[FEATURE_VOICE_RECOGNITION_END]//
			return response;
		}
	}

	/*
	* (non-Javadoc)
	*
	* @see com.nds.core.voice.VoiceToTextProvider#start();
	*/

	public void start() throws VoiceRecognitionException {
		int ret = NativeStatus.ERROR;
//[FEATURE_VOICE_RECOGNITION_START]//
		/* Check whether application is trying to do the start again or not. */
		 if (sessionHandler != INVALID_HANDLER) {
			throw new VoiceRecognitionException(
				 VoiceRecognitionException.VR_PREVIOUS_SESSION_ACTIVE);
		 }

		/*
		* Start the search. If session is not created, will be created at the
		* native layer.
		*/
		ret = natStart();
//[FEATURE_VOICE_RECOGNITION_END]//
		if (ret != NativeStatus.OK)
		throw new VoiceRecognitionException(VoiceRecognitionException.VR_OPERATION_FAILED);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.voice.VoiceToTextProvider#stop();
	 */
	public void stop() throws VoiceRecognitionException {
		int ret = NativeStatus.ERROR;
//[FEATURE_VOICE_RECOGNITION_START]//
		/*
		 * Check whether the session is already created or not. If not, then
		 * throw the exception.
		 */
		if (this.sessionHandler == INVALID_HANDLER) {
			throw new VoiceRecognitionException(
					VoiceRecognitionException.VR_SESSION_NOT_STARTED_PREVIOUSLY);
		}
		/* Stop the voice data. */
		ret = natStop();
//[FEATURE_VOICE_RECOGNITION_END]//

		if (ret != NativeStatus.OK)
			throw new VoiceRecognitionException(VoiceRecognitionException.VR_OPERATION_FAILED);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.voice.VoiceToTextProvider#dispose();
	 */
	public void dispose() throws VoiceRecognitionException {
		int status = NativeStatus.ERROR;
//[FEATURE_VOICE_RECOGNITION_START]//
		/*
		 * Check whether the session is already created or not. If not, then
		 * throw the exception.
		 */
		if (sessionHandler == INVALID_HANDLER) {
			throw new VoiceRecognitionException(
					VoiceRecognitionException.VR_SESSION_NOT_STARTED_PREVIOUSLY);
		}
		
		status = natCancel();
//[FEATURE_VOICE_RECOGNITION_END]//

		if (status != NativeStatus.OK) {
			throw new VoiceRecognitionException(VoiceRecognitionException.VR_OPERATION_FAILED);
		}
	}
	
	public VoiceRecognitionRequestInfo VoiceRecognitionRequestInfo() {
		return vrRequestInfo;
	}
	/* Native Methods. */
//[FEATURE_VOICE_RECOGNITION_START]//
	private native int natStart();

	private native int natStop();

	private native int natCancel();

	private native boolean natGetFinalResponseFlag();

	private native String natGetLanguage();
//[FEATURE_VOICE_RECOGNITION_END]//

//[FEATURE_VOICE_COMMAND_START]//
	private native int natGetNumVoiceCommandListParam();
	
	private native int natFillVoiceCommandActionInfo(VoiceCommandAction action);
//[FEATURE_VOICE_COMMAND_END]//
}
