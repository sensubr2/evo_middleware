/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip          							*
 *  File Name           :  ServerInfoFilter.java	       						*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Serevr Info filters         	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

import com.nds.core.FeatureNotSupportedException;

/**
 * This filter is used request a server info [in IPManager] of the specified
 * type. The SerevrInfoList can list of different server type. Use
 * setServerInfoType for this.
 */

public abstract class ServerInfoFilter {

	public static final boolean featureEnabled = true;

	static public ServerInfoFilter getServerInfoFilter() {
		//[FEATURE_IP_SUPPORT_START]//
		if (featureEnabled) {
			return new ServerInfoFilterImpl();
		} else
		//[FEATURE_IP_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_IP_SUPPORT);
		}
	}

	/**
	 * Set the Serevr info type that is desired.[see
	 * 
	 * @com.nds.core.ip.ServerInfoType]
	 * 
	 * @param ServerInfoType
	 *            [see
	 * @com.nds.core.ip.ServerInfoType]
	 * @throws InvalidParameterException
	 */
	public abstract void setServerInfoType(int ServerInfoType)
			throws IllegalArgumentException;

	/**
	 * Get the server info type of the filter. i.e., the filter is for server
	 * info list.
	 * 
	 * @return ServerInfoType from package com.nds.core.ip.ServerInfoType
	 */
	public abstract int getServerInfoType();
}

