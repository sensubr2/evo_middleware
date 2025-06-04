/**
 * 
/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.app.helper
 *  File Name           :  ServiceSelector.java
 *  Author              :  anoops
 */
package com.nds.droid.app.helper;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;

/**
 * @author anoops
 * 
 */
public class ServiceSelector {

    private ServiceList serviceList = null;

    private DVBService currService = null;

    private static final int serTypeAll = DVBServiceFilter.SVC_TYPE_ALL_MASK;

    /* Constructor to create a list of services. */
    public ServiceSelector() {
	    DVBServiceFilter sf = (DVBServiceFilter) DVBServiceFilter
		    .getDVBServiceFilter();
        TestLog.debug("Inside createServiceList: constructor");
	    try {
	        sf.setDVBServiceTypeMask(serTypeAll);
	        serviceList = SIManager.getInstance().getServiceList(sf);
	    } catch (InvalidParameterException e) {
	        TestLog.debug(" InvalidParameterException ");
	    } catch (InvalidServiceFilterException e) {
	        TestLog.debug(" InvalidServiceFilterException ");
	    }
    }

	/**
	 * @deprecated
	 * 
	 * @see com.nds.droid.app.helper.EnhancedServiceList#getServiceListWithAllServices()
	 * @see com.nds.droid.app.helper.EnhancedServiceList#getDigitalTvServiceList()
	 * 
	 */
	public ServiceList createServiceList(int filterMask) throws
        InvalidParameterException, InvalidServiceFilterException, 
        FeatureNotSupportedException {
		DVBServiceFilter serviceFilter = 
            (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();

        TestLog.debug("Inside createServiceList: createServiceList");
	    serviceFilter.setDVBServiceTypeMask((long)filterMask);
	    serviceList = null;
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);
	    TestLog.debug("service list size " + serviceList.size());

	    return serviceList;
    }

	
    public ServiceList createServiceList(int filterMask,
	    ServiceCategory category) throws InvalidParameterException,
	    InvalidServiceFilterException, FeatureNotSupportedException {
	    DVBServiceFilter serviceFilter = 
            (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        TestLog.debug("Inside createServiceList: createServiceList");
        
	    serviceFilter.setDVBServiceTypeMask(filterMask);
	    if (category != null) {
            serviceFilter.setServiceFilterServiceCategory(category);
	    }
	    serviceList = null;
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);
	    TestLog.debug("service list size " + serviceList.size());

	    serviceFilter = null;
	    return serviceList;
    }

	/**
	 * @deprecated
	 * 
	 * @see com.nds.droid.app.helper.EnhancedServiceList#getServiceListWithAllServices()
	 * @see com.nds.droid.app.helper.EnhancedServiceList#getDigitalTvServiceList()
	 * @see com.nds.droid.app.helper.EnhancedServiceList#getEpgServiceListFilter(int
	 *      networkType, int listType, int dvbServiceTypeMask)
	 */
    public ServiceList createServiceList(int filterMask, int networkType)
	    throws InvalidParameterException, InvalidServiceFilterException,
	    FeatureNotSupportedException {
	    DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();

	    serviceFilter.setNetworkType(networkType);

	    serviceFilter.setDVBServiceTypeMask(filterMask);
	    serviceList = null;
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);
	    TestLog.debug("service list size " + serviceList.size());

	    return serviceList;
    }

    public int getCurrentChannelNumber() {
	return currService.getServiceChannelNumber();
    }

    /**
     * Method will return the tune status for next service tune.
     * 
     * @param none
     * 
     * @return tuneStatus
     * @throws InvalidLocatorException
     * @throws StreamException
     * @throws ServiceNotFoundException
     */
    public boolean channelUp() throws InvalidLocatorException, StreamException,
	    ServiceNotFoundException, InvalidServiceException {
	boolean tuneStatus = false;
	String channelName = null;

	try {
	    if (!serviceList.isEmpty()) {
		currService = (DVBService) serviceList.next();
		channelName = currService.getServiceName();
		tune();
		tuneStatus = true;
	    } else {
		throw new ServiceNotFoundException(0,
			"Service not found exception");
	    }
	} catch (IllegalArgumentException e) {
	    tuneStatus = false;
	    throw e;
	} catch (InvalidLocatorException e) {
	    tuneStatus = false;
	    throw new InvalidLocatorException(0, "Invalid Locator");
	} catch (StreamException e) {
	    tuneStatus = false;
	    throw e;
	} catch (InvalidServiceException e) {
	    throw e;
	}

	return tuneStatus;
    }

    /**
     * Method will return the tune status for previous service tune.
     * 
     * @param none
     * 
     * @return tuneStatus
     * @throws StreamException
     * @throws InvalidLocatorException
     * @throws StreamException
     * @throws ServiceNotFoundException
     */
    public boolean channelDown() throws ServiceNotFoundException,
	    InvalidLocatorException, StreamException {
	boolean tuneStatus = false;

	try {
	    if (!serviceList.isEmpty()) {
		currService = (DVBService) serviceList.previous();
		tune();
		tuneStatus = true;
	    } else {
		throw new ServiceNotFoundException(0,
			"Service not found exception");
	    }
	} catch (IllegalArgumentException e) {
	    tuneStatus = false;
	    throw e;
	} catch (InvalidLocatorException e) {
	    tuneStatus = false;
	    throw new InvalidLocatorException(0, "Invalid Locator");
	} catch (StreamException e) {
	    tuneStatus = false;
	    throw e;
	}
	return tuneStatus;
    }

    /**
     * Method will return the tune status for requested service tune.
     * 
     * @param index
     * 
     * @return tuneStatus
     * @throws IllegalArgumentException
     * @throws InvalidLocatorException
     * @throws StreamException
     * @throws ServiceNotFoundException
     */
    public void tuneToChannelByIndex(int index)
	    throws ServiceNotFoundException, InvalidLocatorException,
	    StreamException, IllegalArgumentException {
	TestLog.debug("Inside tuneToChannelByIndex\n");

	if (!serviceList.isEmpty()) {
	    serviceList.setCurrentIndex(index);
	    currService = (DVBService) serviceList.elementAt(index);
	    tune();
	} else {
	    throw new ServiceNotFoundException(0, "Service not found exception");
	}
    }

    public boolean tuneToChannel(int pseudoChanelNo)
	    throws ServiceNotFoundException, InvalidLocatorException,
	    StreamException, IllegalArgumentException {
	boolean tuneStatus = false;
	int index = -1;

	TestLog.debug("Inside ServiceSelector.tuneToChannel\n");
	if (!serviceList.isEmpty()) {

	    index = serviceList.findService(pseudoChanelNo);

	    if (index >= 0) {
		serviceList.setCurrentIndex(index);
		currService = (DVBService) serviceList.elementAt(index);
		tune();
		tuneStatus = true;
	    }
	} else {
	    throw new ServiceNotFoundException(0, "Service not found exception");
	}
	return tuneStatus;
    }

    /**
     * Method will tune to the requested service.
     * 
     * @param
     * 
     * @return
     * @throws IllegalArgumentException
     * @throws StreamException
     * @throws InvalidLocatorException
     */

	/*Making forcetune as true, so that same channel tune can happen*/
    private void tune() throws StreamException, InvalidLocatorException,
	    IllegalArgumentException {
	TestLog.debug("Inside tune");
	if (currService != null) {
	    try {
		StreamManager.getInstance().tune(
			currService.getServiceLocator(),true);
	    } catch (StreamException e) {
		if (e.getMessageId() == StreamException.PVR_SERVICES_FAILED) {
		    throw new StreamException(
			    StreamException.PVR_SERVICES_FAILED,
			    "Unable to tune to locator");
		} else if (e.getMessageId() == StreamException.TUNER_NOT_AVAILABLE) {
		    throw new StreamException(
			    StreamException.TUNER_NOT_AVAILABLE);
		} else {
		    throw e;
		}
	    }
	}
	TestLog.debug("Exiting tune");
    }

    public void unInit() {
	serviceList = null;
	currService = null;
    }

    public ServiceList getServiceList() {
	return serviceList;
    }
    /*
     * public void (ServiceChangeListener lis) { if(lis != null &&
     * !listeners.contains(lis)) { listeners.addElement(lis); } }
     * 
     * public void deregisterServiceListener(ServiceChangeListener lis) { if(lis
     * != null && listeners.contains(lis)) { listeners.removeElement(lis); } }
     * 
     * private void notifyListeners() { for(int i=0;i<listeners.size();i++) {
     * ((ServiceChangeListener)listeners.elementAt(i)).serviceChanged(); } }
     */

}
