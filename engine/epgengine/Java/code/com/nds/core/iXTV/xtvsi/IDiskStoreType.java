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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi							*
 *  File Name           :  iDiskStoreType         							    *
 *  Author              :  							                           	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to provide Disk store types	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * Interface provides the Disk store types.
 */
public interface IDiskStoreType {

	/**
	 * The Event is not guarded from deletion & can be deleted at times of disk
	 * conflict
	 */
	public static int NON_RESIDENT = 0;

	/**
	 * The Event is stored permanently on the disk. The item can only be deleted
	 * by the user.
	 */
	public static int RESIDENT = 1;

}
//[FEATURE_IXTV_END]//
