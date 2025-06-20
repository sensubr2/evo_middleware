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
 *  File Name           :  UserProfileResponse.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Interface to deal with User Profile Response
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfileResponse</code> is used to provide interface for the
 * response for the UserProfileRequest.
 * 
 * @see UserProfileResponseStatus
 * @see UserProfilePropertyDescription
 */
public interface UserProfileResponse {

	/**
	 * Method to get the overall response status.
	 * 
	 * @return The repose status which will be any of the below, <br>
	 *         {@link UserProfileResponseStatus#SUCCESS}, <br>
	 *         {@link UserProfileResponseStatus#FAILURE}, <br>
	 *         {@link UserProfileResponseStatus#PARTIAL}, <br>
	 *         {@link UserProfileResponseStatus#AWAITING_RESPONSE}
	 */
	public int getStatus();

	/**
	 * Method to get the response of each property which was requested.
	 * 
	 * @return {@link UserProfilePropertyDescription} object
	 */
	public UserProfilePropertyDescription[] getUserProfilePropertyDescription();
}
//[FEATURE_DUPM_SUPPORT_END]//
