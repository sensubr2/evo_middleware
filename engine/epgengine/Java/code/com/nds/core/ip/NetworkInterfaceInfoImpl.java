//[FEATURE_IP_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG Engine                                           *
 *  Task/Module Name    :  com.nds.core.ip   									*
 *  File Name           :  NetworkInterfaceInfoImpl.java                   		*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Get the netweork inteface info.                      *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

/**
 * <code>NetworkInterfaceInfoImpl</code> contains all the information related to
 * network interface.
 */
public class NetworkInterfaceInfoImpl implements NetworkInterfaceInfo {

	/**
	 * This method will return the name of currently being used network
	 * interface like Eth0 , Eth1 etc. 
	 * 
	 * @return string :- Network interface name.
	 * @throws IPException
	 *             If network interface name is not available.
	 */
	public String getInterfaceName() throws IPException {
		String interfaceName;
		interfaceName = natGetNetworkInterfaceName();

		if (interfaceName == null) {
			throw new IPException(IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
		}
		return interfaceName;
	}
	/**
	 * Native method that gets the Active network interface being used
	 * 
	 * @return interfaceName
	 */
	 private static native String natGetNetworkInterfaceName();
}
//[FEATURE_IP_SUPPORT_END]//
