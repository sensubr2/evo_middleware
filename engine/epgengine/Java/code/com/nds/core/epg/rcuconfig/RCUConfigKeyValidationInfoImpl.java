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
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigKeyValidationInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.RCUConfigKeyValidationInfo;

/**
 * <p>
 * <code>RCUConfigKeyValidationInfoImpl</code> class for implementation of the
 * <code>RCUConfigKeyValidationInfo</code> interface which was used to hold the
 * RCU config key validation related information
 * </p>
 */
public class RCUConfigKeyValidationInfoImpl implements RCUConfigKeyValidationInfo {

	private String key;
	private String codeSet;
	private int totalCodeSet;
	private int currentCodeSet;
	private int validationStatus;

	protected RCUConfigKeyValidationInfoImpl() {
		this.totalCodeSet = 0;
		this.currentCodeSet = 0;
		this.codeSet = null;
		this.key = null;
		this.validationStatus = VALIDATION_STATUS_UNDEF;
	}

	public int getTotalCodeSet() {
		return this.totalCodeSet;
	}

	public int getCurrentCodeSet() {
		return this.currentCodeSet;
	}

	public String getCodeSet() {
		return this.codeSet;
	}

	public String getKey() {
		return this.key;
	}

	public int getKeyValidationStatus() {
		return this.validationStatus;
	}

	public void setKeyValidationStatus(int validationStatus) {
		if ((validationStatus != VALIDATION_STATUS_SUCCESS) && (validationStatus != VALIDATION_STATUS_FAILURE)) {
			throw new IllegalArgumentException();
		}
		this.validationStatus = validationStatus;
	}
}
