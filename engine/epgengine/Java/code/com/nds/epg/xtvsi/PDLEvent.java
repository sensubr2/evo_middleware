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
 *  Project Name        		:  VMEngine                                     *
 *  Task/Module Name    		:  com.nds.epg.xtvsi							*
 *  File Name           		:  PDLEvent.java                   				*
 *  Author              		:  Kirti Kitekar                                *
 *  Originated          		:									            *
 *                                                                             	*
 *  Description         		:  Interface to deal with various XTV SI module	*
 *                                                              				*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                		*
 *  $Revision:   1.0  $$Author:   KirtiK  $$Date:   Sept 28 2007   $ 			*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.system.DiskException;

/**
 * <p>
 * <code>PDLEvent</code> is an interface represents the PDL events.
 * </p>
 *
 * <p>
 * <code>PDLEvent</code> interface provides methods for the PDL events stored
 * in disk.
 * </p>
 *
 * <p>
 * <code> PDLEvent </code> extends <code> DiskEvent </code> Interface. Events
 * that are downloaded from the OIG server are part of PDLEvent.
 * </p>
 *
 * <p>
 * API {@link getIPEvent} return an IPEvent. The IPEvent properties should be
 * set in the EPG. To book the IPEvent {@link addEventBooking} is used.
 * <code>PDLEvent</code> have API's to know the download status of the event,
 * download priority of an event, download start time of an event, content type
 * of an event(it can be trailor or movie), content url of an event, progressive
 * playback flag setting of an event.
 * </p>
 *
 * <p>
 * The list of API's that are supported for HOME_NETWORK / REMOTE_NETWORK events:
 * <li> {@link #getEventDownloadStatus()} </li>
 * <li> {@link #getEventContentType()} </li>
 * </p>
 */

public interface PDLEvent extends DiskEvent {

	/**
	 * Method returns event downloaded Status. The event's status - download,
	 * downloading, partial etc...
	 *
	 * @return integer that indicates event downloaded Status.
	 * @see DownloadStatus
	 * @throws BookingException
	 *             If download status is not valid.
	 */
	public int getEventDownloadStatus() throws BookingException;

	/**
	 * Method returns the various event Download status reason. if Download
	 * Status is partial downloadinging then getdownloadReasonCode() will return
	 * a reason like no disk, tuner not released from middleware.
	 *
	 * @deprecated Replaced by {@link DiskEvent#getEventRecordReasonCode()}
	 *
	 * @return the values of com.nds.epg.xtvsi.RecordReasonCode
	 *
	 * @throws BookingException
	 *             If booking type is not CONTENT_DOWNLOAD.
	 *
	 */
	public int getEventDownloadReasonCode() throws BookingException;

	/**
	 * Method returns download start time. The accurate time when program
	 * started (seconds in UTC) downloading.
	 *
	 * @deprecated Replaced by {@link DiskEvent#getEventRecordStartTime()}
	 *
	 * @return integer that indicates event download start type.
	 * @throws BookingException
	 *             If download start time is null.
	 */
	public int getEventDownloadStartTime() throws BookingException;

	/**
	 * Method returns the event Download duration in milli seconds.
	 *
	 * @deprecated Replaced by {@link DiskEvent#getEventRecordDuration()}
	 *
	 * @return the event duration in milli second.
	 * @throws BookingException
	 *             If booking type is not CONTENT_DOWNLOAD.
	 */
	public int getEventDownloadDuration() throws BookingException;

	/**
	 * Methods returns an event record size in kilo bytes.
	 *
	 * @deprecated Replaced by {@link DiskEvent#getEventDiskRecordSize()}
	 *
	 * @return
	 * <p>
	 * It will return the actual disk size occupied for the event already
	 * recorded/recording.
	 * </p>
	 * @throws BookingException
	 *             If booking type is not CONTENT_DOWNLOAD.
	 */
	public int getEventDiskDownloadSize() throws BookingException;

	/**
	 * Method returns content URL.
	 *
	 * @return String that indicates content URL.
	 */
	public String getEventContentURL();

	/**
	 * Method returns progressive playback options.
	 *
	 * @return true that indicates progressive playback is allowed, false
	 *         otherwise.
	 */
	public boolean getEventProgressivePlaybackOption();

	/**
	 * Method returns Content type. The Content Type can be Trailor or movie or marketing video.
	 *
	 * @return integer that indicates event Content type.
	 * {@link IPEventContentType}
	 */
	public int getEventContentType();

	/**
	 * Method returns catchup event start time in UTC.
	 *
	 * @return start time in UTC.
	 */
	public long getCatchupEventStartTime();

	/**
	 * Method returns suspend reason code.
	 *
	 * @return suspend reason code.
	 */
	public long getSuspendedReasonCode();

	/**
	 * Method returns bytes transferred.
	 *
	 * @return bytes transferred.
	 */
	public long getBytesTransferred();

	/**
	 * Method returns current transfer rate.
	 *
	 * @return current transfer rate.
	 */
	public long getCurrentTransferRate();

	/**
	 * Method to override the content type of an PDL event.
	 *
	 * Note: If the contentType to be overridden is
	 * {@link IPEventContentType#CONTENT_TYPE_MOVIE} from the existing value
	 * {@link #getEventContentType()} of type
	 * {@link IPEventContentType#CONTENT_TYPE_TRAILERS},
	 * {@link IPEventContentType#CONTENT_TYPE_MARKETING_VIDEO},
	 * {@link IPEventContentType#CONTENT_TYPE_HELP_VIDEO} then the auto delete
	 * property set via {@link BookingOptions#setAutoDeleteOption(boolean)} will
	 * be reseted to make the content permanent and vice versa.
	 *
	 * @param integer
	 *            that indicates the content type of an IP event.
	 *            {@link IPEventContentType}
	 * @throws IllegalArgumentException
	 *             if the content type is not valid.
	 * @throws DiskException
	 *             If fails to modify the content type in disk
	 */
	public void setEventContentType(int contentType) throws DiskException;

	/**
	 * Method to override the offerType of a PDL event.
	 *
	 * @param offerType - One of the values from the below links
	 * {@link BookingOptions.PURCHASED_OFFER_TYPE_NONE}
	 * {@link BookingOptions.PURCHASED_OFFER_TYPE_BUY_TO_OWN}
	 * {@link BookingOptions.PURCHASED_OFFER_TYPE_TVOD_GROUP}
	 *
	 * @throws DiskException
	 *            If fails to modify the offer Type in disk
	 */
	public void setEventOfferType(int offerType) throws DiskException;
}

