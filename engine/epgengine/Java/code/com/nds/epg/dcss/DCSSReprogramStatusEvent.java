/*******************************************************************************
 *           Copyright (c) 2006       : Synamedia             					*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  epgengine                                            *
 *  Task/Module Name    :  com.nds.epg.dcss										*
 *  File Name           :  DCSSReprogramStatusEvent.java  							*
 *  Author              :  Sandesh Mainkar                                      *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with dCSS reprogramming          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   samainka  $$Date:   28 Oct 2020 23:17:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_DCSS_REPROGRAMMING_START]//
package com.nds.epg.dcss;

/**
 * This class provides the getter for the reprogram status event whenever its notified
 * from Engine to Application
 * @author samainka
 *
 */
public class DCSSReprogramStatusEvent {

	private int reprogramStatus = -1;
	
	public static final int DCSS_STATUS_NONE = 0;
	
	/**
	 * DCSS TS SCAN STARTED. 
	 */
	public static final int TEST_STATUS_IN_PROGRESS = 1;
	
	/**
	 * DCSS TS SCAN SUCCESS.
	 */
	public static final int TEST_STATUS_SUCCESS = 2;
	
	/**
	 * DCSS TS SCAN FAILED. 
	 */
	public static final int TEST_STATUS_FAILURE = 3;
	/**
	 * DCSS REPROGRAM IN PROGRESS.
	 */
	public static final int REPROGRAM_IN_PROGRESS = 4;
	
	/**
	 * DCSS REPROGRAM SUCCESS.
	 */
	public static final int REPROGRAM_SUCCESS = 5;

	/**
	 * DCSS REPROGRAM FAILURE.
	 */
	public static final int REPROGRAM_FAILURE = 6;
	

	

	/**
	 * constructor to create DCSSReprogramStatusEvent object
	 * @param status
	 */
	public DCSSReprogramStatusEvent(int status) {

		reprogramStatus = status;
	
	}

	/**
	 * responsible to get the present reprogramStatus
	 * @return present reprogramStatus
	 */
	public int getReprogramStatus() {
		return reprogramStatus;
	}	
	
}
//[FEATURE_DCSS_REPROGRAMMING_END]//