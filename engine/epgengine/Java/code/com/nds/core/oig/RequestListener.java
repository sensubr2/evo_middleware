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
 *  File Name           :  RequestListener.java   	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This interface should be implemented by the			*
 *  					   classes that requires notification when data/error 	*	
 *  					   is received from OIG Server.							*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
 * This interface should be implemented by the classes that requires
 * notification when data/error is received from OIG Server.
 * 
 */
public interface RequestListener {

	/**
	 * This method will be called by VODCLient when data is received from OIG
	 * Server
	 * 
	 * @param responseEvent
	 *            ResponseEvent object that contains data.
	 */
	public void eventRecieved(ResponseEvent responseEvent);
}
//[FEATURE_IP_OIG_CLIENT_END]//
