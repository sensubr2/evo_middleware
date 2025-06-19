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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.content
 *  File Name           :  GroupContent.java
 *  Author              :  Sunil Kumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.si.event;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;

/**
 * <code>GroupContent</code> provides interface to Application for getting the
 * information related to Group result set like group id, Title of the result
 * which is represented in the group list, price, star rating, parental rating
 * rank, epginfo bits,genre, subgenre, grouptype, season number, thumbnail url.
 *
 * <p>
 * <B>For Example:</B>
 *
 * <pre>
 * Suppose there are 2 movies: Casino Royale and
 * Die Another Day which belongs to the
 * James Bond Series broadcaster can group together these contents
 * as 1 Group content with Title: Bond Series.
 * </pre>
 *
 * </p>
 */
public interface GroupContent extends Content {

	/**
	 * This value indicates group type is PUSH.
	 */
	public static final int GROUP_TYPE_PUSH = 0x01;

	/**
	 * This value indicates group type is SERIES.
	 */
	public static final int GROUP_TYPE_SERIES = 0x02;

	/**
	 * This value indicates group type is PRESENTATION.
	 */
	public static final int GROUP_TYPE_PRESENTATION = 0x04;

	/**
	 * This value indicates group type is SHOW.
	 */
	public static final int GROUP_TYPE_SHOW = 0x08;

	//GROUP_TYPE_FLAG_ONE_OFF is not required for Evolution. Hence
	// 0x10 is not exposed to Application.
	/**
	 * This value indicates group type is SERIES which is currently active also.
	 */
	public static final int GROUP_TYPE_ACTIVE_SERIES = 0x20;
	
	/**
	 * This value indicates groups are formed based on the Series name used in
	 * the event name which is signaled using the delimiter <0x8C> as specified
	 * in MOR-TCN-056.<br>
	 * Usually this group type is applicable for Broadcast events signaled as
	 * SERIES/PUSH Groups. NOTE: 0x40 is used for catchup in GSA
	 */
	public static final int GROUP_TYPE_SERIES_NAME = 0x80;
	/**
	 * This value indicates groups are formed based on the events booked in the
	 * PRIME TIME channels.<br>
	 * Usually this group type is applicable for Prime Time recored events.
	 */
	public static final int GROUP_TYPE_PRIME_TIME = 0x100;
	/**
	 * This value indicates groups are formed based on the season number <br>
	 * Usually this group type is applicable for episode grouping based on season number.
	 */
	public static final int GROUP_TYPE_SEASON = 0x200;

	/**
	 * Method returns the title of the group contents.
	 *
	 * @return the title of the grouped contents.
	 */
	public String getTitle();

	/**
	 * This method retrieves all the Content information for this Group.
	 *
	 * @return the content bits.
	 */
	public int getContentBits();

	/**
	 * Method returns the star rating of the group content.
	 *
	 * @return a star rating of the group content.
	 */
	public int getStarRating();

	/**
	 * Method returns the season number of the group content.
	 *
	 * @return a season number of the group content.
	 */
	public int getSeasonNumber();

	/**
	 * Method returns the number of members, of the group content.
	 *
	 * @return a number of members, of the group content.
	 */
	public int getNumberOfMembers();

	/**
	 * Method returns the parental rating of the group content.
	 *
	 * @return a parental rating of the group content.
	 */
	public int getParentalRating();

	/**
	 * Method to get the Group Type value.
	 * <p>
	 * Group Type can be any of the following:
	 * <ol>
	 * <li> {@link #GROUP_TYPE_PUSH}</li>
	 * <li> {@link #GROUP_TYPE_SERIES}</li>
	 * <li> {@link #GROUP_TYPE_PRESENTATION}</li>
	 * <li> {@link #GROUP_TYPE_SHOW}</li>
	 * </ol>
	 * </p>
	 *
	 * @return group type
	 */
	public int getType();

	/**
	 * Method returns the year of release for the associated group content.
	 *
	 * @return the yearOfRelease.
	 */
	public int getYearOfRelease();

	/**
	 * Method returns the series Id of group content, if group type is
	 * {@link #GROUP_TYPE_SERIES} else return 0.
	 *
	 * @return the seriesId.
	 */
	public int getSeriesId();

	/**
	 * Method returns the main genre of the group content.
	 *
	 * @return a main genre of the group content.
	 */
	public int getMainGenre();

	/**
	 * Method returns the sub genre of the group content.
	 *
	 * @return a sub genre of the group content.
	 */
	public int getSubGenre();

	/**
	 * Method returns the Thumbnail URL for the given group content.
	 *
	 * @return the thumbnailURL that application can use to display the image.
	 */
	public String getThumbnailURL();

	/**
	 * Method returns the source of <code>Content</code>.
	 *
	 * @return sourceType {@link ContentSourceType}
	 */
	public int getSource();

	/**
	 * Method returns the <code>Locator</code> associated with group content.
	 *
	 * @return Locator {@link Locator}
	 */
	public Locator getLocator();
	
	/**
	 * Method returns the <code>Locator</code> of associated parent group content, if this group content
	 * belongs to another group.
	 *
	 * @return Locator {@link Locator}
	 */
	public Locator getParentLocator();
	
	/**
	 * This method returns whether the content is Locked or unlocked. This
	 * method is used to get the lock status of remote events.
	 * 
	 * @return the lock status of series groups
	 */
	public boolean isLocked();
	
	/**
 	 * Method returns the recorded duration of last (recorded) episode in this group series
	 * 
	 * @return the recorded duration of last (recorded) episode in this group series
	 */
	public int getLastEpisodeRecordedDuration();

	/**
	 * Method returns content's channel number.
	 * 
	 * @return channelNumber
	 */
	public int getChannelNumber();

	/**
	 * Method to get Exhibition time of group content
	 * <p>
	 * Exhibition time is more of provision for operator to populate this as per
	 * requirement.
	 * <p>
	 * 
	 * @return the Exhibition time, time calculated in number of seconds since
	 *         EPOCH i.e. since 1st Jan 1970
	 */
	public long getExhibitionTime();

	/**
	 * Method returns channel name to which this Group belongs.
	 * 
	 * <p>
	 * NOTE: This property will be available only for the Group which
	 * contains Disk contents.
	 * </p>
	 * 
	 * @return the channelName
	 */
	public String getChannelName();

	/**
	 * Method sets the Offer title of the Group event, by which it has been
	 * purchased. If application calls this method the Group Offer title will be
	 * set in NVRAM Purchase history instead of Group title, based on the
	 * feature diversity defined in the lower layer.
	 *
	 * @param string
	 *            is passed that indicates the offer name of an IP event.
	 * @throws InvalidParameterException
	 *             if the offer name is null.
	 */
	public void setOfferTitle(String offerTitle)
			throws InvalidParameterException;
	
	/**
	 * Method to get the price of the content if it is a paid content.
	 * 
	 * <p>
	 * Price string returned will have maximum two decimal places.
	 * </p>
	 * 
	 * @return the price
	 */
	public String getPrice();
	
	/**
	 * Method to get the currency symbol for the group content.
	 * 
	 * <p>
	 * This field is used to display the currency format to the user.
	 * </p>
	 * 
	 * @return the currencySymbol
	 */
	public String getCurrencySymbol();

	/**
	 * Method returns the Service locator associated with group content.
	 *
	 * @return the service locator to which the Group belongs to.<br>
	 *
	 *         <b>Note:</b> Currently supported only for {@link #getOrigin()} of
	 *         ContentOriginType.HOME_NETWORK
	 */
	public Locator getServiceLocator();
	
	/**
	 * Method returns the CMDC content loctor, Polulated during content list query.
	 * This locator can be used  again in content list query to get next item.
	 * 
	 * @return the CMDCContentLocator string
	 */
	public String getCMDCContentLoctor();

	/**
	 * Method returns classification key string array list.
	 * This keys are currently used to show the packshot image in the asset listing screen.
	 *
	 * NOTE: When there is no classification key for any asset, will get empty string array.
	 *
	 * @return the ClassificationKeys string array.
	 */
	public String[] getClassificationKeys();

	/**
	 * Method returns the bill board URL for the group content.
	 *
	 * @return the billboardURL that application can use to display the image.
	 */
	public String getBillboardURL();

	/**
	 * Method returns ExtendedDescription object array list.
	 * <code>ExtendedDescription</code> provides interface for application to access
	 * the extended description of a content/offer/classification.
	 *
	 * @return ExtendedDescription[] object {@link ExtendedDescription}
	 */
	public Object[] getExtendedDescription();

	/**
	 * Method returns the sort title for the group content.
	 *
	 * @return the sort title that application can use to display.
	 */
	public String getSortTitle();
}
