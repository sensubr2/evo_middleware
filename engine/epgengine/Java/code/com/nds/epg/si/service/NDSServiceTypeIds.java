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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  NDSServiceTypeIds.java         						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Apr 13 2006 14:42:52  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

/**
 * Service Type provided by the NDS middleware.
 */
public interface NDSServiceTypeIds {
	// This list must be kept in sync with the one in App Engine.
	/**
	 * All NDS Service Types(NDS can define the propertiery descriptor for the
	 * service).
	 */
	public static short SVC_TYPE_NDS_ALL_TYPES = 0x00;
}