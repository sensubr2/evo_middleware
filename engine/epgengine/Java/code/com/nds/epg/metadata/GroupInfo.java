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
 *  File Name           :  GroupInfo.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.Locator;

/**
 * <code>GroupInfo</code> provides interface to application for accessing the
 * group information associated with a content.
 * 
 * <p>
 * This information will be available only if {@link BaseContent} is of type
 * {@link BaseContent#GROUP} or {@link BaseContent#COLLAPSED}
 * </p>
 * 
 * @see BaseContent
 */
public interface GroupInfo {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */

	/**
	 * Content is of sub group type push.
	 */
	public static final byte PUSH = 0x01;

	/**
	 * Content is of sub group type series.
	 */
	public static final byte SERIES = 0x02;

	/**
	 * Content is of sub group type presentation.
	 */
	public static final byte PRESENTATION = 0x04;

	/**
	 * Content is of sub group type show.	 
	 */
	public static final byte SHOW = 0x08;

	/**
	 * Method returns the Group Id.
	 * 
	 * <p>
	 * This field will be present only if {@link #getType()} returns
	 * {@link #SERIES}.<br>
	 * If a content is not part of any series then this method will return 0
	 * else a valid series id greater than 0 is returned.
	 * </p>
	 * 
	 * @return the groupId.
	 */
	public long getId();

	/**
	 * Method to get the parent group locator, to which this content belongs to.
	 * 
	 * @return the Locator.
	 */
	public Locator getParentLocator();

	/**
	 * Method returns the sub group type of the content.
	 * 
	 * @return the groupType which could be {@link #PRESENTATION} or
	 *         {@link #PUSH} or {@link #SERIES} or {@link #SHOW}
	 */
	public int getType();

	/**
	 * Method to get the episode title for this content if it a part of series.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This field will be available only if
	 * {@link #getType()} returns {@link #SERIES}. In this case, the content
	 * title is the series name.
	 * </p>
	 * 
	 * @return the episodeTitle.
	 */
	public String getEpisodeTitle();

	/**
	 * Method to get the season number associated with this content, if it is a
	 * part of a series.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>Only present if this content is a season of a show
	 * or series i.e. if {@link #getType()} is either {@link #SERIES} or
	 * {@link #SHOW}.
	 * </p>
	 * 
	 * @return the seasonNumber.
	 */
	public long getSeasonNumber();

	/**
	 * Method to get the episode number of this content if it belongs to a
	 * series.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>Only present if this content is a season of a show
	 * or series i.e. if {@link #getType()} is either {@link #SERIES} or
	 * {@link #SHOW}.
	 * </p>
	 * 
	 * @return the episodeNumber.
	 */
	public long getEpisodeNumber();

	/**
	 * Method to return the number of members of this type of contents present.
	 * 
	 * <p>
	 * <strong>NOTE: </strong>This will be present only if the content is of
	 * type either {@link BaseContent#GROUP} or {@link BaseContent#COLLAPSED}.
	 * </p>
	 * 
	 * @return the numOfMembers.
	 */
	public long getMemberCount();
}
//[FEATURE_RICH_METADATA_END]//
