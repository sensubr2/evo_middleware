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
 *  Task/Module Name    : com.nds.core.iXTV.xtvsi								*
 *  File Name           :  iRecordStatus.java          						*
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
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * Interface values describe the status of an event that was scheduled for a
 * recording.
 *
 */
public interface IRecordStatus {

	/**
	 * The Event is scheduled to be recorded.
	 */
	public static final int SCHEDULED_TO_RECORD = 1;

	/**
	 * The Event was recorded onto the Disk.
	 */
	public static final int RECORDING = 2;

	/**
	 * The Event was partially recorded.
	 */
	public static final int PARTIAL_RECORDED = 3;

	/**
	 * The Event failed to be recorded.
	 */
	public static final int FAILED_TO_RECORD = 4;

	/**
	 * The Event is is fully recorded
	 */
	public static final int FULLY_RECORDED = 5;

	/**
	 * The Event is currently recording (partial recorded).
	 */
	public static final int PARTIAL_RECORDING = 6;
}

//[FEATURE_IXTV_END]//

