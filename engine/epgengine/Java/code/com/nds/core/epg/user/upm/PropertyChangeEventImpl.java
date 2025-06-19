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
 *  File Name           :  PropertyChangeEventImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Interface to deal with Property Change Event Implementation.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import com.nds.epg.user.upm.PropertyChangeEvent;
import com.nds.epg.user.upm.UserProfilePropertyDescription;

/**
 * <code>PropertyChangeEventImpl</code> provides implementation for the
 * PropertyChangeEvent object.
 */
public class PropertyChangeEventImpl implements PropertyChangeEvent {

	private UserProfilePropertyDescription[] propDesc;
	
	protected PropertyChangeEventImpl(final UserProfilePropertyDescription[] propDesc) {
		this.propDesc = propDesc;
	}

	public UserProfilePropertyDescription[] getUserProfilePropertyDescription() {
		return this.propDesc;
	}
}
//[FEATURE_DUPM_SUPPORT_END]//
