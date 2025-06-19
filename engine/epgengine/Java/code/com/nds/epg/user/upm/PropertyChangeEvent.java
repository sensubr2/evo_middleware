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
 *  File Name           :  PropertyChangeEvent.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         : Interface to deal with User Property change event
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

public interface PropertyChangeEvent {
	/**
	 * Method to get the response of each property which was modified.
	 * 
	 * @return {@link UserProfilePropertyDescription} object
	 */
	public UserProfilePropertyDescription[] getUserProfilePropertyDescription();
}
//[FEATURE_DUPM_SUPPORT_END]//	