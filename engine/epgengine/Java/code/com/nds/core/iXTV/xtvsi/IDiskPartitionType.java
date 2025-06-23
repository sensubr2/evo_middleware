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
 *  Project Name        :   NDS Core EPG Engine                                             	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi							*
 *  File Name           :  iDiskPartitionType.java                   				*
 *  Author              :
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to describe Diskpartition Types    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Jul 27 2006 14:23:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * Interface to provide the disk partion types.
 */
public interface IDiskPartitionType {
	/**
	 * User Disk partion.
	 */
	public static final int USER = 1;

	/**
	 * Network Disk partion.
	 */
	public static final int NETWORK = 2;

}
//[FEATURE_IXTV_END]//
