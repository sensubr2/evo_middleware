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
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  UserProfileRequest.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile Request information.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfileRequest</code> defines interfaces to set/get request
 * parameters corresponding to which response is expected.
 */
public interface UserProfileRequest {

	/**
	 * Request type Get
	 */
	public static final int REQUEST_TYPE_GET = 1;

	/**
	 * Request type Set
	 */
	public static final int REQUEST_TYPE_SET = 2;

	/**
	 * Request type Get most recent data. If this request type is set STB 
	 * will always try to fetch the data from UPM server, ignoring
	 * the cached data available.
	 */
	public static final int REQUEST_TYPE_GET_RECENT_DATA = 3;

	/**
	 * Constant for Synchronous response
	 */
	public static final int STATUS_SYNCHRONOUS = 0;

	/**
	 * Constant for Asynchronous response
	 */
	public static final int STATUS_ASYNCHRONOUS = 1;

	/**
	 * Method to get the request type set in this object.
	 * 
	 * @return the requestType, could be anyone of {@link #REQUEST_TYPE_GET} or
	 *         {@link #REQUEST_TYPE_SET}
	 */
	public int getType();

	/**
	 * Method to get the property info set in this object.
	 * 
	 * @return the UserProfileProperty, {@link UserProfileProperty}
	 */
	public UserProfileProperty[] getUserProfileProperty();

	/**
	 * Method to send the User profile property request.
	 * 
	 * <p>
	 * The response can be get either synchronously/asynchronously.<br>
	 * 
	 * If the return status is {@link #STATUS_ASYNCHRONOUS} then application
	 * need to wait for the response, which will be notified through <br>
	 * {@link UserProfileRequestListener#notifyResponse(UserProfileRequest)}
	 * callback method.
	 * </p>
	 * 
	 * @return either {@link #STATUS_SYNCHRONOUS} or
	 *         {@link #STATUS_ASYNCHRONOUS}
	 * 
	 * @throws UserProfileException
	 *             INVALID_OPERATION - If the same object is used which is
	 *             already used for sending a request.<br>
	 *             REQUEST_IN_PROGRESS - called when already a request is in
	 *             progress.<br>
	 *             FAILED - when failed to send the response.<br>
	 *             NETWORK_NOT_CONNECTED - request sent when network not
	 *             available.<br>
	 *             INVALID_PARAMETER - request sent for not supported inputs.
	 *             Ex. if get user user rating is not supported in lower layer
	 *             and the request called, etc.
	 *             SAC_FAILURE - If SAC was not established before send call made.
	 */
	public int send() throws UserProfileException;

	/**
	 * Method is to cancel the already sent user profile request.
	 * 
	 * @throws UserProfileException
	 *             If request was not send previously or request was already
	 *             completed.
	 */
	public void cancel() throws UserProfileException;

	/**
	 * Method to destroy User profile property request.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This is a <i><b>mandatory</b></i> call to be made
	 * by application when <code>UserProfileRequest</code> object is no longer
	 * in use. Also this has to be called after application getting the response
	 * {@link UserProfileProvider#getUserProfileResponse()}. <br>
	 * This call will ensure that the resources allocated for this object are
	 * flushed completely. <br>
	 * Once destroyed, application will not get any response, if it is in queue.
	 * <br>
	 * Application can still make use of the previous responses till those are
	 * not explicitly destroyed. This call should be made after done with the
	 * request object even though failed to get the response.
	 * </p>
	 * 
	 * @throws UserProfileException
	 *             If any error occurred while destroying the request like
	 *             Unrecognized request object or request is already destroyed
	 *             etc.
	 */
	public void destroy() throws UserProfileException;

	/**
	 * Method to register the User profile request listener.
	 * 
	 * <p>
	 * When response is available, application will be notified using this
	 * registered listener
	 * </p>
	 * 
	 * @param reqListener
	 *            {@link UserProfileRequestListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If input is null
	 */
	public void registerUserProfileRequestListener(
			UserProfileRequestListener reqListener);
}
//[FEATURE_DUPM_SUPPORT_END]//

