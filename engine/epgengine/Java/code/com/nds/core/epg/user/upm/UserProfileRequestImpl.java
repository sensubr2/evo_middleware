//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.user.upm
 *  File Name           :  UserProfileRequestImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile Request information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import com.nds.epg.user.upm.UserProfileException;
import com.nds.epg.user.upm.UserProfileProperty;
import com.nds.epg.user.upm.UserProfileRequest;
import com.nds.epg.user.upm.UserProfileRequestListener;
import com.nds.epg.user.upm.UserProfileResponseEvent;

/**
 * <code>UserProfileRequestImpl</code> provides implementation for the
 * UserProfileRequest object.
 */
public class UserProfileRequestImpl implements UserProfileRequest {

	private UserProfileProperty[] property;
	private UserProfileRequestListener reqListener;
	private UserProfileRequestHandler handler;
	private long requestHandle;
	private int requestType;
	private int requestState;

	/**
	 * Invalid handle value
	 */
	public static final int INVALID_HANDLE = 0xFFFFFFFF;

	/**
	 * Internal error mapping for STATUS error/not ok
	 */
	private static final int STATUS_NOT_OK = 2;

	/**
	 * Internal error mapping for STATUS network not connected
	 */
	private static final int STATUS_NETWORK_NOT_CONNECTED = 3;

	/**
	 * Internal error mapping for STATUS invalid parameter
	 */
	private static final int STATUS_INVALID_PARAMETER = 4;

	/**
	 *Internal error mapping for STATUS SAC failure
	 */
	private static final int STATUS_SAC_FAILURE = 5;

	/**
	 * Variable maintaining the status as initial
	 */
	private static final int STATE_INITIAL = 1;

	/**
	 * Variable maintaining the status as request in progress
	 */
	private static final int STATE_REQUEST_IN_PROGRESS = 2;

	/**
	 * Variable maintaining the status as Response available
	 */
	private static final int STATE_RESPONSE_AVAILABLE = 3;

	/**
	 * Variable maintaining the status as destroyed
	 */
	private static final int STATE_DESTROYED = 4;

	UserProfileRequestImpl(final int type, final UserProfileProperty[] property) {
		this.property = property;
		this.requestType = type;
		this.requestHandle = INVALID_HANDLE;
		this.requestState = STATE_INITIAL;
		this.reqListener = null;
		this.handler = new UserProfileRequestHandler();
	}

	public int getType() {
		return this.requestType;
	}

	public UserProfileProperty[] getUserProfileProperty() {
		return this.property;
	}

	public int send() throws UserProfileException {
		if (this.requestState == STATE_REQUEST_IN_PROGRESS) {
			throw new UserProfileException(
					UserProfileException.REQUEST_IN_PROGRESS);
		} else if (this.requestState != STATE_INITIAL) {
			throw new UserProfileException(
					UserProfileException.INVALID_OPERATION);
		}

		/* Update the reqyest state to request in progress */
		this.requestState = STATE_REQUEST_IN_PROGRESS;

		final int status = natSend();

		throwUserProfileExceptionFromReturnStatus(status);

		if (status == UserProfileRequest.STATUS_SYNCHRONOUS) {
			this.requestState = STATE_RESPONSE_AVAILABLE;
		}

		return status;
	}

	public void cancel() throws UserProfileException {
		if (this.requestState != STATE_REQUEST_IN_PROGRESS) {
			throw new UserProfileException(
					UserProfileException.INVALID_OPERATION);
		}
		final int status = natCancel();
		this.requestState = STATE_DESTROYED;
		throwUserProfileExceptionFromReturnStatus(status);
	}

	public void destroy() throws UserProfileException {
		final int status = natDestroy();
		this.requestState = STATE_DESTROYED;
		throwUserProfileExceptionFromReturnStatus(status);
	}

	public void registerUserProfileRequestListener(
			final UserProfileRequestListener reqListener) {
		if (reqListener == null) {
			throw new IllegalArgumentException();
		}

		this.reqListener = reqListener;
	}

	/*
	 * Method to throw the appropriate UserProfileException corresponding to the
	 * return status returned from the native.
	 */
	private void throwUserProfileExceptionFromReturnStatus(final int retVal)
			throws UserProfileException {

		switch (retVal) {
		case STATUS_NOT_OK:
			throw new UserProfileException(UserProfileException.FAILED);

		case STATUS_NETWORK_NOT_CONNECTED:
			throw new UserProfileException(
					UserProfileException.NETWORK_NOT_CONNECTED);

		case STATUS_INVALID_PARAMETER:
			throw new UserProfileException(
					UserProfileException.INVALID_PARAMETER);

		case STATUS_SAC_FAILURE:
			throw new UserProfileException(UserProfileException.SAC_FAILURE);
			
		default:
			break;
		}
	}

	/*
	 * Method to throw the appropriate UserProfileException based on the
	 * request object.
	 */
	public void validateRequestObject() throws UserProfileException {
		switch (this.requestState) {
			case STATE_INITIAL:
			case STATE_DESTROYED:
				throw new UserProfileException(
					UserProfileException.INVALID_OPERATION);
			case STATE_REQUEST_IN_PROGRESS:
				throw new UserProfileException(
					UserProfileException.REQUEST_IN_PROGRESS);
			default:
				break;
		}
	}

	/* Internal class for maintaining listener */
	private class UserProfileRequestHandler {

		/* Method will be triggered from Native */
		public void requestStatus(final UserProfileRequest request) {
			final UserProfileResponseEvent responseEvent = new UserProfileResponseEventImpl(
					request);

			// Update the request completed flag.
			requestState = STATE_RESPONSE_AVAILABLE;

			if (reqListener != null) {
				reqListener.notifyResponse(responseEvent);
			}
		}

		/**
		 * Protected constructor
		 */
		protected UserProfileRequestHandler() {
			/* Empty constructor */
		}
	}

	/* Native methods */
	private native int natSend();

	private native int natCancel();

	private native int natDestroy();
}
//[FEATURE_DUPM_SUPPORT_END]//

