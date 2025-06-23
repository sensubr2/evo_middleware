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
 *  File Name           :  UserProfileResponseEvent.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         : Interface to deal with User Profile Response Status
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfileResponseEvent</code> provides interface to application to
 * get the request status
 */
public interface UserProfileResponseEvent {
	/**
	 * Method to get the request object which response is expected.
	 * 
	 * @return {@link UserProfileRequest} object
	 */
	public UserProfileRequest getRequest();
}
//[FEATURE_DUPM_SUPPORT_END]//
