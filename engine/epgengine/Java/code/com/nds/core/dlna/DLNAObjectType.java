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
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :
 *  File Name           :  DLNAObjectType.java
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * Interface to provide the various type of objects used in DLNA package.
 */

public interface DLNAObjectType {

	/**
	 * Indicates DLNA object of an unknown type.
	 */
	public static final int UNKNOWN_DLNA_OBJECT = 0;

	/**
	 * Indicates DLNA object of type item.
	 */
	public static final int DLNA_ITEM = 1;

	/**
	 * Indicates DLNA object of type audio item.
	 */
	public static final int DLNA_AUDIO_ITEM = 2;

	/**
	 * Indicates DLNA object of type music track.
	 */
	public static final int DLNA_MUSIC_TRACK = 3;

	/**
	 * Indicates DLNA object of type audio broadcast.
	 */
	public static final int DLNA_AUDIO_BROADCAST = 4;

	/**
	 * Indicates DLNA object of type audio book.
	 */
	public static final int DLNA_AUDIO_BOOK = 5;

	/**
	 * Indicates DLNA object of type video item.
	 */
	public static final int DLNA_VIDEO_ITEM = 6;

	/**
	 * Indicates DLNA object of type movie.
	 */
	public static final int DLNA_MOVIE = 7;

	/**
	 * Indicates DLNA object of type video broadcast.
	 */
	public static final int DLNA_VIDEO_BROADCAST = 8;

	/**
	 * Indicates DLNA object of type music video clip.
	 */
	public static final int DLNA_MUSIC_VIDEOCLIP = 9;

	/**
	 * Indicates DLNA object of type image item.
	 */
	public static final int DLNA_IMAGE_ITEM = 10;

	/**
	 * Indicates DLNA object of type photo.
	 */
	public static final int DLNA_PHOTO = 11;

	/**
	 * Indicates DLNA object of type playlist item.
	 */
	public static final int DLNA_PLAYLIST_ITEM = 12;

	/**
	 * Indicates DLNA object of type text item.
	 */
	public static final int DLNA_TEXT_ITEM = 13;

	/**
	 * Indicates DLNA object of type container.
	 */
	public static final int DLNA_CONTAINER = 14;

	/**
	 * Indicates DLNA object of container type album.
	 */
	public static final int DLNA_ALBUM = 15;

	/**
	 * Indicates DLNA object of container type photo album.
	 */
	public static final int DLNA_PHOTO_ALBUM = 16;

	/**
	 * Indicates DLNA object of container type music album.
	 */
	public static final int DLNA_MUSIC_ALBUM = 17;

	/**
	 * Indicates DLNA object of container type genre.
	 */
	public static final int DLNA_GENRE = 18;

	/**
	 * Indicates DLNA object of container type music genre.
	 */
	public static final int DLNA_MUSIC_GENRE = 19;

	/**
	 * Indicates DLNA object of container type movie genre.
	 */
	public static final int DLNA_MOVIE_GENRE = 20;

	/**
	 * Indicates DLNA object of type playlist container.
	 */
	public static final int DLNA_PLAYLIST_CONTAINER = 21;

	/**
	 * Indicates DLNA object of container type person.
	 */
	public static final int DLNA_PERSON = 22;

	/**
	 * Indicates DLNA object of container type music artist.
	 */
	public static final int DLNA_MUSIC_ARTIST = 23;

	/**
	 * Indicates DLNA object of container type storage system.
	 */
	public static final int DLNA_STORAGE_SYSTEM = 24;

	/**
	 * Indicates DLNA object of container type storage volume.
	 */
	public static final int DLNA_STORAGE_VOLUME = 25;

	/**
	 * Indicates DLNA object of container type storage folder.
	 */
	public static final int DLNA_STORAGE_FOLDER = 26;

	/**
	 * Indicates DLNA object of private container type Audio Root.
	 */
	public static final int DLNA_PRIVATE_AUDIO_ROOT = 27;

	/**
	 * Indicates DLNA object of private container type Video Root.
	 */
	public static final int DLNA_PRIVATE_VIDEO_ROOT = 28;

	/**
	 * Indicates DLNA object of private container type Image Root.
	 */
	public static final int DLNA_PRIVATE_IMAGE_ROOT = 29;

	/**
	 * Indicates DLNA object of private container type Internet Root.
	 */
	public static final int DLNA_PRIVATE_INTERNET_ROOT = 30;

	/**
	 * Indicates DLNA object of private container type Folder Root.
	 */
	public static final int DLNA_PRIVATE_FOLDER_ROOT = 31;

	/**
	 * Indicates DLNA object of private container type Genre Root.
	 */
	public static final int DLNA_PRIVATE_GENRE_ROOT = 32;

	/**
	 * Indicates DLNA object of private container type Publisher Root.
	 */
	public static final int DLNA_PRIVATE_PUBLISHER_ROOT = 33;

	/**
	 * Indicates DLNA object of private container type Album Root.
	 */
	public static final int DLNA_PRIVATE_ALBUM_ROOT = 34;

	/**
	 * Indicates DLNA object of private container type Playlist Root.
	 */
	public static final int DLNA_PRIVATE_PLAYLIST_ROOT = 35;

	/**
	 * Indicates DLNA object of private container type Artist Root.
	 */
	public static final int DLNA_PRIVATE_ARTIST_ROOT = 36;

	/**
	 * Indicates DLNA object of private container type Date Root.
	 */
	public static final int DLNA_PRIVATE_DATE_ROOT = 37;

	/**
	 * Indicates DLNA object of private container type All Root.
	 */
	public static final int DLNA_PRIVATE_ALL_ROOT = 38;

	/**
	 * Indicates DLNA object of type all.
	 */
	public static final int DLNA_PRIVATE_ALL_ITEMS = 39;

}
//[FEATURE_MEDIA_EXTENDER_END]//