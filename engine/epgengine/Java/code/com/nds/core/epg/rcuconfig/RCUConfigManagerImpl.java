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
 *  File Name           :  RCUConfigManagerImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.epg.rcuconfig;

import com.nds.epg.appbase.JNI;
import com.nds.epg.rcuconfig.RCUConfigError;
import com.nds.epg.rcuconfig.RCUConfigException;
import com.nds.epg.rcuconfig.RCUConfigListener;
import com.nds.epg.rcuconfig.RCUConfigManager;
import com.nds.epg.rcuconfig.RCUConfigProvider;
import com.nds.epg.rcuconfig.RCUConfigRequestInfo;
import com.nds.epg.rcuconfig.RCUConfigStatus;

/**
 * <p>
 * <code>RCUConfigManagerImpl</code> class for implementation of the
 * <code>RCUConfigManager</code> abstract class which was used to hold the RCU
 * config related information
 * </p>
 */
public class RCUConfigManagerImpl extends RCUConfigManager {

	public RCUConfigRequestInfo createRCUConfigRequestInfo() {
		return new RCUConfigRequestInfoImpl();
	}

	public RCUConfigProvider getRCUConfigProvider(RCUConfigRequestInfo requestInfo, RCUConfigListener listener) {
		return new RCUConfigProviderImpl(requestInfo, listener);
	}

	public void triggerRCUProperties(RCUConfigRequestInfo requestInfo) throws RCUConfigException {
		RCUConfigError rcuConfigError = new RCUConfigError();
		final int ret = natTriggerRCUProperties(requestInfo.getRemoteAddress(), rcuConfigError);

		if (ret != JNI.OK) {
			throw new RCUConfigException(ret, rcuConfigError);
		}
	}

	public void resetRCUProperties() throws RCUConfigException {
		RCUConfigError rcuConfigError = new RCUConfigError();
		final int ret = natResetRCUProperties(rcuConfigError);

		if (ret != JNI.OK) {
			throw new RCUConfigException(ret, rcuConfigError);
		}
	}

	private native int natTriggerRCUProperties(byte[] address, RCUConfigError rcuConfigError);

	private native int natResetRCUProperties(RCUConfigError rcuConfigError);

}
