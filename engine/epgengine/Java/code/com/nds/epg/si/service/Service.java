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
 *  File Name           :  Service.java         								*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI Service module    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.service;

import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <p>
 * <code>Service</code> interface which has the essential methods of TV Service.
 * </p>
 *
 * <p>
 * <code>Service</code> interface provides the essential methods of TV service
 * to the tv application.
 * </p>
 */
public interface Service {

	/**
	 * Constant for delivery type Satellite.
	 */
	public static final int DELIVERY_TYPE_SATELLITE = 0x01;

	/**
	 * Constant for delivery type IP.
	 */
	public static final int DELIVERY_TYPE_IP = 0x02;

	/**
	 * Constant for delivery type Cable.
	 */
	public static final int DELIVERY_TYPE_CABLE = 0x04;

	/**
	 * Constant for delivery type Terrestrial.
	 */
	public static final int DELIVERY_TYPE_TERRESTRIAL = 0x08;

	/**
	 * Constant for delivery type Terrestrial 2.
	 */
	public static final int DELIVERY_TYPE_TERRESTRIAL_2 = 0x10;

	/**
	 * Constant for delivery type ISDB Terrestrial.
	 */
	public static final int DELIVERY_TYPE_ISDB_TERRESTRIAL = 0x20;

	/**
	 * Constant for unknown delivery sub type
	 */
	public static final int DELIVERY_SUBTYPE_UNKNOWN = 0;
	/**
	 * Constant for IP multicast delivery sub type
	 */
	public static final int DELIVERY_SUBTYPE_MULTICAST = 1;
	/**
	 * Constant for OTT delivery sub type
	 */
	public static final int DELIVERY_SUBTYPE_ABR = 2;

	/**
	 * Constant for abr delivery mode for HLS
	 */
	public static final int DELIVERY_SUBTYPE_ABR_MODE_HLS = 0;
	
	/**
	 * Constant for abr delivery mode for NDS
	 */
	public static final int DELIVERY_SUBTYPE_ABR_MODE_NDS = 1;
	
	/**
	 * Constant for abr delivery mode for SMOOTH
	 */
	public static final int DELIVERY_SUBTYPE_ABR_MODE_SMOOTH = 2;
	
	/**
	 * Constant for abr delivery mode for MPEG DASH
	 */
	public static final int DELIVERY_SUBTYPE_ABR_MODE_MPEGDASH = 3;
	
	/**
	 * Invalid constant value in case no abr mode specified.
	 */
	public static final int DELIVERY_SUBTYPE_ABR_MODE_INVALID = 0xff;
	   

	/**
	 * Method is used to get the locator of the service.
	 *
	 * @return locator of the service.
	 * @see Locator for more information about the <code>Locator</code>
	 * @throws InvalidServiceException
	 */
	public ServiceLocator getServiceLocator();

	/**
	 * Method is used to get the service type of the service
	 *
	 * @return the service type.
	 * @see DVBService for more information about the <code>DVBService</code>
	 *      type.
	 */
	public int getServiceType();

	/**
	 * Method is used to get the service category of the service.
	 *
	 * @return service category of the service.
	 * @see ServiceCategory <code>ServiceCategory</code> for general service
	 *      category.
	 * @see DVBServiceCategory <code>DVBServiceCategory</code> for DVB service
	 *      category.
	 */
	public ServiceCategory getServiceCategory();

	/**
	 * Method is used to get the service rating of the service
	 *
	 * @return the service rating.
	 * @see DVBService for more information about the <code>DVBService</code>
	 *      rating.
	 */
	public int getServiceRating();

	/**
	 * Method is used to get the Service content of the service
	 *
	 * @return the Service content.
	 * @see DVBService for more information about the <code>DVBService</code>
	 *      content.
	 */
	public int getServiceContent();

	/**
	 * Method is used to get the Service Name of the service in the TV(DVB)
	 * Language which was configured currently for SI database.
	 *
	 * @return String of the Service Name in TV Language.
	 * @throws InvalidServiceException
	 */
	public String getServiceName() throws InvalidServiceException;

	/**
	 * Returns service name as a DVBString object. By using the DVBString
	 * object, the EPG can get the short name, long name and emphasis string
	 * information in Language which was configured currently for SI database.
	 *
	 * @return Service name as a DVBString object.
	 * @throws InvalidServiceException
	 */
	public DVBString getName() throws InvalidServiceException;

	/**
	 * Method used to get the Service Description of the service in the TV(DVB)
	 * Language which was configured currently for SI databse.
	 *
	 * @return String of the Service Description in TV Language.
	 * @throws InvalidServiceException
	 */
	public String getServiceDescription() throws InvalidServiceException;

	/**
	 * Method used to get the Service Provider Name of the service in the
	 * TV(DVB) Language which was configured currently for SI databse.
	 *
	 * @return String of the service Provider Name in TV Language.
	 * @throws InvalidServiceException
	 */
	public String getServiceProviderName() throws InvalidServiceException;

	/**
	 * Methods tells about whether the service is blocked by the Guard
	 * system(i.e it may the user child lock system or CA Guard System or
	 * broadcaster guard system). This service wont allow any streaming of
	 * av/data unless you unblock using guard system. For further information
	 * application should enquire the CA system.
	 *
	 * @return <code>true</code> if it is blocked.
	 */
	public boolean isBlockedService();

	/**
	 * Methods tells about whether the service is added as favourite by user.
	 *
	 * @return <code>true</code> if it is favourite.
	 */
	public boolean isFavouriteService();

	/**
	 * Method to get Favourite user information. If Service belongs to favourite
	 * then Application can query for User info for which this service set as
	 * favourite via different masks.
	 *
	 * @return int -Each Bit of this will indicate about the Users.
	 *
	 *         Bit 0 to be set for User id = 0 Bit 1 to be set for User id = 1
	 *         Bit 2 to be set for User id = 2 Bit 3 to be set for User id = 3
	 *         Bit 4 to be set for User id = ALL
	 */

	public int getFavouriteUsersInfo();

	/**
	 * Methods to add service as favourite. This will directly commit in
	 * Persistent storage.
	 *
	 * Note: 1)This should be used in scenarios like adding the currently viewed
	 * service to favourite from banner or adding the Service to favourite from
	 * All channel list screen. 2)This should be used sparingly considering that
	 * a call to this method results in direct commit to PersistentStore.
	 *
	 * 3)OR operation on userIDMask is not supported.
	 *
	 * @param userID
	 *            takes User ID values of com.nds.epg.si.service.DVBService.
	 */
	public void addToFavourite(int userID) throws PersistentStoreException,
			InvalidParameterException;

	/**
	 * Method to get skipped service user information. If service 
	 * belongs to skipped services then Application can query for User 
	 * info for which this service set as skipped service via different    
     * masks.
	 *
	 * @return int -Each Bit of this will indicate about the Users.
	 *
	 * Bit 0 to be set for User id = 0 
	 * Bit 1 to be set for User id = 1
	 * Bit 2 to be set for User id = 2 
	 * Bit 3 to be set for User id = 3
	 * Bit 4 to be set for User id = 4
	 * Bit 5 to be set for User id = ALL
	 */
    public int getSkippedServiceUsersInfo();

	/**
	 * Methods tells about whether the service is added as OtherNetworkService
	 * in persistent store or not.
	 *
	 * @return <code>true</code> if it is added else <code>false</code>.
	 */
	public boolean isStoredInOtherNetworkServices();

	/**
	 * Methods tells about whether service is of type hidden to the viewer or
	 * not. Its unlike of <code>isBlockedService</code> method, here the
	 * application can get all the information and video/audio/data related to
	 * the service. From this interface application can differenciate the Hidden
	 * interactive and broadcaster content pushing service from the other
	 * regular service.
	 *
	 * @return <code>true</code> if it is hidden.
	 */
	public boolean isHiddenService();

	/**
	 * Method is used to determine whether the service is from broadcaster
	 * network or from other network
	 *
	 * @return <code>true</code> if it is a broadcaster network service false
	 *         otherwse
	 */
	public boolean isBroadcasterNetworkService();

	/**
	 * Method get the event list from the service which was filtered on event
	 * filter
	 *
	 * @param filter
	 *            for filtering the event from the service.
	 * @see EventFilter <code> EventFilter </code> for generic type.
	 * @see DVBEventFilter <code> DVBEventFilter </code> for dvb type.
	 * @throws InvalidServiceException
	 *             If the locator is invalid or the service is not found
	 * @throws InvalidEventFilterException
	 *             If the event filter is not valid
	 */
	public EventList getServiceEventList(EventFilter filter)
			throws InvalidServiceException, InvalidEventFilterException;

	/**
	 * Method to get delivery types associated with the service. Method return
	 * mask as hybrid service(same channel number) can comes from multiple
	 * delivery types.
	 *
	 * @return delivery type mask.
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_SATELLITE},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_IP},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_CABLE},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL_2}
	 *
	 * @see com.nds.epg.si.service.getAssociatedDeliveryType().
	 */
	public int getAvailableDeliveryTypeMask();

	/**
	 * Method to get associated delivery type for service. Hybrid Service(A
	 * Service with same channel number and different service triplet) comes
	 * from multiple devilery. This method return delivery type associated with
	 * this service triplet.
	 *
	 * @return delivery type.
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_SATELLITE},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_IP},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_CABLE},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL},
	 *         {@link com.nds.epg.si.service.Service#DELIVERY_TYPE_TERRESTRIAL_2}
	 *
	 * @see com.nds.epg.si.service.getAvailableDeliveryTypeMask().
	 */
	public int getAssociatedDeliveryType();

	/**
	 * Method to get Restart information. Services transmitted through OTT(Over
	 * The Top)IP front-end, supports restart functionality and User can perform
	 * pause and Jump operation on these services based on RestartServiceInfo.
	 *
	 * @return RestartServiceInfo.
	 *         {@link com.nds.epg.si.service.RestartServiceInfo}.
	 * @see com.nds.epg.si.RestartInfo.
	 */
	public RestartServiceInfo getRestartInfo();

	/**
	 * Method gives information that catch-up functionality is Supported for
	 * this Service or not.
	 * 
	 * @return boolean - Catch up available or not.
	 */
	public boolean isCatchupAvailable();

	/**
	 * Method to get the user information details for this service.
	 *
	 * @return int- which has user information details.
	 *
	 *         Bit 0-1 LSB - is blocked, Bit 2-6 - is for user IDs that have
	 *         this service as a favourite service. Bit 7 - is Service Available
	 *         (found in last scan). Rest of the bits are for future uses
	 */
	public int getUserInfo();
	
	/**
	 * Method gives information on whether the time shift operation is available on this service or not
	 * 
	 * NOTE:In case of Non-EvoDB, where FEATURE_EMD_SUPPORT is not used this API will return TRUE.
     * Similarly when FEATURE_TIMESHIFT_AVAILABILITY is not used, this API will return TRUE.
	 * 
	 * @return boolean - Time shift available or not.
	 */
	public boolean isTimeshiftAvailable();

	/**
	 * Method to get delivery sub type for a service. IP services are of different	
	 * types and may be delivered through different delivery channels like OTT or IPMC.
	 * This method returns the delivery sub type associated with this service. 
	 *
	 * @return delivery sub type.
	 *		   {@link com.nds.epg.si.service.Service#DELIVERY_SUBTYPE_UNKNOWN},
	 *		   {@link com.nds.epg.si.service.Service#DELIVERY_SUBTYPE_MULTICAST},
	 *		   {@link com.nds.epg.si.service.Service#DELIVERY_SUBTYPE_ABR},
	 *
	 */
	public int getServiceDeliverySubtype();
	
	
	
	/**
	 * Method to get delivery mode for delievry subtype. Modes can be different types for
	 * different  service subtypes. This method returns the delivery  mode associated with
	 * the service subtypes.Currently the modes are parsed only for ABR subtype mode.
	 *
	 * @return delivery ABR Mode.
	 *         {@link com.nds.epg.si.service.Service#SERVICE_DEL_ABR_MODE_HLS},
	 *         {@link com.nds.epg.si.service.Service#SERVICE_DEL_ABR_MODE_NDS},
	 *         {@link com.nds.epg.si.service.Service#SERVICE_DEL_ABR_MODE_SMOOTH},
	 *         {@link com.nds.epg.si.service.Service#SERVICE_DEL_ABR_MODE_MPEGDASH}
	 */
	public int getDeliverySubTypeMode();
	
}
