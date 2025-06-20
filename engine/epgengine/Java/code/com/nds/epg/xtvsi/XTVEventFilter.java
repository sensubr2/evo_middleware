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
 *  File Name           :  XTVEventFilter.java              					*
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
 *  $Revision:   1.1  $$Author:   ramarajb  $$Date:   Dec 30 2006 15:48:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.core.epg.xtvsi.XTVEventFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.content.management.Folder;
/**
 * <code>XTVEventFilter</code> provides an interface for the XTV Event Filter
 * that is to be set while retrieving the XTV Events from PVR database.
 */
public abstract class XTVEventFilter implements EventFilter {

	/**
	 * Event Record Status Mask to filter all the Events scheduled to be
	 * recorded.
	 */
	public static final int RECORD_STATUS_MASK_SCHEDULED_TO_RECORD = 0x00000001;

	/**
	 * Event Record Status Mask to filter all the Events that are currently
	 * being recorded.
	 */
	public static final int RECORD_STATUS_MASK_RECORDING = 0x00000002;

	/**
	 * Event Record Status Mask to filter all the Events that are partially
	 * recorded.
	 */
	public static final int RECORD_STATUS_MASK_PARTIAL_RECORDED = 0x00000004;

	/**
	 * Event Record Status Mask to filter all the Events that are failed to be
	 * recorded.
	 */
	public static final int RECORD_STATUS_MASK_FAILED_TO_RECORD = 0x00000008;

	/**
	 * Event Record Status Mask to filter all the Events that are fully recorded
	 * on to Disk.
	 */
	public static final int RECORD_STATUS_MASK_FULLY_RECORDED = 0x00000010;

	/**
	 * Event Record Status Mask to filter all the Events that are currently
	 * being recorded, and recording not started from the beginning of the
	 * event.
	 */
	public static final int RECORD_STATUS_MASK_PARTIAL_RECORDING = 0x00000020;

	/*
	 * NOTE: XTVEventFilterImpl.EVT_RECORD_STATUS_MASK_ALL must be updated when
	 * a new Record Status is added. This value is used for Invalid Check.
	 */

	/**
	 * Retrieve next XTV events
	 */
	public static final byte LIST_NAVIGATION_ORDER_NEXT = 0;

	/**
	 * Retrieve previous XTV events
	 */
	public static final byte LIST_NAVIGATION_ORDER_PREVIOUS = 1;

	/**
	 * Collection type mask to retrieve the series events.
	 */
	public static final int COLLECTION_TYPE_MASK_SERIES = 0x0001;

	/**
	 * Collection type mask to retrieve the xpush events.
	 */
	public static final int COLLECTION_TYPE_MASK_XPUSH = 0x0002;

	/**
     * Collection type mask to retrieve the TBR events.
	 */
	public static final int COLLECTION_TYPE_MASK_MANUAL_RECORD_RECURRENCE = 0x0004;

	/**
	 * Collection type mask to retrieve series plus TBR events.
	 */
	public static final int COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE = 0x0008;
	
	/**
	 * Event type mask to clear previously set event query type mask.
	 */
	public static final int EVENT_TYPE_MASK_NONE = 0x0000;
	
	/**
	 * Event type mask to retrieve events that does not have series delimiters in the event name.
	 */
	public static final int EVENT_TYPE_MASK_EXCLUDE_SERIES_DELIMITER_EVENTS = 0x0001;
	
	/**
	 * Method returns the instance of DVB Event Filter with default value.
	 *
	 * @return EventFilter Object
	 */
	static public EventFilter getXTVEventFilter() {
		return (EventFilter) (new XTVEventFilterImpl());
	}

	/**
	 * Method to get the xtv event list filter type, which has been set by
	 * application.
	 *
	 * @return xtvFilterType. This will be one among the
	 *         {@link com.nds.epg.xtvsi.XTVFilterType}
	 */
	public abstract int getXTVFilterType();

	/**
	 * Method sets the xtv event list filter.
	 *
	 * @param filterId
	 *            takes the values of com.nds.epg.xtvsi.XTVFilterType
	 */
	public abstract void setXTVFilterType(int xtvFilterType);

	/**
	 * Method to set current xtv event locator from which XTV events will be
	 * retrieved
	 *
	 * @param locator
	 *            xtv locator from which next/ previous xtv events are retrieved
	 *            according to the order set using
	 *            {@link #setXTVEventListOrder(byte)} default order being
	 *            LIST_NAVIGATION_ORDER_NEXT
	 * @throws InvalidParameterException
	 *
	 */
	public abstract void setCurrentIndexXTVLocator(Locator locator)
			throws InvalidParameterException;

	/**
	 * Method to set current xtv event locator from which XTV events will be
	 * retrieved
	 *
	 * @param locator
	 *            xtv locator from which next/ previous xtv events are retrieved
	 *            according to the order set using
	 *            {@link #setXTVEventListOrder(byte)} default order being
	 *            LIST_NAVIGATION_ORDER_NEXT
	 * @param includeLocator
	 *            XTV event reffered by locator should be added into the list or not
	 * @throws InvalidParameterException
	 *
	 */
	public abstract void setCurrentIndexXTVLocator(Locator locator, boolean includeLocator)
			throws InvalidParameterException;
	/**
	 * Method to get the XTV Locator which has been set by app.
	 *
	 * @return Locator.
	 */
	public abstract Locator getCurrentIndexXTVLocator();

	/**
	 * Method to specify the order in which events(previous/next) are retrieved
	 * w.r.t to xtv locator set by app.
	 *
	 * @param listOrder
	 *            listOrder specifies
	 *            LIST_NAVIGATION_ORDER_NEXT/LIST_NAVIGATION_ORDER_NEXT
	 *            Note:This method should be used in conjunction with
	 *            {@link #setCurrentIndexXTVLocator(Locator)}
	 * @see LIST_NAVIGATION_ORDER_NEXT
	 * @see LIST_NAVIGATION_ORDER_PREVIOUS
	 * @throws InvalidParameterException
	 */
	public abstract void setXTVEventListOrder(byte listOrder)
			throws InvalidParameterException;

	/**
	 * Method to get the navigation order set by the app.
	 *
	 * @return list order.
	 */
	public abstract byte getXTVEventListOrder();

	/**
	 * @deprecated replaced by {@link #getLocator()}
	 * 
	 *             Method to get the SI Locator which has been set by app.
	 * 
	 * @return Locator.
	 */
	public abstract Locator getSILocator();

	/**
	 * @deprecated replaced by {@link #setLocator(Locator)}
	 * 
	 *             Method to set the si locator to get the xtv event list. It
	 *             can filter the si event basis or si service basis XTV event
	 *             list.
	 * 
	 * @param locator
	 * @throws InvalidParameterException
	 *             If the requsted locator is not valid locator.
	 */
	public abstract void setSILocator(Locator locator)
			throws InvalidParameterException;

	/**
	 * Method to get the EPG info bit Mask which is set by the Application
	 *
	 * @return int [] the int array of the filter mask
	 */

	public abstract int[] getEventFilterEPGInfoMask();

	/**
	 * @deprecated replaced by {@link #setLanguage(int, String)}
	 *             <p>
	 *             Method to set the EPG info Bit Mask for every EPG info byte.
	 *             If the EPG info mask is set then engine get the stored EPG
	 *             Info data from XTV and returns the event if the mask set by
	 *             EPG matches. The length of the int array mask depends upon
	 *             the EPG Info data length. The EPG info Data length is project
	 *             specific.
	 *             </p>
	 * 
	 * @param EPGInfoBitMask
	 *            the int array of the byte mask. Each element of array should
	 *            give the mask for the entire byte.The length of the int byte
	 *            array mask depends on number of EPG info bytes.The number EPG
	 *            info bytes is project specific configuration.
	 * 
	 */

	public abstract void setEventFilterEPGInfoMask(int[] epgInfoMask)
			throws InvalidParameterException;

    /**
     * Method to set Event Record status to XTVEventFilter.
     * This event status would be applied in conjunction with the Filter type set using {@link com.nds.epg.xtvsi.XTVEventFilter#setXTVFilterType(int)},
     * for filetring the events with required combinations of event record status.
     * Event Record status masks to be used are defined in XTVEventFilter.
     *
     * <p>NOTE: This method is recommended to use when XTVFilterType.RECORDED_ON_DISK / XTVFilterType.BOOKED
     * is selected as Filter Type, for which Engine uses Open Catalogs for better performance.
     * Nevertheless, this EventRecordStatus can be set in Filter for all the Filter types defined in XTVFilterType. </p>
     *
     * Example to Filter all the Fully Recorded events alone.
     * <pre>
     * <code>
     * xtvEventFilter.setXTVFilterType(XTVFilterType.RECORDED_ON_DISK);
     * try {
     *     xtvEventFilter.setXTVEventRecordStatusMask(XTVEventFilter.RECORD_STATUS_MASK_FULLY_RECORDED);
     * } catch (BookingException e) {
     *    // BookingException
     * }
     *
     * try {
     *   xtvEventList = XTVManager.getInstance().getXTVEventList.
     *                   getXTVEventList(xtvEventFilter,XTVSortType.EVENT_START_TIME_REVERSE);
     * } catch (BookingException e) {
     *    // BookingException
     * }
     *
     * </code>
     * </pre>
     * @param eventRecordStatusMask
     *                      Combination of Event Record Status Masks required for the filtered XTV Event List.
     *                      The possible values for the Event Record Status Mask are defined above in this class.
     *
     * @throws BookingException
     * 						if the set event record status is Invalid.
     *
     * @see com.nds.epg.xtvsi.XTVFilterType
     */

	public abstract void setXTVEventRecordStatusMask(int eventRecordStatusMask)
			throws BookingException;

	/**
	 * Method to get XTV Event Record Status Mask set with the XTV Filter.
	 *
	 * @return int: XTV Event Record Status Mask.
	 *
	 */
	public abstract int getXTVEventRecordStatusMask();

	/**
	 * Method to set the collection type mask with XTVEventFilter. This
	 * collection type would be applied in conjunction with the Filter type set
	 * using {@link XTVEventFilter#setXTVFilterType(int)}, for filtering the
	 * events.
	 * 
	 * @param collectionTypeMask
	 *            Events of collection to be retrieved. Ex :
	 *            {@link XTVEventFilter#COLLECTION_TYPE_MASK_SERIES}
	 * @param negate
	 *            Negation of the collection type set. Ex : if negate is true,
	 *            then the list will be having events other than the collection
	 *            type mentioned above.
	 * 
	 * @throws IllegalArgumentException
	 *             If the collection type mask is not valid.
	 */
	public abstract void setXTVCollectionTypeMask(final int collectionTypeMask,
			final boolean negate) throws IllegalArgumentException;

	/**
	 * Method to get the collection type mask which is set using method
	 * {@link XTVEventFilter#setXTVCollectionTypeMask(int, boolean)}.
	 * 
	 * @return collection type mask
	 */
	public abstract int getCollectionTypeMask();
	
	/**
	 * Method to set the event Query type mask with XTVEventFilter. This
	 * collection type would be applied in conjunction with the Filter type set
	 * using {@link XTVEventFilter#setXTVFilterType(int)}, for filtering the
	 * events.
	 * 
	 * @param eventQueryTypeMask
	 *            Mask for the type of events to be fetched.
	 *            {@link XTVEventFilter#EVENT_TYPE_MASK_NONE}
	 *            {@link XTVEventFilter#EVENT_TYPE_MASK_EXCLUDE_SERIES_DELIMITER_EVENTS}
	 * 
	 * @throws IllegalArgumentException
	 *             If the event query type mask is not valid.
	 */
	public abstract void setXTVEventQueryTypeMask(final int eventQueryTypeMask) 
			throws IllegalArgumentException;

	/**
	 * Method to get the event Query type mask which is set using method
	 * {@link XTVEventFilter#setXTVEventQueryTypeMask(int)}.
	 * 
	 * @return event Query type mask
	 */
	public abstract int getXTVEventQueryTypeMask();
	
	/**
	 * Method to return the negation of the collection type mask which is set
	 * using the method
	 * {@link XTVEventFilter#setXTVCollectionTypeMask(int, boolean)}.
	 * 
	 * @return Negation of collection type mask
	 */
	public abstract boolean isCollectionTypeMaskNegated();

	/**
	 * Method to set the viewed flag. This will be used in conjunction with the
	 * filter type which is set using
	 * {@link XTVEventFilter#setXTVFilterType(int)} to filter the events which
	 * are viewed/ not viewed.
	 * 
	 * @param viewed
	 *            Events to be filtered viewed/non viewed. <br>
	 *            Ex: If true, it gives list of only viewed events.
	 */
	public abstract void setEventViewedFlag(final boolean viewed);

	/**
	 * Method to get the viewed flag which is set using the method
	 * {@link XTVEventFilter#setEventViewedFlag(boolean)}.
	 * 
	 * @return viewed flag
	 * 
	 * @throws DataNotAvailableException
	 *             if no value is set using
	 *             {@link XTVEventFilter#setEventViewedFlag(boolean)}
	 */
	public abstract boolean isViewed() throws DataNotAvailableException;
	
	/**
	* Method to set the UCRID to get the XTV/PDL event list.
	* This is used to find xtv event for given UCRID
	*
	* @param UCRID
	*				UCRID value to find relevant xtv event
	* @param checkUCRIDExpiry
	*				check the expiry of UCRID
					TRUE: filter out the XTV/PDL event of expired UCRID
					FALSE: don't check for expiry of UCRID
	*
	* @throws IllegalArgumentException
	*/

	public abstract void setUCRID(long UCRID, boolean checkUCRIDExpiry)
								throws IllegalArgumentException;

	/**
	 * Method to get the UCRID which has been set by app.
	 *
	 * @return UCRID.
	 */
	public abstract long getUCRID();

	/**
	 * Method to get the UCRID Expiry Check Option which has been set by app.
	 *
	 * @return UCRIDExpiryCheckOption.
	 */
	public abstract boolean getUCRIDExpiryCheckOption();
	
	
		/**
	* Method to set the folder. If a valid folder is set, user can retrieve events belonging to a 
	* folder along with other filter criteria.
	* 
	*
	* @param folder
	*				folder object. If this is set, 
	*				the event list will return events that are associated with a particular folder
	* 
	* 
	* @throws IllegalArgumentException if folder is null.
	*/

	public abstract void setFolder(Folder folder);

	/**
	 * Method to get the Folder object associated with this filter set by the application.
	 *
	 * @return Folder.
	 */
	public abstract Folder getFolder();
	
	/**
	 * Sets the DVB Service filter to support the filtering based on the
	 * properties of service filter.
	 * 
	 * Currently only service type based filtering is supported. i.e. filtering
	 * can be done based on service type through
	 * {@link com.nds.epg.si.service.DVBServiceFilter#setDVBServiceTypeMask(long)}
	 * 
	 * @param filter
	 *            Service Filter to set. Check all the mask supported by
	 *            {@link com.nds.epg.si.service.DVBServiceFilter}
	 * 
	 * @throws NullPointerException
	 *             if passed filter is NULL
	 * @throws IllegalArgumentException
	 *             if passed filter is other than
	 *             {@link com.nds.epg.si.service.DVBServiceFilter}
	 */
	public abstract void setServiceFilter(ServiceFilter filter);

	/**
	 * Gets the service filter that is being set in the object.
	 * 
	 * @return {@link com.nds.epg.si.service.DVBServiceFilter} Object
	 */
	public abstract ServiceFilter getServiceFilter();

	/**
	 * Sets the <code>Locator</code> as filter to get the XTV/PDL
	 * event list.<br>
	 * <p>
	 * If the Locator type of <code>Locator</code> is
	 * {@link Locator#LOCATOR_TYPE_LINK_EVENT}, then this locator
	 * set with with XTV FIlter, to extract the XTV events
	 * corresponding the UPID. <br>
	 * <b>NOTE:</b>This UPID will be present as part of content identifier
	 * inside Locator.</br></br><br>
	 * If the Locator type of <code>Locator</code> is other than
	 * {@link Locator#LOCATOR_TYPE_LINK_EVENT} then this locator
	 * is set with XTV to get the XTV Event List based on SI
	 * Event/Service.</br>
	 * <b>NOTE:</b>If
	 * the Locator passed is null, then remove the SI filter mask set with
	 * XTV.
	 *
	 * @param loc
	 *            locator, that has to be set with XTV.
	 */
	public abstract void setLocator(Locator loc);

	/**
	 * Gets the <code>Locator</code> which was set previously by application
	 * using {@link #setLocator(Locator)}.
	 *
	 * @return Locator.
	 */
	public abstract Locator getLocator();
	
	/**
	 * Method to set the EPG info Bit Mask for every EPG info byte.
	 * <p>
	 * On Setting this filter, Application gets the list of all the events
	 * matched with the passed EPG info bytes, if the negate value is false.
	 * Otherwise will get all the other events which does not match with the
	 * passed EPG info bytes .
	 * </p>
	 * 
	 * @param epgInfoMask
	 *            the int value consisting of the byte mask.<br>
	 *            <b>NOTE:</b> Application has to set the zeroth byte of
	 *            epgInfoBits in 0x00FF of epgInfoMask and first byte in 0xFF00
	 *            of epgInfoMask and so on.
	 * 
	 * @param negate
	 *            false – means this param is ignored. <br>
	 *            true – means the result of the epgInfoMask match is negated.
	 * 
	 * @throws IllegalArgumentException
	 *             if epgInfoMask is null or epgInfoMask lenghth is zero.
	 */
	public abstract void setEventFilterEPGInfoMask(int[] epgInfoMask,
			final boolean negate);
	
	/**
	 * Method to get whether EPG Info Mask is negated or not which was set previously
	 * {@link #setEventFilterEPGInfoMask(int[], boolean)
	 * 
	 * @return negateEpgInfoMask.
	 */
	public abstract boolean isEPGInfoMaskNegated();
	
}
