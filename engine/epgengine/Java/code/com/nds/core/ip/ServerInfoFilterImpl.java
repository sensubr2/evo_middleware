//FEATURE_IP_SUPPORT_START]//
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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.ip.ServerInfoFilterImpl
 *  File Name           :  ServerInfoFilterImpl.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.core.ip;


/**
 * This filter is used request a server info [in IPManager] of the specified
 * type. The SerevrInfoList can list of different server type. Use
 * setServerInfoType for this.
 */

class ServerInfoFilterImpl extends ServerInfoFilter {
	/**
	 * serverInfoType is used to define the Server info type i.e.from
	 * com.nds.core.ip.ServerInfoType
	 */
	private int serverType = 0;

	public void setServerInfoType(int serverInfoType)
			throws IllegalArgumentException {
		if ((serverInfoType >= ServerInfoType.UNKNOWN_PROVISION_INFORMATION)
				&& (serverInfoType <= ServerInfoType.TSTV_DISPATCH_INFO)) {
			this.serverType = serverInfoType;
		} else {
			throw new IllegalArgumentException("Invalid Server Info Type");
		}
	}

	public int getServerInfoType() {
		return this.serverType;
	}
}
//FEATURE_IP_SUPPORT_END]//
