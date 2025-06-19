/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system.transportstream		*
 *  File Name           :  NetworkInformationImpl.java 	                        *
 *  Author              :  Dipankar Dey                              		*
 *  Originated          :							*
 *                                                                             	*
 *  Description         :  Interface to deal with various other network service *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:     $$Date:   Apr 27 2007 18:24:34  $ 		*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.NetworkInformation;

public class NetworkInformationImpl implements NetworkInformation {

	/**
	 * Stores the type of its child
	 */
	public int networkInfoType = NETWORK_INFO_TYPE_INVALID;

	public NetworkInformationImpl() {
		// empty constructor
	}

	/**
	 * Constructor NetworkInformationImpl
	 * 
	 * @param networkInfoType
	 */
	public NetworkInformationImpl(int networkInfoType) {
		this.networkInfoType = networkInfoType;
	}

	/**
	 * @see NetworkInformation#getNetworkInfoType() for more information
	 */
	public int getNetworkInfoType() {
		return this.networkInfoType;
	}
}
