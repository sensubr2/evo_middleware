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
package com.nds.core.epg.si.event;

import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.service.ServiceLocator;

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
public class GroupContentImpl implements GroupContent {

    private static final int PRICE_CONVERSION_FACTOR = 100;

	/*
	 * extendedDescriptors
	 */
	public Object[] extDescriptions;

	/*
	 * ClassificationKeys.
	 * NOTE:
	 * Should not be access directly other than GlobalSearchResultListImpl.java file.
	 * Only getter is implemented to get the values of classificationKeys member.
	 */
	public String[] classificationKeys;

	private ServiceLocator serviceLocator;

	/*
	 * locator.
	 */
	private Locator loc;

	/*
	 * locator.
	 */
	private Locator parentLoc;

	/*
	 * Group title.
	 */
	private String title;

	/*
	 * Group offer title.
	 */
	private String offerTitle;

	/*
	 * Thumbnail URL associated with the group
	 */
	private String thumbnailURL;

	/*
	 * Channel Name to which this group is associated with
	 */
	private String channelName;

	/*
	 * Currency symbol.
	 */
	private String currencySymbol;

	/*
	 * Price value converted in to string format.
	 */
	private String priceStr;
	
	/*
	 * CMDC content loctor. Populated during global search
	 */
	private String CMDCContentLocator;

	/*
	 * Bill board URL associated with the event
	 */
	private String billboardURL;

	/*
	 * Sort title associated with the event
	 */
	private String sortTitle;

	/*
	 * Exhibition Time
	 */
	private long exhibitionTime;

	/*
	 * Price value.
	 */
	private long price;
	
	/*
	 * Group Content.
	 */
	private int contentBits;

	/*
	 * Group type of the Content.
	 */
	private int groupType;

	/*
	 * Series Id.
	 */
	private int seriesId;

	/*
	 * Star Rating
	 */
	private int starRating;

	/*
	 * Group Content parental Rating.
	 */
	private int parentalRating;

	/*
	 * Group Content Season number.
	 */
	private int seasonNumber;

	/*
	 * Group Content number of members.
	 */
	private int numberOfMembers;

	/*
	 * Year of Release
	 */
	private int yearOfRelease;

	/*
	 * Main Genre
	 */
	private int mainGenre;

	/*
	 * Sub Genre
	 */
	private int subGenre;

	/*
	 * the recorded duration of last (recorded) episode in this group series
	 */
	private int lastEpRecDur;

	/*
	 * Group Content Channel number.
	 */
	private int channelNumber;

	/*
	 * Disk Storing Type
	 */
	private boolean lockStatus;
	
	/*
	 * Public constructor to instantiate the object of
	 * <code>GroupContent</code>.
	 */
	public GroupContentImpl() {
		this.exhibitionTime = 0;
		this.price = 0;
		this.thumbnailURL = null;
		this.title = null;
		this.offerTitle = null;
		this.channelName = null;
		this.currencySymbol = null;
		this.priceStr = null;
		this.contentBits = 0;
		this.groupType = 0;
		this.parentalRating = 0;
		this.seasonNumber = 0;
		this.seriesId = 0;
		this.starRating = 0;
		this.numberOfMembers = 0;
		this.yearOfRelease = 0;
		this.mainGenre = 0;
		this.subGenre = 0;
		this.loc = new LocatorImpl();
		this.parentLoc = new LocatorImpl();
		this.lockStatus = false;
		this.lastEpRecDur = 0;
		this.serviceLocator = new DVBServiceLocatorImpl();
		this.classificationKeys = new String[0];
		this.billboardURL = null;
		this.extDescriptions = null;
		this.sortTitle = null;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getTitle()
	 */
	public String getTitle() {
		return this.title;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getContentBits()
	 */
	public int getContentBits() {
		return this.contentBits;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getStarRating()
	 */
	public int getStarRating() {
		return this.starRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getSeasonNumber()
	 */
	public int getSeasonNumber() {
		return this.seasonNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getNumberOfMembers()
	 */
	public int getNumberOfMembers() {
		return this.numberOfMembers;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getParentalRating()
	 */
	public int getParentalRating() {
		return this.parentalRating;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getType()
	 */
	public int getType() {
		return this.groupType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getYearOfRelease()
	 */
	public int getYearOfRelease() {
		return this.yearOfRelease;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getSeriesId()
	 */
	public int getSeriesId() {
		if (this.groupType == GroupContent.GROUP_TYPE_SERIES) {
			return this.seriesId;
		} else {
			return 0;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getMainGenre()
	 */
	public int getMainGenre() {
		return this.mainGenre;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getSubGenre()
	 */
	public int getSubGenre() {
		return this.subGenre;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getThumbnailURL()
	 */
	public String getThumbnailURL() {
		return this.thumbnailURL;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getSource()
	 */
	public int getSource() {
		return ContentSourceType.TYPE_GROUP;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.content.Content#getOrigin()
	 */
	public int getOrigin() {
		return ((LocatorImpl)this.getLocator()).getOrigin();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getLocator()
	 */
	public Locator getLocator() {
		return this.loc;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getParentLocator()
	 */
	public Locator getParentLocator(){
		return this.parentLoc;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#isLocked()
	 */
	public boolean isLocked() {
		//[FEATURE_PPVR_SUPPORT_START]//
		/* this.lockStatus will be updated during gsa query based on the filter , 
		a proper solution to be to handle this in a separate interface by passing a filter, which is to be implemented
		*/
		if ( ((this.groupType&GroupContent.GROUP_TYPE_SERIES) == GroupContent.GROUP_TYPE_SERIES) || 
		      ((this.groupType&GroupContent.GROUP_TYPE_ACTIVE_SERIES) == GroupContent.GROUP_TYPE_ACTIVE_SERIES))  {
			return this.lockStatus;
		}
		else 
		//[FEATURE_PPVR_SUPPORT_END]//
		{
			return natIsGroupLocked(this.loc, this.groupType);
		}	
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getLastEpisodeRecordedDuration()
	 */
	public int getLastEpisodeRecordedDuration(){
		return this.lastEpRecDur;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getChannelNumber()
	 */
	public int getChannelNumber() {
		return this.channelNumber;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getExhibitionTime()
	 */
	public long getExhibitionTime() {
		return this.exhibitionTime;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.si.event.GroupContent#getChannelName()
	 */
	public String getChannelName() {
		return this.channelName;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.si.event.GroupContent#setOfferTitle()
	 */
	public void setOfferTitle(final String offerTitle)
			throws InvalidParameterException {
		if (offerTitle == null) {
			throw new InvalidParameterException(0, "Invalid Offer title");
		}
		this.offerTitle = offerTitle;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.si.event.GroupContent#getPrice()
	 */
	public String getPrice() {
		if (this.priceStr == null) {
			/*
			 * Price value got from Headend is multiples of 10000, So the price
			 * is twice divided by 100 and to accomplish the currency format for
			 * two decimal places, the Price conversion factor value is changed
			 * to 100 instead of 10000
			 */
			long wholeVal = this.price / PRICE_CONVERSION_FACTOR;
			wholeVal = wholeVal / PRICE_CONVERSION_FACTOR;
			final long decVal = this.price % PRICE_CONVERSION_FACTOR;
			String wholeNumber = null;
			String decimalNumber = null;
			final StringBuffer wholeNumberBuff = new StringBuffer(
					Long.toString(wholeVal));
			StringBuffer decNumberBuff = null;

			if ((decVal > 0) && (decVal < 10)) {
				decNumberBuff = new StringBuffer(".0");
				decNumberBuff.append(Long.toString(decVal));
				decimalNumber = new String(decNumberBuff);
			} else if ((decVal >= 10) && (decVal < 100)) {
				decNumberBuff = new StringBuffer(".");
				decNumberBuff.append(Long.toString(decVal));
				decimalNumber = new String(decNumberBuff);
			} else {
				decNumberBuff = new StringBuffer(".00");
				decimalNumber = new String(decNumberBuff);
			}

			wholeNumberBuff.append(decimalNumber);
			wholeNumber = new String(wholeNumberBuff);
			this.priceStr = wholeNumber;
		}
		
		return this.priceStr;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.si.event.GroupContent#getCurrencySymbol()
	 */
	public String getCurrencySymbol() {
		return this.currencySymbol;
	}

	public Locator getServiceLocator() {
		return this.serviceLocator;
	}
	
	/*
	 * (non-Javadoc)
	 * @see com.nds.core.content.Content.GroupContent#getCMDCContentLoctor()
	 */
	public String getCMDCContentLoctor()
	{
		return this.CMDCContentLocator;
	}

	public String[] getClassificationKeys() {
		return this.classificationKeys;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.si.event.GroupContent#getBillboardURL()
	 */
	public String getBillboardURL() {
		return this.billboardURL;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.si.event.GroupContent#getExtendedDescription()
	 */
	public Object[] getExtendedDescription() {
		return this.extDescriptions;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.si.event.GroupContent#getSortTitle()
	 */
	public String getSortTitle() {
		return this.sortTitle;
	}

	/* Native functions */
	private native boolean natIsGroupLocked(Locator loc, int groupType);
}
