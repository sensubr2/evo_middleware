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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  XTVEventStatus.java             						*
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
package com.nds.epg.xtvsi;

/**
 * Interface values describe the status of an event that was scheduled for a
 * recording and/or a reminder.
 * 
 */
public interface XTVEventStatus {

	/**
	 * The Event was in canceled status.
	 */
	public static final int CANCELED = 1;

	/**
	 * The Event was in booked status.
	 */
	public static final int BOOKED = 2;

	/**
	 * The item which is not booked by the user. it is appeared becuase of live
	 * configuration in the list which is usefull in the case like conflict
	 * resolution etc...
	 */
	public static final int DISAPPEARED = 3;

	/**
	 * Live entry in catalog
	 */
	public static final int LIVE = 9;

}
