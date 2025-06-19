//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  Media.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>Media</code> interface provides application with the media related
 * information like media url, media type (thumbnail, poster, logo etc.)
 * 
 * <p>
 * Application can get a list of <code>Media</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_MEDIA_LIST} <br>
 * or <br>
 * through {@link Classification#getMediaList()} or
 * {@link Credit#getMediaList()}
 * </p>
 */
public interface Media {

	/**
	 * Constant to indicate that the media type is of POSTER.
	 */
	public static final int POSTER = 1;

	/**
	 * Constant to indicate that the media type is of TRAILER.
	 */
	public static final int TRAILER = 2;

	/**
	 * Constant to indicate that the media type is of BOX COVER.
	 */
	public static final int BOX_COVER = 3;

	/**
	 * Constant to indicate that the media type is of THUMBNAIL.
	 */
	public static final int THUMBNAIL = 4;

	/**
	 * Constant to indicate that the media type is of Channel Logo.
	 */
	public static final int CHANNEL_LOGO = 5;

	/**
	 * Constant to indicate that the media type is of Help Video.
	 */
	public static final int HELP_VIDEO = 6;

	/**
	 * Constant to indicate that the media type is of Theatre Logo.
	 */
	public static final int THEATRE_LOGO = 7;

	/**
	 * Constants 8 to 11, viz. PROVIDER_LOGO, LOGO, LOGO_HIGHLIGHTED & ARR are not used by Evolution.
	 */

	/**
	* Constant to indicate that the media type is of SVOD Classification.
	*/
	public static final int SVOD = 12;

	/**
	* Constant to indicate that the media type is of Broadcaster logo.
	*/
	public static final int BROADCASTER_LOGO = 13;

	/**
	* Constant to indicate that the media type is of Title Poster.
	*/
	public static final int TITLE_POSTER = 15;


	/**
	 * Method to get the media URL from where actual information can be
	 * retrieved.
	 *
	 * @return the uri.
	 */
	public String getUri();

	/**
	 * Method to get the media type.
	 * 
	 * <p>
	 * Media can be of following types:
	 * <ol>
	 * <li> {@link #POSTER}</li>
	 * <li> {@link #THUMBNAIL}</li>
	 * <li> {@link #TRAILER}</li>
	 * <li> {@link #BOX_COVER}</li>
	 * <li> {@link #CHANNEL_LOGO}</li>
	 * <li> {@link #HELP_VIDEO}</li>
	 * <li> {@link #THEATRE_LOGO}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the mediaType.
	 */
	public int getType();
}
//[FEATURE_RICH_METADATA_END]//
