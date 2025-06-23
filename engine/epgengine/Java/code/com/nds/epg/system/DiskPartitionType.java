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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  XTVDiskQuotaId.java                   				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv disk utilites    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Jul 27 2006 14:23:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

/**
 * Interface to provide the disk partion types.
 */
public interface DiskPartitionType {
	/**
	 * User Disk partion.
	 */
	public static final int USER = 1;

	/**
	 * Network Disk partion.
	 */
	public static final int NETWORK = 2;

	/**
	 * Irrespective of Disk partion like Format the Total Disk
	 */
	public static final int MASTER = 3;

}
