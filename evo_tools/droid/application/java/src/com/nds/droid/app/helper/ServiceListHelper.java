/* ***************************************************************************
 *  Copyright (c) 20011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.helper
 *  File Name               :   ServiceListHelper.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.SortCriteria;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

public class ServiceListHelper {

	private EPGServiceList epgServiceList;

	private EPGServiceListFilter epgServiceListFilter;

	private ServiceListFactory serviceListFactory = ServiceListFactory
			.getInstance();

	private PersistentStoreManager persistentStoreManager = PersistentStoreManager
			.getInstance();

	private static int DEFAULT_NETWORK_TYPE = EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK;

	private static int DEFAULT_LIST_TYPE = EPGServiceListFilter.LIST_TYPE_AUTO;

	public static int DEFAULT_INDEX = 0;

	/**
	 * Helper method to create a service list with all service including Radio
	 * and Digital TV services
	 * 
	 * @return The created service list
	 * @throws InvalidParameterException
	 *             If invalid parameter filter is passed
	 * @throws ObjectNotCreatedException
	 *             if there is failure in the creation of service list
	 */
	public EPGServiceList getServiceListWithAllServices()
			throws InvalidParameterException, ObjectNotCreatedException {

		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		epgServiceListFilter = getEpgServiceListFilterForAllServices();
		boolean isAdded = compositeServiceFilter.add(epgServiceListFilter);

		if (!isAdded) {
			throw new IllegalArgumentException();
		}
		epgServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);

		return epgServiceList;
	}

	/**
	 * Helper method to create a other network search service list including
	 * Radio and Digital TV services
	 * 
	 * @param deliveryType#Service.DELIVERY_TYPE_TERRESTRIAL
	 * @param onsListSourceSearch#EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH
	 * 
	 * @return The created service list
	 * @throws InvalidParameterException
	 *             If invalid parameter filter is passed
	 * @throws ObjectNotCreatedException
	 *             if there is failure in the creation of service list
	 */
	public EPGServiceList getOtherNetworkServiceList(int deliveryType, int onsListSourceSearch)
			throws InvalidParameterException, ObjectNotCreatedException {

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		epgServiceListFilter.setListType(DEFAULT_LIST_TYPE);
		epgServiceListFilter.setDeliveryType(deliveryType);
		epgServiceListFilter
				.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_OTHER_NETWORK);
		epgServiceListFilter
				.setDVBServiceTypeMask(EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK
						| EPGServiceListFilter.SVC_TYPE_DIGITAL_RADIO_MASK);
		epgServiceListFilter
				.setOtherNetworkServiceListSource(onsListSourceSearch);

		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		boolean isAdded = compositeServiceFilter.add(epgServiceListFilter);

		if (!isAdded) {
			throw new IllegalArgumentException();
		}
		epgServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);

		return epgServiceList;
	}
	
	/**
	 * Helper method to create Profile Service List
	 *
	 * @param userID
	 *
	 * @return The created service list
	 * @throws InvalidParameterException
	 *             If invalid parameter filter is passed
	 * @throws ObjectNotCreatedException
	 *             if there is failure in the creation of service list
	 */
	public EPGServiceList getProfileServiceList(int userID)
			throws IllegalArgumentException, IllegalArgumentException, ObjectNotCreatedException {
		/* Prepare Profile Service List Filter */
		EPGServiceListFilter filter = (EPGServiceListFilter) EPGServiceListFilter
			.getEPGServiceListFilter();
		try {
			filter.setUserID(userID);
		} catch (InvalidParameterException e) {
			TestLog.info("ERR: getProfileServiceList setUserID InvalidParameterException "+userID);
			e.printStackTrace();
		}
		filter.setUserListSource(EnhancedServiceFilter.PROFILE_SERVICE);
		try {
			filter.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
		} catch (InvalidParameterException e1) {
			TestLog.info("ERR: getProfileServiceList setListType InvalidParameterException "+userID);
			e1.printStackTrace();
		}
		
		/* Add the prepared filter to composite service filter */
		CompositeServiceFilter compFilter = CompositeServiceFilter
			.getCompositeServiceFilter();
		compFilter.add(filter);
		
		/* Get the EPG Service List corresponding to the filter */
		SortCriteria criteria = new SortCriteria();
		EPGServiceList profileServList = null;
		try {
			profileServList = serviceListFactory.getEPGServiceList(compFilter, criteria);	
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ERR: getProfileServiceList getEPGServiceList ObjectNotCreatedException "+userID);
			e.printStackTrace();
		}		
		
		return profileServList;
	}

	/**
	 * 
	 * Returns the EPG service filter with the said parameters
	 * 
	 * 
	 * @param networkType
	 *            Network type to be set for the filter
	 * @param listType
	 * 
	 * @param dvbServiceTypeMask
	 * 
	 * @return Filter with the said arguments
	 * 
	 * @throws InvalidParameterException
	 *             thrown if the filter arguments passed are invalid
	 */
	public EPGServiceListFilter getEpgServiceListFilter(int networkType,
			int listType, int dvbServiceTypeMask)
			throws InvalidParameterException {

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		epgServiceListFilter.setNetworkType(networkType);
		epgServiceListFilter.setListType(listType);
		epgServiceListFilter.setDVBServiceTypeMask(dvbServiceTypeMask);
		return epgServiceListFilter;
	}

	/**
	 * Filter to get all the services
	 * 
	 * @return Filter object to be used
	 * @throws InvalidParameterException
	 */
	public EPGServiceListFilter getEpgServiceListFilterForAllServices()
			throws InvalidParameterException {
		EPGServiceListFilter epgServiceListFilter = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				DVBServiceFilter.SVC_TYPE_ALL_MASK);
		return epgServiceListFilter;
	}

	/**
	 * Filter to get only digital services
	 * 
	 * @return EPG filter object to be used
	 * 
	 * @throws InvalidParameterException
	 */
	public EPGServiceListFilter getEPGServiceListFilterForDigitalTVServices()
			throws InvalidParameterException {
		EPGServiceListFilter epgServiceListFilter = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);
		return epgServiceListFilter;
	}

	/**
	 * 
	 * Create a service list with only digital TV services
	 * 
	 * @return ServiceList object having only digital TV services
	 * 
	 * @throws InvalidParameterException
	 * 
	 * @throws ObjectNotCreatedException
	 */
	public EPGServiceList getDigitalTvServiceList()
			throws InvalidParameterException, ObjectNotCreatedException {
		epgServiceListFilter = getEPGServiceListFilterForDigitalTVServices();

		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		compositeServiceFilter.add(epgServiceListFilter);
		EPGServiceList epgDigitalTvServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);
		return epgDigitalTvServiceList;
	}

	/**
	 * Create a service list with only radio services
	 * 
	 * @return Service list having only radio services
	 * 
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 */
	public EPGServiceList getRadioServiceList()
			throws InvalidParameterException, ObjectNotCreatedException {
		EPGServiceListFilter epgServiceListFilterForRadioServices = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				EPGServiceListFilter.SVC_TYPE_DIGITAL_RADIO_MASK);
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		compositeServiceFilter.add(epgServiceListFilterForRadioServices);
		EPGServiceList epgRadioServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);
		return epgRadioServiceList;
	}

	/**
	 * Create favorite service list for ALL users
	 * 
	 * @return list of favorite services
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 */
	public EPGServiceList getFavoriteServiceList()
			throws InvalidParameterException, ObjectNotCreatedException {
		EnhancedServiceFilter epgFavoriteServiceListFilter = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK);
		epgFavoriteServiceListFilter
			.setUserID(DVBService.FAVOURITE_USER_ALL);
		CompositeServiceFilter componentServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		componentServiceFilter.add(epgFavoriteServiceListFilter);
		EPGServiceList epgFavoriteServiceList = serviceListFactory
				.getEPGServiceList(componentServiceFilter);
		return epgFavoriteServiceList;
	}

	/**
	 * Method to retrieve the list of blocked services for all users
	 * 
	 * @return List of Blocked services
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 */
	public EPGServiceList getBlockedServiceList()
			throws InvalidParameterException, ObjectNotCreatedException {
		/*
		 *changed  EPGServiceListFilter.SVC_TYPE_DIGITAL_TV_MASK to EPGServiceListFilter.SVC_TYPE_ALL_MASK because 
		 *if there are services other than SVC_TYPE_DIGITAL_TV_MASK, then it is not retrieving from NVRAM.
		 */
		//Asif kamal

		EnhancedServiceFilter epgBlockedServiceListFilter = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				EPGServiceListFilter.SVC_TYPE_ALL_MASK);
		epgBlockedServiceListFilter.setBlock(EnhancedServiceFilter.BLOCK);
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		compositeServiceFilter.add(epgBlockedServiceListFilter);
		EPGServiceList epgBlockedServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);
		return epgBlockedServiceList;
	}

	/**
	 * Method to retrieve the list of skipped services for USER_ID_1
	 * 
	 * @return List of skipped services
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 */
	public EPGServiceList getSkippedServiceList() 
			throws InvalidParameterException, ObjectNotCreatedException {
		EnhancedServiceFilter epgSkippedServiceListFilter = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				EPGServiceListFilter.SVC_TYPE_ALL_MASK);
		epgSkippedServiceListFilter
				.setUserListSource(EnhancedServiceFilter.SKIPPED_SERVICE);
		epgSkippedServiceListFilter
				.setUserID(DVBService.USER_ID_1);
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		compositeServiceFilter.add(epgSkippedServiceListFilter);

		EPGServiceList epgSkippedServiceList = serviceListFactory
				.getEPGServiceList(compositeServiceFilter);
		return epgSkippedServiceList;
	}
	
	/**
	 * Method to add a service to the skipped list
	 * 
	 * @param serviceToBeAdded
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 * @throws PersistentStoreException
	 */
	public void addServiceToSkippedList(DVBService serviceToBeAdded)
		throws InvalidParameterException, ObjectNotCreatedException, PersistentStoreException {
		EPGServiceList skippedListToBeAdded = getSkippedServiceList();
		skippedListToBeAdded.add(serviceToBeAdded);
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES);
		skippedListToBeAdded.destroy();
	}
	
	
	/**
	 * Remove all skipped services added to the skipped list
	 * 
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 * @throws PersistentStoreException
	 */
	public void removeAllSkippedServices() throws InvalidParameterException,
		ObjectNotCreatedException, PersistentStoreException {
		EPGServiceList skippedEPGServiceList = getSkippedServiceList();
		
		/*
		 *removing all skippped services from list 
		 */
		while(skippedEPGServiceList.size() > 0) {
			skippedEPGServiceList.remove(0);
		}
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES);
		
		/*
		 * if you are required to create new list, then first must delete the old one, otherwise it can affect the expected result. 
		 */
		skippedEPGServiceList.destroy();
	}

	/**
	 * Method to add a service to the favorite list
	 * 
	 * @param serviceToBeAdded
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 * @throws PersistentStoreException
	 */
	public void addServiceToFavoriteList(DVBService serviceToBeAdded)
			throws InvalidParameterException, ObjectNotCreatedException,
			PersistentStoreException {
		EPGServiceList listToBeAdded = getFavoriteServiceList();
		listToBeAdded.add(serviceToBeAdded);
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
		
		/*
		 * added destroy API
		 *list needs to be destroyed after adding service //Asif Kamal 
		 */
		listToBeAdded.destroy();
	}

	/**
	 * Remove all favorites added to the favorites list
	 * 
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 * @throws PersistentStoreException
	 */
	public void removeAllFavorites() throws InvalidParameterException,
			ObjectNotCreatedException, PersistentStoreException {
		EPGServiceList favoriteEPGServiceList = getFavoriteServiceList();
		while(favoriteEPGServiceList.size() > 0) {
			favoriteEPGServiceList.remove(0);
		}
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
		favoriteEPGServiceList.destroy();
	}

	/**
	 * The method is used to add services to blocked list
	 * 
	 * @param serviceToBeAdded
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 *             Thrown if the list is full
	 * @throws PersistentStoreException
	 *             If there is failure during the commit operation of the list
	 */
	public void addServiceToBlockedList(DVBService serviceToBeAdded)
			throws InvalidParameterException, ObjectNotCreatedException,
			PersistentStoreException {
		EPGServiceList listToBeAdded = getBlockedServiceList();
		listToBeAdded.add(serviceToBeAdded);
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
		
		/*
		 * added destroy API
		 *list needs to be destroyed after adding service //Asif Kamal 
		 */
		listToBeAdded.destroy();
	}

	/**
	 * Remove all blocked services from the blocked list
	 * 
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 * @throws PersistentStoreException
	 */
	public void removeAllBlockedServices() throws InvalidParameterException,
			ObjectNotCreatedException, PersistentStoreException {
		EPGServiceList blockedServiceList = getBlockedServiceList();
		while(blockedServiceList.size() > 0) {
			blockedServiceList.remove(0);
		}
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
		blockedServiceList.destroy();
	}

	/**
	 * Remove all Profile Services
	 * 
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 * @throws PersistentStoreException
	 */
	public void removeAllProfileServices() throws InvalidParameterException,
			ObjectNotCreatedException, PersistentStoreException {
		EPGServiceList profileServList;
		
		profileServList = getProfileServiceList(DVBService.USER_ID_2);
		profileServList.removeAll();
		persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
		profileServList.destroy();
	}

	/**
	 * The method will check if the event in the service to be tuned is about to
	 * end in twenty seconds
	 * 
	 * @param availableDigtialTVServices
	 * @return
	 */
	public int waitBeforeChannelTune(EPGServiceList availableDigtialTVServices) {
		int timeToWait = 0;
		try {
			TestLog.debug("[EnhancedServiceList] [waitBeforeChannelTune] "
					+ availableDigtialTVServices.size());
			DVBService currentService = (DVBService) availableDigtialTVServices
					.get(DEFAULT_INDEX);
			TestLog
					.debug("[EnhancedServiceList] [waitBeforeChannelTune] Service to be tuned"
							+ currentService.getName());
			DVBEventFilter dvbEventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			dvbEventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			DVBEvent currentEvent;
			RecordHelper recordHelper = new RecordHelper();
			DVBEventList currentDvbEventList = (DVBEventList) currentService
					.getServiceEventList(dvbEventFilter);

			TestLog
					.debug("[EnhancedServiceList] [waitBeforeChannelTune] The size of the event list "
							+ currentDvbEventList.size());
			if (currentDvbEventList.size() > 0) {
				currentEvent = (DVBEvent) currentDvbEventList
						.elementAt(DEFAULT_INDEX);
				TestLog
						.debug("[EnhancedServiceList] [waitBeforeChannelTune] Event being checked for boundary condition"
								+ currentEvent.getEventName());
				int returnValue = recordHelper
						.checkForBoundaryCondition(currentEvent);
				availableDigtialTVServices = (EPGServiceList) getDigitalTvServiceList();
				if (returnValue != 0) {
					TestLog
							.debug("[EnhancedServiceList] [getChannelToBeTuned] Boundary condition reached");
					timeToWait = 40000;
				}
			}

		} catch (NoSuchElementException e) {
			TestLog.info("Err: NoSuchElementException" + e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.info("Err: InvalidServiceException" + e.getMessage()
					+ e.getMessageId());
		} catch (InvalidEventFilterException e) {
			TestLog.info("Err: InvalidEventFilterException" + e.getMessage()
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
		}
		return timeToWait;
	}
}
