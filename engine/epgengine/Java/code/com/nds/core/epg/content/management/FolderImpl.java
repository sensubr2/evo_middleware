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
 *  File Name           :  FolderImpl.java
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

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.xtvsi.XTVEventImpl;
import com.nds.core.content.ContentOriginType;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.Folder;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

public class FolderImpl implements Folder {
   
    private ContentCollectionProperty property;
	private Locator locator = null;
	private int tagId = 0xFF; /*Invalid tag id*/

	protected FolderImpl(final ContentCollectionProperty collectionProperty) {
		property = collectionProperty;
	}

	public int getType() {
		return ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER;
	}

	public boolean updateCollectionProperty(
			final ContentCollectionProperty contentProperty) {
		if (null == contentProperty) {
			throw new IllegalArgumentException();
		}
		if (JNI.OK == natUpdateFolderProperty(tagId, contentProperty)) {
			((ContentCollectionPropertyImpl) property)
					.updateProperty(contentProperty);
			return true;
		} else {
			return false;
		}
	}

	public ContentCollectionProperty getCollectionProperty() {
		return this.property;
	}

	public int getChildCount() {
		return natGetSize(tagId);
	}

	public boolean isEmpty() {
		return getChildCount() == 0;
	}

	public boolean contains(final Content content) {
		boolean isContained = false;
		if (content == null) {
			throw new IllegalArgumentException();
		}
		if (content instanceof DiskEvent) {
			final XTVEventLocator evtLoc = (XTVEventLocator) ((DiskEvent) content)
					.getEventLocator();
			isContained = natIsEventPresent(this.tagId, evtLoc);
		}
		return isContained;
	}

	public boolean add(final Content content) {
		if (content == null) {
			throw new IllegalArgumentException();
		}
		if (!(content instanceof DiskEvent)) {
			throw new UnsupportedOperationException();
		}
		final EventLocator evtLoc = ((Event) content).getEventLocator();
		return natAddEventToFolder(evtLoc, this.tagId);
	}

	public boolean remove(final Content content) {
		if (content == null) {
			throw new IllegalArgumentException();
		}
		if (!(content instanceof DiskEvent)) {
			throw new UnsupportedOperationException();
		}
		final XTVEventLocator evtLoc = (XTVEventLocator) ((DiskEvent) content)
				.getEventLocator();
		return natRemoveEventFromFolder(this.tagId, evtLoc);
	}

	public boolean removeAll() {
		return natRemoveAllEventsInFolder(this.tagId);
	}

	public int getSource() {
		return ContentSourceType.TYPE_COLLECTION;
	}

	public int getOrigin() {
		return ContentOriginType.LOCAL;
	}

	public ContentIterator getIterator() {
		final FolderContentListIteratorImpl iterator = new FolderContentListIteratorImpl(
				tagId, this.getChildCount());
		return iterator;
	}

	/**
	 * Method returns the {@link com.epg.appbase.Locator} of the Collection
	 * Object
	 * 
	 * @return a locator for the ContentCollection
	 */
	public Locator getLocator() {
		/*
		 * The locator can get the tag id only after the folder has been created
		 * The tag id is not at the time of creation of FolderImpl. It is
		 * updated from native
		 */

		if (locator == null) {
			locator = new FolderLocatorImpl(tagId);
		}
		return locator;
	}

	public boolean contains(final Locator contentLocator)
			throws InvalidLocatorException {
		if ((contentLocator == null)
				|| (contentLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {
			throw new InvalidLocatorException(0);
		}
		final Content content = getContentFromLocator(contentLocator);
		return contains(content);
	}

	public boolean add(final Locator contentLocator)
			throws InvalidLocatorException {
		if ((contentLocator == null)
				|| (contentLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {
			throw new InvalidLocatorException(0);
		}
		final Content content = getContentFromLocator(contentLocator);
		return add(content);
	}

	public boolean remove(final Locator contentLocator)
			throws InvalidLocatorException {
		if ((contentLocator == null)
				|| (contentLocator.getType() != Locator.LOCATOR_TYPE_XTV_EVENT)) {
			throw new InvalidLocatorException(0);
		}
		final Content content = getContentFromLocator(contentLocator);
		return remove(content);
	}

	private Content getContentFromLocator(final Locator contentLocator) {
		Content content = null;
		try {
			content = new XTVEventImpl((EventLocator) contentLocator);
		} catch (Exception e) {
			e.printStackTrace();
		}
		return content;
	}

	private native int natUpdateFolderProperty(int tagId,
			ContentCollectionProperty property);

	private native int natGetSize(int tagId);

	private native boolean natAddEventToFolder(EventLocator evtLoc, int tagId);

	private native boolean natIsEventPresent(int tagId, XTVEventLocator evtLoc);

	private native boolean natRemoveEventFromFolder(int tagId,
			XTVEventLocator evtLoc);

	private native boolean natRemoveAllEventsInFolder(int tagId);

}
