/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  ContentCollectionFilterImpl.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.core.epg.content.management;

import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.SortCriteria;

public class ContentCollectionFilterImpl extends ContentCollectionFilter {

	private SortCriteria sortCriteria = new SortCriteria();
	private int filterType = ContentCollectionFilterType.FILTER_NONE;

	public void setFilter(final int filterType) {
		if ((filterType < ContentCollectionFilterType.FILTER_NONE)
				|| (filterType > ContentCollectionFilterType.FILTER_TYPE_AUTO_GROUP_ENABLED)) {
			throw new IllegalArgumentException();
		}
		this.filterType = filterType;
	}

	public int getFilter() {
		return filterType;
	}

	public void setSortCriteria(final SortCriteria sortCriteria) {
		if (sortCriteria == null) {
			throw new IllegalArgumentException();
		}
		this.sortCriteria = sortCriteria;
	}

	public SortCriteria getSortCriteria() {
		return sortCriteria;
	}

}
