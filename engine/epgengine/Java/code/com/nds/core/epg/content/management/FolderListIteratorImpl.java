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
 *  File Name           :  FolderListIteratorImpl.java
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
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.appbase.JNI;

public class FolderListIteratorImpl implements ContentIterator {

	private int size = 0;
	private int lastRet = 0;
	private int listIndex = 0;
	private ContentCollectionFilter filter;

	protected FolderListIteratorImpl(final ContentCollectionFilter filter) {
		size = natGetFolderListSize(filter);
		this.filter = filter;
	}

	private Object get(final int index) throws IndexOutOfBoundsException {

		if (index < 0 || index >= this.size) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		final ContentCollectionProperty collectionProperty = ContentCollectionProperty
				.getContentCollectionProperty();
		FolderImpl folder = new FolderImpl(collectionProperty);
		if (JNI.OK != natGetFolderPropertiesAtIndex(index, folder, filter)){
			folder = null;
		}
		return folder;
	}

	public boolean hasNext() {
		return this.lastRet < this.size;
	}

	public Object next() {
		Object object = null;
		object = get(this.lastRet);
		this.listIndex = this.lastRet;
		this.lastRet++;
		return object;
	}

	public boolean hasPrevious() {
		return this.listIndex > 0;
	}

	public Object previous() {
		Object object = null;
		object = get(this.listIndex - 1);
		this.lastRet = this.listIndex;
		this.listIndex--;
		return object;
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

	private native int natGetFolderListSize(ContentCollectionFilter filter);

	private native int natGetFolderPropertiesAtIndex(int index, FolderImpl folder,
			ContentCollectionFilter filter);

}
