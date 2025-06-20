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
 *  Task/Module Name    :  com.nds.core.epg.servicequery						*
 *  File Name           :  ModifiableServiceListImpl.java  						*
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
 *  $Revision:   1.5  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
package com.nds.core.epg.servicequery;

import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.DVBServiceLocator;

public class ModifiableServiceListImpl extends GenericServiceListImpl {

	public ModifiableServiceListImpl(final ListPropertyImpl listProperty) {
		this.listCategory = listProperty.listCategory;
		this.listID = listProperty.listID;
		this.listSize = listProperty.listSize;
		this.listType = listProperty.listType;
		this.listSubType = listProperty.listSubType;
		this.numOfValidServices = listProperty.numOfValidServices;
	}

	public boolean add(final Object object) {
		int ret = JNI.ERROR;
		int index = INVALID_INDEX;

		if (object == null) {
			throw new NullPointerException();
		}
		if ((object instanceof DVBService) != true) {
			throw new ClassCastException();
		}

		if (this.listType == EPGServiceListFilter.LIST_TYPE_MANUAL) {
			index = getFirstFreeSlot();
			if (index != INVALID_INDEX) {
				ret = natAddService(this.listID, index, (DVBServiceImpl) object);
				if (ret == JNI.OK) {
					++this.numOfValidServices;
				}
			}
		} else {
			ret = natAddService(this.listID, this.listSize,
					(DVBServiceImpl) object);
			if (ret == JNI.OK) {
				++this.listSize;
				++this.numOfValidServices;
			}
		}
		if (ret == JNI.OK) {
			return true;
		} else {
			return false;
		}
	}

	public boolean add(final Locator object) {
		int ret = JNI.ERROR;
		int index = INVALID_INDEX;

		if (object == null) {
			throw new NullPointerException();
		}
		if ((object instanceof DVBServiceLocator) != true) {
			throw new ClassCastException();
		}

		if (this.listType == EPGServiceListFilter.LIST_TYPE_MANUAL) {
			index = getFirstFreeSlot();
			if (index != INVALID_INDEX) {
				ret = natAddServiceByLocator(this.listID, index, (DVBServiceLocator) object);
				if (ret == JNI.OK) {
					++this.numOfValidServices;
				}
			}
		} else {
			ret = natAddServiceByLocator(this.listID, this.listSize,
					(DVBServiceLocator) object);
			if (ret == JNI.OK) {
				++this.listSize;
				++this.numOfValidServices;
			}
		}
		if (ret == JNI.OK) {
			return true;
		} else {
			return false;
		}
	}

	public Object set(final int index, final Object object) {
		int ret = JNI.ERROR;

		final DVBServiceImpl dvbService = new DVBServiceImpl();

		if (object == null) {
			throw new NullPointerException();
		}

		if (this.listType == EPGServiceListFilter.LIST_TYPE_AUTO) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_LIST_TYPE_AUTO);
		}

		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		if ((object instanceof DVBService) != true) {
			throw new ClassCastException();
		}
		ret = natSetService(this.listID, index, (DVBServiceImpl) object,
				dvbService);

		if (ret == JNI.OK) {
			if (dvbService.getServiceChannelNumber() == 0) {
				++this.numOfValidServices;
			}
		}
		return (DVBService) dvbService;
	}

	public Object remove(final int index) {
		int ret = JNI.ERROR;
		DVBServiceImpl service = null;

		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		service = new DVBServiceImpl();
		ret = natRemoveServiceAtIndex(this.listID, index, service);
		if ((ret == JNI.OK)) {
			if (this.listType == EPGServiceListFilter.LIST_TYPE_AUTO) {
				--this.listSize;
				--this.numOfValidServices;
			} else {
				--this.numOfValidServices;
			}

		} else {
			service = null;
		}
		return (DVBService) service;
	}

	public boolean remove(final Object object) {
		DVBService service = null;
		boolean ret = false;
		int index = JNI.ERROR;

		if (object == null) {
			throw new NullPointerException();
		}
		if ((object instanceof DVBService) != true) {
			throw new ClassCastException();
		}
		try {
			index = findService((Service) object);
		} catch (InvalidServiceException e) {
		}
		if (index != -1) {
			service = (DVBService) remove(index);
			if (service != null) {
				ret = true;
			}
		}
		return ret;
	}

	public boolean removeAll() {
		int ret = JNI.ERROR;

		ret = natRemoveAllService(this.listID);
		if (ret == JNI.OK) {
			if (this.listType == EPGServiceListFilter.LIST_TYPE_AUTO) {
				this.listSize = 0;
				this.numOfValidServices = 0;
			} else {
				this.numOfValidServices = 0;
			}
			return true;
		} else {
			return false;
		}
	}

	public boolean move(final int fromIndex, final int toIndex) {
		int ret = JNI.ERROR;

		if ((fromIndex < 0 || fromIndex >= this.listSize)
				|| (toIndex < 0 || toIndex >= this.listSize)) {
			throw new IndexOutOfBoundsException("Invalid index");
		}
		ret = natMoveService(this.listID, fromIndex, toIndex);
		return (ret == JNI.OK) ? true : false;
	}

	public boolean deFragment() {
		int ret = JNI.ERROR;

		if (this.listSize > 0) {
			ret = natDeFragment(this.listID);
		}
		return (ret == JNI.OK) ? true : false;
	}

	public boolean swap(final int index1, final int index2)
			throws IndexOutOfBoundsException {
		int ret = JNI.ERROR;

		if ((index1 < 0 || index1 >= this.listSize)
				|| (index2 < 0 || index2 >= this.listSize)) {
			throw new IndexOutOfBoundsException("Invalid index");
		}
		ret = natSwapService(this.listID, index1, index2);
		return (ret == JNI.OK) ? true : false;
	}

	public int getFirstFreeSlot() {
		if (this.listType != EPGServiceListFilter.LIST_TYPE_MANUAL) {
			throw new OperationNotSupportedException(
					OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_LIST_TYPE_AUTO);
		}
		return natGetFirstFreeSlot(this.listID);
	}

	public int copy(final int operation, final EPGServiceList list)
			throws IllegalArgumentException, UnsupportedOperationException,
			NullPointerException {
		int numOfCopiedService = 0;
		final int copyAll = EPGServiceList.COPY_ALL;
		final int copyOnlyMarked = EPGServiceList.COPY_ONLY_MARKED;
		final int copyDuplicates = EPGServiceList.COPY_DUPLICATES;

		if (list == null) {
			throw new NullPointerException();
		}

		if ((copyDuplicates & operation) == copyDuplicates) {
			throw new IllegalArgumentException("Illegal Argument");
		}

		if (((copyAll & operation) == copyAll)
				|| ((copyOnlyMarked & operation) == copyOnlyMarked)) {
			numOfCopiedService = natCopyEPGServiceList(this.listID, operation,
					list);

			this.listSize += numOfCopiedService;
			this.numOfValidServices += numOfCopiedService;
		} else {
			throw new IllegalArgumentException("Illegal Argument");
		}

		return numOfCopiedService;
	}

	public int removeAllMarked() throws UnsupportedOperationException {
		int numOfRemovedServices = 0;

		numOfRemovedServices = natRemoveAllMarkedServices(this.listID);

		this.listSize -= numOfRemovedServices;
		this.numOfValidServices -= numOfRemovedServices;

		return numOfRemovedServices;
	}

	/** **Native Functions*********** */

	private static native int natRemoveServiceAtIndex(int listID, int index,
			DVBServiceImpl service);

	private static native int natRemoveAllService(int listID);

	private static native int natAddService(int listID, int index,
			DVBServiceImpl service);

	private static native int natAddServiceByLocator(int listID, int index,
			DVBServiceLocator service);

	private static native int natSetService(int listID, int index,
			DVBServiceImpl inputService, DVBServiceImpl outputService);

	private static native int natMoveService(int listID, int fromIndex,
			int toIndex);

	private static native int natDeFragment(int listID);

	private static native int natSwapService(int listID, int index1, int index2);

	private static native int natGetFirstFreeSlot(int listID);

	private static native int natCopyEPGServiceList(int listId, int operation,
			EPGServiceList sourceList);

	private static native int natRemoveAllMarkedServices(int listId);
}
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
