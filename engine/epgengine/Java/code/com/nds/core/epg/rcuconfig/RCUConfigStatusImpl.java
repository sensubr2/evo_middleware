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
 *  File Name           :  RCUConfigStatusImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.rcuconfig.*;

/**
 * <p>
 * <code>RCUConfigStatusImpl</code> class for implementation of the
 * <code>RCUConfigStatus</code> interface which was used to hold the RCU config
 * status information
 * </p>
 */
public class RCUConfigStatusImpl implements RCUConfigStatus {

	private RCUConfigError rcuConfigError;
	private int status;
	private int restoreStatus;

	protected RCUConfigStatusImpl() {
		this.status = FAILURE;
		this.restoreStatus = RESTORE_STATUS_UNDEF;
		this.rcuConfigError = new RCUConfigError();
	}

	public int getStatus() {
		return this.status;
	}

	public int getRestoreStatus() {
		return this.restoreStatus;
	}

	public RCUConfigError getRCUConfigError() {
		return this.rcuConfigError;
	}
}
