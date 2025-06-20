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
 *  Task/Module Name    :  com.nds.epg.servicequery								*
 *  File Name           :  EnhancedServiceFilter.java             				*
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
 *  $Revision:   1.4  $$Author:   surendras  $$Date:   14 Jun 2007 13:22:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.servicequery;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.service.DVBServiceCategoryImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceFilter;

/**
 * <p>
 * <code>EnhancedServiceFilter</code> is the Filter interface for query the
 * Services from System database.
 * </p>
 *
 * <p>
 * EnhancedServiceFilter provides the various types of service filtering
 * functionality for the System Database.
 * </p>
 */
public abstract class EnhancedServiceFilter implements ServiceFilter {

    protected String[]windowServiceFilterString = null;

	protected int[] windowServiceFilterNetworkId;

	protected DVBServiceCategoryImpl windowServiceCategory = null;

	protected ServiceExclusionFilterCriteria serviceExclusionFilter = null;

	protected long windowDvbServiceTypeMask = DVBServiceFilter.SVC_TYPE_ALL_MASK;

	protected int windowStartChannelNumber = DVBServiceFilter.SVC_DEFAULT_START_CHANNEL_NUMBER;

	protected int windowEndChannelNumber = DVBServiceFilter.SVC_DEFAULT_END_CHANNEL_NUMBER;

	protected int windowNumberOfService = DVBServiceFilter.SVC_DEFAULT_MAX_SERVICE;

	protected int windowServiceGroupSortId = DVBServiceFilter.SVC_GROUP_SORT_NONE_ID;

	protected int windowNetworkTypeFilterMask = DVBServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK;

	protected int windowFavouriteUserIDMask = 0;

	protected int windowOtherNetworkServiceSourceMask = 0;

	protected int windowServiceFilterMaskId = DVBServiceFilter.SVC_FILTER_NONE_MASK;

	protected int windowServiceFilterEITbit = 0;

	protected int windowSortType = 0;

	protected int windowServiceEPGInfoBits = 0;

	protected int windowServiceFilterNetworkIdIncludeFlag = 0;

    protected int windowServiceFilterStringCriteria = EnhancedServiceFilter.STRING_START_WITH;

	protected int windowAccessCriteriaType = 0;

	protected int windowUserListSource = 0;

	protected int windowDvbCATypeMask = DVBServiceFilter.SVC_CA_TYPE_ALL_MASK;

	protected int windowDeliveryType = 0;

	protected int serviceCriteriaFlags = 0;

	protected int serviceSubscriptionFlags = 0;

	protected int userCriteriaFlags = 0;

	private static final boolean featureEnabled = true;

	/**
	 * Service Type mask unknown.
	 */
	public static final int SVC_TYPE_UNKNOWN_MASK = 0x00000000;

	/**
	 * Service type mask for digital tv service.
	 */
	public static final int SVC_TYPE_DIGITAL_TV_MASK = 0x00000001;

	/**
	 * Service type mask for digital radio service.
	 */
	public static final int SVC_TYPE_DIGITAL_RADIO_MASK = 0x00000002;

	/**
	 * Service type mask for tele text.
	 */
	public static final int SVC_TYPE_TELE_TEXT_MASK = 0x00000004;

	/**
	 * Service type mask for nvod reference service.
	 */
	public static final int SVC_TYPE_NVOD_REF_MASK = 0x00000008;

	/**
	 * Service type mask for nvod time shifted service.
	 */
	public static final int SVC_TYPE_NVOD_SHIFTED_MASK = 0x00000010;

	/**
	 * Service type mask for mosaic service.
	 */
	public static final int SVC_TYPE_MOSAIC_MASK = 0x00000020;

	/**
	 * Service type mask for PAL coded service.
	 */
	public static final int SVC_TYPE_PAL_CODED_MASK = 0x00000040;

	/**
	 * Service type mask for SECAM coded service.
	 */
	public static final int SVC_TYPE_SECAM_CODED_MASK = 0x00000080;

	/**
	 * Service type mask for D_D2_MAC service.
	 */
	public static final int SVC_TYPE_D_D2_MAC_MASK = 0x00000100;

	/**
	 * Service type mask for FM radio service.
	 */
	public static final int SVC_TYPE_FM_RADIO_MASK = 0x00000200;

	/**
	 * Service tyoe mask for NTSC coded service.
	 */
	public static final int SVC_TYPE_NTSC_CODED_MASK = 0x00000400;

	/**
	 * Service type mask for data broadcast service.
	 */
	public static final int SVC_TYPE_DATA_BROADCAST_MASK = 0x00000800;

	/**
	 * Service type mask for interactive URL service.
	 */
	public static final int SVC_TYPE_URL_MASK = 0x00001000;

	/**
	 * Service type mask for pure interactive service.
	 */
	public static final int SVC_TYPE_PURE_INTERACTIVE_MASK = 0x00002000;

	/*
	 * Service type mask for Recordable interactive.
	 */
	public static final int SVC_TYPE_RECORDABLE_INTERACTIVE_MASK = 0x00004000;

	/*
	 * Service type mask for SD digital TV.
	 */
	public static final int SVC_TYPE_AVC_SD_DIGITAL_TV_MASK = 0x00008000;

	/*
	 * Service type mask for AVC SD NVOD Shift.
	 */
	public static final int SVC_TYPE_AVC_SD_NVOD_SHIFT_MASK = 0x00010000;

	/*
	 * Service type mask for AVC SD NVOD REF.
	 */
	public static final int SVC_TYPE_AVC_SD_NVOD_REF_MASK = 0x00020000;

	/*
	 * Service type mask for AVC HD Digital TV.
	 */
	public static final int SVC_TYPE_AVC_HD_DIGITAL_TV_MASK = 0x00040000;

	/*
	 * Service type mask for AVC HD NVOD Shift.
	 */
	public static final int SVC_TYPE_AVC_HD_NVOD_SHIFT_MASK = 0x00080000;

	/*
	 * Service type mask for AVC HD NVOD Ref.
	 */
	public static final int SVC_TYPE_AVC_HD_NVOD_REF_MASK = 0x00100000;

	/*
	 * Service type mask for Multi feed services.
	 */
	public static final int SVC_TYPE_MULTIFEED_MASK = 0x00200000;

	/*
	 * Service type mask for Smart content delivery services.
	 */
	public static final int SVC_TYPE_SMART_CONTENT_DELIVERY_MASK = 0x00400000;

	/*
	 * Service type mask for MPEG2 HD Digital TV.
	 */
	public static final int SVC_TYPE_MPEG2_HD_DIGITAL_TV_MASk = 0x01000000;

	/**
	 * Service type mask for 3D AVC HD Frame Compatible Digital TV.
	 */
	public static final int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_DIGITAL_TV_MASK = 0x02000000;

	/**
	 * Service type mask for 3D AVC HD Frame Compatible NVOD Time-Shifted.
	 */
	public static final int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_NVOD_TIME_SHIFT_MASK = 0x04000000;

	/**
	 * Service type mask for 3D AVC HD Frame Compatible NVOD Reference.
	 */
	public static final int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_NVOD_REFERENCE_MASK  = 0x08000000;

	/**
	 * Service type mask for user defined service types 0xFA
	 * {@link DVBService#SVC_TYPE_PRIVATE_02}.
	 */
	public static final int SVC_TYPE_PRIVATE_02_MASK  = 0x10000000;

	/*
	 * Service type mask for mask all the service.
	 */

	public static final int SVC_TYPE_AVC_HEVC_DIGITAL_TV_MASK = 0x20000000;

	/*
	 * Service type mask for Broadcaster download services.
	 */
	public static final int SVC_TYPE_BROADCASTER_DOWNLOAD_MASK = 0x80000000;
	/*
	 * Service type mask for mask all the service.
	 */
	public static final int SVC_TYPE_ALL_MASK = 0xffffffff;

	/**
	 * Service Filtering based on group sort
	 */
	public static final int SVC_GROUP_SORT_NONE_ID = 0x0000;

	/**
	 * No service filtering mask applied
	 */
	public static final int SVC_FILTER_NONE_MASK = 0x0000;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * Service type
	 */
	public static final int SVC_FILTER_SERVICE_TYPE_MASK = 0x0001;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * start channel
	 */
	public static final int SVC_FILTER_START_CHANNEL_MASK = 0x0002;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * End Channel
	 */
	public static final int SVC_FILTER_END_CHANNEL_MASK = 0x0004;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * channel count
	 */
	public static final int SVC_FILTER_CHANNEL_COUNT_MASK = 0x0008;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * group ID
	 */
	public static final int SVC_FILTER_GROUP_SORT_ID_MASK = 0x0010;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * Network Type
	 */
	public static final int SVC_FILTER_NETWORK_TYPE_MASK = 0x0020;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * Service category
	 */
	public static final int SVC_FILTER_SERVICE_CATEGORY_MASK = 0x0040;

	/**
	 * Service Filtering Mask for getting first radio service with other
	 * services requested services requested
	 */

	public static final int SVC_FILTER_RADIO_GROUP_MASK = 0x0080;

	/**
	 * Service Filtering Mask for getting favourite service with other services
	 * requested
	 */
	public static final int SVC_FILTER_FAVOURITE_GROUP_MASK = 0x0100;

	/**
	 * Mask for filtering by blocked status of a service.
	 */
	protected static final int SVC_FILTER_BLOCK_SERVICE_MASK = 0x0200;

	/**
	 * Mask for filtering by Source of Other Network service.
	 */
	protected static final int SVC_FILTER_OTHER_NETWORK_SOURCE_MASK = 0x0400;

	/**
	 * Mask for filtering by Source of Other Network service.
	 */
	protected static final int SVC_FILTER_LIST_TYPE_MASK = 0x0800;

    /**
     * Mask for filtering by EIT information.
     */
    protected static final int SVC_FILTER_WITH_EIT_INFO_MASK = 0x1000;

	/**
	 * Service Filter Mask representing that the service filtering is based on Sort Type.
	 */
	protected static final int SVC_FILTER_SORTING_MASK = 0x2000;

	/**
	 * Mask for filtering by EPG Info bits.
	 */
	public static final int SVC_FILTER_EPG_INFO_BITS_MASK = 0x4000;

	/**
	 * Mask for filtering Auto Favourite services.
	 */
	protected static final int SVC_FILTER_AUTO_FAV_SERVICE_MASK = 0x8000;

    /**
	 * Mask for filtering by Network ID .
	 */
    protected static final int SVC_SERVICE_FILTER_NETWORK_ID_MASK = 0x10000;

    /**
	 * Mask for filtering by alphabet.
	 */
    protected static final int SVC_SERVICE_FILTER_ALPHABET_MASK  = 0x20000;

	/**
	 * Mask for filtering by Access Criteria.
	 */
	protected static final int SVC_SERVICE_FILTER_ACCESS_CRITERIA = 0x40000;

	/**
	 * Mask for filtering by User List Source (Favorite / Profile).
	 */
	protected static final int SVC_SERVICE_FILTER_USER_LIST_SOURCE = 0x80000;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * CA filtering type
	 */
	protected static final int SVC_FILTER_CA_TYPE_MASK = 0x100000;

	/**
	 * Constant to get services based on delivery type.
	 */
	protected static final int SVC_FILTER_DELIVERY_TYPE_MASK = 0x200000;

	/**
	 * Constant to define the filter criteria for service removal
	 */
	protected static final int SVC_FILTER_EXCLUSION_MASK = 0x400000;

	/**
	 * Constant to define the filter for service criteria
	 */
	protected static final int SVC_FILTER_SERVICE_CRITERIA_MASK = 0x800000;

	/**
	 * Constant to define the filter for service subscription criteria
	 */

	protected static final int SVC_FILTER_SERVICE_SUBSCRIPTION_STATUS_MASK = 0x1000000;

	/**
	 * Constant to define the filter for OWR recommendation channels
	 */
	protected static final int SVC_FILTER_OWR_RC_CRITERIA_MASK = 0x2000000;

	/**
	* Constant to define the filter for user criteria like Most viewed channels
	*/
	protected static final int SVC_FILTER_USER_CRITERIA_MASK = 0x8000000;

	/**
	 * CA type mask for free CA mode
	 */
	public static final int SVC_CA_TYPE_FTA_MASK = 0x00000001;

	/**
	 * CA type mask for Scrambled Services
	 */
	public static final int SVC_CA_TYPE_SCRAMBLED_MASK = 0x00000002;

	/**
	 * CA type mask for ALL Services
	 */
	public static final int SVC_CA_TYPE_ALL_MASK = 0x0000000f;

	/**
	 * Service Filter Mask representing that the service filtering is based on
	 * Max number of services
	 */
	public static final int SVC_DEFAULT_MAX_SERVICE = 10;

	/**
	 * Default start channel number to be used when the service filtering mask
	 * is SVC_FILTER_START_CHANNEL_MASK
	 */
	public static final int SVC_DEFAULT_START_CHANNEL_NUMBER = 0;

	/**
	 * Default start channel number to be used when the service filtering mask
	 * is SVC_FILTER_END_CHANNEL_MASK
	 */
	public static final int SVC_DEFAULT_END_CHANNEL_NUMBER = 1000;

    /**
     * Define to specify the EIT_SCH flag in SDT for service filtering based on EIT info.
     * @see #setServiceFilterWithEITInfo()
	 */
	public static final int EIT_INFO_SCH = 1;

	/**
	 * Define to specify the EIT_PF flag in SDT for service filtering based on EIT info.
	 * @see #setServiceFilterWithEITInfo()
	 */
	public static final int EIT_INFO_PF = 2;

    /**
    *
    * The value must start with the substring provided. that controls what kind of substring
    * search will be performed.This can be one of the following
    * STRING_START_WITH-Defines to specify the string start with
    *
    */
    public static final int STRING_START_WITH = 1;

	/**
	 * Search will find the service whose name contains with the substring provided.
	 * It is case insensitive match.
	 */
	public static final int STRING_CONTAINS = 3;

	/**
	 * Search will find the service whose name starts with the substring provided.
	 * It is case insensitive match.
	 */
	public static final int STRING_START_WITH_NO_CASE = 4;

	/**
	 * Network type to filter the services in home network.
	 */
	public static final int NETWORK_TYPE_BROADCASTER_NETWORK = 0x0001;

	/**
	 * Network type to filter the services in other network.
	 */
	public static final int NETWORK_TYPE_OTHER_NETWORK = 0x0002;

	/**
	 * constant need to set to get search EPG Service list.
	 */
	public static final int OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH = 1;

	/**
	 * constant need to set to get stored EPG Service list.
	 */
	public static final int OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED = 2;

	/**
	 * block type to filter the services.
	 */
	public static final int BLOCK = 1;

	/**
	 * favourite type to filter the services.
	 */
	public static final int FAVOURITE = 2;

	/**
	 * Profile Services type to filter the services.
	 */
	public static final int PROFILE_SERVICE = 3;

	/**
	 * Auto Favourite Services type to filter the services.
	 */
	public static final int AUTO_FAV = 4;

	/**
	 * Skipped Service type to filter the services.
	 */
	public static final int SKIPPED_SERVICE = 5;

	/**
	 * constant need to set to sort the PCN based Favourite List.
	 */
	public static final int SORT_BY_PCN = 1;

	/**
	 * Auto Fav type to filter the services.
	 */
	public static final int AUTO_FAVORITE = 1;

	/**
	 * Constant to get All Services which are enabled.
	 */
	public static final int ACCESS_CRITERIA_TYPE_SERVICE_ENABLE = 1;

	/**
	 * Constant to get All Services which are disable.
	 */
	public static final int ACCESS_CRITERIA_TYPE_SERVICE_DISABLE = 2;

	/**
	 * Constant to set the sourceMask as skipped service
	 */
	public static final int USER_ID_SOURCE_FAV_SERVICE_MASK = 0x000001;

	/**
	 * Constant to set the sourceMask as profile service
	 */
	public static final int USER_ID_SOURCE_PROFILE_SERVICE_MASK =0x000002;
	
	/**
	 * Constant to set the sourceMask as favorite service
	 */
	public static final int USER_ID_SOURCE_SKIPPED_SERVICE_MASK = 0x000004;
	
	/**
	 * Constant to indicate the service criteria for Catchup TV content
	 * available on service.
	 * 
	 * @see #setServiceCriteriaFlags(int)
	 */
	public static final int SERVICE_CRITERIA_FLAG_CATCHUP_AVAILABLE = 0x000001;

	/**
	 * Constant to indicate the service criteria for Restart TV Content
	 * available on service.
	 * 
	 * @see #setServiceCriteriaFlags(int)
	 */
	public static final int SERVICE_CRITERIA_FLAG_RESTART_AVAILABLE = 0x000002;
	
	/**
	 * Constant to indicate the service criteria for CDVR Capability
	 * available on service.
	 * 
	 * @see #setServiceCriteriaFlags(int)
	 */
	public static final int SERVICE_CRITERIA_FLAG_CDVR_AVAILABLE = 0x000003;

	/**
	 * Constant to indicate the service flag mask for No Authorization of content on
	 * service.
	 *
	 * @see #setServiceSubscriptionFlags(int)
	 */
	public static final int SERVICE_SUBSCRIPTION_FLAG_UNAUTHORIZED = 0x1;
	
	/**
	 * Constant to indicate the service flag mask for Authorization of content
	 * available on service.
	 *
	 * @see #setServiceSubscriptionFlags(int)
	 */
	public static final int SERVICE_SUBSCRIPTION_FLAG_AUTHORIZED = 0x2;

	/**
	 * Constant to indicate the service flag mask for Authorization of content not
	 * available on service.
	 *
	 * @see #setServiceSubscriptionFlags(int)
	 */
	public static final int SERVICE_SUBSCRIPTION_FLAG_NOT_AVAILALBLE = 0x4;

	/**
	 * Constant to indicate the user viewing criteria for the content
	 * available on service.
	 * 
	 * @see #setUserCriteriaFlags(int)
	 */
	public static final int USER_CRITERIA_FLAG_MOST_VIEWED = 0x000001;

	/**
	 * Get the current DVB Service Type mask for filter.
	 *
	 * @return the service type mask value.
	 */
	 
	public long getDVBServiceTypeMask() {
		return this.windowDvbServiceTypeMask;
	}

	/**
	 * Sets the DVB Service Type mask for filter.
	 *
	 * @param dvbServiceTypeMask
	 *            Service Filter Mask to set
	 * @throws InvalidParameterException
	 *             if the Service Filter Mask passed is invalid
	 */
	public void setDVBServiceTypeMask(final long dvbServiceTypeMask)
			throws InvalidParameterException {
		//[FEATURE_MOSAIC_START]//
		if (featureEnabled) {
			//DO Nothing
		} else
		//[FEATURE_MOSAIC_END]//
		{
			if (dvbServiceTypeMask == DVBServiceFilter.SVC_TYPE_MOSAIC_MASK)
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_MOSAIC);
		}
		this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_SERVICE_TYPE_MASK;
		this.windowDvbServiceTypeMask = dvbServiceTypeMask;
	}

	/**
	 * Sets the CA Type Mask for the filter
	 *
	 * @param caTypeMask
	 *            CAType mask to be set can be {@link #SVC_CA_TYPE_FTA_MASK} ,
	 *            {@link #SVC_CA_TYPE_SCRAMBLED_MASK},
	 *            {@link #SVC_CA_TYPE_ALL_MASK }
	 * @throws IllegalArgumentException
	 *             If the CA type mask passed is invalid
	 */
	public void setDVBServiceCATypeMask(final int caTypeMask)
			throws IllegalArgumentException {

		if ((caTypeMask != SVC_CA_TYPE_FTA_MASK)
			&& (caTypeMask != SVC_CA_TYPE_SCRAMBLED_MASK) && (caTypeMask != SVC_CA_TYPE_ALL_MASK)) {
			throw new IllegalArgumentException();
		}
		this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_CA_TYPE_MASK;
		this.windowDvbCATypeMask = caTypeMask;
	}

	/**
	 * Method to Get the current DVB Service CAType mask for filter.
	 *
	 * @return CAType Mask value
	 */
	public int getDVBServiceCATypeMask() {
		return this.windowDvbCATypeMask;
	}

	/**
	 * Method is used to get the service filter ServiceCategory in the search.
	 *
	 * @return service filter ServiceCategory in the search.
	 */
	public ServiceCategory getServiceFilterServiceCategory() {
		return this.windowServiceCategory;
	}

	/**
	 * Method is used to set the service filter ServiceCategory in the search.
	 *
	 * @param category
	 *            service filter ServiceCategory in the search.
	 * @throws InvalidParameterException
	 */
	public void setServiceFilterServiceCategory(final ServiceCategory category)
			throws InvalidParameterException {
		this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_SERVICE_CATEGORY_MASK;
		this.windowServiceCategory = (DVBServiceCategoryImpl) category;

	}

	/**
	 * Method returns the maximum channel can be reteriewed from this filter.
	 *
	 * @return the max service can be reteriewed.
	 */
	private int getServiceFilterMaxService() {
		return this.windowNumberOfService;
	}

	/**
	 * Method set the max service in the filter.
	 *
	 * @param maxService
	 *            sets max service reterieval count.
	 * @throws InvalidParameterException
	 */
	public void setServiceFilterMaxService(final int maxService)
			throws InvalidParameterException {
		this.windowNumberOfService = maxService;
	}

	/**
	 * Sets the Radio Grouping Mask.
	 *
	 * @param groupingEnabled
	 *            Enable the Radio Grouping
	 * @throws InvalidParameterException
	 *             if invalid parameter is passed
	 */

	public void setRadioGroupFilterMask(final boolean groupingEnabled)
			throws InvalidParameterException {
		if (groupingEnabled) {
			this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_RADIO_GROUP_MASK;
		} else {
			this.windowServiceFilterMaskId &= ~(DVBServiceFilter.SVC_FILTER_RADIO_GROUP_MASK);
		}
	}

	/**
	 * Method returns the service filter start channel number in the
	 * ServiceList.
	 *
	 * @return the start channel set in the service filter
	 */
	public int getServiceFilterStartChannelNumber() {
		return this.windowStartChannelNumber;
	}

	/**
	 * Method set the Service filter start channel number in the ServiceList.
	 *
	 * @param channelNumber
	 * @throws InvalidParameterException
	 */
	public void setServiceFilterStartChannelNumber(final int channelNumber)
			throws InvalidParameterException {
		this.windowStartChannelNumber = channelNumber;
		this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_START_CHANNEL_MASK;
	}

	/**
	 * Method returns the service filter end channel number in the ServiceList.
	 *
	 * @return the end channel number set in the service filter
	 */
	public int getServiceFilterEndChannelNumber() {
		return this.windowEndChannelNumber;
	}

	/**
	 * Method returns the service filter end channel number in the ServiceList.
	 *
	 * @param channelNumber
	 * @throws InvalidParameterException
	 */
	public void setServiceFilterEndChannelNumber(final int channelNumber)
			throws InvalidParameterException {
		this.windowEndChannelNumber = channelNumber;
		this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_END_CHANNEL_MASK;
	}

	/**
	 * Set method to specify the service filter based EPG info bits <br>
	 * Note : EPG Info bits information based on SDT and if SDT is not acquired
	 * than service will be added into the list
	 * 
	 * @param epgInfoBits
	 *            specifies EPG info bits value
	 */
	public void setEPGInfoBits(final byte epgInfoBits) {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			this.windowServiceEPGInfoBits = (int) epgInfoBits;
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_EPG_INFO_BITS_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method returns EPG info bits for the service filter.
	 * 
	 * @return the EPG info bits information
	 */
	public byte getEPGInfoBits() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return (byte) this.windowServiceEPGInfoBits;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	private void setServiceFilterGroupSort(final int groupSortId)
			throws InvalidParameterException {
		this.windowServiceGroupSortId = groupSortId;
	}

	private int getServiceFilterEndGroupSort() {
		return this.windowServiceGroupSortId;
	}

	/**
	 * Get the UserID for filter.
	 * 
	 * Note:Currently its only supported for favourite
	 * 
	 * @return the user id value.
	 */
	public int getUserID() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.windowFavouriteUserIDMask;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Sets the UserID for filter.
	 * 
	 * Note: OR operation on userID is not supported and currently its only
	 * supported for Favourite.
	 * 
	 * @param userID
	 *            user id to set. Takes the values of
	 *            com.nds.epg.si.service.DVBService.java
	 * @throws InvalidParameterException
	 *             if invalid parameter is passed.
	 */
	public void setUserID(final int userID) throws InvalidParameterException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (((userID == DVBService.USER_ID_1)
					|| (userID == DVBService.USER_ID_2)
					|| (userID == DVBService.USER_ID_3)
					|| (userID == DVBService.USER_ID_4)
					|| (userID == DVBService.USER_ID_5) || (userID == DVBService.USER_ALL))
					&& ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK) != EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK)
					&& ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK) != EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK)) {
				this.windowFavouriteUserIDMask = userID;
				this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_FAVOURITE_GROUP_MASK;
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
	 * Get the Block type for filter.
	 * 
	 * @return the block value.
	 */
	public int getBlock() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		int block = 0;
		if (featureEnabled) {
			if ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK) == EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK) {
				block = EnhancedServiceFilter.BLOCK;
			}
			return block;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Sets the Block for filter.
	 * 
	 * @param block
	 *            block value to set in filter.
	 * 
	 * @throws InvalidParameterException
	 *             if invalid parameter is passed.
	 */
	public void setBlock(final int block) throws InvalidParameterException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (block != EnhancedServiceFilter.BLOCK
					|| ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_FAVOURITE_GROUP_MASK) == EnhancedServiceFilter.SVC_FILTER_FAVOURITE_GROUP_MASK)
					|| ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK) == EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK)) {
				throw new InvalidParameterException(0,
						"Invalid block ServiceType Mask");
			}
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Get the Auto Favourite type for filter.
	 *
	 * @return the Auto Favourite value.
	 */
	public int getAutoFavourite() {
		int autoFav = 0;
		if ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK) == EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK) {
			autoFav = EnhancedServiceFilter.AUTO_FAVORITE;
		}
		return autoFav;
	}

	/**
	 * Sets the Auto Favourite type for filter.
	 * 
	 * @param autoFav
	 *            Auto Fav value to set in filter.
	 * 
	 * @throws IllegalArgumentException
	 *             if invalid parameter is passed.
	 */
	public void setAutoFavourite(final int autoFav) throws IllegalArgumentException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]// && //[FEATURE_AUTO_FAVOURITES_START]//
		if (featureEnabled) {
			if (autoFav != EnhancedServiceFilter.AUTO_FAVORITE
					|| ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK) == EnhancedServiceFilter.SVC_FILTER_BLOCK_SERVICE_MASK)
					|| ((this.windowServiceFilterMaskId & EnhancedServiceFilter.SVC_FILTER_FAVOURITE_GROUP_MASK) == EnhancedServiceFilter.SVC_FILTER_FAVOURITE_GROUP_MASK)) {
				throw new IllegalArgumentException(
						"Invalid Auto Favourite ServiceType Mask");
			}
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_AUTO_FAV_SERVICE_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]// && //[FEATURE_AUTO_FAVOURITES_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}


	/**
	 * Method to get the user list source type for filter.
	 * 
	 * @return the user list source value.
	 * 
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#FAVOURITE
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#BLOCK
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#PROFILE_SERVICE
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#AUTO_FAV
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#SKIPPED_SERVICE	
	 */
	public int getUserListSource() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.windowUserListSource;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}

	}

	/**
	 * Method to set the user list source type for filter.
	 * 
	 * @param userListSource
	 * 
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#FAVOURITE
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#BLOCK
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#PROFILE_SERVICE
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#AUTO_FAV
	 * @see com.nds.epg.servicequery.EnhancedServiceFilter#SKIPPED_SERVICE	
	 * 
	 * @exception IllegalArgumentException
	 *                if input parameter are wrong
	 */
	public void setUserListSource(final int source) throws IllegalArgumentException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((source < EnhancedServiceFilter.BLOCK)
					|| (source > EnhancedServiceFilter.SKIPPED_SERVICE)) {
				throw new IllegalArgumentException();
			}
			this.windowUserListSource = source;
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_SERVICE_FILTER_USER_LIST_SOURCE;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Get the current Network Type mask for filter.
	 *
	 * @return the network type mask value.
	 */
	public int getNetworkType() {
		return this.windowNetworkTypeFilterMask;
	}

	/**
	 * Sets the Network Type.
	 *
	 * @param networkType
	 *            Network Type to set. values are
	 *            DVBServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK for home
	 *            network and DVBServiceFilter.NETWORK_TYPE_OTHER_NETWORK for
	 *            other network.
	 *
	 * @throws InvalidParameterException
	 *             if the Network Type invalid
	 */
	public void setNetworkType(final int networkType)
			throws InvalidParameterException {
		if (networkType < EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK
				|| networkType > EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK) {
			throw new InvalidParameterException(0, "Invalid network Type");
		}
		this.windowNetworkTypeFilterMask = networkType;
		this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_NETWORK_TYPE_MASK;
	}

	/**
	 * Get Other Network Service List Source for filter.
	 * 
	 * @return Other Network Service List Source.
	 */
	public int getOtherNetworkServiceListSource() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.windowOtherNetworkServiceSourceMask;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Set Other Network Service List Source for filter.
	 * 
	 * @param sourceType
	 * 
	 * @throws InvalidParameterException
	 *             if the Source Type invalid
	 */
	public void setOtherNetworkServiceListSource(final int sourceType)
			throws InvalidParameterException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((sourceType < EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_SEARCH)
					|| (sourceType > EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED)) {
				throw new InvalidParameterException(0,
						"Invalid Other Network Service List Source");
			}
			this.windowOtherNetworkServiceSourceMask = sourceType;
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_OTHER_NETWORK_SOURCE_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Gets the EIT filter information for the filter.
	 * 
	 * @return EIT bit information, EIT_sch or EIT_pf.
	 * 
	 * @see #EIT_INFO_SCH
	 * @see #EIT_INFO_PF
	 */
	public int getServiceFilterWithEITInfo() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.windowServiceFilterEITbit;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Set method to specify the service filter based EIT info bits.
	 * 
	 * @param eitBit
	 *            to specify the EIT Bit value. The values of EIT bit are
	 *            EIT_sch or EIT_pf.
	 * 
	 * @throws InvalidParameterException
	 *             if eitBit is invalid
	 * 
	 * @see #EIT_INFO_SCH
	 * @see #EIT_INFO_PF
	 */
	public void setServiceFilterWithEITInfo(final int eitBit)
			throws InvalidParameterException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (eitBit <= 0 || eitBit > EIT_INFO_PF) {
				throw new InvalidParameterException(0, "Invalid eit bit");
			}
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_WITH_EIT_INFO_MASK;
			this.windowServiceFilterEITbit = eitBit;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method set the Sorted Service filter based on the Sorting Type in the
	 * ServiceList.
	 * 
	 * @param sortType
	 *            SORT_BY_PCN
	 * @throws InvalidParameterException
	 */
	public void setServiceFilterSortType(final int sortType)
			throws InvalidParameterException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			this.windowSortType = sortType;
			this.windowServiceFilterMaskId |= DVBServiceFilter.SVC_FILTER_SORTING_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method returns the service filter sort type.
	 * 
	 * @return sort type set for the service filter.
	 */
	public int getServiceFilterSortType() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return this.windowSortType;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method sets the NetworkId in the Service filter to retrieve service list
	 * based on networkID
	 * 
	 * @param nwId
	 *            Network Id
	 * 
	 * @returns void
	 * 
	 * @throws IllegalArgumentException
	 *             thrown if network Id is invalid
	 * 
	 **/
	public void setNetworkId(final int nwId) {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (nwId > 0) {
				windowServiceFilterNetworkId = new int[1];
				windowServiceFilterNetworkId[0] = nwId;
				windowServiceFilterNetworkIdIncludeFlag = 1;
				this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_SERVICE_FILTER_NETWORK_ID_MASK;
			} else {
				throw new IllegalArgumentException("Invalid NetworkId");
			}

		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * This method sets the networkIDs to the Service filter to retrieve service
	 * list. Application can specify one or more network IDs as an array.
	 * Services belonging to any of the network IDs will be included/excluded
	 * based on the second parameter passed. For projects which use only one
	 * home network ID the same can be retrieved using
	 * SystemManager.getBroadcasterNetworkId() or from
	 * ClientProfile.getBroadcasterNetworkId () For projects which use only
	 * multiple home network IDs the same can be retrieved from
	 * ClientProfile.getBroadcasterNetworkId which will be implemented in
	 * future.
	 * 
	 * 
	 * @param nwId
	 *            Array of Network IDs
	 * @param includeFlag
	 *            If set to TRUE will include only the services which are
	 *            belonging to any of the network IDs mentioned in nwId. If set
	 *            to FALSE will include only the services which are NOT
	 *            belonging to any of the network IDs mentioned in nwId
	 * @returns void
	 * 
	 * @throws IllegalArgumentException
	 *             thrown if network ID array is null or if individual network
	 *             IDs are invalid
	 * 
	 **/
	public void setOriginalNetworkId(final int nwId[], final boolean includeFlag)
			throws IllegalArgumentException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((null == nwId) || (0 == nwId.length)
					|| (nwId.length > natGetMaxNetworkIDs())) {
				throw new IllegalArgumentException();
			}

			windowServiceFilterNetworkId = new int[nwId.length];
			System.arraycopy(nwId, 0, windowServiceFilterNetworkId, 0,
					nwId.length);
			windowServiceFilterNetworkIdIncludeFlag = (int) (includeFlag ? 1
					: 0);
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_SERVICE_FILTER_NETWORK_ID_MASK;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method gets the Network IDs set in the Service filter by the application
	 * using setOriginalNetworkId API
	 * 
	 * @param void
	 * @returns Integer array Array of network IDs. Will return null if
	 *          setOriginalNetworkId was not called.
	 */
	public int[] getOriginalNetworkId() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return windowServiceFilterNetworkId;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method gets the network ID inclusion flag which was set in the Service
	 * filter by the application using setNetworkIDs API.
	 * 
	 * @param void
	 * @returns Boolean
	 * 
	 */
	public boolean getOriginalNetworkIDIncludeFlag() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return (windowServiceFilterNetworkIdIncludeFlag > 0);
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method sets the searchStr in the Service filter to retrieve service list
	 * based on strings.
	 * 
	 * @param searchStr
	 *            List of strings
	 * @param criteria
	 *            int value of criteria
	 * 
	 * @returns void
	 * 
	 * @throws IllegalArgumentException
	 *             thrown if searchStr is invalid
	 * 
	 */
	public void setSearchString(final String[] searchStr, final int criteria)
			throws IllegalArgumentException {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (searchStr != null
					&& ((criteria >= DVBServiceFilter.STRING_START_WITH)
					&&(criteria <= DVBServiceFilter.STRING_START_WITH_NO_CASE))) {

				windowServiceFilterString = new String[searchStr.length];
				for (int stringindex = 0; stringindex < searchStr.length; stringindex++) {
					windowServiceFilterString[stringindex] = new String(
							searchStr[stringindex]);
				}
				windowServiceFilterStringCriteria = criteria;
				this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_SERVICE_FILTER_ALPHABET_MASK;
			} else {
				throw new IllegalArgumentException(
						"Invalid search string parameter");
			}

		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method gets the NetworkId in the Service filter which is used to retrieve
	 * service list based on networkID
	 * 
	 * @param void
	 * @returns int
	 * 
	 */

	public int getNetworkId() {
		int nwId = 0;
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((null != windowServiceFilterNetworkId)
					&& (0 < windowServiceFilterNetworkId.length)) {
				nwId = windowServiceFilterNetworkId[0];
			}
			return nwId;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method gets the searchStr in the Service filter
	 * 
	 * @param void
	 * 
	 * @returns searchStr
	 * 
	 */
	public String[] getSearchString() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return windowServiceFilterString;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to get access criteria filter type set by Application.It is to be
	 * used only for EPG Colouring feature.
	 * 
	 * @throws FeatureNotSupportedException
	 *             If feature FEATURE_EPG_COLOURING is not defined for project
	 *             and Application try to call this method.
	 * 
	 * @return criteriaType
	 *         {@link com.nds.epg.servicequery.EnhancedServiceFilter#ACCESS_CRITERIA_TYPE_SERVICE_ENABLE}
	 *         ,
	 *         {@link com.nds.epg.servicequery.EnhancedServiceFilter#ACCESS_CRITERIA_TYPE_SERVICE_DISABLE}
	 * 
	 * @see com.nds.epg.si.service.DVBService#isServiceEnabled()
	 */
	public int getAccessCriteriaType() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]// && //[FEATURE_EPG_COLOURING_START]//
		if (featureEnabled) {
			return windowAccessCriteriaType;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]// &&	//[FEATURE_EPG_COLOURING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}

	}

	/**
	 * Method to set access criteria filter type.Method to filter all services
	 * which matches access criteria passed by Application.It is to be used only
	 * for EPG Colouring feature.
	 * 
	 * @param criteriaType
	 *            {@link com.nds.epg.servicequery.EnhancedServiceFilter#ACCESS_CRITERIA_TYPE_SERVICE_ENABLE}
	 *            ,
	 *            {@link com.nds.epg.servicequery.EnhancedServiceFilter#ACCESS_CRITERIA_TYPE_SERVICE_DISABLE}
	 * 
	 * @throws FeatureNotSupportedException
	 *             If feature FEATURE_EPG_COLOURING is not defined for project
	 *             and Application try to call this method.
	 * 
	 * @throws IllegalArgumentException
	 *             If Application passes wrong access criteria.
	 * 
	 * @see com.nds.epg.si.service.DVBService#isServiceEnabled()
	 */
	public void setAccessCriteriaType(final int criteriaType) {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]// && //[FEATURE_EPG_COLOURING_START]//
		if (featureEnabled) {
			if ((criteriaType < ACCESS_CRITERIA_TYPE_SERVICE_ENABLE)
					|| (criteriaType > ACCESS_CRITERIA_TYPE_SERVICE_DISABLE)) {
				throw new IllegalArgumentException(
						"Invalid access criteria type");
			}
			windowAccessCriteriaType = criteriaType;
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_SERVICE_FILTER_ACCESS_CRITERIA;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]// && //[FEATURE_EPG_COLOURING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method gets the deliverType in the service filter which is used to
	 * retrieve service list based on deliverType.
	 * 
	 * @returns int - deliverType- Delivery type can be a single value or mask
	 *          of
	 *          {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_SATELLITE},
	 *          {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_IP},
	 *          {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_CABLE},
	 *          {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL},
	 *          {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL_2}
	 * 
	 * @param void
	 * 
	 */
	public int getDeliveryType() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return windowDeliveryType;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method sets the deliverType in the service filter to retrieve service
	 * list based on deliverType.
	 * 
	 * @param int deliverType - Delivery type can be a single value or mask of
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_SATELLITE},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_IP},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_CABLE},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL},
	 *        {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL_2}
	 * 
	 * @returns void
	 * 
	 * @throws IllegalArgumentException
	 *             thrown if deliver type is invalid
	 * 
	 **/
	public void setDeliveryType(final int deliveryType) {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if ((deliveryType > 0x0) && (deliveryType <= 0xF)) {
				windowDeliveryType = deliveryType;
				this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_DELIVERY_TYPE_MASK;
			} else {
				throw new IllegalArgumentException();
			}
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
	private static native int natGetMaxNetworkIDs();
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//

	/**
	 * Method is used to set the service exclusion filter criteria.
	 * 
	 * @param filter
	 *			  filter for the exclusion of services.
	 *			  
	 * @throws IllegalArgumentException if the filter is null Or if    
	 * the invalid filter argument is set.e.g. UserIDMAsk is set but 
	 * the depended service list source is not set.
	 */
	public void setServiceExclusionFilter(final ServiceExclusionFilterCriteria filter) {
        if(filter.getSimulcastServiceLinkage() == 0 &&
            ((filter.getUserIDMask() != 0  && filter.getUserListSourceMask() == 0) || 
                (filter.getUserIDMask() == 0  && filter.getUserListSourceMask() == 0)) &&
                (filter.getCriteria() & ServiceExclusionFilterCriteria.EXCLUSION_FILTER_MASK_TRANSPORTSTREAM)
                != ServiceExclusionFilterCriteria.EXCLUSION_FILTER_MASK_TRANSPORTSTREAM) {
                    throw new IllegalArgumentException();
        }
		   this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_EXCLUSION_MASK;
           this.serviceExclusionFilter = filter;
	}

	/**
	 * Method is used to set the service exclusion filter criteria
	 *
	 * @param filter
	 *			  filter for the exclusion of services.
	 */
	public ServiceExclusionFilterCriteria getServiceExclusionFilter() {  //bnatikar
		return this.serviceExclusionFilter;
	}

	/**
	 * Sets the Service criteria flags to be used while filtering the service
	 * list.
	 * 
	 * @param criteriaFlagMask
	 *            Service criteria flags to set for filtering. supported values
	 *            are {@link #SERVICE_CRITERIA_FLAG_CATCHUP_AVAILABLE} or
	 *            {@link #SERVICE_CRITERIA_FLAG_RESTART_AVAILABLE}
	 * 
	 * @throws IllegalArgumentException
	 *             if the Service criteria flag Mask passed is invalid
	 */
	public void setServiceCriteriaFlags(final int criteriaFlagMask) {
        if ((criteriaFlagMask != SERVICE_CRITERIA_FLAG_CATCHUP_AVAILABLE) &&
            (criteriaFlagMask != SERVICE_CRITERIA_FLAG_RESTART_AVAILABLE)) {
            throw new IllegalArgumentException();
        }
        this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_SERVICE_CRITERIA_MASK;
        this.serviceCriteriaFlags = criteriaFlagMask;
	}

	/**
	 * Get the Service criteria flag set for filter.
	 * 
	 * @return the service criteria flag mask value.
	 */
	public int getServiceCriteriaFlags() {
		return this.serviceCriteriaFlags;
	}

	/**
	 * Sets the Service Authorization flags mask to be used while filtering the
	 * service list.<br>
	 * Used to get the list of subscribed channels.<br>
	 * Note : This filter is applicable for the operator services in BAT and not
	 * applicable for added channels
	 *
	 * @param subscrptionFlagType
	 *            Service subscription flags to set for filtering. supported values
	 *            are {@link #SERVICE_SUBSCRIPTION_FLAG_NOT_AVAILALBLE} or
	 *            {@link #SERVICE_SUBSCRIPTION_FLAG_AUTHORIZED} or
	 *            {@link #SERVICE_SUBSCRIPTION_FLAG_UNAUTHORIZED}
	 *
	 */
	public void setServiceSubscriptionFlags(final int subscriptionFlagMask) {
		this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_SERVICE_SUBSCRIPTION_STATUS_MASK;
		this.serviceSubscriptionFlags = subscriptionFlagMask;
	}

	/**
	 * Sets the Service Authorization flags mask to be used while filtering the
	 * service list.<br>
	 * Used to get the list of subscribed channels.<br>
	 * Note : This filter is applicable for the operator services in BAT and not
	 * applicable for added channels
	 *
	 * @param subscrptionFlagType
	 *            Service subscription flags to set for filtering. supported values
	 *            are {@link #SERVICE_SUBSCRIPTION_FLAG_NOT_AVAILALBLE} or
	 *            {@link #SERVICE_SUBSCRIPTION_FLAG_AUTHORIZED} or
	 *            {@link #SERVICE_SUBSCRIPTION_FLAG_UNAUTHORIZED}
	 * @param includeRcs
	 *            Whether to include OWR 'Recommended Channels'(RCs), note that the
	 *            subscription flag is ignored when includeRcs is set to true
	 *
	 */
	public void setServiceSubscriptionFlags(final int subscriptionFlagMask, boolean includeRcs) {
			this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_SERVICE_SUBSCRIPTION_STATUS_MASK;
			this.serviceSubscriptionFlags = subscriptionFlagMask;
			if(includeRcs == true){
				this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_OWR_RC_CRITERIA_MASK;
			}
	}

	/**
	 * Get the Service subscription flag mask set for filter.
	 *
	 * @return the service subscription flag value.
	 *
	 * @see #setServiceSubscriptionFlags(int)
	 */
	public int getServiceSubscriptionFlags() {
		return this.serviceSubscriptionFlags;
	}

	/**
	* Sets the User criteria flags to be used while filtering the service
	* list.
	* 
	* @param userCriteriaFlagMask
	*              user criteria flags to set for filtering. supported values
	*              are {@link #USER_CRITERIA_FLAG_MOST_VIEWED}
	* 
	* @throws IllegalArgumentException
	*               if the Service criteria flag Mask passed is invalid
	*/
	public void setUserCriteriaFlags(final int userCriteriaFlagMask) {
	        if (userCriteriaFlagMask != USER_CRITERIA_FLAG_MOST_VIEWED) {
	            throw new IllegalArgumentException();
	        }
	        this.windowServiceFilterMaskId |= EnhancedServiceFilter.SVC_FILTER_USER_CRITERIA_MASK;
	        this.userCriteriaFlags = userCriteriaFlagMask;
	}

	/**
	* Get the user criteria flag set for filter.
	* 
	* @return the user criteria flag mask value.
	*/
	public int getUserCriteriaFlags() {
		return this.userCriteriaFlags;
	}
}
