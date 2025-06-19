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
 *  File Name           :  BaseContent.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.core.content.ContentSourceType;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.VideoOutputGroup;

/**
 * <code>BaseContent</code> provides interface for application to access the
 * minimum basic content properties.
 * 
 * <p>
 * These properties are the basic properties which application needs to display
 * at the 1st level.
 * </p>
 * 
 * <p>
 * Application can get <code>BaseContent</code> object through a previous query
 * to {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_BASE_CONTENT}
 * </p>
 */
public interface BaseContent {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Content is a concrete instance.
	 */
	public static final byte INSTANCE = 1;

	/**
	 * Content is of type group.
	 * 
	 * <p>
	 * This means that this is a grouped content based on different grouping
	 * criteria. Grouping criteria could be based on show, series, presentation,
	 * push etc. Application/User can expand this content further to get the
	 * node contents belonging to this group.
	 * </p>
	 */
	public static final byte GROUP = 2;

	/**
	 * Content is of type collapsed instance.
	 * 
	 * <p>
	 * This means that this is a collapsed content based on different collapsing
	 * criteria. Collapsing criteria could be series or similar content title
	 * etc. Application/User can expand this content further to get the node
	 * contents belonging to this collapsed group. <br>
	 * Collapsed Instance can be part of grouped content also but not vice
	 * versa. Usually collapsed instances are part of the global search result
	 * where collapsing is performed by the search engines. </br>
	 * </p>
	 */
	public static final byte COLLAPSED = 3;

	/**
	 * Method to get the type of content.
	 * 
	 * <p>
	 * Well known types are:
	 * <ol>
	 * <li>{@link #INSTANCE}</li>
	 * <li>{@link #GROUP}</li>
	 * <li>{@link #COLLAPSED}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the baseContentType
	 */
	public int getType();

	/**
	 * Method to indicate whether the content is an adult content or not.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This field is independent of
	 * {@link #getParentalRating()} return value. Server is responsible for
	 * filling this information and return it as part of response. This value
	 * will not be determined at the client STBs.
	 * </p>
	 * 
	 * @return true/false
	 */
	public boolean isAdult();

	/**
	 * Method to get the source of content i.e. from where the content is being
	 * transmitted.
	 * 
	 * <p>
	 * A content can be available on the Broadcast stream or VOD server or PDL
	 * server or it could also be present on the local storage i.e. hard disk.
	 * </p>
	 * 
	 * @return the sourceType.
	 * @see ContentSourceType
	 */
	public int getSource();

	/**
	 * Method to get the event id associated with this content.
	 * 
	 * <p>
	 * <b>NOTE:</b> This field is available only for broadcast contents i.e. if
	 * {@link #getSource()} returns {@link ContentSourceType#TYPE_BROADCAST}
	 * </p>
	 * 
	 * @return the eventId.
	 */
	public int getEventId();

	/**
	 * Method to get the parental rating associated with this content.
	 * 
	 * @return the parentalRating.
	 */
	public int getParentalRating();

	/**
	 * Method to get the title of the content.
	 * 
	 * @return the contentTitle.
	 */
	public String getTitle();

	/**
	 * Method returns the content user nibble in the content descriptor(present
	 * in EIT).
	 * 
	 * @return the array of userNibble
	 */
	public byte[] getUserNibbles();

	/**
	 * Method to get the grouping related information for this content.
	 * 
	 * <p>
	 * This information will be available only if {@link BaseContent} is of type
	 * {@link #GROUP} or {@link #COLLAPSED}
	 * </p>
	 * 
	 * @return the groupInfo.
	 * @see GroupInfo
	 */
	public GroupInfo getGroupInfo();

	/**
	 * Method to get the Service details for this content.
	 * 
	 * <p>
	 * A service is represented as a dvb triplet: <b>dvb://onid.tsid.sid.</b>
	 * where onid, tsid and sid are 16 bits integer encoded as hexadecimal
	 * characters. <br>
	 * <strong>NOTE: </strong> This field will be available only for the
	 * broadcasted contents. That is if {@link #getSource()} is equal to
	 * {@link ContentSourceType#TYPE_BROADCAST} </br>
	 * </p>
	 * 
	 * @return the serviceId - Unique string containing the DVB service triplet.
	 */
	public String getService();

	/**
	 * Method returns the content duration in milli seconds.
	 * 
	 * @return the contentDuration in milli seconds.
	 */
	public long getDuration();

	/**
	 * Method to get the start time of this content.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> For VOD/PDL contents this method will return the
	 * content ingestion time into the server.
	 * </p>
	 * 
	 * @return the startTime, time calculated in number of seconds since EPOCH
	 *         i.e. since 1st Jan 1970
	 */
	public long getStartTime();

	/**
	 * Method to get the star rating associated with this content.
	 * 
	 * @return the starRating.
	 */
	public int getStarRating();

	/**
	 * Method to get the audio type associated with this content.
	 * 
	 * <p>
	 * Audio types could be:
	 * <ol>
	 * <li> {@link AudioTypes#NO_SOUND}</li>
	 * <li> {@link AudioTypes#MONO}</li>
	 * <li> {@link AudioTypes#STEREO}</li>
	 * <li> {@link AudioTypes#DOLBY_DIGITAL}</li>
	 * <li> {@link AudioTypes#DOLBY_PROLOGIC}</li>
	 * <li> {@link AudioTypes#SURROUND}</li>
	 * <li> {@link AudioTypes#MOVIE_THEATRE}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the audioType.
	 * @see AudioTypes
	 */
	public int getAudioType();

	/**
	 * Method returns the aspect ratio of this content.
	 * 
	 * <p>
	 * Aspect ratio values could be:
	 * <ol>
	 * <li> {@link VideoOutputGroup#ASPECT_RATIO_16_9}</li>
	 * <li> {@link VideoOutputGroup#ASPECT_RATIO_4_3}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the aspectRatio.
	 */
	public int getAspectRatio();

	/**
	 * Method to get the video format of the content.
	 * 
	 * <p>
	 * Video format values could be:
	 * <ol>
	 * <li> {@link VideoOutputGroup#VIDEO_OUTPUT_GROUP_TYPE_SD}</li>
	 * <li> {@link VideoOutputGroup#VIDEO_OUTPUT_GROUP_TYPE_HD}</li>
	 * <li> {@link VideoOutputGroup#VIDEO_OUTPUT_GROUP_TYPE_3D}</li>
	 * <li> {@link VideoOutputGroup#VIDEO_OUTPUT_GROUP_TYPE_UHD_4K}</li>
	 * <li> {@link VideoOutputGroup#VIDEO_OUTPUT_GROUP_TYPE_UHD_HDR}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the videoFormat.
	 */
	public int getVideoFormat();

	/**
	 * Method to get the end availability for this content.
	 * 
	 * <p>
	 * For content instance of source {@link ContentSourceType#TYPE_BROADCAST},
	 * this carry the content end broadcast time. <br>
	 * For content instance of source {@link ContentSourceType#TYPE_VOD} or
	 * {@link ContentSourceType#TYPE_PDL}, this carry the expiry date time.
	 * </p>
	 * 
	 * @return the endAvailibility, time calculated in number of milliseconds
	 *         since EPOCH i.e. since 1st Jan 1970
	 */
	public long getEndAvailibility();

	/**
	 * Method to get the production year of the content.
	 * 
	 * <p>
	 * By production year it is meant the year of release for this particular
	 * content. This information is generally useful for content like movies. <br>
	 * Production year will be returned as integers like 2000 or 1992 etc.
	 * </p>
	 * 
	 * @return the productionYear.
	 */
	public int getProductionYear();

	/**
	 * Method to get the production location of the content i.e. the country
	 * where the content has been produced.
	 * 
	 * @return the productionLocation.
	 */
	public String getProductionLocation();

	/**
	 * Method to indicate whether the content is of type catch-up or not.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> Server is responsible for filling this information
	 * and return it as part of response. This value will not be determined at
	 * the client STBs.
	 * </p>
	 * 
	 * @return true/false
	 */
	public boolean isCatchup();

	/**
	 * Method to get the locator, for identifying this content.
	 * 
	 * @return the Locator.
	 */
	public Locator getLocator();
}
//[FEATURE_RICH_METADATA_END]//
