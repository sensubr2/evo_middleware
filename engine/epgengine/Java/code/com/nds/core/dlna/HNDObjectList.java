/*  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y		C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name 	   :  EPG Engine
 *  Task/Module Name    :
 *  File Name		   :  HNDObjectList.java
 *  Author			   :  Vijay Prakash
 *  Originated		   :
 *
 ******************************************************************************
 *
 *  Last Modification:
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;

public class HNDObjectList extends ListImpl {

	private HNDObject[] hndObjList = null;

	private int size = 0;

	private int listIndex;

	/**
	 * Default constructor.
	 */
	protected HNDObjectList() {
		// For restricting creation of object outside this package.
	}

	/**
	 * Constructor of the list HNDObjectList implementation.
	 * 
	 * @param hndObjLocatorList
	 *            Array of Locators of the HND objects found in the browse.
	 * @throws IllegalArgumentException
	 *             If hndObjLocatorList is null.
	 * @throws DLNAException
	 *             If any object could not be created with the given locator.
	 */
	protected HNDObjectList(int listIndex, HNDObjectLocator[] hndObjLocatorList)
			throws IllegalArgumentException, DLNAException {
		if (hndObjLocatorList == null) {
			throw new IllegalArgumentException();
		}

		this.listIndex = listIndex;
		this.size = hndObjLocatorList.length;
		hndObjList = new HNDObject[this.size];

		for (int i = 0; i < this.size; i++) {
			hndObjList[i] = getHNDObject(hndObjLocatorList[i]);
		}
	}

	/**
	 * Gets the HND object pointed by the index.
	 * 
	 * @return Object at the index
	 * @throws IndexOutOfBoundsException
	 *             if the index is out of range (index < 0 || index >= size()).
	 */
	public Object get(int index) throws IndexOutOfBoundsException {
		if (index >= this.size) {
			throw new IndexOutOfBoundsException();
		}
		return this.hndObjList[index];
	}

	/** 
	 * @see com.nds.core.util.List#size()
	 */
	public int size() {
		return this.size;
	}

	/** 
	 * @see com.nds.core.util.List#contains(java.lang.Object)
	 */
	public boolean contains(Object object) {
		if (object == null) {
			throw new IllegalArgumentException();
		}
		final HNDObjectLocator locator = ((HNDObject) object).getLocator();
		return natFindHNDObject(locator, this.listIndex);
	}

	/**
	 * @see com.nds.core.util.List#destroy() 
	 * @throws UnsupportedOperationException.
	 */
	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * @see com.nds.core.util.List#add(java.lang.Object)
	 * @throws UnsupportedOperationException.
	 */
	public boolean add(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * @see com.nds.core.util.List#add(int, java.lang.Object)
	 * @throws UnsupportedOperationException.
	 */
	public void add(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * @see com.nds.core.util.List#set(int, java.lang.Object)
	 * @throws UnsupportedOperationException.
	 */
	public Object set(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * @see com.nds.core.util.List#remove(int)
	 * @throws UnsupportedOperationException.
	 */
	public Object remove(int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * @see com.nds.core.util.List#remove(java.lang.Object)
	 * @throws UnsupportedOperationException.
	 */
	public boolean remove(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * @see com.nds.core.util.List#removeAll()
	 * @throws UnsupportedOperationException.
	 */
	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/**
	 * Method that gives the HNDObject of the {@link HNDObjectLocator} given.
	 * The object being queried for should be part of last browse results.
	 * 
	 * @param loc
	 *            Locator of the HNDObject being queried for.
	 */
	private HNDObject getHNDObject(HNDObjectLocator loc)
			throws IllegalArgumentException, DLNAException {

		if (loc == null) {
			throw new IllegalArgumentException("Null listener Object");
		}

		HNDObject objectRef = null;
		final int objectType = loc.getHNDObjectType();

		switch (objectType) {

		case DLNAObjectType.DLNA_AUDIO_ITEM:
			objectRef = new AudioItem(loc);
			break;

		case DLNAObjectType.DLNA_MUSIC_TRACK:
			objectRef = new MusicTrack(loc);
			break;

		case DLNAObjectType.DLNA_AUDIO_BROADCAST:
			objectRef = new AudioBroadcast(loc);
			break;

		case DLNAObjectType.DLNA_AUDIO_BOOK:
			objectRef = new AudioBook(loc);
			break;

		case DLNAObjectType.DLNA_ITEM:
			objectRef = new Item(loc);
			break;

		case DLNAObjectType.DLNA_IMAGE_ITEM:
			objectRef = new ImageItem(loc);
			break;

		case DLNAObjectType.DLNA_VIDEO_ITEM:
			objectRef = new VideoItem(loc);
			break;

		case DLNAObjectType.DLNA_MOVIE:
			objectRef = new Movie(loc);
			break;

		case DLNAObjectType.DLNA_VIDEO_BROADCAST:
			objectRef = new VideoBroadcast(loc);
			break;

		case DLNAObjectType.DLNA_MUSIC_VIDEOCLIP:
			objectRef = new MusicVideoclip(loc);
			break;

		case DLNAObjectType.DLNA_PHOTO:
			objectRef = new Photo(loc);
			break;

		case DLNAObjectType.DLNA_PLAYLIST_ITEM:
			objectRef = new PlaylistItem(loc);
			break;

		case DLNAObjectType.DLNA_TEXT_ITEM:
			objectRef = new TextItem(loc);
			break;

		case DLNAObjectType.DLNA_CONTAINER:
			objectRef = new Container(loc);
			break;

		case DLNAObjectType.DLNA_ALBUM:
		case DLNAObjectType.DLNA_PHOTO_ALBUM:
			objectRef = new Album(loc);
			break;

		case DLNAObjectType.DLNA_MUSIC_ALBUM:
			objectRef = new MusicAlbum(loc);
			break;

		case DLNAObjectType.DLNA_GENRE:
			objectRef = new Genre(loc);
			break;

		case DLNAObjectType.DLNA_MUSIC_GENRE:
			objectRef = new MusicGenre(loc);
			break;

		case DLNAObjectType.DLNA_MOVIE_GENRE:
			objectRef = new MovieGenre(loc);
			break;

		case DLNAObjectType.DLNA_PLAYLIST_CONTAINER:
			objectRef = new PlaylistContainer(loc);
			break;

		case DLNAObjectType.DLNA_PERSON:
			objectRef = new Person(loc);
			break;

		case DLNAObjectType.DLNA_MUSIC_ARTIST:
			objectRef = new MusicArtist(loc);
			break;

		case DLNAObjectType.DLNA_STORAGE_SYSTEM:
			objectRef = new StorageSystem(loc);
			break;

		case DLNAObjectType.DLNA_STORAGE_VOLUME:
			objectRef = new StorageVolume(loc);
			break;

		case DLNAObjectType.DLNA_STORAGE_FOLDER:
		case DLNAObjectType.DLNA_PRIVATE_AUDIO_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_VIDEO_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_IMAGE_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_INTERNET_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_FOLDER_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_GENRE_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_PUBLISHER_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_ALBUM_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_PLAYLIST_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_ARTIST_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_DATE_ROOT:
		case DLNAObjectType.DLNA_PRIVATE_ALL_ROOT:
			objectRef = new StorageFolder(loc);
			break;

		default:
			/* Dummy object */
			objectRef = new HNDObject();
		}
		return objectRef;
	}

	/* ** Native Functions ** */
	private native boolean natFindHNDObject(HNDObjectLocator loc, int listIndex);
}
//[FEATURE_MEDIA_EXTENDER_END]//