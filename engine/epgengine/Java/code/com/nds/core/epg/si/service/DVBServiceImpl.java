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
 *  File Name           :  DVBServiceImpl.java                 					*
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
 *  $Revision:   1.12  $$Author:   latishg  $$Date:   May 11 2007 14:31:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si.service;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.appbase.DVBStringImpl;
import com.nds.core.epg.si.event.DVBEventListImpl;
//[FEATURE_CHANNEL_SEGMENTATION_START]//
import com.nds.core.epg.si.service.SwitchedServiceInfoImpl;
//[FEATURE_CHANNEL_SEGMENTATION_END]//
import com.nds.core.epg.system.transportstream.NetworkConfigImpl;
import com.nds.core.epg.system.transportstream.TransportStreamManagerImpl;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.Descriptortag;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.MosaicServiceInfo;
import com.nds.epg.si.service.RestartServiceInfo;
//[FEATURE_CHANNEL_SEGMENTATION_START]//
import com.nds.epg.si.service.SwitchedServiceInfo;
//[FEATURE_CHANNEL_SEGMENTATION_END]//
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.TransportStreamManager;
/**
 * <p>
 * <code>DVBServiceImpl</code> is an implementation of DVB Service.
 * </p>
 *
 * <p>
 * <code>DVBServiceImpl</code> interface provides the DVB Service methods for
 * the DVB Compliant broadcasting service.
 * </p>
 */
public class DVBServiceImpl implements DVBService {

	/**
	 * DVB service locator.
	 */
	private DVBServiceLocatorImpl svcLoc;

	/**
	 * DVB service category.
	 */
	private DVBServiceCategoryImpl svcCategory;

	/**
	 * DVB service type.
	 */
	private int svcType;

	/**
	 * DVB service channel number.
	 */
	private int svcChannelNum;

	/**
	 * DVB service Rating.
	 */
	private int svcRating;

	/**
	 * DVB service Content value.
	 */
	private int svcContent;

	/**
	 * DVB service hidden flag.
	 */
	private int svcHiddenFlag;

	/**
	 * DVB service present/following flag associated.
	 */
	private int eitPFFlag;

	/**
	 * DVB service SC flag associated.
	 */
	private int eitSchFlag;

	/**
	 * DVB service ca mode.
	 */
	private int freeCaMode;

	private int userInfo;

	private int actualChannelNumber;

    private int isServiceAvailable;

	private int deliveryTypeMask;

	private int deliveryType;

	private int deliverySubType;

	private int deliverySubTypeMode = DELIVERY_SUBTYPE_ABR_MODE_INVALID;

	private boolean serviceEnabled;

	private static final boolean featureEnabled = true;

	private static final int USER_INFO_BLOCKED_MASK = 0x01;

	private static final int USER_INFO_IS_FAVOURITE_MASK = 0x7E;

	private static final int USER_INFO_IS_SKIPPED_MASK = 0x7E000;

	private static final int USER_INFO_SKIPPED_MASK = 0xC;

	/**
	 * Defualt constructor to avoid the the illegal DVB service Creation.
	 *
	 */
	public DVBServiceImpl() {
		this.svcLoc = new DVBServiceLocatorImpl();
		this.svcCategory = new DVBServiceCategoryImpl();
	}

	/**
	 * Create the DVB Service using the service locator
	 *
	 * @param loc
	 *            is the Service locator represents the DVB service.
	 * @throws InvalidLocatorException
	 * @throws ServiceNotFoundException
	 */
	public DVBServiceImpl(final ServiceLocator loc) throws InvalidLocatorException,
			ServiceNotFoundException {

		// construct the data structure
		this.svcLoc = new DVBServiceLocatorImpl(loc);
		this.svcCategory = new DVBServiceCategoryImpl();

		// native call will initializes the data members.
		final int ret = natIntializeDVBService(this);
		if (ret != JNI.OK) {
			throw new ServiceNotFoundException(0, "Invalid service");
		}
	}

	public DVBServiceImpl(final int channelNumber, final int sourceType,
			final boolean findNearestService) throws ServiceNotFoundException {
		int ret = JNI.OK;

		this.svcLoc = new DVBServiceLocatorImpl();
		this.svcCategory = new DVBServiceCategoryImpl();
		this.svcChannelNum = channelNumber;

		ret = natIntializeDVBServiceEx(this, sourceType, findNearestService);

		if (ret == JNI.ERROR) {
			throw new ServiceNotFoundException(0, "Invalid channel Number");
		}
	}

	public DVBServiceImpl(ServiceLocator serviceLocator, int serviceAvailable)
			throws InvalidLocatorException {
		this.svcLoc = new DVBServiceLocatorImpl(serviceLocator);
		this.isServiceAvailable = serviceAvailable;
	}

	/**
	 * @see DVBService for more information.
	 */
	public int getServiceType() {
		return this.svcType;
	}

	/**
	 * @see DVBService for more information.
	 */
	public ServiceLocator getServiceLocator() {
		DVBServiceLocatorImpl svc = null;
		try {
			svc = new DVBServiceLocatorImpl(this.svcLoc);
		} catch (InvalidLocatorException e) {
		}
		return svc;
	}

	/**
	 * @see DVBService for more information.
	 */
	public ServiceCategory getServiceCategory() {
		return new DVBServiceCategoryImpl(this.svcCategory);
	}

	/**
	 * @see DVBService for more information.
	 */
	public int getServiceRating() {
		return this.svcRating;
	}

	/**
	 * @see DVBService for more information.
	 */
	public int getServiceContent() {
		return this.svcContent;
	}

	/**
	 * @see DVBService for more information.
	 */
	public String getServiceName() {
		return natGetDVBServiceName(this.svcLoc);
	}

	public DVBString getName() throws InvalidServiceException {
		final DVBStringImpl name = new DVBStringImpl();
		natPopulateDVBEServiceName(this.svcLoc, name);
		return name;
	}

	/**
	 * @see DVBService for more information.
	 */
	public String getServiceProviderName() {
		return natGetDVBServiceProviderName(this.svcLoc);
	}

	/**
	 * @see DVBService for more information.
	 */
	public String getServiceDescription() {
		return natGetDVBServiceDescription(this.svcLoc);
	}

	/**
	 * @see DVBService for more information.
	 */
	public String getThumbnailURL(final int imageMask) {
//[FEATURE_CHANNEL_LOGO_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if ((imageMask == DVBService.IMAGE_MASK_001)
					|| (imageMask == DVBService.IMAGE_MASK_002)
					|| (imageMask == DVBService.IMAGE_MASK_003)
					|| (imageMask == DVBService.IMAGE_MASK_ALL)) {
				return natGetDVBServiceLogoURL(this.svcLoc, imageMask);
			} else {
				throw new IllegalArgumentException();
			}
		} else
//[FEATURE_CHANNEL_LOGO_END]//
		{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_CHANNEL_LOGO);
		}
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isBlockedService() {
		boolean isBlocked = false;
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((this.userInfo & USER_INFO_BLOCKED_MASK) == USER_INFO_BLOCKED_MASK) {
				isBlocked = true;
			}
		}else
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			final int ret = natGetDVBServiceBlockedState(this.svcChannelNum);
			if (ret == JNI.TRUE) {
				isBlocked = true;
			}
		}
		return isBlocked;
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isServiceBlockedByServiceCategory() {
			boolean isBlocked = false;
			final int ret = natIsServiceBlockedByServiceCategory(this.svcLoc);
			if (ret == JNI.TRUE) {
				isBlocked = true;
			}
			return isBlocked;
		}

	public boolean isFavouriteService() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			boolean isFavourite = false;
			if ((this.userInfo & USER_INFO_IS_FAVOURITE_MASK) != 0) {
				isFavourite = true;
			}
			return isFavourite;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	public int getFavouriteUsersInfo() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return ((this.userInfo & USER_INFO_IS_FAVOURITE_MASK) >> 1);
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	public void addToFavourite(final int userID) throws PersistentStoreException,
			InvalidParameterException {
		int ret = JNI.ERROR;
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((userID == DVBService.USER_ID_1)
					|| (userID == DVBService.USER_ID_2)
					|| (userID == DVBService.USER_ID_3)
					|| (userID == DVBService.USER_ID_4)
					|| (userID == DVBService.USER_ID_5)
					|| (userID == DVBService.USER_ALL)) {
				ret = natAddServiceToFavourite(this.svcLoc, userID);
				if (ret != JNI.OK) {
					throw new PersistentStoreException(
							PersistentStoreException.NVRAM_SET_FAILED);
				}
			} else {
				throw new InvalidParameterException(0,
						"Invalid User ID type mask");
			}
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to get skipped service user information. If service
	 * belongs to skipped services then Application can query for User
	 * info for which this service set as skipped service via different
     * masks.
	 *
	 * @return int -Each Bit of this will indicate about the users.
	 *
	 * Bit 0 to be set for User id = 0
	 * Bit 1 to be set for User id = 1
	 * Bit 2 to be set for User id = 2
	 * Bit 3 to be set for User id = 3
	 * Bit 4 to be set for User id = 4
	 * Bit 5 to be set for User id = ALL
	 */

	public int getSkippedServiceUsersInfo() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			/*
			 * 13 to 18 bits are stored skipped service information
			 * since, right shift the userInfo into 13bits.
			 */
			return (this.userInfo & USER_INFO_IS_SKIPPED_MASK) >> USER_INFO_SKIPPED_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	public boolean isStoredInOtherNetworkServices() {
		int ret = JNI.ERROR;
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			ret = natIsStoredOtherNetworkService(svcLoc);
			return (ret == JNI.OK) ? true : false;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isHiddenService() {
		return (this.svcHiddenFlag != 0);
	}

	/**
	 * @see DVBService for more information.
	 */
	public EventList getServiceEventList(final EventFilter filter)
			throws InvalidServiceException, InvalidEventFilterException {
		DVBEventListImpl evtList = null;
		try {
			evtList = new DVBEventListImpl(this, filter);
		} catch (InvalidLocatorException e) {
			throw new InvalidServiceException(0, "Invalid service");
		}
		return evtList;
	}

	/**
	 * @see DVBService for more information.
	 */
	public int getServiceChannelNumber() {
		return this.svcChannelNum;
	}

	public int getActualChannelNumber() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.actualChannelNumber;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isEitPFInformationAvaliable() {
		boolean isAvailable = false;
		if (this.eitPFFlag != 0) {
			isAvailable = true;
		}
		return isAvailable;
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isEitSchInformationAvaliable() {
		boolean isAvailable = false;
		if (this.eitSchFlag != 0) {
			isAvailable = true;
		}
		return isAvailable;
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isFreeCaMode() {
		boolean isAvailable = true;
		if (this.freeCaMode != 0) {
			isAvailable = false;
		}
		return isAvailable;
	}

	/**
	 * @see DVBService for more information.
	 */
	public boolean isBroadcasterNetworkService() {
		int ret = JNI.ERROR;
		ret = natIsBroadcasterNetworkService(svcLoc.getOriginalNetworkId());
		return (ret == JNI.OK) ? true : false;
	}

	/**
	 * @throws InvalidServiceException
	 * @see DVBService for more information.
	 */
	public MosaicServiceInfo getMosaicServiceInfo()
			throws InvalidServiceException {
//[FEATURE_MOSAIC_START]//
	if(featureEnabled)
	{
		if (getServiceType() != DVBService.SVC_TYPE_MOSAIC)
			throw new InvalidServiceException(0, "Invalid Service");
		try {
			return new MosaicServiceInfoImpl(svcLoc);
		} catch (InvalidLocatorException e) {
			throw new InvalidServiceException(0, "Invalid Service");
		}
	}else
//[FEATURE_MOSAIC_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_MOSAIC);
		}
	}

	public NetworkConfig getNetworkConfig() {
		// TODO_ : get the delivery descriptor from the native as per the
		// current
		// implementation we can assume its only satelite
		int retValue = JNI.ERROR;

		final NetworkConfigImpl netConfig = new NetworkConfigImpl(
				((TransportStreamManagerImpl) TransportStreamManager
						.getInstance()).constructEmptyTransportStream());

		retValue = natGetNetworkConfig(this.svcLoc, netConfig);
		if (retValue < JNI.OK) {
			// throw a exception.
		}
		return netConfig;
	}

	/**
	 * Private method which returns boolean value on checking whether
	 * the parameters sent are valid.
	 *
	 * @param descriptorTag
	 * @param numBytes
	 * @return isInValid
	 */
	private boolean isParamaterValid(final int descriptorTag, final int numBytes){
		boolean isValid = false;
		if((numBytes <= 0) || (numBytes > DVBService.MAX_NUM_EPG_INFO_BYTES_FOR_EXT_SVC_DESC)){
			return isValid;
		}
		else{
			switch(descriptorTag){
			case Descriptortag.CA_ASSOCIATION_DESCRIPTOR:
			case Descriptortag.DT_EPG_INFORMATION:
			case Descriptortag.RECORD_REPLAY_DESCRIPTOR:
				if(numBytes > DVBService.MAX_NUM_EPG_INFO_BYTES){
					isValid = false;
				}
				else{
					isValid = true;
				}
				break;
			case Descriptortag.EXTENDED_SERVICE_DESCRIPTOR:
			case Descriptortag.URL_SERVICE_DESCRIPTOR:
				isValid = true;
				break;
			default :
				break;
			}
		}
		return isValid;
	}
	/**
	 * Get the EPG Info bytes. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the number of bytes
	 * actually fetched.
	 *
	 * @param numBytes
	 *		  descriptorTag
	 *
	 * @return epg-info byte array.
	 * @throws InvalidParameterException
	 */

	public byte[] getEPGPrivateInfoBits(final int descriptorTag, final int numBytes)
		throws InvalidParameterException{

		if (!isParamaterValid(descriptorTag,numBytes)){
			throw new InvalidParameterException(0);
		}
			return natGetPrivateEPGInfoBits(this.svcLoc, descriptorTag, numBytes);

		}

	public short[] getEPGInfoBits(final int descriptorTag, final int numBytes)
	throws IllegalArgumentException{
		if ((numBytes < 0) ||
		    ((numBytes > MAX_NUM_EPG_INFO_BYTES) && !(descriptorTag == Descriptortag.EXTENDED_SERVICE_DESCRIPTOR || descriptorTag == Descriptortag.EXTENDED_SERVICE_DESCRIPTOR_2)) ||
		    ((descriptorTag == Descriptortag.EXTENDED_SERVICE_DESCRIPTOR) &&
		     (numBytes > DVBService.MAX_NUM_EPG_INFO_BYTES_FOR_EXT_SVC_DESC))){
		throw new IllegalArgumentException();
	}
		return natGetEPGPrivateInfo(this.svcLoc, descriptorTag, numBytes);

	}

    public boolean isServiceEnabled()
    {
    //[FEATURE_EPG_COLOURING_START]//
        if(featureEnabled)
        {
            return this.serviceEnabled;
        }
        else
    //[FEATURE_EPG_COLOURING_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EPG_COLOURING);
        }
    }

	public int getServiceDeliverySubtype()
	{
		return this.deliverySubType;
	}

	public int getDeliverySubTypeMode()
	{
		return this.deliverySubTypeMode;
	}
	
    public boolean isServiceAvailable()
    {
        return (this.isServiceAvailable == 0) ? false : true;
    }

	public int getAvailableDeliveryTypeMask() {
		return this.deliveryTypeMask;
	}

	public int getAssociatedDeliveryType() {
		//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
	        if(featureEnabled)
	        {
	        	return natGetAssociatedDeliveryType(this.svcLoc);
	        }
	        else
		//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
	        {
	        	return this.deliveryType;
	        }
	}

	public RestartServiceInfo getRestartInfo() {
		final RestartServiceInfoImpl restartServiceInfo = new RestartServiceInfoImpl();
		natGetRestartServiceInfo(this.svcLoc, restartServiceInfo);

		return restartServiceInfo;
	}

	public boolean isCatchupAvailable() {

		return natIsCatchupAvailable(this.svcLoc);
	}

	public int getServiceCAStatus() {
		return natGetServiceCAStatus(this.svcLoc);
	}

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	/**
	 * @see DVBService for more information.
	 */
	public SwitchedServiceInfo getSwitchedServiceInfo() {
		SwitchedServiceInfoImpl switchedServiceInfo = new SwitchedServiceInfoImpl();
		final int ret = natGetSwitchedServiceInfo(this.svcLoc, switchedServiceInfo);
		if (ret == JNI.ERROR) {
			switchedServiceInfo = null;
		}
		return switchedServiceInfo;
	}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

	public boolean isTimeshiftAvailable() {
		return natIsTimeshiftAvailable(this.svcLoc);
	}

	/*
	 * Method to get the user information details for this service.
	 *
	 * @return int- which has user information details.
	 */
	public int getUserInfo() {
		return this.userInfo;
	}

	/*
	 * Method returns the alternate service instance if available in another
	 * delivery mechanism else returns null object.
	 */
	public Service getAlternateInstance() {

		final DVBServiceLocatorImpl altSvcLoc = new DVBServiceLocatorImpl();
		DVBServiceImpl dvbService = null;

		if (JNI.OK == natGetAlternateServiceRef(this.svcLoc, this.deliveryType,
				altSvcLoc)) {
			try {
				dvbService = new DVBServiceImpl(altSvcLoc);
			} catch (InvalidLocatorException e) {
				dvbService = null;
			} catch (ServiceNotFoundException e) {
				dvbService = null;
			}
		}
		return dvbService;
	}

	/*
	 * Overridden equals method to find if two DVBService objects represent the
	 * same Service.
	 * 
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	public boolean equals(final Object obj) {
		boolean isEqual = false;
		if ((obj == null) || !(obj instanceof DVBServiceImpl)) {
			return isEqual;
		}
		final DVBServiceLocatorImpl servLoc = ((DVBServiceImpl) obj).svcLoc;

		if ((servLoc.getType() == this.svcLoc.getType())
				&& (servLoc.getOrigin() == this.svcLoc.getOrigin())
				&& (servLoc.getServiceId() == this.svcLoc.getServiceId())
				&& (servLoc.getTransportStreamId() == this.svcLoc
						.getTransportStreamId())
				&& (servLoc.getOriginalNetworkId() == this.svcLoc
						.getOriginalNetworkId())) {
			isEqual = true;
		}
		return isEqual;
	}

	public int hashCode() {
		int hash = 7;
		int prime = 31;

		hash = prime * hash + (this.svcLoc.getType() >>> prime);
		hash = prime * hash + (hash ^ this.svcLoc.getOrigin() >>> prime);
		hash = prime * hash + (hash ^ this.svcLoc.getServiceId() >>> prime);
		hash = prime * hash
				+ (hash ^ this.svcLoc.getTransportStreamId() >>> prime);
		hash = prime * hash
				+ (hash ^ this.svcLoc.getOriginalNetworkId() >>> prime);

		return hash;
	}

	/**
	 * Intilaize the DVB Service object from the native.
	 *
	 * @param thisObject
	 *            represents the object of current DVBservice class.
	 * @return the operation status code.
	 */
	private static native int natIntializeDVBService(DVBServiceImpl thisObject);

	/**
	 * Intilaize the DVB Service object from the native by using channel number.
	 *
	 * @param thisObject
	 *            represents the object of current DVBservice class.
	 * @param findNearestService
	 * @return the operation status code.
	 */
	private static native int natIntializeDVBServiceEx(DVBServiceImpl thisObject, int sourceType, boolean findNearestService);

	/**
	 * Get the name of the service from native layer.
	 *
	 * @param locator
	 *            represents the service locator.
	 * @return the byte array of name in the DVB language format.
	 */
	private static native String natGetDVBServiceName(
			DVBServiceLocatorImpl locator);

	/**
	 * Get the name of the DVB string object as service name from native layer.
	 *
	 * @param locator
	 *              represents the service locator.
	 *         name
	 *              DVBString object.
	 *
	 * @return the status of native API.
	 */
	private static native int natPopulateDVBEServiceName(
			DVBServiceLocatorImpl locator, DVBStringImpl name);

	/**
	 * Get the description of the service from native layer.
	 *
	 * @param locator
	 *            represents the service locator.
	 * @return the byte array of description in the DVB language format.
	 */
	private static native String natGetDVBServiceDescription(
			DVBServiceLocatorImpl locator);

	/**
	 * Get the provider of the service from native layer.
	 *
	 * @param locator
	 *            represents the service locator.
	 * @return the byte array of provider in the DVB language format.
	 */
	private static native String natGetDVBServiceProviderName(
			DVBServiceLocatorImpl locator);

	/**
	 *
	 * @param channelNumber
	 * @return
	 */
	private static native int natGetDVBServiceBlockedState(int channelNumber);

//[FEATURE_CHANNEL_LOGO_START]//
	private static native String natGetDVBServiceLogoURL(
			DVBServiceLocatorImpl locator,int imageMask);
//[FEATURE_CHANNEL_LOGO_END]//

	/**
	 *
	 * @param locator
	 * @param nwConfig
	 * @return
	 */
	private static native int natGetNetworkConfig(
			DVBServiceLocatorImpl locator, NetworkConfigImpl nwConfig);

	/**
	 * Get the EPG Info bytes. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the number of bytes
	 * actually fetched.
	 *
	 * @param numBytes
	 *		  descriptorTag
	 *
	 * @return epg-info byte array.
	 * @throws InvalidParameterException
	 */

	private static native byte[] natGetPrivateEPGInfoBits(
			DVBServiceLocatorImpl locator, int descriptorTag, int numBytes);
	
	private static native short[] natGetEPGPrivateInfo(
			DVBServiceLocatorImpl locator, int descriptorTag, int numBytes);

	private static native void natGetRestartServiceInfo(DVBServiceLocatorImpl locator,
			RestartServiceInfoImpl restartServiceInfo);

//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
	private static native int natAddServiceToFavourite(
			DVBServiceLocatorImpl svcLoc, int userIDMask);

	private static native int natIsStoredOtherNetworkService(
			DVBServiceLocatorImpl serviceLocatorImpl);
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
	private static native int natIsBroadcasterNetworkService(
			int network_id);

    private static native boolean natIsCatchupAvailable(DVBServiceLocatorImpl locator);

	private static native int natGetServiceCAStatus(DVBServiceLocatorImpl locator);

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	private static native int natGetSwitchedServiceInfo(
			DVBServiceLocatorImpl locator,
			SwitchedServiceInfoImpl switchedServiceInfoImpl);
//[FEATURE_CHANNEL_SEGMENTATION_END]//

    private static native boolean natIsTimeshiftAvailable(DVBServiceLocatorImpl locator);

	private static native int natGetAlternateServiceRef(
			DVBServiceLocatorImpl svcLoc, int deliveryType,
			DVBServiceLocatorImpl altSvcLoc);
	//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
	private static native int natGetAssociatedDeliveryType(DVBServiceLocatorImpl locator);
	//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//

	private static native int natIsServiceBlockedByServiceCategory(DVBServiceLocatorImpl locator);
}
