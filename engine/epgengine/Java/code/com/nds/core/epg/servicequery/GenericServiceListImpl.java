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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  DVBServiceListImpl.java             					*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   surendras  $$Date:   Apr 18 2006 13:20:02  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
package com.nds.core.epg.servicequery;
import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ListProperty;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;

/**
 * <p>
 * <code>EPGServiceListImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>EPGServiceListImpl</code> will implements the
 * <code>EPGServiceList</code> interface.
 * </p>
 */
public class GenericServiceListImpl extends ListImpl implements EPGServiceList {
	protected static final int INVALID_LIST_ID = -1;

	protected static final int INVALID_INDEX = -1;

	protected static final int INVALID_LIST_SIZE = -1;

	protected static final int MARK_SERVICE = 1;

	protected static final int UNMARK_SERVICE = 0;

	protected int listSize;

	protected int listID;

	protected int listCategory;

	protected int listType;

	protected int listSubType;

	protected int numOfValidServices;

	public GenericServiceListImpl() {
		this.listSize = 0;
		this.listID = INVALID_LIST_ID;
		this.listCategory = 0;
		this.listType = 0;
		this.listSubType = 0;
		this.numOfValidServices = 0;
	}

	public GenericServiceListImpl(final ListPropertyImpl listProperty) {
		this.listCategory = listProperty.listCategory;
		this.listID = listProperty.listID;
		this.listSize = listProperty.listSize;
		this.listType = listProperty.listType;
		this.listSubType = listProperty.listSubType;
		this.numOfValidServices = listProperty.numOfValidServices;
	}

	public ListProperty getListProperty() {
		final ListPropertyImpl listProp = new ListPropertyImpl();

		listProp.listSize = this.listSize;
		listProp.listID = this.listID;
		listProp.listCategory = this.listCategory;
		listProp.listType = this.listType;
		listProp.listSubType = this.listSubType;
		listProp.numOfValidServices = this.numOfValidServices;

		return listProp;
	}

	public int findService(final Service service) throws InvalidServiceException {
		int listIndex = JNI.ERROR;
		int serviceChannelNumber = 0;

		if (service == null) {
			throw new InvalidServiceException(0, "Null Service object");
		}

		serviceChannelNumber = ((DVBService) service).getServiceChannelNumber();

		if ((((DVBService) service).isServiceAvailable() == false)
				&& (((DVBServiceLocator) service.getServiceLocator())
						.getServiceId() == 0
						&& ((DVBServiceLocator) service.getServiceLocator())
								.getTransportStreamId() == 0 && ((DVBServiceLocator) service
						.getServiceLocator()).getOriginalNetworkId() == 0)) {
			listIndex = natFindServiceByChannelNumber(
					((DVBService) service).getActualChannelNumber(),
					this.listID, true);
		} else if ((serviceChannelNumber != ((DVBService) service)
				.getActualChannelNumber())) {
			listIndex = natFindService((DVBService)service,this.listID);
		} else {
			listIndex = findService(((DVBService) service).getServiceLocator());
		}
		return listIndex;
	}

	public int findService(final ServiceLocator serviceLocator)
			throws InvalidServiceException {
		int listIndex = JNI.ERROR;
		DVBServiceLocatorImpl loc = null;
		if (serviceLocator == null) {
			throw new InvalidServiceException(0, "Null Service object");
		}
		try {
			loc = new DVBServiceLocatorImpl((Locator) serviceLocator);
		} catch (InvalidLocatorException e) {
		}

		listIndex = natFindServiceByLocator(loc, this.listID);
		return listIndex;
	}

	public int findService(final int channelNumber) {
		int listIndex = JNI.ERROR;
		listIndex = natFindServiceByChannelNumber(channelNumber, this.listID, false);
		return listIndex;
	}

	public Object get(final int index) throws IndexOutOfBoundsException {
	    int ret = JNI.ERROR;
		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

        DVBServiceImpl service = new DVBServiceImpl();
        ret = natGetServiceAtIndex(index, this.listID, service);
        if ((ret == JNI.ERROR) && (this.listCategory == EPGServiceList.LIST_CATEGORY_FAVORITE) &&
            (this.listType == EPGServiceListFilter.LIST_TYPE_MANUAL)){
            service = null;
        }
        return service;
	}

	public int size() {
		return this.listSize;
	}

	public boolean contains(final Object object) {
		int listIndex = JNI.ERROR;
		try {
			listIndex = findService((Service) object);
		} catch (InvalidServiceException e) {
		}
		return ((listIndex != JNI.ERROR) ? true : false);
	}

	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public boolean add(final Locator object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"set operation is not supported on read only list");
	}

	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"remove operation is not supported on read only list");
	}

	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"remove operation is not supported on read only list");
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"removeAll operation is not supported on read only list");
	}

	public void destroy() {
		natDestroyEPGServiceList(this.listID);
	}

	public boolean move(final int serviceIndex, final int toIndex)
			throws IndexOutOfBoundsException {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"move operation is not supported on read only list");

	}

	public boolean deFragment() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"deFragment operation is not supported on read only list");
	}

	public boolean swap(final int serviceIndex1, final int serviceIndex2)
			throws IndexOutOfBoundsException {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"swap operation is not supported on read only list");

	}

	public int getFirstFreeSlot() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"get free slot is not supported on read only master list");
	}

	public int numberOfValidServices() {
		return this.numOfValidServices;
	}

	public int copy(final int operation, final EPGServiceList list)
			throws IllegalArgumentException, UnsupportedOperationException,
			NullPointerException {
		throw new OperationNotSupportedException(
			OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
			"Copy operation is not supported in read only list");
	}

	public int removeAllMarked() throws UnsupportedOperationException {
		throw new OperationNotSupportedException(
			OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
			"Remove All Marked operation is not supported in read only list");
	}

	public boolean clear(final int index) throws IndexOutOfBoundsException{
		int numOfUnmarkedService = 0;
		boolean result = false;

		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		numOfUnmarkedService = natMarkUnmarkServiceAtIndex(index, this.listID,
			UNMARK_SERVICE);

		if (numOfUnmarkedService != 0) {
			result = true;
		}

		return result;
	}

	public int clearAll() {
		int numOfUnmarkedService = 0;

		numOfUnmarkedService = natMarkUnmarkAllServices(this.listID,
			UNMARK_SERVICE);

		return numOfUnmarkedService;
	}

	public boolean isMark(final int index) throws IndexOutOfBoundsException{
		int markedState = 0;
		boolean result = false;

		if(index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		markedState = natIsServiceMarked(index, this.listID);

		if (markedState != 0) {
			result = true;
		}

		return result;
	}

	public boolean mark(final int index) throws IndexOutOfBoundsException {
		int numOfMarkedService = 0;
		boolean result = false;

		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		numOfMarkedService = natMarkUnmarkServiceAtIndex(index, this.listID,
			MARK_SERVICE);

		if (numOfMarkedService != 0) {
			result = true;
		}

		return result;
	}

	public int markAll() {
		int numOfMarkedService = 0;

		numOfMarkedService = natMarkUnmarkAllServices(this.listID, MARK_SERVICE);

		return numOfMarkedService;
	}

	public int markFirstNNonStoredItems(final int size)
			throws IllegalArgumentException {
		int numOfMarkedService = 0;

		if (size < 0 || size > this.listSize) {
			throw new IllegalArgumentException("Invalid size");
		}

		numOfMarkedService = natMarkFirstNNonStoredItems(this.listID, size);

		return numOfMarkedService;
	}

	/* ** Native Functions ** */
	private static native int natFindServiceByLocator(
			DVBServiceLocatorImpl svcLoc, int listID);

	private static native int natFindServiceByChannelNumber(int channelNumber,
			int listID, boolean InvalidService);

	private static native int natFindService(DVBService service,int listID);

	private static native int natGetServiceAtIndex(int index, int listID,
			DVBServiceImpl service);

	private static native int natDestroyEPGServiceList(int listID);

	private static native int natMarkUnmarkServiceAtIndex(int index, int listID,
		int opID);

	private static native int natMarkUnmarkAllServices(int listID, int opID);

	private static native int natIsServiceMarked(int index, int listID);

	private static native int natMarkFirstNNonStoredItems(int listId, int size);
}
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
