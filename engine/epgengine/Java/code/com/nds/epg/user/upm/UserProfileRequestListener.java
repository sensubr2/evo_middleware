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
 *  File Name           :  UserProfileRequestListener.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Interface to deal with User Profile Manager
 *                        Request listener
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfileRequestListener</code> interface is used to handle User
 * profile response events that are triggered to indicate the status of the
 * request.
 * 
 * <P>
 * Application will get notified with the registered listener via
 * {@link UserProfileRequest#registerUserProfileRequestListener(UserProfileRequestListener)}
 * <br>
 * On receiving the callback, application need to get the status object via <br>
 * {@link UserProfileProvider#getUserProfileResponse(UserProfileRequest)}
 * </P>
 * 
 * @see UserProfileResponseEvent
 */
public interface UserProfileRequestListener {

	/**
	 * Callback method that notifies application with the response event.
	 * 
	 * @param responseEvent
	 *            response event which contains request object i.e.
	 *            {@link UserProfileRequest}
	 * 
	 * @see UserProfileResponseEvent
	 * @see UserProfileRequest
	 */
	public void notifyResponse(final UserProfileResponseEvent responseEvent);
}
//[FEATURE_DUPM_SUPPORT_END]//
