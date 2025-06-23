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
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  ServerListUpdateListener.java   	                  	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This is a Interface for the availabe list of OIG 	*
 *  						server URL updates.									*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
* This interface has to be registered from application in order to select the OIG server for communication.
*/

public interface ServerListUpdateListener {
	/**
	 * This is a call back on server listing success. Application has to
	 * register this listener with OIGClient.
	 */
	public void listUpdated(int status);
}
//[FEATURE_IP_OIG_CLIENT_END]//
