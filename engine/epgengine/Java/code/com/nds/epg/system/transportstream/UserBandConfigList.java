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
 *  Task/Module Name    :  com.nds.core.epg.system.persistentstore				*
 *  File Name           :  PersistentStoreManagerImpl.java        				*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with persistence module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jul 05 2007 21:04:02  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.ListIterator;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <p>
 * UserBandConfigList is a interface for the list of UserbandConfig objects
 * retrieved from the NVRAM.
 * </p>
 */
public interface UserBandConfigList extends ListIterator {

	/**
	 * Commits the UserBandListObjects into the PersistentStore (NVRAM).
	 * 
	 * @throws PersistentStoreException
	 *             if set to PersistentStore is failed.
	 */
	public void commit() throws PersistentStoreException;

}
