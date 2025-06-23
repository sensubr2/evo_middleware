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
 *  Task/Module Name    :  com.nds.core.epg.si.service
 *  File Name           :  EPGServiceListInfoImpl.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.si.service;

import com.nds.epg.servicequery.SortCriteria;
import com.nds.epg.si.service.EPGServiceListInfo;
import com.nds.epg.user.UserProfileInfo;

/*
 * <p>
 * <code>EPGServiceListInfoImpl</code> Class provide the information about EPG
 * service list. like: {@link SortCriteria}. This information can be used as a
 * filter during EPG service list query.
 *
 * @see PersistentStoreManager#getEPGServiceListInfo
 * @see PersistentStoreManager#setEPGServiceListInfo
 *      </p>
 */
public class EPGServiceListInfoImpl implements EPGServiceListInfo {

	/* EPG service list sort criteria */
	private SortCriteria criteria = null;

	private int surfMode = UserProfileInfo.SURF_MODE_ALL;

	public EPGServiceListInfoImpl() {
		this.criteria = new SortCriteria();
	}

	public SortCriteria getSortCriteria() {
		return this.criteria;
	}

	public int getSurfMode() {
		return surfMode;
	}

	public void setSurfMode(final int surfMode) throws IllegalArgumentException {
		if (surfMode < UserProfileInfo.SURF_MODE_ALL
				|| (surfMode > UserProfileInfo.SURF_MODE_SERVICE_ENABLE))
			throw new IllegalArgumentException();
		this.surfMode = surfMode;
	}
}