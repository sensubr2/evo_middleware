/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  GirgitActivityStatusListener.java      				*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

import com.nds.core.epg.resourcepool.ResourcePool;

/**
 * Application will get notifications whenever there is any change in the girgit resourcepool status.
 */
public interface GirgitResourcePoolStatusListener {

	/**
	 *	Resourcepool status Not Available
	 */
	public static final byte RP_NOT_AVAILABLE = 0;

	/**
	 *  Resourcepool status Busy
	 */
	public static final byte RP_BUSY = 1;

	/**
	 * Resourcepool status Ready
	 */
	public static final byte RP_READY = 2;

	/**
	 * Resourcepool status No language Loaded
	 */
	public static final byte RP_NO_LANGUAGE_LOADED = 3;

	/**
	 * Method to notify application related girgit resourcepool status change.
	 * @param resourcePool
	 * @param resourcePoolStatus
	 */
	public void notifyResourcePoolStatus(ResourcePool resourcePool,byte resourcePoolStatus);
}

