/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        		:  NDS Core EPG Engine
 *  Task/Module Name    	:  com.nds.core.util
 *  File Name           		:  FeatureConfig.java
 *  Author              			:  Riteshg
 *  Originated          		:
 *  Description			:
 *
 ******************************************************************************/
//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_START]//

package com.nds.core.util;

import com.nds.epg.appbase.JNI;

/**
 * This class <code>FeatureConfig</code> contains the feature name and
 * and feature state of each feature. The feature name can be obtained by
 * the getter method. The feature state can be obtained through getter method
 * and can be set through setter method.
 *
 */
public class FeatureConfig {

	/*
	 * Represents feature name for the xdebug feature
	 */
	private String featureName;
	
	/*
	 * Represents feature state of the xdebug feature
	 */
	private boolean featureState;

	/**
	 * protected constructor, initialise the name as blank and state with false
	 *
	 */
	protected FeatureConfig() {
		this.featureName = "";
		this.featureState = false;
	}

	/**
	 * This method is to get the feature name, this method needs to be
	 * called to retrieve the feature name of the object.
	 *
	 * @return Returns the String to display the feature name.
	 *
	 */
	public String getName() {
		return featureName;
	}

	/**
	 * This method is to get the feature state, this method needs to be
	 * called to retrieve the feature state of the object.
	 *
	 * @return Returns the boolean value to display the feature state.
	 *
	 */
	public boolean getState() {
		return featureState;
	}

	/**
	 * This method is to set the feature state at a particular index in a list,
	 * this method needs to be called to set the feature state of the object
	 * accessed through a list of FeatureConfig objects.
	 *
	 */
	public void setState(boolean state){
		this.featureState = state;
	}
}

//[FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT_END]//
