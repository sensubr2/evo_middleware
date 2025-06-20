/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.si.service
 *  File Name           :  EPGServiceListInfo.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.si.service;

import com.nds.epg.servicequery.SortCriteria;

/**
 * <p>
 * <code>EPGServiceListInfo</code> Interface provide the information about EPG
 * service list. like: {@link SortCriteria}. This information can be used as a
 * filter during EPG service list query.
 * 
 * @see PersistentStoreManager#getEPGServiceListInfo
 * @see PersistentStoreManager#setEPGServiceListInfo
 *      </p>
 */
public interface EPGServiceListInfo {

	/**
	 * This method returns the sort criteria used for EPG service list creation.
	 * 
	 * @return :- {@link SortCriteria}
	 */
	public SortCriteria getSortCriteria();

	/**
	 * Method gets the SurfMode value used for EPG service list creation and
	 * stored in persistent store .This surfMode is used to determine the
	 * zapping behavior for EPG service list.
	 * 
	 * @return -surfMode, possible return values are below
	 * @see UserProfileInfo#SURF_MODE_ALL
	 * @see UserProfileInfo#SURF_MODE_FAVOUTIRE
	 * @see UserProfileInfo#SURF_MODE_SERVICE_ENABLE
	 */
	public int getSurfMode();

	/**
	 * Method sets the SurfMode value used for EPG service list creation and
	 * stored in persistent store .This surfMode is used to determine the
	 * zapping behavior for EPG service list.
	 * 
	 * @param surfMode
	 * 
	 * @see UserProfileInfo#SURF_MODE_ALL
	 * @see UserProfileInfo#SURF_MODE_FAVOUTIRE
	 * @see UserProfileInfo#SURF_MODE_SERVICE_ENABLE
	 * 
	 * @throws IllegalArgumentException
	 *             throws exception if surf mode is wrong.
	 */
	public void setSurfMode(int surfMode);
}
