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
 *  File Name           :  AppMenuConfigEvent.java                   		    *
 *  Author              :  Basavanta                                          	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system;

public interface AppMenuConfigEvent {
	/**
     * Method returns the menu block state
     *
     * @return boolean if blocked TRUE else FALSE
     */
     public boolean isBlocked();

     /**
      * Method returns the unblock expiry time in MJD.
      * It says for how much time the menu items are unblocked.
      *
      * @return int - expiry in UTC
      */
     public int getUnblockExpiryTime();
}
