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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  DVBService.java                   					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI service module.   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.9  $$Author:   adityaa  $$Date:   Jun 14 2007 12:00:32  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.appbase.InvalidParameterException;
//[FEATURE_CHANNEL_SEGMENTATION_START]//
import com.nds.epg.si.service.SwitchedServiceInfo;
//[FEATURE_CHANNEL_SEGMENTATION_END]//

/**
 * <p>
 * <code>DVBService</code> is an interface that provides information on the DVB
 * Service.
 * </p>
 *
 * <p>
 * <code>DVBService</code> provides methods for the DVBServices that are
 * operating on the DVB Compliant broadcasting service.
 * </p>
 */
public interface DVBService extends Service {
	// This list must be kept in sync with the one in APP Engine.

	/**
	 * The value representing the maximum number of bytes that can be fetched as
	 * EPG Info.
	 *
	 * @see getEPGInfoBits().
	 */
	public static final int MAX_NUM_EPG_INFO_BYTES = 2;

	/**
	 * The value representing the maximum number of bytes that can be fetched as
	 * EPG Info. EPG can get these many number of bytes only if the descriptor
	 * tag is {@link Descriptortag#EXTENDED_SERVICE_DESCRIPTOR}
	 *
	 * @see getEPGInfoBits().
	 */
	public static final int MAX_NUM_EPG_INFO_BYTES_FOR_EXT_SVC_DESC = 255;

	/**
	 * Unknown Service Type.
	 */
	public static final int SERVICE_TYPE_UNKNOWN = (0x0000);

	/**
	 * Digital TV Service Type with audio, video and data as a primary
	 * components.
	 */
	public static int SVC_TYPE_DIGITAL_TV = (0x0001);

	/**
	 * Digital Radio Service Type with only audio and data as a primary
	 * components.
	 */
	public static int SVC_TYPE_DIGITAL_RADIO = (0x0002);

	/**
	 * TeleText Service Type with data(text) as a primary components.
	 */
	public static int SVC_TYPE_TELE_TEXT = (0x0003);

	/**
	 * NVOD Reference Service Type which has only the NVOD Reference events
	 * information as the primary components.
	 */
	public static int SVC_TYPE_NVOD_REFERENCE = (0x0004);

	/**
	 * NVOD Time Shifted Service Type which has only the NVOD Time shifted
	 * events audio and video as the primary components without any event
	 * information.
	 */
	public static int SVC_TYPE_NVOD_TIME_SHIFT = (0x0005);

	/**
	 * Mosaic Service Type which has Mosiac cell information and video as the
	 * primary components.
	 */
	public static int SVC_TYPE_MOSAIC = (0x0006);

	/**
	 * PAL Encodeded Service Type.
	 */
	public static int SVC_TYPE_PAL_CODED = (0x0007);

	/**
	 * SECAM Encoded Service Type.
	 */
	public static int SVC_TYPE_SECAM_CODED = (0x0008);

	/**
	 * D and D2 Mac Encoded service type.
	 */
	public static int SVC_TYPE_D_D2_MAC_CODED = (0x0009);

	/**
	 * FM Digital Radio Service Type with only audio as a primary components.
	 */
	public static int SVC_TYPE_FM_RADIO = (0x000A);

	/**
	 * NTSC Encoded service type.
	 */
	public static int SVC_TYPE_NTSC_CODED = (0x000B);

	/**
	 * Broadcaster data Service Type which has only the data belongins to
	 * broadcaster.
	 */
	public static int SVC_TYPE_DATA_BROADCAST = (0x000C);

	/* 0x0D to 0x7F reserved for future use */
	/**
	 * Interactive URL Service type which has an interactive.
	 */
	public static int SVC_TYPE_URL = (0x0080);

	/**
	 * DSMCC Interactive Service type Which has a Only DSMCC data components for
	 * the interactive
	 */
	public static int SVC_TYPE_PURE_INTERACTIVE = (0x0082);

	/**
	 * Recordable interactive Service type which has a recordable interactive
	 * application.
	 */
	public static int SVC_TYPE_RECORDABLE_INTERACTIVE = (0x0092);

	/**
	 * MPEG 2 HD Digital Service Type
	 */
	public static int SVC_TYPE_MPEG2_HD_DIGITAL_TV = (0x11);

	/**
	 * AVC Standard Definition Digital TV Service Type
	 */
	public static int SVC_TYPE_AVC_SD_DIGITAL_TV = (0x16);

	/**
	 * AVC Standard Definition NVOD Time Shift Service Type.
	 */
	public static int SVC_TYPE_AVC_SD_NVOD_TIME_SHIFT = (0x17);

	/**
	 * AVC Standard Definition NVOD Reference Service Type.
	 */
	public static int SVC_TYPE_AVC_SD_NVOD_REFERENCE = (0x18);

	/**
	 * AVC HD Digital TV Service Type
	 */
	public static int SVC_TYPE_AVC_HD_DIGITAL_TV = (0x19);

	/**
	 * AVC HD NVOD Time Shift Service Type
	 */
	public static int SVC_TYPE_AVC_HD_NVOD_TIME_SHIFT = (0x1A);

	/**
	 * AVC HD NVOD Reference Service Type
	 */
	public static int SVC_TYPE_AVC_HD_NVOD_REFERENCE = (0x1B);

	/**
	 * 3D AVC HD Frame Compatible Digital TV Service Type
	 */
	public static int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_DIGITAL_TV = (0x1C);

	/**
	 * 3D AVC HD Frame Compatible NVOD Time-Shifted Service Type
	 */
	public static int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_NVOD_TIME_SHIFT = (0x1D);

	/**
	 * 3D AVC HD Frame Compatible NVOD Reference Service Type
	 */
	public static int SVC_TYPE_3D_AVC_HD_FRAME_COMPATIBLE_NVOD_REFERENCE  = (0x1E);

	/**
	* HEVC Digital TV Service Type
	*/
	public static int SVC_TYPE_HEVC_DIGITAL_TV  = (0x1F);

	/**
	* HEVC HDR Digital TV Service Type
	*/
	public static int SVC_TYPE_HEVC_HDR_DIGITAL_TV  = (0x20);

	/**
	 * Broadcaster download Service Type
	 */
	public static int SVC_TYPE_BROADCASTER_DOWNLOAD = (0xC6);

	/**
	 * Smart content delivery Service Type
	 */
	public static int SVC_TYPE_SMART_CONTENT_DELIVERY = (0xC7);

	/**
	 * Multi feed service(multiple angle of same services) type Type-1
	 */
	public static int SVC_TYPE_MULTIFEED_TYPE_1 = (0xD3);

	/**
	 * Multi feed service(multiple angle of same services) type Type-2
	 */
	public static int SVC_TYPE_MULTIFEED_TYPE_2 = (0xD4);

	/**
	 * Service Type defined by Broadcaster. Based on project config, existing
	 * service filter mask will be used to filter services. EPG shall use this
	 * Type to update service information.
	 */
	public static int SVC_TYPE_PRIVATE_000 = (0x81);

	/**
	 * Service Type defined by Broadcaster. Based on project config, existing
	 * service filter mask will be used to filter services. EPG shall use this
	 * Type to update service information.
	 */
	public static int SVC_TYPE_PRIVATE_001 = (0x93);

	/**
	 * Service Type defined by Broadcaster (0xFA). The filter mask that should be
	 * used for this service type is {@link EnhancedServiceFilter#SVC_TYPE_PRIVATE_002_MASK}  
	 */
	public static int SVC_TYPE_PRIVATE_002 = (0xFA);

	/**
	 * Constant to check whether service stored as favourite for User ID 0.
	 */
	public static final int FAVOURITE_USER_ID_1 = 0x01;

	/**
	 * Constant to check whether service stored as favourite for User ID 1.
	 */
	public static final int FAVOURITE_USER_ID_2 = 0x02;

	/**
	 * Constant to check whether service stored as favourite for User ID 2.
	 */
	public static final int FAVOURITE_USER_ID_3 = 0x04;

	/**
	 * Constant to check whether service stored as favourite for User ID 3.
	 */
	public static final int FAVOURITE_USER_ID_4 = 0x08;

	/**
	 * Constant to check whether service stored as favourite for User ID 4.
	 */
	public static final int FAVOURITE_USER_ID_5 = 0x10;

	/**
	 * Constant to check whether service stored as favourite for User ID ALL.
	 */
	public static final int FAVOURITE_USER_ALL = 0x20;

	/**
	 * Constant to get Service list (Favorite/Profile Service List)for User ID 0
	 * and to check whether service stored as favourite for User ID 0.
	 */
	public static final int USER_ID_1 = 0x01;

	/**
	 * Constant to get Service list (Favorite/Profile Service List)for User ID 1
	 * and to check whether service stored as favourite for User ID 1.
	 */
	public static final int USER_ID_2 = 0x02;

	/**
	 * Constant to get Service list (Favorite/Profile Service List)for User ID 2
	 * and to check whether service stored as favourite for User ID 2.
	 */
	public static final int USER_ID_3 = 0x04;

	/**
	 * Constant to get Service list (Favorite/Profile Service List)for User ID 3
	 * and to check whether service stored as favourite for User ID 3.
	 */
	public static final int USER_ID_4 = 0x08;

	/**
	 * Constant to get Service list (Favorite/Profile Service List)for User ID 4
	 * and to check whether service stored as favourite for User ID 4.
	 */
	public static final int USER_ID_5 = 0x10;

	/**
	 * Constant to get Service list (Favorite/Profile Service List)for User ID
	 * ALL and to check whether service stored as favourite for User ID ALL.
	 */
	public static final int USER_ALL = 0x20;

	/**
	 * Constant to get broadcasted Image Type 001 for channel logo.
	 */
	public static final int IMAGE_MASK_001 = 0x01;

	/**
	 *  Constant to get broadcasted Image Type 002 for channel logo.
	 */
	public static final int IMAGE_MASK_002 = 0x02;

	/**
	 *  Constant to get broadcasted Image Type 003 for channel logo.
	 */
	public static final int IMAGE_MASK_003 = 0x04;

	/**
	 *  Constant to get all Image types for channel logo.
	 */
	public static final int IMAGE_MASK_ALL = 0xFFFF;

	/**
	 * Constant to indicate the service CA status of the channel as unauthorized to
	 * view.
	 *
	 * @see #getServiceCAStatus()
	 */
	public static final int SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED = 0x0;

	/**
	 * Constant to indicate the service CA status of the channel as authorized to
	 * view.
	 *
	 * @see #getServiceCAStatus()
	 */
	public static final int SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED = 0x1;

	/**
	 * Constant to indicate the service CA status of the channel not available.
	 *
	 * @see #getServiceCAStatus()
	 */
	public static final int SERVICE_SUBSCRIPTION_STATUS_UNKNOWN = 0x2;

	/**
	 * Constant to indicate the service CA status of the channel as free preview.
	 *
	 * @see #getServiceCAStatus()
	 */
	public static final int SERVICE_SUBSCRIPTION_STATUS_FREE = 0x3;

	/**
	 * Returns the service channel number associated with the service.
	 *
	 * @return the channel number.
	 */
	public int getServiceChannelNumber();

	/**
	 * Gets the mosaic service information
	 *
	 * @return MosaicServiceInfo Object that has the mosaic service info
	 * @throws InvalidServiceException
	 *             if the mosaic service from which the info is being retrieved
	 *             is invalid
	 */
	public MosaicServiceInfo getMosaicServiceInfo()
			throws InvalidServiceException;

	/**
	 * Returns whether the EIT PF information is available or not for the
	 * service
	 *
	 * @return true if the PF info is available, otherwise returns false
	 */
	public boolean isEitPFInformationAvaliable();

	/**
	 * Returns whether the EIT schedule information is available or not for the
	 * service
	 *
	 * @return true if the schedule info is available, otherwise returns false
	 */
	public boolean isEitSchInformationAvaliable();

	/**
	 * Returns whether the service is available for free viewing or not
	 *
	 * @return true if its a free service , otherwise returns false
	 */
	public boolean isFreeCaMode();

	/**
	 * Method to return the NetworkConfig associated with the service.
	 *
	 * @return networkInfo
	 */
	public NetworkConfig getNetworkConfig();

	/**
	 * Get the EPG Info bytes. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the descriptor tag
	 * and the number of bytes actually fetched.
	 *
	 * @deprecated please use new method {@link #getEPGInfoBits(int descriptorTag, int numBytes)}
	 * @param numBytes
	 *            descriptorTag
	 *
	 * @return epg-info byte array.
	 * @throws InvalidParameterException
	 */
	public byte[] getEPGPrivateInfoBits(int descriptorTag, int numBytes)
			throws InvalidParameterException;

	/**
	 * Method to get the EPG Info bits. The number of bytes returned may be less than or
	 * equal to the number of bytes requested, depending on the descriptor tag
	 * and the number of bytes actually fetched.
	 *
	 * @param numBytes
	 *          number of bytes fetched
	 * 
	 * @param descriptorTag
	 *          should be one of the values from {@link #Descriptortag} interface
	 *
	 * @return epg-info short array.
	 * @throws IllegalArgumentException
	 */
	public short[] getEPGInfoBits(int descriptorTag, int numBytes)
			throws IllegalArgumentException;
	
	/**
	 * Method to get whether the service is enabled or not. It is to be used
	 * only for EPG Colouring feature. If the service is not enabled, then
	 * tuning to that service should not be performed. Also, any action related
	 * to that service should be disabled.
	 *
	 * @return boolean - <code>true</code> if the service is enabled
	 *         <code>false</false> otherwise
	 */
	public boolean isServiceEnabled();

	/**
	 * Method to get whether the service is available or not. Even if service is
	 * stored in persistent store, it might not be available to user. Reason:
	 * STB did not find this service in last service scan, however this service
	 * is available in stored service list. Note: This method should be used
	 * only if DVBService object is a valid service, not empty.
	 *
	 * @return boolean - <code>true</code> if the service is available,
	 *         <code>false</code> otherwise
	 */
	public boolean isServiceAvailable();

	/**
	 * Method returns the actual channel number associated with the service.
	 * Actual channel number is, if a project request to handle the favourite
	 * with specified LCN range, STB will generate the LCN.
	 *
	 * @return return the actual channel number which retrieved from SI table.
	 */
	public int getActualChannelNumber();

	/**
	 * Method returns the Channel Logo URL associated with the service for the given image mask.
	 * If the channel logo is not found then it returns null.
	 *
	 * @param imageMask
	 *              type of image used to display i.e. any one of {@link #IMAGE_MASK_001}/
	 *              {@link #IMAGE_MASK_002}/{@link #IMAGE_MASK_003}/{@link #IMAGE_MASK_ALL}
	 * @return the channelLogoURL.
	 * @throws IllegalArgumentException
	 *         imageMask will be one of the values (IMAGE_MASK_001,IMAGE_MASK_002,...)
	 *         and will not take any combinations of values ,for eg IMAGE_MASK_001|IMAGE_MASK_002, IMAGE_MASK_ALL.
	 * @throws FeatureNotSupportedException
	 *         when FEATURE_CHANNEL_LOGO is not enabled.
	 */
    public String getThumbnailURL(int imageMask);

	/**
	 * Method returns the alternate service instance if available in another
	 * delivery mechanism. <br>
	 * Ex: EPG can use this method to get the IP Service instance in case of
	 * hybrid service for alternate service tuning.
	 * 
	 * @return return DVB service instance if available else returns null.
	 */
	public Service getAlternateInstance();

	/**
	 * Method that returns whether service is blocked by ServiceCategory(genre lock)
	 * @return true, if service is blocked by service category (genre lock)
	 * 		   false, if service is not blocked by service category (genre lock)
	 */
	public boolean isServiceBlockedByServiceCategory();

	/**
	 * Method returns the CA service Authorization status available in the CA
	 * Systems. <br>
	 *
	 * @return the service CA status. supported values are
	 *         {@link #SERVICE_SUBSCRIPTION_STATUS_UNKNOWN} or
	 *         {@link #SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED} or
	 *         {@link #SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED} or
	 *         {@link #SERVICE_SUBSCRIPTION_STATUS_FREE}
	 */
	public int getServiceCAStatus();

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	 /**
	 * Gets the Channel segmentation service information of Enhanced Service.
	 *
	 * @return SwitchedServiceInfo Object if channel segmentation is applicable
	 * 				else will return null.
	 */
	public SwitchedServiceInfo getSwitchedServiceInfo();
//[FEATURE_CHANNEL_SEGMENTATION_END]//

}
