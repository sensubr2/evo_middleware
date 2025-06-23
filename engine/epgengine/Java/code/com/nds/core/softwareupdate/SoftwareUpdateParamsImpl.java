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
 *  Task/Module Name    :  com.nds.core.device.swupgrade
 *  File Name           :  SoftwareUpdateParamsImpl.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

/**
 * This class holds the parameters filled by the application to check the
 * updates/start the updates
 *
 */
public class SoftwareUpdateParamsImpl extends SoftwareUpdateParams {

	private int softwareUpdateMode = SoftwareUpdateProvider.NORMAL_MODE;

	protected SoftwareUpdateParamsImpl() {
	}

	public int getSoftwareUpdateMode() {
		return softwareUpdateMode;
	}

	public void setSoftwareUpdateMode(int softwareUpdateMode) {
		if(!((SoftwareUpdateProvider.NORMAL_MODE == softwareUpdateMode)
				|| (softwareUpdateMode == SoftwareUpdateProvider.FORCE_MODE)))
		{
			throw new IllegalArgumentException();
		}

		this.softwareUpdateMode = softwareUpdateMode;
	}
}

