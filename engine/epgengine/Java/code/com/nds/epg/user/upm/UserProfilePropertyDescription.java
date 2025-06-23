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
 *  File Name           :  UserProfilePropertyDescription.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Manage User Profile property response information.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfilePropertyDescription</code> defines interfaces to get the
 * status and property information corresponding to which response is expected.
 * 
 */
public interface UserProfilePropertyDescription {
	/**
	 * Method to get the response status for the specific property.
	 * 
	 * @return The repose status which will be any of the below, <br>
	 *         {@link UserProfileResponseStatus#SUCCESS}, <br>
	 *         {@link UserProfileResponseStatus#AWAITING_RESPONSE}, <br>
	 *         {@link UserProfileResponseStatus#ERROR_UNAUTHORIZED}, <br>
	 *         {@link UserProfileResponseStatus#ERROR_FORBIDDEN}, <br>
	 *         {@link UserProfileResponseStatus#ERROR_INTERNAL_SERVER_ERROR}, <br>
	 *         {@link UserProfileResponseStatus#ERROR_SERVICE_UNAVAILABLE}
	 * 
	 * @see UserProfileResponseStatus
	 */
	public int getStatus();

	/**
	 * Get the User profile property response
	 * 
	 * @return UserProfileProperty
	 */
	public UserProfileProperty getUserProfileProperty();
}
//[FEATURE_DUPM_SUPPORT_END]//
