//[FEATURE_DRM_SUPPORT_START]//
/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  SACStatusImpl.java
 *  Author              :  Bharathi
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.videoguard;

import com.nds.epg.videoguard.SACStatus;
import com.nds.epg.videoguard.VideoGuardException;

public class SACStatusImpl implements SACStatus {

	private int sacStatus;

	public SACStatusImpl() {
		sacStatus = 0;
	}
	
	public SACStatusImpl(final int status) {
		sacStatus = status;
	}

	public int getStatus() {
		return sacStatus;
	}

	public String getText() throws VideoGuardException{
		 return new VideoGuardMessageImpl(sacStatus).getText();
	}
}

//[FEATURE_DRM_SUPPORT_END]//


