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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  CaServiceMapperStatusListener.java   	        *
 *  Author              :                                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   latishg  $$Date:   Oct 16 2006 15:41:44  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;


/**
 * Application will get notifications whenever there is any change in the Ca Service Mapper status
 */

public interface CaServiceMapperStatusListener {

	/**
	 *	Ca Service Mapper status Invalid
	 */
	public static final byte CA_SERVICE_MAPPER_INVALID = 0;

	/**
	 *  Ca Service Mapper status Success
	 */
	public static final byte CA_SERVICE_MAPPER_SUCCESS = 1;

	/**
	 * Ca Service Mapper status Fail
	 */
	public static final byte CA_SERVICE_MAPPER_FAILURE = 2;

	/**
	 * Ca Service Mapper status update
	 */
	public static final byte CA_SERVICE_MAPPER_UPDATE = 3;

	/**
	 * This method needs to be implemented by the application if it wants to
	 * receive the Ca Service Mapper load status notifications from middleware and verifier system.
	 * 
	 * @param status
	 *            - integer denoting status of the Ca Service Mapper load status
	 * 
	 */
	public void caServiceMapperStatus(int status);
}
