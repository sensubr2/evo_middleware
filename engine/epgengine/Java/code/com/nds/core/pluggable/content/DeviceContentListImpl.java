/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  DeviceContentListImpl.java
 *  Author              :  Sunil SH
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.Device;
import com.nds.epg.appbase.JNI;

/**
 * <p>
 * <code>DeviceContentListImpl</code> is an implementation of DeviceContentList
 * interface class.
 * </p>
 */
public class DeviceContentListImpl implements DeviceContentList {

	private int size = 0;

	private int lastRet = 0;

	private int listIndex = 0;

	private int listId = 0xFFFF;

	/*
	 * DeviceContentListImpl Constructor
	 */
	public DeviceContentListImpl(Device storageDevice, ContentQuery query) throws ObjectNotCreatedException {

		int ret = JNI.ERROR;
		ret = natCreateDeviceContentList(this, storageDevice, query);
		if (ret != 0) {
			throw new ObjectNotCreatedException(ObjectNotCreatedException.NUM_LIST_EXCEED_MAX_DEVICE_LIST_CAPACITY);
		}
	}

	public boolean hasNext() {
		return (this.lastRet < this.size) ? true : false;
	}

	public Object next() {
		Object object = null;
		object = get(this.lastRet);
		this.listIndex = this.lastRet;
		this.lastRet++;
		return object;
	}

	public boolean hasPrevious() {
		return (this.listIndex > 0) ? true : false;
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

	public Object elementAt(int index) throws NoSuchElementException {
		Object object = null;
		object = get(index);
		return object;

	}

	public Object getCurrentElement() throws NoSuchElementException {
		Object object = null;
		object = get(this.listIndex);
		return object;
	}

	public void setCurrentIndex(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		this.listIndex = index;
	}

	public int size() {
		return size;
	}

	public boolean isEmpty() {
		return this.size == 0;
	}

	public void destroy() {
		this.lastRet = 0;
		this.listIndex = 0;
		this.size = 0;
		natdestroyDeviceContentList(this.listId);
		this.listId = 0xFFFF;
	}

	private Object get(final int index) throws IndexOutOfBoundsException {
		int contentType = 0;
		Content content = null;

		if (index < 0 || index >= this.size) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		contentType = natGetContentType(this.listId, index);

		if (contentType == ContentType.CONTENT_TYPE_FOLDER) {
			final Content folder = new FolderImpl();
			natGetDeviceContentFromIndex(this.listId, index, (FolderImpl) folder);
			content = folder;

		} else if (contentType == ContentType.CONTENT_TYPE_MEDIA_FILE) {
			final Content mediaFile = new MediaFileImpl();
			natGetDeviceContentFromIndex(this.listId, index, (MediaFileImpl) mediaFile);
			content = mediaFile;
		}
		return content;
	}

	/* Native methods */
	private static native int natGetDeviceContentFromIndex(int listId, int index, Content content);

	private static native int natGetContentType(int listId, int index);

	private static native int natCreateDeviceContentList(DeviceContentListImpl deviceContentListImpl,
			Device storageDevice, ContentQuery query);

	private static native int natdestroyDeviceContentList(int listId);
}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//
