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
 *  Task/Module Name    :  com.nds.epg.si                  						*
 *  File Name           :  ServiceListUpdateListener.java	     	        	*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	* 
 *                                                                            	* 
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

/**
 * <p>
 * <code>ServiceListUpdateListener</code> Interface provides method to notify
 * Application about Service list updation.
 * </p>
 * {@link com.nds.epg.si.SIManager#addServiceListUpdateListener(ServiceListUpdateListener)}
 * {@link com.nds.epg.si.SIManager#removeServiceListUpdateListener(ServiceListUpdateListener)}
 */

public interface ServiceListUpdateListener {

	/**
	 * Method to notify JEPG about Service list updates. Note: On Service List
	 * Update notification, EPG shall destroy all cached service list and
	 * recreate.
	 * 
	 * @param event
	 *            Event contains the source and status info of service list
	 *            update event.
	 *            {@link com.nds.epg.si.ServiceListUpdateEvent#SOURCE_HOME_NETWORK}
	 *            {@link com.nds.epg.si.ServiceListUpdateEvent#SOURCE_OTHER_NETWORK}
	 *            {@link com.nds.epg.si.ServiceListUpdateEvent#STATUS_SUCCESS}
	 *            {@link com.nds.epg.si.ServiceListUpdateEvent#STATUS_TIME_OUT}
	 * @see com.nds.epg.si.ServiceListUpdateEvent.
	 */
	public void notifyServiceListUpdate(ServiceListUpdateEvent event);
}
