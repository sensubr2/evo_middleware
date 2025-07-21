/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  SkippedChannel
 *  File Name               :  SkipServiceHelper.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

public class SkipServiceHelper {

	private EPGServiceListFilter epgServiceListFilter;
	private static int DEFAULT_NETWORK_TYPE = EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK;
	private static int DEFAULT_LIST_TYPE = EPGServiceListFilter.LIST_TYPE_AUTO;
	private ServiceListFactory serviceListFactory = ServiceListFactory
	.getInstance();
	private PersistentStoreManager persistentStoreManager = PersistentStoreManager
	.getInstance();
	
	/*
	 * 
	 * Returns the EPG service filter with the said parameters
	 * 
	 * @param networkType
	 *            Network type to be set for the filter
	 * @param listType
	 * @param dvbServiceTypeMask
	 * @return Filter with the said arguments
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

	/*
	 * Create favorite service list for USER_ID_1
	 * 
	 * @return list of favorite services
	 * @throws InvalidParameterException
	 * @throws ObjectNotCreatedException
	 */
	public EPGServiceList getFavoriteServiceList()
	throws InvalidParameterException, ObjectNotCreatedException {
		EnhancedServiceFilter epgFavoriteServiceListFilter = getEpgServiceListFilter(
				DEFAULT_NETWORK_TYPE, DEFAULT_LIST_TYPE,
				EPGServiceListFilter.SVC_TYPE_ALL_MASK);
		epgFavoriteServiceListFilter
			.setUserListSource(EnhancedServiceFilter.FAVOURITE);
		epgFavoriteServiceListFilter
			.setUserID(DVBService.USER_ID_1);
		CompositeServiceFilter componentServiceFilter = CompositeServiceFilter
			.getCompositeServiceFilter();
		componentServiceFilter.add(epgFavoriteServiceListFilter);
		EPGServiceList epgFavoriteServiceList = serviceListFactory
			.getEPGServiceList(componentServiceFilter);
		return epgFavoriteServiceList;
	}
	
	/*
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
		 *list needs to be destroyed after adding service
		 */
		listToBeAdded.destroy();
	}
	
	/*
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
}
