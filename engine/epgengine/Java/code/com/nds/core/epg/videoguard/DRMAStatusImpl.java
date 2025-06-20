//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_START]//
/* ***************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  DRMAStatusImpl.java
 *  Author              :  Devendhiran S
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.DRMAStatus;

public class DRMAStatusImpl implements DRMAStatus {

	private int drmaStatus;

	protected DRMAStatusImpl() {
		drmaStatus = DRMA_STATUS_ERROR;
	}

	public int getStatus() {
		return drmaStatus;
	}
}
//[FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT_END]//
