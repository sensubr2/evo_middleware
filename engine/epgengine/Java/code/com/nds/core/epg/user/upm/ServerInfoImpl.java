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
 *  File Name           :  ServerInfoImpl.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Provide interface for server information.
 *
 ******************************************************************************/
package com.nds.core.epg.user.upm;

import com.nds.core.ip.ServerInfoType;
import com.nds.epg.user.upm.ServerInfo;

/**
 * <code>ServerInfoImpl</code> provides implementation for the ServerInfo
 * object.
 */
public class ServerInfoImpl implements ServerInfo {
	private int type;

	protected ServerInfoImpl() {
		this.type = ServerInfoType.UNKNOWN_PROVISION_INFORMATION;
	}

	public int getType() {
		return this.type;
	}
}
//[FEATURE_DUPM_SUPPORT_END]//