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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.girgit									*
 *  File Name           :  ThemeInfo.java             				    		*
 *  Author              :  Gokula Krishnan R                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for Theme									*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.girgit;

import com.nds.epg.system.persistentstore.PersistentStoreException;

public interface ThemeInfo
{
	/**
	 * Get currently loaded theme id
	 *
	 * @ return Theme ID
	 *
	 */
	public int getCurrentThemeID();

	/**
	 * Set currently loaded theme
	 *
	 * @ param Theme ID
	 *
	 */
	public void setCurrentThemeID(int themeID);

	/**
	 * Application need to call this method to persist the modified values in the NVRAM,
	 * if not Engine will not remember the last settings after the Box restarted
	 *
	 * @throws PersistentStoreException when storing the data in the
	 *		   NVRAM has failed
	 */
	public void commit() throws PersistentStoreException;
}

