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
 *  File Name           :  XTVCollectionInfo.java        						*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with collection module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   dipankard  $$Date:   Jun 05 2007 16:16:12  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;

/**
 * <p>
 * <code>XTVCollectionInfo</code> is the Interface which will indicate a
 * Collection, collection can be collection of series events or XPUSH events
 * </p>
 *
 * <p>
 * <code>XTVCollectionInfo</code> will provide the functionality to access and
 * manage the collection information.
 * <p>
 * <p>
 * Java Application can get the object of <code>XTVCollectionInfo</code> by
 * calling getCollectionInfoList(...) of <code>XTVManager</code>.
 * </p>
 */
public interface XTVCollectionInfo {

	public static final int COLLECTION_TYPE_UNKNOWN = -1;

	/**
	 * This field indicate that the Collection is for series events.
	 */
	public static final int COLLECTION_TYPE_SERIES = 0;

	/**
	 * This field indicate that the Collection is for XPUSH events.
	 */
	public static final int COLLECTION_TYPE_XPUSH = 1;

	/**
	 * This field indicate that the Collection is for Manual Record type
	 * RECURRENCE.
	 */
	public static final int COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE = 2;

	/**
	 * This field indicate that the Collection is for Series and Manual Record
	 * type RECURRENCE both.
	 */
	public static final int COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE = 3;

	/**
	 * This field indicates that the Collection is for Prime Time Recording.
	 */
	public static final int COLLECTION_TYPE_PRIME_TIME = 4;

	/**
	 * This field indicates that the Collection sorting type is based on
	 * signup priority set at booking time. Most recently booked events will be
	 * considered as of highest priority.
	 */
	public static final int COLLECTION_SORT_TYPE_PRIORITY = 0;

	/**
	 * This field indicates that the Collection sorting type is based on
	 * signup name.
	 */
	public static final int COLLECTION_SORT_TYPE_NAME = 1;

	/**
	* This field indicates that the Collection sorting type is based on
	* signup booking time in increasing order.
	*/
	public static final int COLLECTION_SORT_TYPE_BOOKING_TIME = 2;

	/**
	* This field indicates that the Collection sorting type is based on 
	* signup booking time in decreasing order. 
	*/
	public static final int COLLECTION_SORT_TYPE_BOOKING_TIME_REVERSE = 3;

	/**
	 * This field indicate that the maximum number of episodes can be stored
	 * onto the disk.
	 */
	public static final int COLLECTION_MAX_RECORDED_EVENTS = 0xffffffff;

	/**
	 * This field indicates that the collection info will be based on Signups.
	 * This is the default type for collection info.
	 */
	public static final int COLLECTION_QUERY_TYPE_SIGNUP = 0;
	
	/**
	 * This field indicates that the "Collections" will be based on Series Name 
	 * used in the event name which is signaled using the delimiter <0x8C> as specified in MOR-TCN-056.
	 * Usually this group type is applicable for Broadcast events signaled as SERIES/PUSH Groups
	 */
	public static final int COLLECTION_QUERY_TYPE_SERIES_NAME = 1;

	/**
	 * Set the maximum number of episodes stored onto the disk
	 */
	public void setMaxRecordedEvents(int maxRecordedSeriesEvents)
			throws BookingException;

	/**
	 * Get the maximum number of episodes that can be stored onto the disk
	 */
	public int getMaxRecordedEvents();

	/**
	 * Get the disk storing type
	 *
	 * @return the values of com.nds.epg.xtvsi.DiskStoreType
	 */
	public int getDiskStoringType();

	/**
	 * Set the Event to store permanently on disk. This events cannot be
	 * automatically deleted during the conflicts. This flag has to be removed
	 * to delete the event. This storing type will be applicable to all the
	 * events in this collection.
	 *
	 * @param diskStoreType
	 *            takes values of com.nds.epg.xtvsi.DiskStoreType
	 */
	public void setDiskStoringType(int diskStoreType) throws BookingException;

	/**
	 * Get the Expiration Date of the Series
	 *
	 * @return time in milliseconds
	 */
	public long getExpirationDate();

	/**
	 * Set the Start Guard time for the event part of this Collection.
	 * No other explicit call need to be made for committing it.
	 * Time is in milli seconds
	 * 
	 * @param time
	 *            Start Guard time in milliseconds
	 */
	public void setStartExtension(long time) throws BookingException;

	/**
	 * Get the Start Extension time for the Series in milliseconds
	 *
	 * @return time in milliseconds
	 */
	public long getStartExtension();

	/**
	 * Set the End Guard Time for the event part of this Collection.
	 * No other explicit call need to be made for committing it.
	 * Time is in milli seconds
	 * 
	 * @param time
	 *            End Guard time in milliseconds
	 */
	public void setEndExtension(long time) throws BookingException;

	/**
	 * Get the End Extension time for the Series in milliseconds
	 */
	public long getEndExtension();

	/**
	 * Get the list of events in this Collection
	 *
	 * @param type
	 *            can be RECORDED/FUTURE/ALL
	 * @return eventList list of events in the Series of the given type
	 */
	public EventList getXTVEventList(EventFilter eventFilter, int sortType)
			throws InvalidParameterException, BookingException;

	/**
	 * Get the title of the Collection
	 *
	 * @return String -- The title of the Collection
	 * @throws BookingException
	 *             This exception will be thrown If API is not able to get the
	 *             series title
	 */
	public String getCollectionTitle() throws BookingException;

	/**
	 * Get the title of the Collection with DVB Encoding of that string
	 *
	 * @return DVBString object that has language type and title of the
	 *         Collection If API is not able to get the Collection title,null
	 *         object will be returned
	 */
	public DVBString getCollectionTitleWithDVBEncoding();

	/**
	 * Check whether Group Name Signaling is used in the collection title.<br>
	 * This API can be used for collection type {@link #COLLECTION_TYPE_XPUSH}
	 * and {@link #COLLECTION_TYPE_SERIES} only.<br>
	 * Group names may differ from STB to STB and this API will take the signup
	 * name from the first event booked hence the group names have to be
	 * consistent across the signup, otherwise this API may not work as
	 * expected.
	 *
	 * @return TRUE - if Group name Signaling is used. <br>
	 *         for example if collection name is in following format<br>
	 *         Lang Prefix<0x8C>Series name<0x8D>Chapter number<0x8E>Episode
	 *         name<br>
	 * <br>
	 *         FALSE - if Group name Signaling is not used.
	 */
	public boolean isGroupNameSignalingUsed();

	/**
	 * Set the title of the Collection
	 *
	 * @param collectionTitle
	 *            --- Collection title as String object to be set.
	 * @throws BookingException
	 *             This exception will be thrown If API is not able to set the
	 *             Collection title
	 */
	public void setCollectionTitle(String collectionTitle)
			throws BookingException;

	/**
	 * Delete the whole series.
	 *
	 * @param deleteType
	 *            takes the values of com.nds.epg.xtvsi.CancelOption
	 *            <p>
	 *            CancelOption.DELETE_ALL_EPISODES,
	 *            Canceloption.DELETE_ALL_EPISODES_RETAIN_RECORDED
	 *            </p>
	 * @throws BookingException
	 *             if the deleteType is invalid or if the collection deletion
	 *             fails
	 */
	public void delete(int deleteType) throws BookingException;

	/**
	 * Deletes an episode from this series. Even if one deletes all events from
	 * this collection one by one using this API, the collection will remain.
	 *
	 * @param eventLocator
	 *            XTVEventLocator of the episode to be deleted
	 * @throws BookingException
	 *             if this function fails to delete or locator passed, is not
	 *             pointing to any Event which is booked as a part of this
	 *             series.
	 */
	public void delete(EventLocator xtvEventLocator) throws BookingException;

	/**
	 * Gets the number of episodes that are recorded on to the disk if
	 * collection type is PUSH, this method returns number of recorded events in
	 * each signup Otherwise returns -1
	 */
	public int getNumOfRecordedEvents();

	/**
	 * Gets the maximum parental rating among the events recorded if collection
	 * type is PUSH, this method returns max parental rating among recorded
	 * events in each signup Otherwise returns -1
	 */
	public int getMaxParentalRating();

	/**
	 * Get the type of the Collection
	 *
	 * @return The type of the Collection
	 *
	 * @throws BookingException
	 *             This exception will be thrown If API is not able to get the
	 *             Collection type
	 */
	public int getCollectionType() throws BookingException;

	/**
	 * Get the Manual Record frequency.
	 *
	 * @return the manual record frequency value see
	 *         com.nds.epg.xtvsi.ManualRecordFrequency.
	 *
	 * @throws BookingException
	 *          This exception will be thrown If API is not able to get the manual
	 *          record frequency values or if the collection type is not MANUAL_RECORD_RECURRENCE.
	 *          [Note:This API is specific to COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE]
	 */
	public int getManualRecordFrequency() throws BookingException;

	/**
	 * Get Service locator for the collection. This is the service
	 * locator which was used during the booking of collection. This is applicable 
	 * only to Manual Recurrence Recording & Prime Time Recording.
	 *
	 * @return the service locator to which the collection belongs to.
	 *
	 * @throws BookingException
	 *             This exception will be thrown If API is not able to get the
	 *             service locator object or if the collection type is not 
	 *             MANUAL_RECORD_RECURRENCE / PRIME_TIME. [Note:As of now this
	 *             API is specific to COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE
	 *             / COLLECTION_TYPE_PRIME_TIME only]
	 */
	public Locator getServiceLocator() throws BookingException;

	/**
	 * Method to get the start time of the recordings in this collection. Time
	 * is given in seconds in UTC time.
	 * 
	 * @return int - Record Start Time in seconds in UTC time.
	 * @throws BookingException
	 *             If failed to get collection properties
	 */
	public int getRecordStartTime() throws BookingException;

	/**
	 * Method to set Record Start Time for the collection. This would update the
	 * start time in this object. Need to rebook the collection once all the
	 * required booking parameters are updated in this object. {@link #rebook()}
	 * shall be called to update the collection with this property. Time is
	 * taken in seconds (timestamp in UTC format). It is supported only for
	 * COLLECTION_TYPE_PRIME_TIME.
	 *
	 * @param startTime
	 *            Record Start time in seconds (timestamp in UTC format).
	 * 
	 * @throws IllegalArgumentException
	 *             If an invalid start time is passed.
	 * @throws UnsupportedOperationException
	 *             If the collection is not of type COLLECTION_TYPE_PRIME_TIME.
	 */
	public void setRecordStartTime(int startTime);

	/**
	 * Method to get the duration of the recordings in this collection. Duration
	 * is given in milliseconds.
	 * 
	 * @return long - Record Duration in milliseconds.
	 * @throws BookingException
	 *             If failed to get collection properties.
	 */
	public int getRecordDuration() throws BookingException;

	/**
	 * Method to set Record Duration for the collection. This would update the
	 * duration in this object. Need to rebook the collection once all the
	 * required booking parameters are updated in this object. {@link #rebook()}
	 * shall be called to update the collection with this property. Time is
	 * taken in milliseconds.
	 * 
	 * It is supported only for COLLECTION_TYPE_PRIME_TIME.
	 *
	 * @param duration
	 *            Record duration in milliseconds.
	 * @throws IllegalArgumentException
	 *             If an invalid duration is passed.
	 * @throws UnsupportedOperationException
	 *             If the collection is not of type COLLECTION_TYPE_PRIME_TIME.
	 */
	public void setRecordDuration(int duration);

	/**
	 * Method to book the collection with modified booking options contained in
	 * this collection object as collection properties. Singup CRID would be
	 * updated with the modified parameters, and the b As of now, this rebooking
	 * option is supported only for COLLECTION_TYPE_PRIME_TIME.
	 * <p>
	 * Note: This will rebook the individual events of this collection as per
	 * the updated parameters. And the events that are already booked under this
	 * collection will be cancelled if they don't fall under updated booking
	 * parameters. Collection as such will remain same and needs no rebooking.
	 * </p>
	 * 
	 * @throws UnsupportedOperationException
	 *             If the collection is not of type COLLECTION_TYPE_PRIME_TIME.
	 * @throws BookingException
	 *             If failed to book collection with updated properties or
	 */
	public void rebook() throws BookingException;

	/**
	 * Method to compare two <code>XTVCollectionInfo</code> objects
	 *
	 * @return true if objects are equal, else false
	 *
	 * @throws IllegalArgumentException
	 *             If XTVCollectionInfo object is null
	 */
	public boolean equals(XTVCollectionInfo collectionInfo)
			throws IllegalArgumentException;
	
	/**
	 * Method to get the Collection Query type.
	 * <p>
	 * Note: The default query type is 
	 * {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SIGNUP}
	 * </p>
	 * 
	 * @return query type {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SIGNUP},
	 *                    {@link XTVCollectionInfo#COLLECTION_QUERY_TYPE_SERIES_NAME}
	 */
	public int getCollectionQueryType() throws BookingException;
}
