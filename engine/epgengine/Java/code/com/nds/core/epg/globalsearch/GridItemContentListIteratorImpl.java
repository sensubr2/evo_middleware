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
 *  File Name           :  GridItemContentListIteratorImpl.java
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

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;

public class GridItemContentListIteratorImpl extends Vector implements
		ContentIterator {

	private int size = 0;

	private int listIndex = 0;

	private int lastRet = 0;

	protected GridItemContentListIteratorImpl() {
		// Default Constructor
	}

	protected GridItemContentListIteratorImpl(long sessionHdl,
			DVBService service, int serIndex)
			throws IllegalArgumentException {
		this.size = natGetGridItemContentListCacheSize(sessionHdl, serIndex);
		if (this.size != 0) {
			for (int i = 0; i < this.size; i++) {
				DVBEventImpl dvbEvent = new DVBEventImpl();
				dvbEvent.setService(service);
				this.addElement(dvbEvent);
			}
			natGetGridItemContentList(sessionHdl,
					super.elementData, this.size);
		}
	}

	public boolean hasNext() {
		return this.lastRet < this.size;
	}

	public Object next() {
		Object evtInfo = null;

		evtInfo = super.elementAt(lastRet);
		this.listIndex = this.lastRet;

		this.lastRet++;
		return evtInfo;
	}

	public boolean hasPrevious() {
		return this.listIndex > 0;
	}

	public Object previous() {
		Object evtInfo = null;
		evtInfo = super.elementAt(listIndex - 1);
		this.lastRet = this.listIndex;
		this.listIndex--;
		return evtInfo;
	}

	public int nextIndex() {
		if (hasNext()) {
			return listIndex + 1;
		} else {
			throw new NoSuchElementException();
		}
	}

	public int previousIndex() {
		if (hasPrevious()) {
			return listIndex - 1;
		} else {
			throw new NoSuchElementException();
		}
	}

	public int getCurrentIndex() {
		return this.listIndex;
	}

	public Object elementAt(int index) {
		Object evtInfo = null;
		try {
			evtInfo = (Object) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return evtInfo;
	}

	public Object getCurrentElement() throws NoSuchElementException {
		Object evtInfo = null;
		try {
			evtInfo = (Object) (super.elementAt(this.listIndex));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return evtInfo;
	}

	public int size() {
		return super.size();
	}

	public boolean isEmpty() {
		return (this.size() == 0);
	}

	/*
	 * **************** Native functions ****************
	 */
	private static native int natGetGridItemContentListCacheSize(
			long sessionHdl, int servIndex);

	private static native int natGetGridItemContentList(long sessionHdl,
			Object obj[], int size);

}
//[FEATURE_GLOBAL_SEARCH_END]//
