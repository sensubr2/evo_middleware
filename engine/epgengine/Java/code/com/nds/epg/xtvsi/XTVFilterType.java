/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  XTVFilterType.java	              					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XtvSI module	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   sujaln  $$Date:   Jun 25 2007 16:33:52  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

/**
 * Interface provides the Xtv filter types.
 */

public interface XTVFilterType {
	/**
	 * No Filter was applied.
	 */
	public static final int NONE = 0;

	/**
	 * Filter all the items those are not marked as hidden.
	 */
	public static final int SHOWN = 1;

	/**
	 * Filter all the items those are marked as hidden.
	 */
	public static final int HIDDEN = 2;

	/**
	 * Filter all the record type items those are present on the disk.
	 */
	public static final int RECORDED_ON_DISK = 3;

	/**
	 * Filter all the items that are currently recording.
	 */
	public static final int RECORDING = 4;

	/**
	 * Filter all the items that are failed.
	 */
	public static final int FAILED_BOOKING = 5;

	/**
	 * Filter all the items booked for record type items(past/present/future).
	 */
	public static final int RECORD = 6;

	/**
	 * Filter only the items shown on to be record/remind list(present/Feature).
	 */
	public static final int BOOKED = 7;

	/**
	 * Filter all the items booked for remind type items(past/present/future).
	 */
	public static final int REMIND = 8;

	/**
	 * Filter all the regular user dvb scheduler items (excluded RB, XPush & Timebased
	 * recordings).
	 */
	public static final int REGULAR = 9;

	/**
	 * Filter all the viewed items(played back events).
	 */
	public static final int VIEWED = 10;

	/**
	 * Filter only the review buffer items.
	 */
	public static final int REVIEW_BUFFER = 11;

	/**
	 * Filter only the booked from review buffer items.
	 */
	public static final int BOOKED_FROM_REVIEW_BUFFER = 12;

	/**
	 * Filter all the IPPV items.
	 */
	public static final int IPPV = 13;

	/**
	 * Filter all that are marked as copy to external devices(like VCR).
	 */
	public static final int COPY = 14;

	/**
	 * Filter all the items in history.
	 */
	public static final int HISTORY = 15;

	/**
	 * Filter all the viewed items of recorded series
	 */
	public static final int SERIES_LINK_RECORDED_VIEWED = 16;

	/**
	 * Filter all the not viewed items of recorded series
	 */
	public static final int SERIES_LINK_RECORDED_NON_VIEWED = 17;

	/**
	 * Filter all the recorded series
	 */
	public static final int SERIES_LINK_RECORDED_ALL = 18;

	/**
	 * Filter all program booked by series link
	 */
	public static final int SERIES_LINK_ALL = 19;

	/**
	 * Filter all program which are pin protected
	 */
	public static final int KEEP = 20;

	/**
	 * Filter all program which are not Viewed
	 */
	public static final int NOT_VIEWED = 21;

	/**
	 * Filter all future program which are booked for record
	 */
	public static final int BOOKED_FOR_RECORD = 22;

	/**
	 * Filter all the record type items those are present on the disk which are
	 * fully or partially recorded
	 */
	public static final int RECORDED_FULL_PARTIAL = 23;

	/**
	 * Filter all the record type items those are currently recording and booked
	 * for record(Present/Future)
	 */
	public static final int CURRENT_FUTURE_RECORD = 24;

	/**
	 * Filter all program booked by series link (present/future)
	 */
	public static final int SERIES_LINK_BOOKED = 25;

	/**
	 * Filter all the XPUSH items those are present on the disk which are fully
	 * recorded.
	 *
	 * NOTE: Above behavior will happen only when the planner visibility flag is
	 * set to record success.
	 */
	public static final int XPUSH = 26;

	/**
	 * Filter all the Manual Record items(past/present/future) those are Booked
	 * or Record for ManualRecordFrequency type ManualRecordFrequency.ONCE
	 *
	 * Application needs to set this filter through
	 * XTVManager.getInstance().getXTVEventList()
	 */
	public static final int MANUAL_RECORD_ONCE = 27;

	/**
	 * Filter all the Manual Record items. This filter will give all manual
	 * booking.(past/present/future) a)if Application set this filter through
	 * XTVManager.getInstance().getXTVEventList() then getXTVEventList() returns
	 * all the manual Recording(ONCE,RECURRENCE both)
	 *
	 * b)If Application set this filter through
	 * XTVCollectionInfo.getXTVEventList() then getXTVEventList returns the
	 * Recurring Manual Recording events corresponding to the single collection
	 */
	public static final int MANUAL_RECORD_ALL = 28;

	/* Latish - Booking impl */
	/**
	 * Filter for the IP events that are downloading or downloaded and are ready
	 * to play.
	 */
	public static final int CONTENT_DOWNLOAD = 29;

	/**
	 * Filter for all the IP Events of download type. It includes all the events
	 * like booked,downloading and downloaded.
	 */
	public static final int CONTENT_DOWNLOAD_ALL = 30;

	/**
	 * Filter for the IP events that are downloading or downloaded and are ready
	 * to play but not viewed yet. It is similar to CONTENT_DOWNLOAD, but
	 * includes only events that are not viewed.
	 */
	public static final int CONTENT_DOWNLOAD_NOT_VIEWED = 31;

	/**
	 * Filter for the booked IP events that are yet to be downloaded. It
	 * includes all the events that are booked for download, but the download is
	 * not yet started i.e. queued for download.
	 */
	public static final int CONTENT_DOWNLOAD_BOOKED = 32;

	/* Latish - Booking imp - END */

	/**
	 * Filter all the XPUSH events (e.g. booked, recording , partially recorded, fully recorded, faild etc)
	 *
	 * NOTE: Above behavior will not happen only when the planner visibility flag is
	 * set to record success, then query will result in only fully recorded events.
	 */
	public static final int XPUSH_ALL = 33;

	/**
	 * Filter all viewed XPUSH events.
	 *
	 * NOTE: If the planner visibility flag is set to record success then
	 * the list will not have partially recorded content.
	 */
	public static final int XPUSH_VIEWED = 34;

	/**
	 * Filter all non viewed XPUSH events
	 *
	 * NOTE: If the planner visibility flag is set to record success then
	 * the list will not have partially recorded content.
	 */
	public static final int XPUSH_NOT_VIEWED = 35;

	/**
	 * Filter for all the IP events that are ready to play,
	 *except trailer/help/marketing videos.
	 */
	public static final int CONTENT_DOWNLOAD_REGULAR_EVENTS = 36;

	/**
	 *  This filter will include the recorded programs and in addition
	 *  will include downloaded and failed PDL assets.
	 *  It excludes the presently downloading assets.
	 */
	public static final int CONTENT_RECORDED_DOWNLOADED = 37;

	/**
	 * Filter for fully downloaded and Failed PDL events.
	 */
	public static final int CONTENT_FULLY_DOWNLOADED_AND_FAILED = 38;

	/**
	 * Filter all downloaded and recorded events which are viewed.
 	 */
 	public static final int RECORDED_AND_DOWNLOADED_VIEWED = 41;

    /**
	 * When STB is in live phase mode and RB reached the depth, xtv will
	 * automatically create a new RB file which is called as file2. During this
	 * sceanrio, user can navigate upto file1 events and when crossing the file1
	 * boundary, xtv will raise the catch up to live event. hence, we can't
	 * navigate on file2 events.
	 *
	 * Suppose if you are quering the RB events with "REVIEW_BUFFER" filter, it
	 * will return the events from file1 + file2 and will lead the confusion to
	 * the user. We can use this new filter to resolve this issue.
	 *
	 * Filter to get the review buffer events from file1. It will return the
	 * list size as zero when the split is not happened. Before calling this
	 * fitler, application need to check whether RB split has happened.
	 *
	 * @see com.nds.epg.stream#isInReviewBufferDepth()
	 */
	public static final int REVIEW_BUFFER_FILE1 = 42;

    /**
     * Filter for the fully downloaded and failed regular events and not the
     * events which are downloading. This will not include the marketing video,
     * trailers and help video.
     */
    public static final int CONTENT_FULLY_DOWNLOADED_AND_FAILED_REGULAR_EVENTS = 44;
	
	/** 
	 * Filter for playable regular events(recorded & recording) and 
	 * playable VOD assets(downloaded & downloading). It excluded failed and
	 * future booked events.
	 */
	  public static final int RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED = 45;
  
	/**
	 * Filter for playable regular events(recorded & recording) and 
	 * playable VOD assets(downloaded & downloading) which are viewed.
	 * It excluded failed one. 
	 */
	 public static final int RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED = 46;

	/**
	 * Filter all currently recording events and 
	 * scheduler triggered to start but not yet recording 
	 *
	 *<p>
	 *<b>NOTE:</b> This filter should not be used for planner display purposes and should be used 
	 * in boot up for getting the list of recordings to decide the first live tune logic.
	 *</p>
	 *
	 *@deprecated Use {@link XTVFilterType#RECORDING_AND_RECORD_STARTING_AND_TOBE_STARTED}
	 */
	 public static final int RECORDING_AND_RECORD_STARTING = 47;
	 
	 /**
	  * Filter all currently recording events and scheduler triggered to
	  * start but not yet recording. For this filter type additional state validation
	  * and condition checks to avoid timing issues are added in XTV.
	  * 
	  * <p>
	  * <b>NOTE:</b> This filter should not be used for planner display purposes and should be used 
	  * in boot up for getting the list of recordings to decide the first live tune logic.
	  * </p>
	  */
	 public static final int RECORDING_AND_RECORD_STARTING_AND_TOBE_STARTED = 48;

	/**
	 * Filter all Prime Time Recording events.
	 * For fetching Prime Time recording events belonging one particular service, 
	 * XTVCollectionInfo shall be used. 
	 * 
	 */
	public static final int PRIME_TIME_ALL = 49;

	/**
	 * This filter will include the recorded programs and in addition will
	 * include downloaded PDL assets (similar to CONTENT_RECORDED_DOWNLOADED).
	 * It excludes the presently downloading assets, Trailers, Marketing videos
	 * and Help videos.
	 */
	public static final int CONTENT_RECORDED_DOWNLOADED_REGULAR = 50;

	/**
	 * Filter all the BDL Ad assets
	 * BDL Ad assets are used for Ads substitution
	 */
	public static final int BDL_AD_ASSETS_ALL = 52;


	/**
	 * Filter recorded BDL Ad assets
	 * BDL Ad assets are used for Ads substitution
	 */
	public static final int BDL_AD_ASSETS_RECORDED = 53;
}
