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
 *  File Name           :  ThemeInfoImpl.java             				    	*
 *  Author              :  Gokula Krishnan R                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation for Theme								*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/
 //[FEATURE_GIRGIT_1_0_START]//
package com.nds.core.epg.girgit;

import com.nds.epg.girgit.ThemeInfo;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public class ThemeInfoImpl implements ThemeInfo
{
	/**
	 * Field for currentThemeID	 */
	private int currentThemeID;

	/**
	 * @see ThemeInfo for more information
	 */
	public int getCurrentThemeID() {
		return currentThemeID;
	}

	/**
	 * @see ThemeInfo for more information
	 */
	public void setCurrentThemeID(final int themeID) {
		currentThemeID = themeID;
	}

	/**
	 * @see ThemeInfo for more information
	 */
	public void commit() throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance()).setThemeInfo(this);
	}
}
//[FEATURE_GIRGIT_1_0_END]//
