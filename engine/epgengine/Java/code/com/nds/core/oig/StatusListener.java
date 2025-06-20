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
 *  File Name           :  StatusListener.java   	                  			*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This is a Interface to update about the purchase 	*
 *  					   initialization status.								*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
 * This class is used as Listener for Purchase Initialization.
 */
public interface StatusListener {
	int PURCHASE_INITIALISATION_FAILED = 0;

	int PURCHASE_INITIALISATION_SUCESS = 1;

	/**
	 * Call back with initialization status.
	 * 
	 * @param status
	 */
	public void initialisationStatus(int status);
}
//[FEATURE_IP_OIG_CLIENT_END]//
