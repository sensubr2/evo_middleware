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
 *  File Name           :  FolderContentListIteratorImpl.java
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

import java.util.NoSuchElementException;

import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;

public class FolderContentListIteratorImpl implements ContentIterator {

	private int size = 0;

	private int tagID = 0;

	private int listIndex = 0;

	private int lastRet = 0;

	protected FolderContentListIteratorImpl(final int tagId, final int size) {
		this.tagID = tagId;
		this.size = size;
	}

	private Object get(final int index) throws IndexOutOfBoundsException {
		if ((index < 0) || (index >= this.size)) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		final EventLocator evtLoc = new XTVEventLocatorImpl();
		XTVEvent event = null;
		if (JNI.OK == natGetEventLocatorAtIndex(tagID,index, evtLoc)) {
			try {
				event = (XTVEvent) XTVManager.getInstance().getXTVEvent(evtLoc);
			} catch (InvalidLocatorException e) {
				e.printStackTrace();
			} catch (BookingException e) {
				e.printStackTrace();
			}
		}
		return event;
	}

	public boolean hasPrevious() {
		return this.listIndex > 0;
	}

	public Object previous() {
		Object evtInfo = null;
		evtInfo = get(listIndex - 1);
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

	public boolean hasNext() {
		return this.lastRet < this.size;
	}

	public Object next() {
		Object evtInfo = null;

		evtInfo = get(lastRet);
		this.listIndex = this.lastRet;

		this.lastRet++;
		return evtInfo;
	}

	private native int natGetEventLocatorAtIndex(int tagID,int index, EventLocator evtLoc);
}
