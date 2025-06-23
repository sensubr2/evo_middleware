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
 *  File Name           :  NetworkInterfaceInfo.java                    		*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Get the netweork inteface info.                      *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

/**
 * <code>NetworkInterfaceInfo</code> contains all the information related to
 * network interface.
 */
public interface NetworkInterfaceInfo {

	/**
	 * This method will return the name of currently being used network
	 * interface like Eth0 , Eth1 etc. 
	 * 
	 * @return string :- Network interface name.
	 * @throws IPException
	 *             If network interface name is not available.
	 */
	public String getInterfaceName() throws IPException;
}
