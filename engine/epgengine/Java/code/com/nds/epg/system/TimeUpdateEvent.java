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
 *  File Name           :  TimeUpdateEvent.java	     	        				*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

/**
 * <p>
 * <code>TimeUpdateEvent</code> Interface gives the information about time
 * update events.
 * </p>
 */

public interface TimeUpdateEvent {
	/**
	 * Method to get time type. Note:- return value can be LOCAL_TIME or/and
	 * UTC_TIME.
	 * 
	 * {@link com.nds.epg.system.SystemManager#LOCAL_TIME},
	 * {@link com.nds.epg.system.SystemManager#UTC_TIME}
	 * 
	 * @return type
	 */
	public int getType();
}
