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
 *  File Name           :  ServiceListUpdateEvent.java	     	        		*
 *  Author              :  Anoop Samar                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

/**
 * <p>
 * <code>ServiceListUpdateEvent</code> Interface gives the information about
 * service list update events.
 * </p>
 */

public interface ServiceListUpdateEvent {

	/**
	 * Constant for source as home network.
	 */
	public static final byte SOURCE_HOME_NETWORK = 0x01;
	
	/**
	 * Constant for source as other network. Note: Defined for Future purpose.
	 */
	public static final byte SOURCE_OTHER_NETWORK = 0x02;
	
	/**
	 * Constant for source as Favourite.
	 */
	public static final byte SOURCE_FAVOURITE = 0x03;

	/**
	 * Constant for source as Subscribed List.
	 */
	public static final byte SOURCE_SKIP_SERVICE_LIST = 0x04;

	
	/**
	 * Constant for status as Not Available. This constant indicates that
	 * service list is not available yet. Application shall wait for
	 * STATUS_SUCCESS for creating Service List.
	 */
	public static final byte STATUS_NOT_AVAILABLE = 0x00;
	
	/**
	 * Constant for status as success. Application shall create the service list
	 * on receiving on STATUS_SUCCESS.
	 */
	public static final byte STATUS_SUCCESS = 0x01;
	
	/**
	 * Constant for status as Time Out. Note: Projects which does not depend on
	 * BAT shall create the service list on Time out.
	 */
	public static final byte STATUS_TIME_OUT = 0x02;
	
	/**
	 * Constant for status as Time Out. Note: Projects which does not depend on
	 * BAT shall create the service list on Time out.
	 */
	public static final byte STATUS_TIME_OUT_SAC_FAILURE = 0x03;
	
	/**
	 * Constant for status as Table update. If Application has created the
	 * sorted service list, it has to be refreshed on receiving this
	 * notification. This is introduced for SDT_ALL_TABLE_ID_MASK. On full SDT
	 * acquisition on Boot up this status will be passed to EPG for
	 * SDT_ALL_TABLE_ID_MASK.
	 * 
	 * Note: For those project which supports Alphabetical sorting of services,
	 * should receive the notification for SDT_ALL_TABLE_ID_MASK before
	 * performing sorting operation. Else the result will be partial/nil.
	 */
	public static final byte STATUS_UPDATE = 0x04;

	/**
	 * Method to get source of the service list update event.
	 * 
	 * {@link com.nds.epg.si.ServiceListUpdateEvent#SOURCE_HOME_NETWORK},
	 * {@link com.nds.epg.si.ServiceListUpdateEvent#SOURCE_OTHER_NETWORK}
	 * 
	 * @return source
	 */
	public int getSource();

	/**
	 * Method to get status of the service list update event.
	 *
	 * {@link com.nds.epg.si.ServiceListUpdateEvent#STATUS_SUCCESS},
	 * {@link com.nds.epg.si.ServiceListUpdateEvent#STATUS_TIME_OUT}
	 *
	 * @return status
	 */
	public int getStatus();

	/**
	 * Method to get Table Type in {@link com.nds.epg.si.ServiceListUpdateEvent#STATUS_TIME_OUT} or {@link com.nds.epg.si.ServiceListUpdateEvent#STATUS_SUCCESS} Scenario<p>
	 * Use Case:<p>
	 * In TimeOut Scenario<p>
	 * Case 1:If Project Depends only on NIT, {@link com.nds.epg.si.SIManager#NIT_TABLE_ID_MASK}
	 * will be Notified<p>
	 * Case 2:If Project Depends on NIT and BAT, {@link com.nds.epg.si.SIManager#BAT_TABLE_ID_MASK}
	 * will be Notified<p>
	 * 
	 * In Success Scenario<p>
	 * Case 1:If Project Depends only on NIT, {@link com.nds.epg.si.SIManager#NIT_TABLE_ID_MASK}
	 * will be Notified<p>
	 * Case 2:If Project Depends on NIT and BAT, {@link com.nds.epg.si.SIManager#NIT_TABLE_ID_MASK} | {@link com.nds.epg.si.SIManager#BAT_TABLE_ID_MASK}
	 * will be Notified<p>
	 * 
	 * {@link com.nds.epg.si.SIManager#NIT_TABLE_ID_MASK},<p>
	 * {@link com.nds.epg.si.SIManager#SDT_ALL_TABLE_ID_MASK},<p>
	 * {@link com.nds.epg.si.SIManager#BAT_TABLE_ID_MASK}
	 *
	 * @return tableMask
	 */
	public int getTableType();
}
