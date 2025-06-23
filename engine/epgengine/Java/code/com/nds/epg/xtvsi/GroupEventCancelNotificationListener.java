/* ******************************************************************************
 *           Copyright (c) 2006       : CISCO					             	*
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
 *  File Name           :  GroupEventCancelNotificationListener.java     		*
 *  Author              :  Guruprasad Jois                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 *******************************************************************************/
package com.nds.epg.xtvsi;

/**
 * Listener interface for the group event delete notification.
 */
public interface GroupEventCancelNotificationListener {

	/**
	 * Method will be triggered to indicate the deletion of the group event.
	 *
	 * @param GroupCancelNotificationEvent
	 *            will give the values of com.nds.epg.xtvsi.GroupCancelNotificationEvent
	 */
	public void handleGroupEventCancelNotification(GroupCancelNotificationEvent groupCancelNotificationEvent);
}
