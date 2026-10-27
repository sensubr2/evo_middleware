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
 *  Task/Module Name    :  com.nds.epg.si										*
 *  File Name           :  SIManager.java                                      	*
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
 *  $Revision:   1.15  $$Author:   ruchid  $$Date:   May 04 2007 12:27:58  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.SIManagerImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EITStorageStatusListener;
import com.nds.epg.si.event.EITscScanStatusListener;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.metadata.SIMetadataProvider;
import com.nds.epg.si.offer.PPVOfferFilter;
import com.nds.epg.si.offer.PPVOfferList;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.MosaicServiceInfo;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
//[FEATURE_CHANNEL_SEGMENTATION_START]//
import com.nds.epg.si.service.SwitchedServiceInfo;
import com.nds.epg.si.service.ServiceTunebackStatusListener;
//[FEATURE_CHANNEL_SEGMENTATION_END]//

/**
 * <p>
 * <code>SIManager</code> is the singleton class for managing the SI
 * service/event database .
 * </p>
 *
 * <p>
 * <code>SIManager</code> will provide the functionality to access the SI
 * database which consists of SI services and event information.
 * <p>
 * <code>SIManager</code> will provide the functionalities 1. SI table
 * monitoring listener management. 2. Service(Service list) retrieval from SI
 * database. 3. Event(Event list) retrieval from SI database
 * </p>
 * The system will have only one instance of the <code>SIManager</code> </p>
 *
 * <p>
 * Synchronization Timing:
 * </p>
 * <p>
 * From the Java Application view <code>SIManager</code> is synchronous in
 * operation. If the requested operation via the interface is inherently
 * asynchronous then the appropriate Listener method must be created to trap any
 * future related event.
 * </p>
 */
public abstract class SIManager {

	/**
	 * SI Table mask of none of the table will be monitored.
	 */
	public static final int NONE_TABLE_ID_MASK = 0x0000;

	/**
	 * SI Table monitor mask for all table.
	 */
	public static final int ALL_TABLE_ID_MASK = 0xFFFF;

	/**
	 * Network Information Table monitor mask.
	 */
	public static final int NIT_TABLE_ID_MASK = 0x0001;

	/**
	 * Boquet Association Table monitor mask.
	 */
	public static final int BAT_TABLE_ID_MASK = 0x0002;

	/**
	 * Service Descriptor Table monitor mask.
	 */
	public static final int SDT_TABLE_ID_MASK = 0x0004;

	/**
	 * Event Information Present/Future Table monitor mask.
	 */
	public static final int EIT_PF_TABLE_ID_MASK = 0x0008;

	/**
	 * Event Information Scheduler Table monitor mask.
	 */
	public static final int EIT_SCH_TABLE_ID_MASK = 0x0010;

	/**
	 * Event Information Referrenc Table monitor mask.
	 */
	public static final int EIT_REF_TABLE_ID_MASK = 0x0020;

	/**
	 * Time & Date Table monitor mask.
	 */
	public static final int TDT_TABLE_ID_MASK = 0x0040;

	/**
	 * Time Offset Table monitor mask.
	 */
	public static final int TOT_TABLE_ID_MASK = 0x0080;

	/**
	 * Service Descriptor Table Full monitor mask. Once full/partial SDTs are
	 * collected SDT_ALL will be notified to application layer.
	 */
	public static final int SDT_ALL_TABLE_ID_MASK = 0x0100;
	
	/**
	 * Private Data Table mask is used to monitor for content update for the
	 * currently decoding service.
	 */
	public static final int PDT_TABLE_ID_MASK_001 = 0x0200;
	

	/**
	 * Table of type BAT
	 */
	public static final int TABLE_TYPE_BAT = 1;

	/**
	 * Table of type NIT
	 */
	public static final int TABLE_TYPE_NIT = 2;


	/**
	 * Search the service info in all the available source.
	 */
	public static final int SOURCE_ALL = 0;

	/**
	 * Search the service information in favorite database.
	 */
	public static final int SOURCE_FAVOURITE = 1;

	/**
	 * Search the service information in BAT and ONS database.
	 */
	public static final int SOURCE_BROADCASTER = 2;

	/**
	 * Private static instance of the SI manager.
	 */
	private static SIManager _Instance = null;

	/**
	 * Method returns Singleton SIManager handle for the application.
	 * Application can perform SI operation(service retrieval, listenr
	 * registration... etc) using this.
	 *
	 * @return an Instance of the SI Manager.
	 */
	public static SIManager getInstance() {
		if (_Instance == null) {
			_Instance = new SIManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method will add the SI Table monitoring listener. The listener will be
	 * notified upon Acquisition(or update) of DVB SI Tables which was requested
	 * in the table monitor mask.
	 *
	 * @param SITableMonitorIdsMask
	 *            is the DVB SI table monitor mask, only the masked tables are
	 *            monitored on the following listener.
	 * @param listener
	 *            interface implemented by the application to monitor the table.
	 */
	public abstract void monitorSITableStatus(int SITableMonitorIdsMask,
			MonitorSITableStatusListener listener);

	/**
	 * Method will remove the SI Table monitoring listener.
	 *
	 * @param SITableMonitorIdsMask
	 *            is the DVB SI table monitor mask, only the masked tables
	 *            monitoring are removed from this listner.In case  the monitor mask
	 *            monitoring are removed from this listner.In case the monitor
	 *            mask values become none listener itslef is deregistered.
	 * @param listener
	 *            interface implemented by the application on which table
	 *            monitor is happening.
	 */
	public abstract void clearSITableStatusMonitor(int SITableMonitorIdsMask,
			MonitorSITableStatusListener listener);

	/**
	 * Method will add the un authronized SI Table status listener. The listener
	 * will be notified upon Acquisition of any un authronized DVB SI Tables
	 * which was requested in the table monitor mask.
	 *
	 * @param SITableMonitorIdsMask
	 *            is the DVB SI table monitor mask, only the masked tables are
	 *            monitored on the following listener.
	 * @param listener
	 *            interface implemented by the application to monitor the table.
	 */
	public abstract void registerUnAuthorizeSITableStatusMonitor(
			int UnAuthorizeSITableIdsMask,
			MonitorUnAuthorizeSITableStatusListener listener);

	/**
	 * Method will unregister the unauthorize SI Table status listener.
	 *
	 * @param SITableMonitorIdsMask
	 *            is the DVB SI table monitor mask, only the masked tables
	 *            monitoring are removed from this listner.In case  the monitor mask
	 *            monitoring are removed from this listner.In case the monitor
	 *            mask values become none listener itslef is deregistered.
	 * @param listener
	 *            interface implemented by the application on which table
	 *            monitor is happening.
	 */
	public abstract void deRegisterUnAuthorizeSITableStatusMonitor(
			int UnAuthorizeSITableIdsMask,
			MonitorUnAuthorizeSITableStatusListener listener);

	/**
	 * Method will get the si table status. whether its already available in the
	 * system or not.
	 *
	 * @param siTableId
	 * 				SI Table ID
	 *            SI Table ID
	 * @see MonitorSITableStatusListener
	 * @return true if loaded.
	 */
	public abstract boolean getSITableLoadStatus(int siTableId);

	/**
	 * Register a listener to tune back to the broadcaster network after tuning
	 * to other network
	 *
	 * to other network
	 * @param listener
	 *            Listener to tune back to the broadcaster network service
	 */
	public abstract void registerBroadcasterNetworkTuneListener(
			BroadcasterNetworkTuneListener listener);

	/**
	 * DeRegister broadcaster network tuneback listener
	 *
	 * @param listener
	 *            Listener to tune back to the broadcaster network service
	 */
	public abstract void deRegisterBroadcasterNetworkTuneListener(
			BroadcasterNetworkTuneListener listener);

	/**
	 * Register SI Query listener
	 *
	 * @param listener
	 *            Listener to get the notification available for a particular
	 *            type fo request
	 */
	public abstract void registerSIQueryListener(SIQueryListener listener);

	/**
	 * DeRegister SI Query listener
	 *
	 * @param listener
	 *            Listener to get the notification available for a particular
	 *            type fo request
	 */
	public abstract void deRegisterSIQueryListener(SIQueryListener listener);

	/**
	 * Method will return the Service list which was filtered on service filter
	 * passed.
	 *
	 * @param filter
	 *            for the service list creation.
	 * @return returns the service list created after applying the filter.
	 * @throws InvalidServiceFilterException
	 *             thrown if service filter is invalid
	 */
	public abstract ServiceList getServiceList(ServiceFilter filter)
			throws InvalidServiceFilterException;

	/**
	 * Method will return the Offer list which was filtered on Offer filter
	 * passed.
	 *
	 * @param PPVOfferFilter
	 *            offerfilter for the offer list creation.
	 * @return PPVOfferList - the offer list created after applying the filter.
	 *
	 */
	public abstract PPVOfferList getOfferList(PPVOfferFilter filter);

	/**
	 * Method will send the request to query the SI Data for various purposes
	 * like Offer Extended Info, Grid, event list etc. This API may behave
	 * synchronusly/asynchronusly depending upon the availability of the data.
	 *
	 * @param SIQueryRequest
	 *            queryObj - object containing the filter to query the SI data
	 * @return SIQueryStatus - Query Status object containing status and query
	 *         handle
	 * @throws DataNotAvailableException
	 *             : In case if there is any error on native side.
	 */
	public abstract SIQueryStatus sendSIQuery(SIQueryRequest queryObj)
			throws DataNotAvailableException;

	/**
	 * Method to get the correct query response object. Based on the query type,
	 * it will return the Correct response object. In case of multi offer, it
	 * will return the object of MultiOfferSiQueryResponse.
	 *
	 * @param queryType
	 * @see SIQueryFilter#QUERY_TYPE_GRID
	 * @see SIQueryFilter#QUERY_TYPE_EVENT_LIST
	 * @see SIQueryFilter#QUERY_TYPE_EVENT
	 * @see SIQueryFilter#QUERY_TYPE_OFFER for more information
	 *
	 * @param queryHandle
	 *            query handle for SI request.
	 * @return Response object of query type passed.
	 * @throws SIQueryException
	 *             - Exception will be thrown if the query type passed is not
	 *             supported.
	 *
	 */
	public abstract SIQueryResponse getSIQueryResponse(int queryType,
			int queryHandle) throws SIQueryException;

	/**
	 * Method to calcel all the ongoing SI query(s) for a perticular query type.
	 * This API will be applicable only when the response returned by
	 *
	 * @see SIManager#sendSIQuery(SIQueryRequest) is ASYNC.
	 *
	 * @param queryType
	 * @see SIQueryFilter#QUERY_TYPE_GRID
	 * @see SIQueryFilter#QUERY_TYPE_EVENT_LIST
	 * @see SIQueryFilter#QUERY_TYPE_EVENT
	 * @see SIQueryFilter#QUERY_TYPE_OFFER for more information
	 *
	 * @throws SIQueryException
	 *             - Exception will be thrown if there are no request to be
	 *             cancel or the query type is invalid.
	 */
	public abstract void cancelAllSIQueries(int queryType)
			throws SIQueryException;

	/**
	 * Method to calcel the ongoing SI query by associated response object. This
	 * API will be applicable only when the response returned by
	 *
	 * @see SIManager#sendSIQuery(SIQueryRequest) is ASYNC.
	 *
	 * @param queryType
	 * @see SIQueryFilter#QUERY_TYPE_GRID
	 * @see SIQueryFilter#QUERY_TYPE_EVENT_LIST
	 * @see SIQueryFilter#QUERY_TYPE_EVENT
	 * @see SIQueryFilter#QUERY_TYPE_OFFER for more information
	 *
	 * @param queryHandle
	 *            Query handle of which the associated request has to be
	 *            canceled
	 * @throws SIQueryException
	 *             Exception will be thrown if the request is not valid or there
	 *             are no request to be cancel or the query handle passed is
	 *             invalid (e.g. 0)
	 */
	public abstract void cancelSIQuery(int queryType, int queryHandle)
			throws SIQueryException;

	/**
	 * Method will return the Service which was filtered on service filter
	 * passed.
	 *
	 * @param filter
	 *            for the service creation.
	 * @return returns the service created after applying the filter.
	 * @throws InvalidServiceFilterException
	 *             thrown if service filter is invalid
	 */
	public abstract Service getService(ServiceFilter filter)
			throws InvalidServiceFilterException;

	/**
	 * Method will return the Service locator corresponding to the passed
	 * channel number.
	 *
	 * @param channelNumber
	 *            Channel number of the service.
	 * @return returns service locator corresponding to this channel.
	 * @throws InvalidParameterException
	 *             If Service not found
	 */
	public abstract ServiceLocator getServiceLocator(int channelNumber)
			throws InvalidParameterException;

	/**
	 * Method will return the Service locator corresponding to the passed
	 * channel number from corresponding source. Note: Application shows the
	 * list together (BAT+ONS+FAV) and overlap the channel number should not be
	 * allow.
	 *
	 * @param channelNumber
	 *            Channel number of the service.
	 * @param sourceType
	 *            Source database type.
	 * @see SIManager#SOURCE_FAVOURITE
	 * @see SIManager#SOURCE_BROADCASTER
	 * @return returns service locator corresponding to this channel.
	 * @throws InvalidParameterException
	 *             If Service not found
	 */
	public abstract ServiceLocator getServiceLocator(int channelNumber,
			int sourceType) throws InvalidParameterException;

	/**
	 * Method will return the Service locator corresponding to the passed
	 * channel number from corresponding source. Note: Application shows the
	 * list together (BAT+ONS+FAV) and overlap the channel number should not be
	 * allow.
	 *
	 * @param channelNumber
	 *            Channel number of the service.
	 * @param sourceType
	 *            Source database type.
	 * @param findNearestService
	 *            true, indicates that when user DCA’s a service number and that
	 *            service does not exist in the service list, Engine finds the
	 *            nearest service to the user entered service number. <br>
	 *            false, indicates to disable the above flexibility and the
	 *            method works same as {@link #getServiceLocator(int, int)}
	 * @see SIManager#SOURCE_FAVOURITE
	 * @see SIManager#SOURCE_BROADCASTER
	 * @return returns service locator corresponding to this channel.
	 * @throws ServiceNotFoundException
	 *             If Service not found
	 */
	public abstract ServiceLocator getServiceLocator(int channelNumber,
			int sourceType, boolean findNearestService)
			throws ServiceNotFoundException;

	/**
	 * Method will return the Service corresponding to the service locator
	 * passed.
	 *
	 * @param svcLoc
	 *            is the locator of the service.
	 * @return returns service from the service locator.
	 * @throws InvalidLocatorException
	 *             Locator Object is invalid.
	 */
	public abstract Service getService(ServiceLocator svcLoc)
			throws InvalidLocatorException;

	/**
	 * Method will return the Service corresponding to the passed channel
	 * number.
	 *
	 * @param channelNumber
	 * @return return Service object from channel number.
	 * @throws ServiceNotFoundException
	 */
	public abstract Service getService(int channelNumber)
			throws ServiceNotFoundException;

	/**
	 * Method will return the Service corresponding to the passed channel number
	 * from corresponding source database. Note: Application shows the list
	 * together (BAT+ONS+FAV) and overlap the channel number should not be
	 * allow.
	 *
	 * @param channelNumber
	 *            Channel number of the service.
	 * @param sourceType
	 *            Source database type.
	 * @see SIManager#SOURCE_FAVOURITE
	 * @see SIManager#SOURCE_BROADCASTER
	 * @return return Service object from channel number.
	 * @throws ServiceNotFoundException
	 */
	public abstract Service getService(int channelNumber, int sourceType)
			throws ServiceNotFoundException;

	/**
	 * Method will return the Service corresponding to the passed channel number
	 * from corresponding source database. Note: Application shows the list
	 * together (BAT+ONS+FAV) and overlap the channel number should not be
	 * allow.
	 *
	 * @param channelNumber
	 *            Channel number of the service.
	 * @param sourceType
	 *            Source database type.
	 * @param findNearestService
	 *            true, indicates that when user DCA’s a service number and that
	 *            service does not exist in the service list, Engine finds the
	 *            nearest service to the user entered service number. <br>
	 *            false, indicates to disable the above flexibility and the
	 *            method works same as {@link #getService(int, int)}
	 * @see SIManager#SOURCE_FAVOURITE
	 * @see SIManager#SOURCE_BROADCASTER
	 * @return return Service object from channel number.
	 * @throws ServiceNotFoundException
	 */
	public abstract Service getService(int channelNumber, int sourceType,
			boolean findNearestService) throws ServiceNotFoundException;

	/**
	 * Method returns the event list from the service(located by service
	 * locator) which was filtered on event filter.
	 *
	 * @param svcLoc
	 *            is the locator of the service.
	 * @param filter
	 *            for the event list creation
	 * @return an Event list from the service and after applying the filter.
	 * @throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 * @throws InvalidEventFilterException
	 *             thrown if event filter is invalid
	 */
	public abstract EventList getServiceEventList(ServiceLocator svcLoc,
			EventFilter filter) throws InvalidLocatorException,
			InvalidEventFilterException;

	/**
	 * Method returns the event from the service(located by service locator)
	 * which was filtered on event filter.
	 *
	 * @param svcLoc
	 *            is the locator of the service.
	 * @param filter
	 *            for the event list creation
	 * @return an Event list from the service and after applying the filter.
	 * @throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 * @throws InvalidEventFilterException
	 *             thrown if event filter is invalid
	 */
	public abstract Event getServiceEvent(ServiceLocator svcLoc,
			EventFilter filter) throws InvalidLocatorException,
			InvalidEventFilterException;

	/**
	 * Method returns the Event from the event locator passed.
	 *
	 * @param evtLoc
	 *            is the locator of the event.
	 * @return an event which was retrervied from the event locator.
	 * @throws InvalidLocatorException
	 *             thrown if Locator Object is invalid.
	 */
	public abstract Event getServiceEvent(EventLocator evtLoc)
			throws InvalidLocatorException;

	/**
	 * Gets the mosaic service information from the service locator passed.
	 *
	 * @param svcLoc
	 *            is the Service Locator.
	 * @return MosaicServiceInfo Object that contains the mosaic service
	 *         information
	 * @throws InvalidLocatorException
	 *             ---- This exception will be thrown if this method unable to
	 *             create the Mosaic Service Info object with the service
	 *             locator passed as an argument.
	 */
	public abstract MosaicServiceInfo getMosaicServiceInfo(ServiceLocator svcLoc)
			throws InvalidLocatorException;

	/**
	 * This method gives the locator of the service of the linkage type and
	 * table type specified.
	 *
	 * @param tableType
	 *            TABLE_TYPE_BAT /TABLE_TYPE_NIT only supported
	 * @param linkageType
	 *            0x00 reserved for future use , 0x01 information service , 0x02
	 *            EPG service , 0x03 CA replacement service , 0x04 TS containing
	 *            complete Network/Bouquet SI , 0x05 service replacement service
	 *            , 0x06 data broadcast service , 0x07 RCS Map , 0x08 mobile
	 *            hand-over , 0x09-0x7F reserved for future use , 0x80-0xFE user
	 *            defined , 0xFF reserved for future use
	 * @param linkageType
	 *		0x00			reserved for future use ,
	 *		0x01			information service ,
	 *		0x02			EPG service ,
	 *		0x03			CA replacement service	,
	 *		0x04			TS containing complete Network/Bouquet SI ,
	 *		0x05			service replacement service	 ,
	 *		0x06			data broadcast service	,
	 *		0x07			RCS Map	  ,
	 *		0x08			mobile hand-over ,
	 *		0x09-0x7F		reserved for future use	,
	 *		0x80-0xFE		user defined ,
	 * @return Service locater
	 * @throws ServiceNotFoundException
	 *             If the likage not found in the NIT/BAT
	 * @throws InvalidParameterException
	 *             If the table id is not supported
	 *
	 */
	public abstract Locator getLinkageService(int tableType, int linkageType)
			throws ServiceNotFoundException, InvalidParameterException;

	/**
	 * This method gives the list of <code>LinkageServices</code> of the
	 * requested linkage type and table type specified.
	 * 
	 * @param obj
	 *            if the table type is NIT or BAT the input should be Integer obj
	 *            containing Network ID or Bouquet ID. If the table type is SDT
	 *            then the input should be DVBServiceLocator obj containing the
	 *            service reference and if the table type is EIT then the input
	 *            should be DVBEventLocator object containing event reference.
	 * @param tableID
	 *            NIT_TABLE_ID/BAT_TABLE_ID/SDT_TABLE_ID/EIT_PF_TABLE_ID only
	 *            supported
	 * @param linkageType
	 *            0x00 reserved for future use , 0x01 information service , 0x02
	 *            EPG service , 0x03 CA replacement service , 0x04 TS containing
	 *            complete Network/Bouquet SI , 0x05 service replacement service
	 *            , 0x06 data broadcast service , 0x07 RCS Map , 0x08 mobile
	 *            hand-over , 0x09-0x7F reserved for future use , 0x80-0xFE user
	 *            defined , 0xFF reserved for future use
	 * @return array of LinkageService objects.
	 * @throws ServiceNotFoundException
	 *             if the linkage service is not found in the specified table type.
	 * @throws IllegalArgumentException
	 *             when the linkage type is invalid  or the table id type not supported 
	 *             or the object passed is either NULL or not valid for the given table type. 
	 * @see {@link #getLinkageService(int, int)}.
	 */

	public abstract LinkageService[] getLinkageServices(
			Object linkageRequestInfo, int tableID, int linkageType)
			throws ServiceNotFoundException, IllegalArgumentException;

	/**
	 * This method gives the list of <code>LinkageService</code> of the
	 * requested linkage type and table type specified.
	 *
	 * @param tableType
	 *            Only below Table type can be supported:- <br>
	 *            <p>
	 *            1. {@link SITablSITableIdentifierseIdentifiers#NIT_TABLE_ID}
	 *            </p>
	 *            <p>
	 *            2. {@link SITablSITableIdentifierseIdentifiers#BAT_TABLE_ID}
	 *            </p>
	 *            <p>
	 *            3. {@link SITablSITableIdentifierseIdentifiers#SDT_TABLE_ID}
	 *            </p>
	 *            <p>
	 *            4.
	 *            {@link SITablSITableIdentifierseIdentifiers#EIT_PF_TABLE_ID}
	 *            </p>
	 * @param linkageType
	 *            0x00 reserved for future use , 0x01 information service , 0x02
	 *            EPG service , 0x03 CA replacement service , 0x04 TS containing
	 *            complete Network/Bouquet SI , 0x05 service replacement service
	 *            , 0x06 data broadcast service , 0x07 RCS Map , 0x08 mobile
	 *            hand-over , 0x09-0x7F reserved for future use , 0x80-0xFE user
	 *            defined , 0xFF reserved for future use
	 * @return array of LinkageService objects.
	 * @throws ServiceNotFoundException
	 *             if the linkage service is not found in the specified table
	 *             type.
	 * @throws IllegalArgumentException
	 *             If the table id type not supported or the linkage type is
	 *             invalid.
	 * @see {@link #getLinkageService(int, int)}.
	 */
	public abstract LinkageService[] getLinkageServices(int tableType,
			int linkageType) throws ServiceNotFoundException,
			IllegalArgumentException;

	/**
	 * This method gives the descriptor of the linkage type and table type
	 * specified.
	 *
	 * @param tableType
	 *            TABLE_TYPE_BAT /TABLE_TYPE_NIT only supported
	 * @param linkageType
	 *            0x00 reserved for future use , 0x01 information service , 0x02
	 *            EPG service , 0x03 CA replacement service , 0x04 TS containing
	 *            complete Network/Bouquet SI , 0x05 service replacement service
	 *            , 0x06 data broadcast service , 0x07 RCS Map , 0x08 mobile
	 *            hand-over , 0x09-0x7F reserved for future use , 0x80-0xFE user
	 *            defined , 0xFF reserved for future use
	 * @return Linkage Descriptor
	 * @throws ServiceNotFoundException
	 *             If the linkage not found in the NIT/BAT
	 * @throws IllegalArgumentException
	 *             If the table id is not supported
	 *
	 */
	public abstract byte[] getLinkageDescriptor(int tableType, int linkageType)
			throws ServiceNotFoundException, IllegalArgumentException;

	/**
	 * Method to find the change in any Table or might be general query for any
	 * update

	 * Method to find the change in any Table or might be general query for any
	 * update
	 *
	 * @see Interface UpdateQueryType
	 *
	 * @param  mode
	 *          Update Query Mode
	 * @see UpdateQueryType#BAT_SERVICE_LIST
	 * @see UpdateQueryType#NIT_VERSION_CHANGE_FOR_MFN_SCAN
     *@see UpdateQueryType#BROADCASTER_SERVICE_LIST
     *
     * @return  true if list get updated
	 *          false if list not get updated
	 *
	 * @throws InvalidParameterException
	 *             Exception will be thrown if the request is not valid
	 *			   parameter
	 */

	public abstract boolean getUpdateStatus(int type)
			throws InvalidParameterException;


	/**
	 * Method to reset the getUpdateStatus
	 *
	 *
	 * @see Interface UpdateQueryType
	 *
	 * @param  mode
	 * @param mode
	 *            Update Query Mode
	 * @see UpdateQueryType#BAT_SERVICE_LIST
	 * @see UpdateQueryType#NIT_VERSION_CHANGE_FOR_MFN_SCAN
	 * @see UpdateQueryType#BROADCASTER_SERVICE_LIST
	 *
	 * @return  void
	 *
	 *
	 * @return void
	 *
	 * @throws InvalidParameterException
	 *             Exception will be thrown if the request is not valid
	 *             Exception will be thrown if the request is not valid
	 *             parameter
	 */
	public abstract void resetUpdateStatus(int type)
			throws InvalidParameterException;

	/**
	 * Method to Register a listener to get EIT storage complete notification
	 *
	 * @param listener
	 * @see com.nds.epg.si.event.EITStorageStatusListener
	 *
	 *
	 * @throws FeatureNotSupportedException
	 *             This runtime exception will be thrown if
	 *             This runtime exception will be thrown if EIT storage is not
	 *             supported.
	 */
	public abstract void registerEITStorageStatusListener(
			EITStorageStatusListener listener);

	/**
	 * Method to DeRegister EITStorageStatusListener
	 *
	 * @param listener
	 * @see com.nds.epg.si.event.EITStorageStatusListener
	 *
	 * @see com.nds.epg.si.event.EITStorageStatusListener
	 *
	 * @throws FeatureNotSupportedException
	 *             This runtime exception will be thrown if
	 *             This runtime exception will be thrown if EIT storage is not
	 *             supported.
	 */
	public abstract void deRegisterEITStorageStatusListener(
			EITStorageStatusListener listener);

	/**
	 * Method to initiate the EIT storage in (Flash File System) FFS. This
	 * method should be called as part of update task.
	 *
	 * @return void
	 *
	 * @throws FeatureNotSupportedException
	 *             This runtime exception will be thrown if EIT storage is not
	 *             supported.

	 *
	 * @return  void
	 *
	 *             This runtime exception will be thrown if
	 */
	public abstract void initiateEITStorage();

	/**
	 * Method to Register a listener to get EITsc Scan Status/Error notification
	 *
	 * @param listener
	 * @see com.nds.epg.si.event.EITscScanStatusListener
	 */
	public abstract void registerEITscScanStatusListener(
			EITscScanStatusListener listener);

	/**
	 * Method to DeRegister EITscScanStatusListener
	 *
	 * @param listener
	 * @see com.nds.epg.si.event.EITscScanStatusListener
	 */
	public abstract void deRegisterEITscScanStatusListener(
			EITscScanStatusListener listener);

	/**
	 * Method to start the EIT-Sc Scan. This method should be called as part of
	 * update task.
	 *
	 * @return int
	 */
	public abstract int startEitScScan();

	/**
	 * Method to stop the EIT-Sc Scan. This method should be called as part of
	 * update task.
	 *
	 * @return int
	 */
    public abstract int stopEitScScan();

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	/**
	* Method to register for listening to service tuneback callback notifications
	* This method will inform EPG when the current viewing slot ends without
	* any channel change
	*
	* @param listener -
	*			   listener, through which application will be notified about the
	*			   service tuneback after the slot end time.
	*
	* @see com.nds.epg.si.service.ServiceTunebackStatusListener
	*/
	public abstract void registerServiceTunebackStatusListener(
			ServiceTunebackStatusListener listener);

	/**
	* Method to deregister for service tuneback callback notifications.
	*
	* @param listener
	*			   listener, through which application will be notified about the
	*			   service tuneback after the slot end time.
	*
	* @see com.nds.epg.si.service.ServiceTunebackStatusListener
	*/
	public abstract void deRegisterServiceTunebackStatusListener(
			ServiceTunebackStatusListener listener);

	/**
	* Method to set Switched service data. This method will inform EPG
	* when the current viewing slot ends with out any channel change.
	*
	* @param switchSerInfo -
	*              SwitchedServiceInfo object where the tuneback monitor to happen.
	*/
  	public abstract void setSwitchedServiceData(SwitchedServiceInfo switchSerInfo);

	/**
	* Method to get the currently applicable campaign promo text (schema-2
	* PromoText block), already pre-filtered natively by applicable profile
	* id, box language and active time window.
	*
	* @return PromoTextInfo object containing the matching promo text.
	*
	* @throws DataNotAvailableException if no promo text block is applicable.
	*
	* @see com.nds.epg.si.PromoTextInfo
	*/
	public abstract PromoTextInfo getPromoTextInfo()
			throws DataNotAvailableException;
//[FEATURE_CHANNEL_SEGMENTATION_END]//

	/**
	 * Method will return the first Service from broadcaster network.
	 *
	 * @param int serviceType is the type of service (e.g. TV or Radio etc).
	 *
	 * @return returns service object.
	 * @throws ServiceNotFoundException
	 *             If the service is not found.
	 */
	public abstract Service getFirstBroadcasterNetworkService(int serviceType)
			throws ServiceNotFoundException;

	/**
     *  This interface is used to get the service from the given table ID(NIT/BAT/SDT).This interface directly queries Middleware API
     *  and the result in returned parsing the Middleware cached table.
     *
	 * This interface is used to get the service from the given table
	 * ID(NIT/BAT/SDT).This interface directly queries Middleware API and the
	 * result in returned parsing the Middleware cached table.
	 *
	 * @param tableId
	 *            The table from which the service locator is needed
	 * @param serviceType
	 *            The type of service e.g. TV or Radio etc
	 * @param index
	 *            Index in the table for which the service is required
	 * @return Service object corresponding to this index from the given table .
	 * @throws InvalidParameterException
	 *             If invalid parameters are passed
	 * @throws ServiceNotFoundException
	 *             If failed to find the service.
	 */

   public abstract Service getBroadcasterNetworkService(int tableId, int serviceType, int index)
	throws InvalidParameterException,ServiceNotFoundException;

   	/**
	 * Method will add the Service List update listener. The listener will be
	 * notified upon update of Service list. Note: Engine will notify service
	 * list update, considering the tables (Only NIT,BAT & NIT Both) based on
	 * Client configuration.
	 *
	 * @param listener
	 *            - Interface implemented by JEPG to monitor Service List
	 *            Update.
	 * @see com.nds.epg.si.ServiceListUpdateListener
	 *
	 * @throws IllegalArgumentException
	 *             - If listener object passed by JEPG is null.
	 */
	public abstract void addServiceListUpdateListener(
			ServiceListUpdateListener listener)
			throws java.lang.IllegalArgumentException;

	 /**
	 * Method will remove the Service List Update listener.
	 *
	 * @param listener
	 *            - Interface implemented by JEPG to monitor Service List
	 *            Update.
	 * @see com.nds.epg.si.ServiceListUpdateListener
	 *
	 * @throws IllegalArgumentException
	 *             - If listener object passed by JEPG is null.
	 */
	public abstract void removeServiceListUpdateListener(
			ServiceListUpdateListener listener)
    		throws java.lang.IllegalArgumentException;
	
	/**
	 * Method to create the <code>SIMetadataProvider</code> object.
	 * 
	 * <p>
	 * <code>SIMetadataProvider</code> object can be used to set information
	 * that is associated with request object like property type, and
	 * <code>SIMetadataRequestListener</code>.
	 * </p>
	 *  
	 *  This doesnot support more than one request.
	 *  
	 * @return {@link SIMetadataProvider}.
	 * 
	 */
	public abstract SIMetadataProvider getSIMetadataProvider();

	/**
	 * This method returns the service list update event based on the input
	 * param source. For ex: - if source is being passed HOME_Network then
	 * method returns corresponding last status and table mask.<br>
	 * 
	 * <b>NOTE</b> Currently this API is only supported for source type
	 * HOME_NETWORK and it throws IllegalArgumentException if source type is
	 * being passed anything other then HOME_NETWORK. This API can support for
	 * other source type as well in future if required
	 * 
	 * <p>
	 * <code>ServiceListUpdateEvent</code> object gives the below info: <br>
	 * <ol>
	 * <li>Source of the service list update event</li>
	 * <li>Status of the service list update event</li>
	 * <li>Table Mask type of the service list update event</li>
	 * <p>
	 * <b>Status can be:
	 * <ol>
	 * <li> {@link ServiceListUpdateEvent#STATUS_TIME_OUT}</li>
	 * <li> {@link ServiceListUpdateEvent#STATUS_SUCCESS}</li>
	 * <li> {@link ServiceListUpdateEvent#STATUS_NOT_AVAILABLE}</li>
	 * </ol>
	 * <p>
	 * <b>Source can be:
	 * <ol>
	 * <li> {@link ServiceListUpdateEvent#SOURCE_HOME_NETWORK}</li>
	 * <li> {@link ServiceListUpdateEvent#SOURCE_FAVOURITE}</li>
	 * <li> {@link ServiceListUpdateEvent#SOURCE_OTHER_NETWORK}</li>
	 * </ol>
	 * <p>
	 * <b>Table id can be:
	 * <ol>
	 * <li> {@link SIManager#NIT_TABLE_ID_MASK}</li>
	 * <li> {@link SIManager#NIT_TABLE_ID_MASK} |
	 * {@link SIManager#BAT_TABLE_ID_MASK}</li>
	 * </ol>
	 * </ol>
	 * </p>
	 * </p>
	 * 
	 * @param source
	 * 
	 * @throws IllegalArgumentException
	 *             - If source is other than SOURCE_HOME_NETWORK.
	 * 
	 * @return {@link ServiceListUpdateEvent}.
	 */
	public abstract ServiceListUpdateEvent getServiceListUpdateEvent(int source);

	/**
	 * This method is used to determine whether services are available for the
	 * frontEndType specified by application.
	 * 
	 * @param frontEndType
	 *            frontEndType can be SATELLITE/IP/CABLE/TERRESTRIAL.<br>
	 *            <p>
	 *            1. {@link FrontEndType#SATELLITE}
	 *            </p>
	 *            <p>
	 *            2. {@link FrontEndType#IP}
	 *            </p>
	 *            <p>
	 *            3. {@link FrontEndType#CABLE}
	 *            </p>
	 *            <p>
	 *            4. {@link FrontEndType#TERRESTRIAL}
	 *            </p>
	 * 
	 * @return boolean - true or false. Availability of services for the
	 *         specified frontEndType.
	 * 
	 * @throws IllegalArgumentException
	 *             if frontEndType in invalid. i.e. either less than
	 *             FrontEndType.SATELLITE or greater than
	 *             FrontEndType.TERRESTRIAL.<br>
	 * 
	 *             <b>NOTE:</b>For non-hybrid use case, if application passes
	 *             frontEndType which is not the actual box front end type, then
	 *             isServiceListAvailable will be returned as false.
	 */
	public abstract boolean isServiceListAvailable(final int frontEndType);

	/**
	 * This method is used to get the Stream_Content for a particular service or
	 * event, This is currently supported only for SDT.
	 * 
	 * @param requestInfoObject
	 *            : Service or event object for which the descriptor has to be
	 *            returned tableID : Descriptor table ID SDT, NIT, BAT, EIT
	 * 
	 * @return short - Stream_Content returned.
	 * 
	 * @throws FeatureNotSupportedException
	 *             : If the table type is other than SDT, this exception will be
	 *             thrown
	 * 
	 * @throws IllegalArgumentException
	 *             : For SDT Table if the requestInfoObject is not service
	 *             object this exception will be thrown.
	 * 
	 * @throws DataNotAvailableException
	 *             : If the data, stream_content is not available from SDT, this
	 *             exception will be thrown.
	 */
	public abstract short getStreamContent(final Object requestInfoObject,
			final int tableID) throws DataNotAvailableException;

	/**
	 * This method is used to get the Component_Type for a particular service or
	 * event, This is currently supported only for SDT.
	 * 
	 * @param requestInfoObject
	 *            : Service or event object for which the descriptor has to be
	 *            returned tableID : Descriptor table ID SDT, NIT, BAT, EIT
	 * 
	 * @return short - Component_type returned.
	 * 
	 * @throws FeatureNotSupportedException
	 *             : If the table type is other than SDT, this exception will be
	 *             thrown
	 * 
	 * @throws IllegalArgumentException
	 *             : For SDT Table if the requestInfoObject is not service
	 *             object this exception will be thrown.
	 * 
	 * @throws DataNotAvailableException
	 *             : If the data, Component_type is not available from SDT, this
	 *             exception will be thrown.
	 */
	public abstract short getComponentType(final Object requestInfoObject,
			final int tableID) throws DataNotAvailableException;
}
