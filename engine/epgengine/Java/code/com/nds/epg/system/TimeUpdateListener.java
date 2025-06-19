/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.system                  					*
 *  File Name           :  TimeUpdateListener.java	     	        			*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                            	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * <p>
 * <code>TimeUpdateListener</code> Interface provides method to notify
 * Application about time updation.
 * </p>
 * {@link com.nds.epg.system.SystemManager#addTimeUpdateListener(TimeUpdateListener)}
 * {@link com.nds.epg.system.SystemManager#removeTimeUpdateListener(TimeUpdateListener)}
 */

public interface TimeUpdateListener {

	/**
	 * Method to notify JEPG about time updates. Note:- Application should use
	 * this new listener for time update notification(TDT and TOT table updates)
	 * instead of com.nds.epg.si.MonitorSITableStatusListener.
	 * 
	 * @param event
	 *            Event contains type of Time.
	 *            {@link com.nds.epg.system.SystemManager#LOCAL_TIME},
	 *            {@link com.nds.epg.system.SystemManager#UTC_TIME}
	 * @see com.nds.epg.system.TimeUpdateEvent.
	 */
	public void notifyTimeUpdate(TimeUpdateEvent event);
}
