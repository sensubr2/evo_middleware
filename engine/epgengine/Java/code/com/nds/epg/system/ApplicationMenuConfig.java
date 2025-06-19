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
 *  File Name           :  ApplicationMenuConfig.java                   		*
 *  Author              :  Basavanta                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system;

import com.nds.epg.system.persistentstore.PersistentStoreException;
/**
 * <code>ApplicationMenuConfig</code> provides an interface to the application to
 * get the application menu configuration. Application can also persist the block
 * state via this interface. Application can get this object via
 * {@link SystemManger#getMenuConfig()} method.
 */

public interface ApplicationMenuConfig {
	/**
     * Get the updated blocked status. On boot up this value will be read from NVRAM
     * and copied to RAM. On Blocking Setting Menu EMM arrival RAM copy will be update
     * with EMM value.
     *
     * @return a boolean value true/false
     */

      public boolean isBlocked();

      /**
      * Gets block menu item list.
      * <p>
      * Block menu items list is combination of
      * static and dynamic block items. Static block menu items are the one which
      * by default project wants to block and which will never be altered. Dynamic
      * block items are the one which when broadcaster decided to add additional
      * block menu items. The dynamic menu block items will be controlled via data2ird EMM.
      * Static block menu item and default dynamic block menu items(if required) should
      * be configured via client configuration. Application can't differentiate static and
      * dynamic menu items.
      * </p>
      *
      * @return {@link BlockMenuItemList}
      */
      public BlockMenuItemList getBlockMenuItemList();

      /**
      * This interface is exposed to application to update the block state
      * in NVRAM.
      *
      * @param state boolean. TRUE block, False unblock
      */
      public void enableBlock(boolean state) throws PersistentStoreException;
}
