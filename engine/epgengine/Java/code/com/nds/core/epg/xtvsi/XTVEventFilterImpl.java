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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  XTVEventFilterImpl.java             					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   dipankard  $$Date:   Jun 05 2007 11:34:08  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.xtvsi;

import com.nds.core.epg.si.service.DVBServiceFilterImpl;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.content.management.Folder;
import com.nds.epg.appbase.SortType;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.GenericEventCategory;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.core.epg.appbase.DVBStringImpl;

/**
 * <p>
 * <code>XTVEventFilterImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>XTVEventFilterImpl</code> will implements the
 * <code>XTVEventFilter</code> interface.
 * </p>
 *
 */
public class XTVEventFilterImpl extends XTVEventFilter {

	/**
	 * Illegal signup id
	 */
	private static final int ILLEGAL_XSIGNUP_ID = 0x0000;

	/**
	 * No Event Filter Mask.
	 */
	private static final int EVT_FILTER_NONE_MASK = 0x00000000;

	/**
	 * Event Filter Mask set to Sort Type.
	 */
	private static final int EVT_FILTER_SORT_MASK = 0x00000001;

	/**
	 * Event Filter Mask set to Filter Type.
	 */
	private static final int EVT_FILTER_FILTER_MASK = 0x00000002;

	/**
	 * Event Filter Mask set to Event duration.
	 */
	private static final int EVT_FILTER_DURATION_MASK = 0x00000004;

	/**
	 * Event Filter Mask set to number of events.
	 */
	private static final int EVT_FILTER_NUM_EVENT_MASK = 0x00000008;

	/**
	 * Event Filter Mask set to conflict Type.
	 */
	private static final int EVT_FILTER_CONFLICT_MASK = 0x00000010;

	/**
	 * Event Filter Mask set to SI Locator.
	 */
	private static final int EVT_FILTER_SI_LOCATOR_MASK = 0x00000020;

	/**
	 * Event Filter Mask set to SI Locator.
	 */
	private static final int EVT_FILTER_EVENT_CATAGORY_MASK = 0x00000040;

	/**
	 * Event Filter Mask set to EPG Info MASK.
	 */

	private static final int EVT_FILTER_EVENT_EPG_INFO_MASK = 0x00000080;

	/**
	 * Event Filter Mask set to Event Record Status.
	 */
	private static final int EVT_FILTER_EVENT_RECORD_STATUS_MASK = 0x00000100;

	/**
	* Event Filter Mask set to XTV Locator
	*/
	private static final int EVT_FILTER_XTV_LOCATOR_MASK = 0x00000200;

	/* Event Filter Mask set to Data */
	private static final int EVT_FILTER_DATA_MASK = 0x00000400;

	/**
	 * Event Filter Mask set to Event duration.
	 */
	private static final int EVT_FILTER_UCRID_MASK = 0x00000800;

	/**
	 * Event Filter Mask set to Negation of Event category.
	 */
	private static final int EVT_FILTER_XTV_CATEGORY_NEGATE_MASK = 0x00001000;

	/**
	 * Event Filter Mask set to Service filter.
	 */
	private static final int EVT_FILTER_SERVICE_FILTER_MASK = 0x00004000;
    /**
     * Event Filter Mask set to Folder category.
     */
    private static final int EVT_FILTER_XTV_FOLDER_MASK = 0x00008000;

    /**
     * Event Filter Mask set to get events of collection.
     */
    private static final int EVT_FILTER_COLLECTION_TYPE_MASK = 0x00010000;

    /**
     * Event Filter Mask set to get negation of collection events.
     */
    private static final int EVT_FILTER_COLLECTION_NEGATE_MASK = 0x00020000;

    /**
     * Event Filter Mask set to get viewed events.
     */
    private static final int EVT_FILTER_VIEWED_FLAG_MASK = 0x00040000;
    
    /**
     * Event Filter Mask set to query events associated to a particular series group name
     */
	private static final int EVT_FILTER_SERIES_NAME_EVENT_MASK = 0x00080000;
	
	/**
	 * Event Filter Mask set to get events that does not have series delimiter in the event name
	 */
	private static final int EVT_FILTER_EXCLUDE_SERIES_DELIMITER_EVENT_MASK = 0x00100000;
	
	/**
	 * Default duration used when the event filter mask is
	 * EVT_FILTER_DURATION_MASK.
	 */
	private static final int EVT_DEFAULT_DURATION = MINIMUM_DURATION;

	/*
	 * ORed value of all Record Status Masks defined in XTVEventFilter class,
	 * used for Invalid condition check.
	*/
	private static final int EVT_RECORD_STATUS_MASK_ALL = XTVEventFilter.RECORD_STATUS_MASK_SCHEDULED_TO_RECORD
			| XTVEventFilter.RECORD_STATUS_MASK_RECORDING
			| XTVEventFilter.RECORD_STATUS_MASK_PARTIAL_RECORDED
			| XTVEventFilter.RECORD_STATUS_MASK_FAILED_TO_RECORD
			| XTVEventFilter.RECORD_STATUS_MASK_FULLY_RECORDED
			| XTVEventFilter.RECORD_STATUS_MASK_PARTIAL_RECORDING;

    private static final int EVT_COLLECTION_TYPE_MASK_ALL = XTVEventFilter.COLLECTION_TYPE_MASK_SERIES
                                      | XTVEventFilter.COLLECTION_TYPE_MASK_XPUSH 
                                      | XTVEventFilter.COLLECTION_TYPE_MASK_MANUAL_RECORD_RECURRENCE
                                      | XTVEventFilter.COLLECTION_TYPE_SERIES_AND_MANUAL_RECORD_RECURRENCE;
	/**
	 * Default maximum number of events to retrieve when the mask is
	 * EVT_FILTER_NUM_EVENT_MASK
	 */
	private static final int EVT_DEFAULT_MAX_EVENTS = 10;

	private int[] epgInfoMask = null;

	private GenericEventCategory eventCategory = null;

	private Locator siLocator = null;

	private Locator xtvLocator = null;
	
	private Locator locator = null;
	
	private Folder folder = null; 
	
	private DVBServiceFilterImpl serviceFilter = null;
	
	private DVBStringImpl collectionNameDvbStr = null;

	private long UCRID = 0;

	private int startTime = EPGTime.getUTCCurrentTime();

	private int duration = XTVEventFilterImpl.EVT_DEFAULT_DURATION;

	private int numberOfEvents = XTVEventFilterImpl.EVT_DEFAULT_MAX_EVENTS;

	private int xtvFilterType = XTVFilterType.NONE;

	private int sortType = SortType.NONE;

	private int conflictType = ConflictType.NONE;

	private int filterMaskId = XTVEventFilterImpl.EVT_FILTER_NONE_MASK;

	private int signUpId = ILLEGAL_XSIGNUP_ID;

	private int recordStatusMask = 0;

	/*CQ653105 byte and boolean datatype have padding Issue in JNI, using int. */

	private int includeCurrentLocator = JNI.FALSE;

	private int order = (int) XTVEventFilter.LIST_NAVIGATION_ORDER_NEXT;

	private int checkUCRIDExpiry = JNI.FALSE;

	private int negateEventCategory = JNI.FALSE;

	private int collectionTypeMask = 0;

    private int viewedFlag = JNI.FALSE;
    
	private int eventQueryTypeMask = 0;
    
	private boolean negateEpgInfoMask;
    
	public XTVEventFilterImpl() {
		this.startTime = EPGTime.getUTCCurrentTime();
		this.duration = XTVEventFilterImpl.EVT_DEFAULT_DURATION;
		this.numberOfEvents = XTVEventFilterImpl.EVT_DEFAULT_MAX_EVENTS;
		this.xtvFilterType = XTVFilterType.NONE;
		this.sortType = SortType.NONE;
		this.filterMaskId = XTVEventFilterImpl.EVT_FILTER_NONE_MASK;
		this.signUpId = XTVEventFilterImpl.ILLEGAL_XSIGNUP_ID;
		this.conflictType = ConflictType.NONE;
		this.siLocator = null;
		this.eventCategory = null;
		this.epgInfoMask = null;
		this.recordStatusMask = 0;
		this.xtvLocator = null;
		this.includeCurrentLocator = JNI.FALSE;
		this.order = (int) XTVEventFilter.LIST_NAVIGATION_ORDER_NEXT;
		this.UCRID = 0;
		this.checkUCRIDExpiry = JNI.FALSE;
		this.negateEventCategory = JNI.FALSE;
		this.folder = null;
		this.serviceFilter = null;
		this.locator = null;
		this.collectionTypeMask = 0;
		this.viewedFlag = JNI.FALSE;
		this.collectionNameDvbStr = new DVBStringImpl();
		this.eventQueryTypeMask = 0;
	}

	public XTVEventFilterImpl(final EventFilter filter)
			throws InvalidEventFilterException {
		this.eventCategory = ((XTVEventFilterImpl) filter).eventCategory;
		this.startTime = ((XTVEventFilterImpl) filter).startTime;
		this.duration = ((XTVEventFilterImpl) filter).duration;
		this.numberOfEvents = ((XTVEventFilterImpl) filter).numberOfEvents;
		this.xtvFilterType = ((XTVEventFilterImpl) filter).xtvFilterType;
		this.sortType = ((XTVEventFilterImpl) filter).sortType;
		this.filterMaskId = ((XTVEventFilterImpl) filter).filterMaskId;
		this.conflictType = ((XTVEventFilterImpl) filter).conflictType;
		this.siLocator = ((XTVEventFilterImpl) filter).siLocator;
		this.signUpId = ((XTVEventFilterImpl) filter).signUpId;
		this.epgInfoMask = ((XTVEventFilterImpl) filter).epgInfoMask;
		this.recordStatusMask = ((XTVEventFilterImpl) filter).recordStatusMask;
		this.xtvLocator = ((XTVEventFilterImpl) filter).xtvLocator;
		this.order = ((XTVEventFilterImpl) filter).order;
		this.includeCurrentLocator = ((XTVEventFilterImpl) filter).includeCurrentLocator;
		this.UCRID = ((XTVEventFilterImpl) filter).UCRID;
		this.checkUCRIDExpiry = ((XTVEventFilterImpl) filter).checkUCRIDExpiry;
		this.negateEventCategory = ((XTVEventFilterImpl) filter).negateEventCategory;
		this.folder = ((XTVEventFilterImpl)filter).folder;
		this.serviceFilter = ((XTVEventFilterImpl) filter).serviceFilter;
		this.locator = ((XTVEventFilterImpl) filter).locator;
		this.collectionTypeMask = ((XTVEventFilterImpl) filter).collectionTypeMask;
		this.viewedFlag = ((XTVEventFilterImpl) filter).viewedFlag;
		this.negateEpgInfoMask = ((XTVEventFilterImpl) filter).negateEpgInfoMask;
		this.collectionNameDvbStr = ((XTVEventFilterImpl) filter).collectionNameDvbStr;
		this.eventQueryTypeMask = ((XTVEventFilterImpl) filter).eventQueryTypeMask;
	}

	/**
	 * This API is exposed only to EpgEngine Implementation layer, not to
	 * application. This API will be called by method getXTVEventList(...) of
	 * XTVCollectionInfoImpl class.
	 *
	 * @param signUpId
	 *            - Sign up id to identify from which Collection we have to
	 *            return the event list
	 * @throws InvalidParameterException
	 *             This exception will be raised If Application is calling
	 *             getXTVEventList(...) of XTVCollectionInfoImpl class and
	 *             setting the XTV event filter, which is not under any series
	 *             filter.
	 */
	public void setSignUpId(final int signUpId) throws InvalidParameterException {
		this.signUpId = signUpId;
		if ((this.xtvFilterType < XTVFilterType.SERIES_LINK_RECORDED_VIEWED)
				&& (this.xtvFilterType > XTVFilterType.SERIES_LINK_BOOKED)) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
	}
	
	protected void setCollectionName(final DVBStringImpl collectionNameDvbStr){
		this.collectionNameDvbStr = collectionNameDvbStr;
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_SERIES_NAME_EVENT_MASK;
		
	}

	public void setXTVEventQueryTypeMask(final int eventQueryTypeMask){
		if ((eventQueryTypeMask == XTVEventFilter.EVENT_TYPE_MASK_EXCLUDE_SERIES_DELIMITER_EVENTS)
				|| (eventQueryTypeMask == XTVEventFilter.EVENT_TYPE_MASK_NONE)){
			this.eventQueryTypeMask = eventQueryTypeMask;
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_EXCLUDE_SERIES_DELIMITER_EVENT_MASK;
		}else {
			throw new IllegalArgumentException("Invalid event query type");
		}
		
	}
	
	public int getXTVEventQueryTypeMask(){
		return this.eventQueryTypeMask;
	}
	
	public EventCategory getEventFilterCategory() {
		return this.eventCategory;
	}

	public void setEventFilterCategory(final EventCategory evtCategory)
			throws InvalidParameterException {
		if(evtCategory == null){
			throw new InvalidParameterException(0, "Event category object NULL");
			}
		this.eventCategory = (GenericEventCategory) evtCategory;
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_EVENT_CATAGORY_MASK;
	}

	public int getEventFilterMaxEvent() {
		return this.numberOfEvents;
	}

	public void setEventFilterMaxEvent(final int maxEventNumber)
			throws InvalidParameterException {
		if (maxEventNumber <= 0) {
			throw new InvalidParameterException(0, "wrong max event number");
		}
		this.numberOfEvents = maxEventNumber;
		this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_DURATION_MASK;
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_NUM_EVENT_MASK;
	}

	public void setCurrentIndexXTVLocator(final Locator locator)
			throws InvalidParameterException {
		setCurrentIndexXTVLocator(locator, false);
	}

	public void setCurrentIndexXTVLocator(final Locator locator,
			final boolean includeLocator) throws InvalidParameterException {
		if ((locator != null)
				&& (locator.getType() == Locator.LOCATOR_TYPE_XTV_EVENT)) {
			this.xtvLocator = locator;
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_XTV_LOCATOR_MASK;
			if(includeLocator){
				this.includeCurrentLocator = JNI.TRUE;
			} else {
				this.includeCurrentLocator = JNI.FALSE;
			}

		} else {
			throw new InvalidParameterException(0, "INVALID INPUT PARAM");
		}
	}

	public Locator getCurrentIndexXTVLocator() {
		return this.xtvLocator;
	}

	public void setXTVEventListOrder(final byte listOrder)
			throws InvalidParameterException {
		if ((this.xtvLocator == null)
				|| ((listOrder != XTVEventFilter.LIST_NAVIGATION_ORDER_NEXT) && (listOrder != XTVEventFilter.LIST_NAVIGATION_ORDER_PREVIOUS))) {
			throw new InvalidParameterException(0, "INVALID INPUT PARAM");
		}
		this.order = (int)listOrder;

	}

	public byte getXTVEventListOrder() {
		if (this.order == (int)XTVEventFilter.LIST_NAVIGATION_ORDER_PREVIOUS){
		        return XTVEventFilter.LIST_NAVIGATION_ORDER_PREVIOUS;
		} else {
		        return XTVEventFilter.LIST_NAVIGATION_ORDER_NEXT;
		}
	}

	public int getEventFilterStartTime() {
		return this.startTime;
	}

	public void setEventFilterStartTime(final int startTime)
			throws InvalidParameterException {
		if (startTime < 0) {
			throw new InvalidParameterException(0, "wrong start time values");
		}
		this.startTime = startTime;
	}

	public int getEventFilterDuration() {
		return this.duration;
	}

	public void setEventFilterDuration(final int duration)
			throws InvalidParameterException {
		if (duration < MINIMUM_DURATION) {
			throw new InvalidParameterException(0, "wrong duration values");
		}
		this.duration = duration;
		this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_NUM_EVENT_MASK;
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_DURATION_MASK;
	}

	public void setXTVFilterType(final int xtvFilterType) {
		this.xtvFilterType = xtvFilterType;
		if (xtvFilterType == XTVFilterType.NONE) {
			this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_FILTER_MASK;
		} else {
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_FILTER_MASK;
		}
	}

	public int getXTVFilterType() {
		return this.xtvFilterType;
	}

	public void setSortType(final int sortType) {
		this.sortType = sortType;
		if (sortType == SortType.NONE) {
			this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_SORT_MASK;
		} else {
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_SORT_MASK;
		}

	}

	public int getSortType() {
		return this.sortType;
	}

	public void setConflictType(final int conflictType) {
		this.conflictType = conflictType;
		if (conflictType == XTVFilterType.NONE) {
			this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_CONFLICT_MASK;
		} else {
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_CONFLICT_MASK;
		}
	}

	public Locator getSILocator() {
		return this.siLocator;
	}

	public void setSILocator(final Locator locator) throws InvalidParameterException {
		this.siLocator = locator;
		if (this.siLocator == null) {
			this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_SI_LOCATOR_MASK;
		} else {
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_SI_LOCATOR_MASK;
		}
	}

	public int[] getEventFilterEPGInfoMask() {
		return this.epgInfoMask;
	}

    public void setEventFilterEPGInfoMask(final int[] epgInfoMask)
			throws InvalidParameterException {
		if (epgInfoMask == null || epgInfoMask.length == 0) {
			throw new InvalidParameterException(0, "INVALID INPUT PARAM");
		} else {
			setEventFilterEPGInfoMask(epgInfoMask, false);
		}
    }

    /* Method to set Event Record status to XTVEventFilter. */
	public void setXTVEventRecordStatusMask(final int eventRecordStatusMask)
                                            throws BookingException {
		if (eventRecordStatusMask <= 0
				|| eventRecordStatusMask > XTVEventFilterImpl.EVT_RECORD_STATUS_MASK_ALL) {
				throw new BookingException(BookingException.INVALID_PARAMETER);
		}

		this.recordStatusMask = eventRecordStatusMask;
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_EVENT_RECORD_STATUS_MASK;
    }

    /* Method to get XTV Event Record Status set with the XTV Filter. */

    public int getXTVEventRecordStatusMask() {
    	return this.recordStatusMask;
    }

	public void setXTVCollectionTypeMask(final int collectionTypeMask, final boolean negate)
                                            throws IllegalArgumentException {
		if (collectionTypeMask <= 0 ||
		    collectionTypeMask > EVT_COLLECTION_TYPE_MASK_ALL) {
				throw new IllegalArgumentException("Invalid Collection type");
		}

		this.collectionTypeMask = collectionTypeMask;
        this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_COLLECTION_TYPE_MASK;

        if (negate == true) {
		    this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_COLLECTION_NEGATE_MASK;
        }
    }

    public int getCollectionTypeMask() {
        return this.collectionTypeMask;
    }

    public boolean isCollectionTypeMaskNegated() {
        return ((this.filterMaskId & XTVEventFilterImpl.EVT_FILTER_COLLECTION_NEGATE_MASK) == 
            XTVEventFilterImpl.EVT_FILTER_COLLECTION_NEGATE_MASK) ? true : false;
    }

    public void setEventViewedFlag(final boolean viewed) {

		this.viewedFlag = (viewed == true) ? JNI.TRUE : JNI.FALSE;
           
        this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_VIEWED_FLAG_MASK;
    }

	public boolean isViewed() throws DataNotAvailableException {
		if (((this.filterMaskId & XTVEventFilterImpl.EVT_FILTER_VIEWED_FLAG_MASK) != XTVEventFilterImpl.EVT_FILTER_VIEWED_FLAG_MASK)) {
			throw new DataNotAvailableException(0, "Info not available");
		}

		return (this.viewedFlag == JNI.TRUE) ? true : false;
	}

	public void setUCRID(final long UCRID, final boolean checkUCRIDExpiry)
			throws IllegalArgumentException {
		if (UCRID == 0) {
			throw new IllegalArgumentException("Invalid UCRID");
		}

		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_UCRID_MASK;

		this.UCRID = UCRID;
		if (checkUCRIDExpiry) {
			this.checkUCRIDExpiry = JNI.TRUE;
		} else {
			this.checkUCRIDExpiry = JNI.FALSE;
		}
	}

	public long getUCRID() {
		return this.UCRID;
	}

	public boolean getUCRIDExpiryCheckOption() {
		return (this.checkUCRIDExpiry == JNI.TRUE);
	}

	public void negateEventFilterCategory(final boolean negationRequired){
		this.negateEventCategory = (negationRequired == true) ? JNI.TRUE : JNI.FALSE;
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_XTV_CATEGORY_NEGATE_MASK;
	}

	public boolean isEventFilterCategoryNegated(){
		return ((this.negateEventCategory == JNI.TRUE) ? true : false);
	}

	public void setServiceFilter(final ServiceFilter filter) {
		if (filter == null) {
			throw new NullPointerException();
		}
		if ((filter instanceof DVBServiceFilter) != true) {
			throw new IllegalArgumentException();
		}
		try {
			this.serviceFilter = new DVBServiceFilterImpl(filter);
		} catch (InvalidServiceFilterException e) {
			/* Catching the exception internally */
		}
		this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_SERVICE_FILTER_MASK;
	}

	public ServiceFilter getServiceFilter() {
		return this.serviceFilter;
	}

	public void setFolder(final Folder folder) {
		if (folder == null) {
			throw new IllegalArgumentException();
		}
		this.folder = folder;
		this.filterMaskId |= EVT_FILTER_XTV_FOLDER_MASK; 
	}

	public Folder getFolder() {
		return this.folder;
	}

          public void setLocator(final Locator loc) {
		/* If loc is null, then reset the SI locator filter mask*/
		if (loc == null) {
			this.siLocator = null;
			this.filterMaskId &= ~XTVEventFilterImpl.EVT_FILTER_SI_LOCATOR_MASK;
		}
		else if (loc.getType() == Locator.LOCATOR_TYPE_LINK_EVENT) {
				this.locator = loc;	
				this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_UCRID_MASK;
		} else {
			/* If loc is not null and locator type is not LOCATOR_TYPE_LINK_EVENT,
			 *  then set the SI locator filter mask
			 */
			this.siLocator = loc;
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_SI_LOCATOR_MASK;
		}
	}

	public Locator getLocator() {
		Locator loc = null;
		if (this.locator.getType() == Locator.LOCATOR_TYPE_LINK_EVENT) {
			loc = this.locator;
		}
		loc = this.siLocator;
		return loc;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.xtvsi.XTVEventFilter#setEventFilterEPGInfoMask(int[], boolean)
	 */
	public void setEventFilterEPGInfoMask(int[] epgInfoMask, boolean negate) {
		if (epgInfoMask == null || epgInfoMask.length == 0) {
			throw new IllegalArgumentException();
		} else {
			this.epgInfoMask = new int[epgInfoMask.length];
			System.arraycopy(epgInfoMask, 0, this.epgInfoMask, 0,
					this.epgInfoMask.length);
			this.negateEpgInfoMask = negate;
			this.filterMaskId |= XTVEventFilterImpl.EVT_FILTER_EVENT_EPG_INFO_MASK;
		}
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.xtvsi.XTVEventFilter#isEPGInfoMaskNegated()
	 */
	public boolean isEPGInfoMaskNegated() {
		return this.negateEpgInfoMask;
	}
}
