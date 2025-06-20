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
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  SearchResultGridItemImpl.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ResultItem;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceNotFoundException;

public class SearchResultGridItemImpl implements SearchResultGridItem {

	private DVBService service;
	private GridItemContentListIteratorImpl iterator;

	private int resultType;

	protected SearchResultGridItemImpl() throws IllegalArgumentException {
		this.resultType = ResultItem.TYPE_GRID_ITEM;
		this.service = new DVBServiceImpl();
		this.iterator = new GridItemContentListIteratorImpl();
	}

	protected SearchResultGridItemImpl(long sessionHdl, Locator serviceLocator,
			int serIndex) throws IllegalArgumentException,
			InvalidLocatorException, ServiceNotFoundException {
		this.resultType = ResultItem.TYPE_GRID_ITEM;
		if (serviceLocator.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE) {
			try {
				this.service = new DVBServiceImpl(
						(DVBServiceLocator) serviceLocator);
			} catch (InvalidLocatorException e) {
				throw new InvalidLocatorException(0, "Invalid Locator");
			} catch (ServiceNotFoundException e) {
				/*
				 * Service is invalid, Signal loss Or RF removed Or IP not
				 * connected. These cases are valid for favorites, blocked
				 * guide. Use dummy service object. Since there wont be any
				 * events for these services its safe to use a dummy service
				 * object. By default isServiceAvailable() will return false.
				 */
				this.service = new DVBServiceImpl();
			}
			this.iterator = new GridItemContentListIteratorImpl(sessionHdl,
					this.service, serIndex);
		} else {
			throw new IllegalArgumentException();
		}

	}

	public int getType() {
		return this.resultType;
	}

	public ContentIterator getGridItemContents() {
		return this.iterator;
	}

	public Service getGridItem() {
		return this.service;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//

