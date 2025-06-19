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
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  ApplicationMenuConfigListener.java                   *
 *  Author              :  Basavanta                                          	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system;

/**
 * The notification will be sent to Application if there is change in block state.
 * The block state can be changed if EMM arrives with different block state then
 * current state or state will change when unblock expiry time out happens.
 * On this notification Application has to block/unblock menu items. List of menu
 * items to be blocked and block state can be obtained via {@link #ApplicationMenuConfig}
 * On this notification application should not call {@link #ApplicationMenuConfig.enableBlock()}
 * Listener registration/de-registration method are 
 * {@link SystemManager#addApplicationMenuConfigListener(com.nds.epg.system.ApplicationMenuConfigListener)} 
 * {@link SystemManager#removeApplicationMenuConfigListener(com.nds.epg.system.ApplicationMenuConfigListener)} 
 * @author basavantak
 */

public interface ApplicationMenuConfigListener {
	/**
     * Callback method through which engine notifies the application about the
     * change in application menu configuration.
     * 
     * @param event 
     *            <code>AppMenuConfigEvent</code> object
     */
	public void notifyMenuConfigChanged(AppMenuConfigEvent event);
}
