/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :
 *  File Name           :  HNDObject.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
/**
 * <p>
 * <code>HNDObject</code> is an abstract class which is extended by the
 * <code> Item </code>, <code> AudioItem </code>, <code> VideoItem </code>,
 * <code> Image </code>, <code> container </code> etc classes.
 *
 * <br>
 * HNDObject methods are provided to get <code>
 * parent ID, title, creator, res, hndClass, writeStatus and isRestriced
 * status. <br>
 */

public class HNDObject implements Content {

	protected HNDObjectLocator objLoc = null;

	protected HNDObjectLocator parentObjLoc = null;

	private String title = null;

	private String creator = null;

	private String hndClass = null;

	private String writeStatus = null;

	private String iconUrl = null;

	private String deviceUDN = null;

	private int rating = 0;

	private boolean isRestricted = false;

	protected HNDObject() {
		this.objLoc = new HNDObjectLocator();
		this.parentObjLoc = new HNDObjectLocator();
	}

	/**
	 * Constructor
	 *
	 * @param loc
	 *            Locator of the HND Object.
	 * @throws DLNAException
	 *             If Object couldn't be created with the given locator. This is
	 *             happens when the results are flushed in native layer.
	 * @throws IllegalArgumentException
	 *             If the loc is null
	 */
	protected HNDObject(HNDObjectLocator loc) throws DLNAException,
			IllegalArgumentException {
		int ret = DLNAConstants.ERROR;

		if (loc == null) {
			throw new IllegalArgumentException();
		}
		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();
		ret = natGetHNDObject(loc);

		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that is used to get the Locator of this HND object.
	 *
	 * @return int indicates the locator of this HND object.
	 */
	public HNDObjectLocator getLocator() {
		return this.objLoc;
	}

	/**
	 * Method that is used to get the Locator of the parent object.
	 *
	 * @return HNDObjectLocator indicates the parent.
	 */
	public HNDObjectLocator getParent() {
		return this.parentObjLoc;
	}

	/**
	 * Method that returns the HND Object Title.
	 *
	 * @return String that indicates the Title.
	 * @throws DLNAException
	 *             will be thrown if the title is null.
	 */
	public String getTitle() {
		return this.title;
	}

	/**
	 * Method that returns the HND Object creator.
	 *
	 * @return String that indicates the creator.
	 * @throws DLNAException
	 *             will be thrown if the creator name is null.
	 */
	public String getCreator() {
		return this.creator;
	}

	/**
	 * Method that returns the HND Object class.
	 *
	 * @return String that indicates the class.
	 * @throws DLNAException
	 *             will be thrown if the class name is null.
	 */
	public String getObjectClass() {
		return this.hndClass;
	}

	/**
	 * Method that returns whether the HND object is restricted or not.
	 *
	 * @return boolean that indicates the hnd object is restricted or not.
	 *
	 */
	public boolean IsRestricted() {
		return this.isRestricted;
	}

	/**
	 * Method that returns the HND Object write status.
	 *
	 * @return String that indicates the write status.
	 * @throws DLNAException
	 *             will be thrown if the write status is not valid.
	 */
	public String getWriteStatus() {
		return writeStatus;
	}

	/**
	 * Method that returns url of Icon of an item.
	 *
	 * @return String that indicates url.
	 */
	public String getIconUrl() {
		return this.iconUrl;
	}

	/**
	 * Method that returns parental rating of an item.
	 *
	 * @return int that indicates Rating.
	 */
	public int getRating() {
		return this.rating;
	}


	/**
	 * This method stores the updated values of the HNDObject into the Media
	 * server.
	 *
	 * Currently this is implemented only for setting Last Viewed Position
	 * of VideoItem. Will be extended in future to support set on all objects.
	 *
	 * @throws DLNAException
	 *             Thrown if failed to save the object in server.
	 */
	public void commit() throws DLNAException {
		/* Implementation is done in sub-classes, where this method is over-ridden. */
	}

	/**
	 * Method that returns source type of the item.
	 *
	 * @return int {@link ContentSourceType.TYPE_DLNA }
	 */
	public int getSource() {
		return (ContentSourceType.TYPE_DLNA);
	}

	/**
	 * Method returns the origin type of <code>HNDObject</code>.
	 * 
	 * @return {@link ContentOriginType#HOME_NETWORK}
	 */
	public int getOrigin() {
		return ContentOriginType.HOME_NETWORK;
	}
	
	/**
	 * Method that returns UDN of the device in which the asset is preset.
	 * Note: This should be used when this object is returned as part
	 * of search results or a heterogeneous list.
	 *
	 * @return String that indicates UDN.
	 */
	public String getDeviceUDN() {

		return this.deviceUDN;
	}

	/*
	 * Method returns HndObject of the requested DLNA item type.
	 *
	 * @return HndObject.
	 */
	public static Content getDLNAObject(int itemType) {

		Content resultElement = null;

		switch (itemType) {

		case DLNAObjectType.DLNA_AUDIO_ITEM:
			resultElement = new AudioItem();
			break;
		case DLNAObjectType.DLNA_AUDIO_BOOK:
			resultElement = new AudioBook();
			break;
		case DLNAObjectType.DLNA_AUDIO_BROADCAST:
			resultElement = new AudioBroadcast();
			break;
		case DLNAObjectType.DLNA_IMAGE_ITEM:
			resultElement = new ImageItem();
			break;
		case DLNAObjectType.DLNA_MUSIC_TRACK:
			resultElement = new MusicTrack();
			break;
		case DLNAObjectType.DLNA_MUSIC_VIDEOCLIP:
			resultElement = new MusicVideoclip();
			break;
		case DLNAObjectType.DLNA_PHOTO:
			resultElement = new Photo();
			break;
		case DLNAObjectType.DLNA_VIDEO_ITEM:
			resultElement = new VideoItem();
			break;
		case DLNAObjectType.DLNA_CONTAINER:
			resultElement = new Container();
			break;
		case DLNAObjectType.DLNA_MOVIE:
			resultElement = new Movie();
			break;
		case DLNAObjectType.DLNA_MUSIC_ALBUM:
			resultElement = new MusicAlbum();
			break;
		case DLNAObjectType.DLNA_MUSIC_ARTIST:
			resultElement = new MusicArtist();
			break;
		case DLNAObjectType.DLNA_PHOTO_ALBUM:
			resultElement = new Album();
			break;
		case DLNAObjectType.DLNA_VIDEO_BROADCAST:
			resultElement = new VideoBroadcast();
			break;
		case DLNAObjectType.DLNA_PLAYLIST_ITEM:
			resultElement = new PlaylistItem();
			break;
		case DLNAObjectType.DLNA_TEXT_ITEM:
			resultElement = new TextItem();
			break;
		case DLNAObjectType.DLNA_PLAYLIST_CONTAINER:
			resultElement = new PlaylistContainer();
			break;
		case DLNAObjectType.DLNA_ALBUM:
			resultElement = new Album();
			break;
		case DLNAObjectType.DLNA_PERSON:
			resultElement = new Person();
			break;
		case DLNAObjectType.DLNA_MUSIC_GENRE:
			resultElement = new MusicGenre();
			break;
		case DLNAObjectType.DLNA_MOVIE_GENRE:
			resultElement = new MovieGenre();
			break;
		case DLNAObjectType.DLNA_GENRE:
			resultElement = new Genre();
			break;
		case DLNAObjectType.DLNA_STORAGE_SYSTEM:
			resultElement = new StorageSystem();
			break;
		case DLNAObjectType.DLNA_STORAGE_VOLUME:
			resultElement = new StorageVolume();
			break;
		case DLNAObjectType.DLNA_STORAGE_FOLDER:
			resultElement = new StorageFolder();
			break;
		default:
			/* Dummy object */
			resultElement = new HNDObject();
			break;
		}

		return resultElement;
	}

	/* Native Methods. */
	private native int natGetHNDObject(HNDObjectLocator loc);
}
//[FEATURE_MEDIA_EXTENDER_END]//