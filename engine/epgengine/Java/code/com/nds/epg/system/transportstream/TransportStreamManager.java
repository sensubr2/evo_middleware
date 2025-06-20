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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  TransportStreamManager.java                         	*
 *  Author              :  Raghu G  	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.15  $$Author:   pramodk  $$Date:   Jul 06 2007 14:29:10  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.core.epg.system.transportstream.TransportStreamManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.Locator;

/**
 * TransportStreamManager class is a singleton class that manages the several
 * TransportStream configurations available through a TransportStreamList
 */
public abstract class TransportStreamManager {

	/**
	 * Tuner ID for Tuner 1
	 */
	public static final byte TUNER_1 = 0;

	/**
	 * Tuner ID for Tuner 2
	 */
	public static final byte TUNER_2 = 1;

	/**
	 * Tuner ID for Tuner 3
	 */
	public static final byte TUNER_3 = 2;

	/**
	 * Tuner ID for Tuner 4
	 */
	public static final byte TUNER_4 = 3;
	
	/**
	 * Tuner ID for Tuner 5
	 */
	public static final byte TUNER_5 = 4;
	
	/**
	 * Tuner ID for Tuner 6
	 */
	public static final byte TUNER_6 = 5;
	
	/**
	 * Tuner ID for Tuner 7
	 */
	public static final byte TUNER_7 = 6;
	
	/**
	 * Tuner ID for Tuner 8
	 */
	public static final byte TUNER_8 = 7;
	/**
	 * Max Tuners allowed
	 */
	public static final int MAX_TUNERS = 8;

	/**
	 * Scans start from the given start frequency of the given transport stream
	 * and increments the frequencies till end frequency is reached
	 */
	// public static final int STEP_SCAN = 2;
	/**
	 * Register for all notification of the other network search.
	 */
	public static final int REGISTER_ALL_NOTICIATIONS = 0;

	/**
	 * TS Buffer HIGH Threshold reached notification
	 */
	public static final byte TS_BUFFER_HIGH_THRESHOLD = 1;

	/**
	 * TS Buffer LOW Threshold reached notification
	 */
	public static final byte TS_BUFFER_LOW_THRESHOLD = 0;

	/**
	 * Source for entry point list is NVRAM
	 */
	public static final int ENTRY_POINT_LIST_SRC_NVRAM = 0;

	/**
	 * Source for entry point list is Client.h
	 */
	public static final int ENTRY_POINT_LIST_SRC_CLIENT = 1;
	
	/*
	 * Instance of TransportManager
	 */
	private static TransportStreamManager _Instance = null;

	/**
	 * Protected constructor to ensure no one can create an instance
	 *
	 */
	protected TransportStreamManager() {
		/* Default constructor */
	}

	/**
	 * This class is a singleton, so do not allow access to constructor but do
	 * offer a getInstance method
	 *
	 * @return A reference to an object of the implementation class
	 */
	public static TransportStreamManager getInstance() {

		if (_Instance == null) {
			_Instance = new TransportStreamManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to register the listener for handling signal locking events.
	 *
	 * @param tunerID
	 *            If registered for box signal status, tuner id in this method
	 *		  shouldn't be referred by application.
	 *
	 *		  If registered for signal monitoring, tunerID should be
	 *            referred.
	 *
	 * @param SignalLockStatus
	 *            If the listener is registered for box signal status(i.e., live
	 *            signal status), then the current decoding signal lock status
	 *            will be notified with tunerID as 0.
	 *
	 *            If the listener is registered for signal monitoring purpose,
	 *            then the corresponding signal lock status will be notified
	 *            with valid tuner ID.
	 *
	 * @throws InvalidParameterException
	 *             Invalid tunerId or Signal Lock Status
	 */
	public abstract void registerSignalListener(byte tunerID,
			SignalLockStatusListener signalLockStatus)
			throws InvalidParameterException;

	/**
	 * Method to register the listener for signal strength/quality events. Note:
	 * For succesful monitoring of the signal strength, there should be no
	 * active recordings/playback. For live signal testing, the application need
	 * not stop any active streams.
	 *
	 * @param tuner
	 *            ID, SignalQuality
	 *
	 * @throw InvalidParameterException Invalid Tuner
	 */
	public abstract void registerSignalListener(byte tunerID,
			SignalQualityListener signalQuality)
			throws InvalidParameterException;

	/**
	 * Method to register the listener for signal strength/quality extended
	 * events. Note: For succesful monitoring of the signal strength, there
	 * should be no active recordings / playback. For live signal testing, the
	 * application need not stop any active streams.
	 *
	 * @param tunerID,
	 *            signalQualityEx
	 *
	 * @throw InvalidParameterException Invalid Tuner
	 */
	public abstract void registerSignalListener(byte tunerID,
			SignalQualityExListener signalQualityEx)
			throws InvalidParameterException;

	/**
	 * This Method is used to register listener for signal monitoring information.
	 *
	 * @param int signalSource -SignalMonitoring will be enabled based on this mask
	 *        value.Possible combination of mask are
	 *        <p>
	 *        1) Only mask value of Stream Type
	 *		  	 Ex:SignalInformationListener.STREAM_TYPE_LIVE
	 *        </p>
	 *        <p>
	 *        2) Only mask value of frontend type associated with Tuner id
	 *		  	 Ex:SignalInformationListener.FRONT_END_SATELLITE |
	 *			 SignalInformationListener.TUNER_ID_1
	 *        </p>
	 *        <p>
	 *        3) Only Mask value of Tuner ID
	 *			Ex:SignalInformationListener.TUNER_ID_1
	 *        </p>
	 * @param SignalInformationListener - This listener object is used to notify
	 *        the signal information.
	 * @see Also:com.nds.epg.system.transportstream.SignalInformationListener.
	 *
	 * @throws InvalidParameterException
	 *             The Exception will be thrown ,If monitoring Type is invalid.
	 */
	public abstract void addSignalInformationListener(int signalSource,
			SignalInformationListener listener)
			throws InvalidParameterException;

	/**
	 * Starts monitoring the available tuners for signal quality and strength.
	 * <p>
	 * NOTE: It is mandatory that there no active streams while monitoring for
	 * signal quality. While monitoring for live signal testing, the application
	 * need not stop any active streams.
	 * </p>
	 *
	 * @param tunerID
	 *            tuner ID of the tuner which is to be monitored
	 * @throws TransportStreamException
	 *             SIGNAL_QUALITY_MONITORING_FAILED
	 * @throws InvalidParameterException
	 *             Invalid Tuner
	 */
	public abstract void startSignalQualityMonitoring(byte tunerID)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Stops the monitoring of the signal quality and strength.
	 *
	 * @param tunerID
	 *            tuner ID of the tuner which is to be monitored
	 * @throws TransportStreamException
	 *             SIGNAL_QUALITY_MONITORING_FAILED
	 * @throws InvalidParameterException
	 *             Invalid Tuner
	 */
	public abstract void stopSignalQualityMonitoring(byte tunerID)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Starts monitoring the available tuners for bit error rate, signal
	 * quality, strength and carrier noise ratio.
	 * <p>
	 * NOTE: It is mandatory that there is no active streams while monitoring
	 * for signal quality. While monitoring for live signal testing, the
	 * application need not stop any active streams.
	 * </p>
	 *
	 * @param tunerID
	 *            tuner ID of the tuner which is to be monitored
	 * @throws TransportStreamException
	 *             SIGNAL_QUALITY_EX_MONITORING_FAILED
	 * @throws InvalidParameterException
	 *             Invalid Tuner
	 */
	public abstract void startSignalQualityExMonitoring(byte tunerID)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Stops the monitoring of bit error rate, signal quality, strength and
	 * carrier noise ratio.
	 *
	 * @param tunerID
	 *            tuner ID of the tuner which is to be monitored
	 * @throws TransportStreamException
	 *             SIGNAL_QUALITY_EX_MONITORING_FAILED
	 * @throws InvalidParameterException
	 *             Invalid Tuner
	 */
	public abstract void stopSignalQualityExMonitoring(byte tunerID)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * This Method is used to start monitoring the signal information on a
	 * stream or a tuner associated with frontEnd Type
	 *
	 * @param int signalSource -SignalMonitoring will be enabled based on this
	 *        mask value.Possible combination of mask are
	 *        <p>
	 *        1) Only mask value of Stream Type
	 *        Ex:SignalInformationListener.STREAM_TYPE_LIVE
	 *        </p>
	 *        <p>
	 *        2) Only mask value of frontend type associated with Tuner id
	 *        Ex:SignalInformationListener.FRONT_END_SATELLITE |
	 *        SignalInformationListener.TUNER_ID_1
	 *        </p>
	 *        <p>
	 *        3) Only Mask value of Tuner ID
	 *        Ex:SignalInformationListener.TUNER_ID_1
	 *        </p>
	 *
	 * @see Also:com.nds.epg.system.transportstream.SignalInformationListener.
	 *
	 * @throws TransportStreamException
	 *             The Exception will be thrown ,If operation is failed.
	 * @throws InvalidParameterException
	 *             The Exception will be thrown ,If monitoring Type is invalid.
	 */
	public abstract void startSignalInformationMonitoring(int signalSource)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * This Method is used to start monitoring the signal information by locator
	 * on a tuner associated with frontEnd Type. If there is a xconnection
	 * associated with the tuner then signal monitoring will be started for the
	 * existing xconnection. If monitoring is to be performed with different
	 * parameter, then the application should close all exiting xconnection
	 * associations before calling this function.
	 * 
	 * {@link #stopSignalInformationMonitoring} method should be called to stop
	 * monitoring
	 * 
	 * @param signalSource
	 *            SignalMonitoring will be enabled based on this mask
	 *            value.Possible combination of mask are
	 *            <p>
	 *            1) Only mask value of Stream Type Ex:
	 *            {@link SignalInformationListener#STREAM_TYPE_LIVE}
	 *            </p>
	 *            <p>
	 *            2) Only mask value of frontend type associated with Tuner id
	 *            Ex: {@link SignalInformationListener#FRONT_END_SATELLITE} |
	 *            {@link SignalInformationListener#TUNER_ID_1}
	 *            </p>
	 *            <p>
	 *            3) Only Mask value of Tuner ID Ex:
	 *            {@link SignalInformationListener#TUNER_ID_1}
	 *            </p>
	 * @param locator
	 *            locator Locator Information for which tuner monitoring is to
	 *            be done. Currently only
	 *            {@link com.nds.epg.si.service.ServiceLocator} is supported.
	 * 
	 * @see com.nds.epg.system.transportstream.SignalInformationListener
	 * 
	 * @throws TransportStreamException
	 *             The Exception will be thrown if start monitoring fails.
	 * @throws IllegalArgumentException
	 *             The Exception will be thrown if the locator object is null or
	 *             invalid signalSource or for locator other than Service
	 *             Locator
	 * @note locator value will be considered only in the case of frontend type
	 *       based monitoring.
	 */
	public abstract void startSignalInformationMonitoring(int signalSource,
			Locator locator) throws TransportStreamException,
			IllegalArgumentException;

	/**
	 * This Method is used to start monitoring the signal information by
	 * delivery descriptor on a tuner associated with frontEnd Type. If there is
	 * a xconnection associated with the tuner then signal monitoring will be
	 * started for the existing xconnection. If monitoring is to be performed
	 * with different parameter, then the application should close all exiting
	 * xconnection associations before calling this function.
	 *
	 * {@link #stopSignalInformationMonitoring} method should be called to stop
	 * monitoring
	 *
	 * @param signalSource
	 *            SignalMonitoring will be enabled based on this mask
	 *            value.Possible combination of mask are
	 *            <p>
	 *            1) Only mask value of Stream Type Ex:
	 *            {@link SignalInformationListener#STREAM_TYPE_LIVE}
	 *            </p>
	 *            <p>
	 *            2) Only mask value of frontend type associated with Tuner id
	 *            Ex: {@link SignalInformationListener#FRONT_END_SATELLITE} |
	 *            {@link SignalInformationListener#TUNER_ID_1}
	 *            </p>
	 *            <p>
	 *            3) Only Mask value of Tuner ID Ex:
	 *            {@link SignalInformationListener#TUNER_ID_1}
	 *            </p>
	 * @param deliveryDescriptor
	 *            deliveryDescriptor deliveryDescriptor Information for which
	 *            tuner monitoring is to be done.
	 *
	 * @see com.nds.epg.system.transportstream.SignalInformationListener
	 *
	 * @throws TransportStreamException
	 *             The Exception will be thrown if start monitoring fails.
	 * @throws IllegalArgumentException
	 *             The Exception will be thrown if the deliveryDescriptor object
	 *             is null.
	 *
	 * @note Support for delivery descriptor based monitoring is not available
	 *       at the moment.
	 */
	public abstract void startSignalInformationMonitoring(int signalSource,
			DeliveryDescriptor deliveryDescriptor)
			throws TransportStreamException, IllegalArgumentException;

	/**
	 * This method is used to stop monitoring the signal information on a stream
	 * or a tuner associated with frontEnd Type.
	 *
	 * @param int signalSource -SignalMonitoring will be enabled based on this
	 *        mask value.
	 * @throws TransportStreamException
	 *             The Exception will be thrown ,If operation is failed.
	 * @throws InvalidParameterException
	 *             The Exception will be thrown ,If monitoring Type is invalid.
	 */
	public abstract void stopSignalInformationMonitoring(int signalSource)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Method to deregister the listener for handling signal lock events.
	 *
	 * @param TunerID
	 *
	 * @param SignalLockStatus
	 *
	 * @throws InvalidParameterException
	 */
	public abstract void deRegisterSignalListener(byte tunerID,
			SignalLockStatusListener signalLockStatus)
			throws InvalidParameterException;

	/**
	 * Method to deregister the listener for signal strength events.
	 *
	 * @param tunerId,
	 *            SignalLockStatus
	 *
	 * @throws InvalidParameterException
	 */
	public abstract void deRegisterSignalListener(byte tunerID,
			SignalQualityListener signalLockStatus)
			throws InvalidParameterException;

	/**
	 * Method to deregister the listener for signal strength extended events.
	 *
	 * @param tunerId,
	 *            signalQualityEx
	 *
	 * @throws InvalidParameterException
	 */
	public abstract void deRegisterSignalListener(byte tunerID,
			SignalQualityExListener signalQualityEx)
			throws InvalidParameterException;

	/**
	 * Method to deregister the listener for monitoring of signal information on
	 * a stream or a Tuner associated with front-End type.
	 *
	 * @param int signalSource -SignalMonitoring will be enabled based on this
	 *        mask value.
	 * @param SignalInformationListener
	 *            listener is used to notify the Signal information .
	 *            <p>
	 * @throws TransportStreamException
	 *             The Exception will be thrown ,If operation is failed.
	 *             </p>
	 * @see Also: com.nds.epg.system.transportstream.SignalInformationListener.
	 */
	public abstract void removeSignalInformationListener(int signalSource,
			SignalInformationListener listener)
			throws InvalidParameterException;

	/**
	 * Get the last notified box signal status. This signal status is not
	 * specific to tuner, so tuner id in this method shouldn't be referred by
	 * application.
	 *
	 * This Api returns box signal status regardless of tuner ID.
	 *
	 * @see TunerStatus in com.nds.epg.system.transportstream package
	 *
	 * @param tunerID
	 *            tuner number
	 * @return Returns the tuning status of the given tuner
	 * @throws TransportStreamException
	 *             when the status is not available.
	 * @throws InvalidParameterException
	 *             if the tuner id is invalid
	 */
	public abstract int getTunerStatus(byte tunerID)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Get the current tuning status.
	 * It will not give the box status, it gives the middleware status.
	 *
	 * @see TunerStatus in com.nds.epg.system.transportstream package
	 *
	 * @param None
	 *
	 * @return Returns the tuning status.
	 * @throws TransportStreamException
	 *			   when the status is not available.
	 */
	public abstract int getCurrentTunerStatus()
			throws TransportStreamException;

	/**
	 * Select the TransportStream to which the given tuner has to be tuned to
	 *
	 * @param tunerID
	 *            represents which tuner is to be used
	 * @param TS
	 *            represents the <code>TransportStream</code> object that the
	 *            tuner has to be tuned to
	 *
	 * @throws InvalidParameterException
	 *             Invalid Tuner
	 * @throws TransportStreamException
	 *             when the status is not available.
	 */
	public abstract void selectTransportStream(byte tunerID, TransportStream TS)
			throws InvalidParameterException, TransportStreamException;

	/**
	 * Store the given delivery descriptor as a registered secondary delivery
	 * descriptor. Currently in hybrid mode, selectTransportStream()
	 * (APIManualTune()) is invoked for both front ends. Null consumer will be
	 * created with primary front end initially. To allow middleware to create
	 * null consumer on secondary front end while primary is lost, secondary
	 * front end delivery needs to be registered with MW. Since APIManualTune()
	 * is doing multiple functionalities(including disabling schedule), it is
	 * better to handle secondary front end delivery registration in another
	 * API.
	 * 
	 * @param TS
	 *            represents the <code>TransportStream</code> object that
	 *            contains the delivery descriptor information
	 * 
	 * @throws IllegalArgumentException
	 *             Null TransportStream object
	 * @throws TransportStreamException
	 *             when the status is not available.
	 * @throws FeatureNotSupportedException
	 *             when FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST is not
	 *             enabled
	 */
	public abstract void registerSecondaryTransportStream(
			TransportStream transportStream) throws TransportStreamException;

	/**
	 * Selects the LNB Configuration
	 *
	 * @param tunerID
	 * @param lnbConfig
	 * @throws InvalidParameterException
	 *             Invalid Tuner
	 * @throws TransportStreamException
	 *             when the status is not available.
	 */
	public abstract void selectLNBConfig(byte tunerID, LNBConfig lnbConfig)
			throws InvalidParameterException, TransportStreamException;

	/**
	 * Gets the default Transport Stream that the tuner is locked to. This
	 * method gets the transport stream object for the current front end type.
	 *
	 * @return
	 */
	public abstract TransportStream getDefaultTransportStream(byte tunerID)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Method to Get default Transport Stream based on front end type passed by
	 * Application.
	 *
	 * @param frontEndType
	 *            Front end type can be SATELLITE/CABLE/IP or TERRESTRIAL.
	 * @see com.nds.epg.system.transportstream.FrontEndType
	 *
	 * @return TransportStream
	 *
	 * @throws PersistentStoreException
	 *             If the method is unable to get the transport stream params.
	 * @throws IllegalArgumentException
	 *             If front end type is invalid.
	 */
	public abstract TransportStream getDefaultTransportStream(int frontEndType)
			throws PersistentStoreException, IllegalArgumentException;

	/**
	 * Gets the index of default Transport Stream that the tuner is locked to,
	 * from the list of entry points stored in NVRAM. In case the default entry point
	 * was not found in the NVRAM list then exception will be thrown. This may happen
	 * if the tuner was locked to a TS among the list of entry points in other source
	 * like client.h
	 *
	 *@param tunerID
	 *			It can be TUNER_1/TUNER_2/TUNER_3
	 *@see com.nds.epg.system.transportstream.TransportStreamManager
	 *
	 *@throws IllegalArgumentException
	 *			If tuner id passed is not among the above mentioned values.
	 *
	 *@throws PersistentStoreException
	 *			NVRAM_GET_FAILED - if NVRAM read fails
	 *			ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_NVRAM - if default entry point is not in
	 *				the list of entry points stored in NVRAM.
	 *@see com.nds.epg.system.persistentstore.PersistentStoreException
	 *
	 * @return
	 */
	public abstract int getDefaultTransportStreamIndex(byte tunerID)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Gets the index of default Transport Stream that the tuner is locked to for a given
	 * front end type and a given entry point list source. Source can be either ENTRY_POINT_LIST_IN_NVRAM
	 * or ENTRY_POINT_LIST_IN_CLIENT. EPG can specify the source list from which default entry
	 * point need to be returned.
	 *
	 *@param frontEndType
	 *			Front end type can be SATELLITE/CABLE/IP or TERRESTRIAL
	 *@see com.nds.epg.system.transportstream.FrontEndType
	 *
	 *@param entryPointListSrc
	 *			This mentions the source of the entry points.
	 *			Entry point source can be ENTRY_POINT_LIST_SRC_NVRAM/ENTRY_POINT_LIST_SRC_CLIENT
	 *@see com.nds.epg.system.transportstream.TransportStreamManager
	 *
	 *@return integer
	 *
	 *@throws IllegalArgumentException
	 *			If front end type is invalid.
	 *@throws PersistentStoreException
	 *			NVRAM_GET_FAILED - if NVRAM read fails
	 *			ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_NVRAM - if entry point list source is passed
	 *				as ENTRY_POINT_LIST_IN_NVRAM and if default entry point is not in the list of
	 *				entry points stored in NVRAM
	 *			ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_CLIENT - if entry point list source is passed
	 *				as ENTRY_POINT_LIST_IN_CLIENT and if default entry point is not in the list of
	 *				entry points listed in client.h
	 *@see com.nds.epg.system.persistentstore.PersistentStoreException
	 */
	public abstract int getDefaultTransportStreamIndex (int frontEndType, int entryPointListSrc)
			throws PersistentStoreException, IllegalArgumentException;

	/**
	 * Method to set default TransportStream based on Front End Type. *
	 *
	 * @param index
	 *            Default Index, Engine uses this index on boot up to select the
	 *            Transport Stream for Signal Lock.
	 *
	 * @param frontEndType
	 * @see com.nds.epg.system.transportstream.FrontEndType
	 * @warning If project supports multiple Front End Type(Example SATELLITE &
	 *          IP) then Application shall call this method only for SATELLITE
	 *          as Engine stores only one startup entry point in NVRAM.
	 *          Currently for IP single entry point is supported so for IP
	 *          Engine shall select 0 index for signal lock.
	 *
	 * @param transportStream
	 *            determines the Transport Stream Object that has to be set as
	 *            the default transportStream
	 *
	 * @throws PersistentStoreException
	 *             If the method is unable to set the transport stream params
	 *             with NVRAM.
	 * @throws IllegalArgumentException
	 *             If the transport stream object is null or when transports
	 *             stream type and front end type mismatch or front end type is
	 *             invalid or when the project is hybrid (SAT & IP) and the API
	 *             is being call for the IP front end type.
	 */
	public abstract void setDefaultTransportStream(int index, int frontEndType,
			TransportStream transportStream) throws PersistentStoreException,
			IllegalArgumentException;

	/**
	 * Sets the TransportStream to which the tuner with tunerID is to be tuned
	 * to
	 *
	 * @param tunerID
	 *            determines which tuner to perform this operation on
	 * @param transportStream
	 *            determines the Transport Stream Object that has to be set as
	 *            the default transportStream
	 */
	public abstract void setDefaultTransportStream(byte tunerID, int index,
			TransportStream transportStream) throws PersistentStoreException,
			InvalidParameterException;

	/**
	 * Returns an object of TransportStreamListImpl class (which implements
	 * TransponderList)
	 */
	public abstract TransportStreamList getTransportStreamList()
			throws PersistentStoreException;
	
	
	/**
	 * To get transport stream list based on the filters provided in
	 * {@link TransportStreamFilter}
	 * 
	 * @param tsFilter
	 *            - An object of TransportStreamListFilter class
	 * @return {@link TransportStreamList} - List of Transport Streams based on
	 *         TS Filter
	 * @throws IllegalArgumentException
	 *             - If input are invalid
	 * @throws TransportStreamException 
	 *             - If Transport Stream Data are invalid(Ex- size of TS)
	 */
	public abstract TransportStreamList getTransportStreamList(
			TransportStreamFilter tsFilter) throws IllegalArgumentException, TransportStreamException;

	/**
	 * Gets the list of the several LNB Configurations used
	 *
	 * @return
	 */
	public abstract LNBConfigList getLNBConfigList()
			throws PersistentStoreException;

	/**
	 * Returns the Network Config List configured by the User It provides the
	 * Network configurations
	 *
	 * @return NetworkInfoList
	 */
	public abstract NetworkConfigList getNetworkConfigList()
			throws PersistentStoreException;

	/**
	 * @deprecated replaced by {@link #getNetworkInformationList(int)}
	 *             <p>
	 *             Returns the Network Info List configured by the User It
	 *             provides the mapping between the Satellite, Diseqc, LNB
	 *             configurations
	 *             </p>
	 * @return NetworkInfoList
	 *
	 * @throws PersistentStoreException
	 */
	public abstract NetworkInfoList getNetworkInfoList()
			throws PersistentStoreException;

	/**
	 * Returns the Network Information List configured by the User. The Network
	 * information returned is based on the network type i.e Satellite, Cable,
	 * Terrestria.
	 *
	 * @return NetworkInfoList
	 */
	public abstract NetworkInformationList getNetworkInformationList(
			int networkInfoType) throws PersistentStoreException;

	/**
	 * Save the LNBConfig Object to PersistentStore (NVRAM) at the given index
	 *
	 * @param index
	 *            index at which the LNBConfig has to be stored
	 * @throws PersistentStoreException
	 */
	public abstract void commit(int index, LNBConfig lnbConfig)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Save the NetworkConfig Object to PersistentStore (NVRAM) at the given
	 * index
	 *
	 * @param index
	 *            index at which the NetworkConfig has to be stored
	 * @throws PersistentStoreException
	 */
	public abstract void commit(int index, NetworkConfig networkConfig)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * @deprecated relpaced by {@link #commit(int, NetworkInformation)}
	 *             <p>
	 *             Save the NetworkInfo Object to PersistentStore (NVRAM) at the
	 *             given index
	 *             </p>
	 * @param index
	 * @param networkInfo
	 *
	 * @throws PersistentStoreException,
	 *             InvalidParameterException
	 */
	public abstract void commit(int index, NetworkInfo networkInfo)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Save the NetworkInfo Object to PersistentStore (NVRAM) at the given index
	 *
	 * @param index
	 * @param networkInfo
	 */
	public abstract void commit(int index, NetworkInformation networkInfo)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Saves the TransportStreamObject into the PersistentStore (NVRAM) at the
	 * given index
	 *
	 * @param index
	 * @param transportStream
	 * @throws PersistentStoreException
	 */
	public abstract void commit(int index, TransportStream transportStream)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Returns the lnb configuration object.
	 *
	 * @return @throws
	 *         TransportStreamException
	 */
	public abstract LNBConfig getLNBConfig() throws TransportStreamException;

	/**
	 * Returns the network info object of type passed by caller
	 *
	 * @param networkInfoType
	 * @return NetworkInfo
	 * @throws TransportStreamException
	 */
	public abstract NetworkInformation getNetworkInformation(int networkInfoType);

	/**
	 * Returns the network configuration object.
	 *
	 * @return @throws
	 *         TransportStreamException
	 */
	public abstract NetworkConfig getNetworkConfig()
			throws TransportStreamException;

	/**
	 * Returns the DiSeqc configuration object.
	 *
	 * @return @throws
	 *         TransportStreamException
	 */
	public abstract DiSeqcConfig getDiSeqcConfig()
			throws TransportStreamException;

	/**
	 * Returns the Network List from the Client Configuration
	 *
	 * @return @throws
	 *         TransportStreamException
	 */
	public abstract NetworkConfigList getClientNetworkConfigList()
			throws TransportStreamException;

	/**
	 * Method to get the Network config List from the client configuration based
	 * on the input param country.
	 *
	 * @param country
	 *            Input parameter format should be as ISO 3166-1 alpha-3 form
	 *            i.e. like for country Sweden input parameter should be "SWE",
	 *            for Latvia it should be "LVA" etc. NOTE :- This parameter is
	 *            case sensitive and its depended on what has been defined in
	 *            client configuration (CLIENT_SATELLITE_IDS_BY_COUNTRY), if
	 *            client macro is defined with lower case letter then this input
	 *            param also should be in lower case and if its defined in upper
	 *            case in client configuration this input param also should be
	 *            in upper case.
	 *
	 * @throws IllegalArgumentException
	 *             if input param is wrong i.e. not in the specified format. Or
	 *             if the country doesn't match in client configuration
	 *             (CLIENT_SATELLITE_IDS_BY_COUNTRY).
	 * @throws NullPointerException
	 *             if input param is NULL.
	 *
	 * @return NetworkConfigList
	 *
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public abstract NetworkConfigList getClientNetworkConfigList(String country)
			throws IllegalArgumentException, NullPointerException;

	/**
	 * Returns the list of Transport Stream for the given Network
	 *
	 * @param networkId
	 * @return @throws
	 *         TransportStreamException
	 * @throws InvalidParameterException
	 */
	public abstract TransportStreamList getClientNetworkTransportStreamList(
			int networkId) throws TransportStreamException,
			InvalidParameterException;

	/**
	 * Register the listener to get the notification for the search This can be
	 * used for both Home network search /other Network search Currently only
	 * auto search is supported for home network
	 *
	 * @param listener -
	 *            that is to be registered
	 *
	 * @param notificationType -
	 * 				Specifies the types of event needs to received. To receive all types
	 *				of notification use TransportStreamManager.REGISTER_ALL_NOTICIATIONS.
	 *				To receive specific types of notifications use the values in
	 *				NetworkScanStatusListener. See below. Please note that
	 *				TransportStreamManager.REGISTER_SEARCH_COMPLETE	has been deprecated and
	 *				the value mentioned below should be used instead.
	 *
	 * @see NetworkScanStatusListener#SEARCH_STARTED
 	 * @see NetworkScanStatusListener#SEARCH_PROGRESS
	 * @see NetworkScanStatusListener#SEARCH_FOUND_NEW_TRANSPORT
 	 * @see NetworkScanStatusListener#SEARCH_FOUND_HOME_TS
	 * @see NetworkScanStatusListener#SEARCH_ACQUIRED_HOME_TS_NIT
 	 * @see NetworkScanStatusListener#SEARCH_FOUND_NEW_SERVICE
 	 * @see NetworkScanStatusListener#SEARCH_FOUND_HOME_NW_SERVICE
 	 * @see NetworkScanStatusListener#SEARCH_COMPLETED
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input parameter passed
	 *             is invalid
	 */
	public abstract void registerNetworkScanStatusListener(int notificationType,
			NetworkScanStatusListener listener) throws IllegalArgumentException;

	/**
	 * DeRegister the listener to not to get the notification
	 *
	 * @param listener -
	 *            that is to be de-registered
	 *
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input parameter passed
	 *             is invalid
	 */
	public abstract void deRegisterNetworkScanStatusListener(
			NetworkScanStatusListener listener) throws IllegalArgumentException;

	/**
	 * Starts the Network Search for the given Network Information
	 *
	 * @param filter -
	 *            NetworkSearchFilter, which mentions the search type and search
	 *            mode during initiating the scan. see NetworkSearchFilter
	 *            interface for more details.
	 * @param networkInfo -
	 *            Configuration information of the scan, in case of satellite
	 *            config with Satellite, LNB and Disecq mappings. in case of
	 *            cable start frequency, step frequency etc
	 * @param flush -
	 *            If passed as true the previous stored services will be
	 *            cleared. In case of cable scanning with post processing of BAT
	 *            supported, then previous BAT will be cleared.
	 * @throws TransportStreamException -
	 *             This exception will be raised if the scanning couldn't be
	 *             performed.
	 * @throws InvalidParameterException -
	 *             This exception will be raised if the input parameter passed
	 *             is null
	 */
	public abstract void startNetworkScan(NetworkSearchFilter filter,
			NetworkInformation networkInformation, boolean flush)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Starts the Network Search for the given Network Type.
	 * <p>
	 * This methods will start the network scan based on the transport stream
	 * list present in the NIT Actual Table for the give network type. As this
	 * is done internally and only possiblity of internal scan is via NIT
	 * Actual, scan can be started based on the network type itself. To
	 * implement the progress of the scan, a new listener is added
	 * (NetworkScanStatusListener) which will notify the total TS to scan and
	 * the current TS being scanned. This new listener should be used for both
	 * network scan start methods and the old listener (NetworkSearchListener)
	 * has been deprecated
	 *
	 * @param filter
	 *            - NetworkSearchFilter, which mentions the search type and
	 *            search mode during initiating the scan. see
	 *            NetworkSearchFilter interface for more details.
	 * @param networkInfoType
	 *            - Specifies the different network information type to be
	 *            scanned
	 * @see NetworkInformation#NETWORK_INFO_TYPE_SATELLITE,
	 * @see NetworkInformation#NETWORK_INFO_TYPE_CABLE,
	 * @see NetworkInformation#NETWORK_INFO_TYPE_TERRESTRIAL,
	 * @see NetworkInformation#NETWORK_INFO_TYPE_ISDB_TERRESTRIAL,
	 * @param flush
	 *            - If passed as true the previous stored services will be
	 *            cleared. In case of cable scanning with post processing of BAT
	 *            supported, then previous BAT will be cleared.
	 * @throws TransportStreamException
	 *             - This exception will be raised if the scanning couldn't be
	 *             performed.
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input parameter passed
	 *             is invalid
	 */
	public abstract void startNetworkScan(NetworkSearchFilter filter,
			int networkInfoType, boolean flush)
			throws TransportStreamException, IllegalArgumentException;

	/**
	 * Starts the Network Search, of all the given Network Informations.
	 * 
	 * @param filter []
	 *            Array of NetworkSearchFilter objects, which mentions the
	 *            search type and search mode each during initiating the scan. @see
	 *            NetworkSearchFilter interface for more details.
	 * @param networkInfo []
	 *            Array of configured network information
	 *            {@link #getNetworkInformationList(int)},
	 * @param flush
	 *            If passed as true, then the previous stored services will be
	 *            cleared otherwise, searched services will be appended at the
	 *            end.
	 * @throws TransportStreamException
	 *             This exception will be raised if the scanning couldn't be
	 *             performed.
	 * @throws IllegalArgumentException
	 *             This exception will be raised if the input parameter passed
	 *             are null or array size of the input parameters are not same.
	 */
	public abstract void startNetworkScan(NetworkSearchFilter[] filters,
			NetworkInformation[] networkInformations, boolean flush)
			throws TransportStreamException;
	
	/**
	 * Method to retrive whether system is performing any kind of network
	 * scanning.
	 *
	 * @return true if scan is on progress, false otherwise
	 */
	public abstract boolean isNetworkScanInProgress();

	/**
	 * Method to retrive whether the Home TS is available.
	 *
	 * @return true if available, false otherwise
	 */
	public abstract boolean isHomeNetworkFound();

	// ULive01477240 : commented out as there is no reference made to this
	// method anywhere.
	/**
	 * Method to retrieve the DVB service locator for Home TS.
	 *
	 * @return {@link DVBServiceLocator}
	 * @throws TransportStreamException
	 *             if Home TS service reference is not available.
	 *//*
	public abstract ServiceLocator getHomeTSServiceLocator()
			throws TransportStreamException;*/

	/**
	 * Starts the Home Network AutoSearch
	 *
	 * @param index -
	 *            the start index in nvram descriptor list from the epg to start
	 *            the search
	 */
	public abstract void startHomeNetworkAutoSearch(int index)
			throws TransportStreamException, InvalidParameterException;

	/**
	 * Stops the OtherNetworkService search that has been started
	 *
	 * @throws TransportStreamException
	 */
	public abstract void stopOtherNetworkServiceSearch()
			throws TransportStreamException;

	/**
	 * Stops the HomeNetwork AutoSearch search that has been started
	 *
	 * @throws TransportStreamException
	 */
	public abstract void stopHomeNetworkAutoSearch()
			throws TransportStreamException;

	/**
	 * Method returns the list of OtherNetworkServices found during the Search
	 *
	 * @param filter
	 * @return OtherNetworkServicesList
	 * @throws TransportStreamException
	 * @throws InvalidServiceFilterException
	 */
	public abstract ServiceList getOtherNetworkServicesSearchList(
			DVBServiceFilter filter) throws TransportStreamException,
			InvalidServiceFilterException;

	/**
	 * Gets the home network name from NIT.
	 *
	 * @return String - If able to acquire network name from NIT then returns
	 *         the name, null otherwise
	 */
	public abstract String getNetworkName();

	/**
	 * Gets the Satellite Name with given Delivery Descriptor.
	 *
	 * @param deliveryDesc
	 *            -DVB Delivery Descriptor of the service for which Satellite
	 *            name is required.
	 *
	 * @return String - Returns the Satellite Name with the given Tuning Data,
	 *         from Client data (Client.h). Returns null, if it fails to find
	 *         the satellite with given tuning data.
	 *
	 * @throws InvalidParameterException
	 */
	public abstract String getNetworkName(DVBDeliveryDescriptor deliveryDesc)
			throws InvalidParameterException;

	/**
	 * Gets the list of the several SatCR user band Configurations used
	 *
	 * @return the list of usebandconfig
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */
	public abstract UserBandConfigList getUserBandConfigList()
			throws PersistentStoreException;

	/**
	 * Gets the list of the several SatCR user band Configurations used
	 *
	 * @param SATCR device number for which the list is queried.
	 *
	 * @return the list of usebandconfig
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */
    public abstract UserBandConfigList getUserBandConfigList(int satcrDevice)
            throws PersistentStoreException;
    
    /**
	 * Gets the list of the several SatCR user band Configurations used
	 * 
	 * @param satcrDevice
	 *            {@link com.nds.epg.system.transportstream.LNBMode}
	 * @param satcrIndex
	 *            {@link com.nds.epg.system.ClientProfile#getClientMaxNumSATCRDevices()}
	 * 
	 * @return the list of usebandconfig
	 * 
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */
	public abstract UserBandConfigList getUserBandConfigList(int satcrDevice,
			int satcrIndex) throws PersistentStoreException;

	/**
	 * Sets RF ports mode values i.e. Universal/SatCR/NONE type.
	 * 
	 * @param mode
	 *            will take the values of
	 *            com.nds.epg.system.transportstream.LNBMode
	 * 
	 * @throws IllegalArgumentException
	 *             if mode is invalid
	 * @throws PersistentStoreException
	 *             if the set PersistentStore is failed.
	 */
	public abstract void setSwitchModes(int[] mode)
			throws PersistentStoreException;

	/**
	 * Gets current RF ports mode values.
	 * 
	 * @return the value set in persitentstore. It gives the values of
	 *         com.nds.epg.system.transportstream.LNBMode
	 * 
	 * @throws PersistentStoreException
	 *             if get from persistentstore is failed.
	 */

	public abstract int[] getSwitchModes() throws PersistentStoreException;


	/**
	 * Sets the LNBMode either to Universal or SatCR type.
	 *
	 * By default the LNB Mode is UNIVERSAL
	 *
	 * @param lnbMode
	 *            will take the values of
	 *            com.nds.epg.system.transportstream.LNBMode
	 *
	 * @throws InvalidParameterException
	 *             if lnbMode is invalid
	 * @throws PersistentStoreException
	 *             if the set persistantstore is failed.
	 */
	public abstract void setLNBMode(int lnbMode)
			throws InvalidParameterException, PersistentStoreException;

	/**
	 * Gets the curent LNBMode value.
	 *
	 * @return the value set in persitantstore. It gives the values of
	 *         com.nds.epg.system.transportstream.LNBMode
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */

	public abstract int getLNBMode() throws PersistentStoreException;

	/**
	 * sets the satCR config set either
	 * SATCR_CONFIG_UB_SET_1,SATCR_CONFIG_UB_SET_2 or SATCR_CONFIG_UB_SET_3 . By
	 * default the satCR Config UB Set is SATCR_CONFIG_UB_SET_1
	 *
	 * @param satCRConfigUBSet
	 *            will take values of com.nds.epg.system.transportstream.LNBMode
	 *            {@link LNBMode#SATCR_CONFIG_UB_SET_1} ,
	 *            {@link LNBMode#SATCR_CONFIG_UB_SET_2} ,
	 *            {@link LNBMode#SATCR_CONFIG_UB_SET_3}
	 *
	 * @throws IllegalParameterException
	 *             if satCRConfigUBSet is invalid
	 *
	 * @throws PersistentStoreException
	 *             if the set persistent store is failed.
	 */
	public abstract void setSatCRConfigUBSet(int satCRConfigUBSet) throws PersistentStoreException;

	/**
	 * gets the current satCR Config UB Set value.
	 *
	 * @return the satCRConfigUBSet {@link LNBMode#SATCR_CONFIG_UB_SET_1} ,
	 *         {@link LNBMode#SATCR_CONFIG_UB_SET_2} ,{@link LNBMode#SATCR_CONFIG_UB_SET_3}
	 * @throws PersistentStoreException
	 *             if get from persistent store is failed.
	 */

    public abstract int getSatCRConfigUBSet() throws PersistentStoreException;

	/**
	 * Sets the active number of LNB's to persistentstore.
	 *
	 * @return the value set in persitantstore. It gives the values of
	 *         com.nds.epg.system.transportstream.LNBMode
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */

	public abstract void setActiveNumOfLnbs(int numOfLnb)
			throws PersistentStoreException;

	/**
	 * Sets the UserBand configuration for the given tuner and satcr index.
	 * 
	 * @param tunerId
	 *            takes the values of TUNER_1 or TUNER_2 or TUNER_3
	 * @param satcrIndex
	 *            {@link com.nds.epg.system.ClientProfile#getClientMaxNumSATCRDevices()}
	 * 
	 * @param userBandConfig
	 *            the object to set the userband frequencies for the given
	 *            tuner.
	 * 
	 * @throws InvalidParameterException
	 *             if tunerId is invalid or userBandConfig is null
	 * @throws PersistentStoreException
	 *             if set to persistent store fails.
	 */

	public abstract void setActiveUserband(int tunerId, int satcrIndex,
			UserBandConfig userBandConfig) throws InvalidParameterException,
			PersistentStoreException;



	/**
	 * Gets the active number of LNB's from persistentstore.
	 *
	 * @return the value set in persitantstore. It gives the values of
	 *         com.nds.epg.system.transportstream.LNBMode
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */
	public abstract int getActiveNumOfLnbs() throws PersistentStoreException;

	/**
	 * Saves the Connection Configuration of LNB in persistentstore.
	 * {@link LNBConnectionConfig} for configuration details.
	 *
	 * @param connectionConfig
	 *            A LNBConnectionConfig Object which would have all the LNB
	 *            configurations with STB.
	 *
	 * @throws PersistentStoreException
	 *             If persisting the Configuration of LNB in NVRAM fails
	 */
	public abstract void setLNBConnectionConfig(
			LNBConnectionConfig connectionConfig)
			throws PersistentStoreException;

	/**
	 * Gets all the Connection configurations between LNB and STB.
	 *
	 * @link LNBConnectionConfig (for configuration details).
	 *
	 * @return LNBConnectionConfig object filled with connection. configuration
	 *         details.
	 * @throws PersistentStoreException
	 *             If retrieving the Connection Configurations from NVRAM fails.
	 */
	public abstract LNBConnectionConfig getLNBConnectionConfig()
			throws PersistentStoreException;

	/**
	 * Sets the UserBand configuration for the given tuner.
	 *
	 * @param tunerId
	 *            takes the values of TUNER_1 or TUNER_2 or TUNER_3
	 * @param userBandConfig
	 *            the object to set the userband frequencies for the given
	 *            tuner.
	 *
	 * @throws InvalidParameterException
	 *             if tunerId is invalid or userBandConfig is null
	 * @throws PersistentStoreException
	 *             if set to persistantstore is failed.
	 */

	public abstract void setActiveUserband(int tunerId,
			UserBandConfig userBandConfig) throws InvalidParameterException,
			PersistentStoreException;

	/**
	 * Gets the current active UserBand configuration for particular tuner
	 *
	 * @param tunerId
	 *            takes the values of TUNER_1 or TUNER_2 or TUNER_3
	 *
	 * @return UserBandConfig for current active tunerId
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */
	public abstract UserBandConfig getActiveUserband(int tunerId)
			throws PersistentStoreException;

	/**
	 * Gets the current active UserBand configuration for particular tuner
	 *
	 * @param tunerId
	 *            takes the values of TUNER_1 or TUNER_2 or TUNER_3
	 *
	 * @param satcrIdx
	 *            {@link com.nds.epg.system.ClientProfile#getClientMaxNumSATCRDevices()}
	 * 
	 * @return UserBandConfig for current active tunerId
	 *
	 * @throws PersistentStoreException
	 *             if get from persistantstore is failed.
	 */
	public abstract UserBandConfig getActiveUserband(int tunerId, int satcrIdx)
			throws PersistentStoreException;

	/**
	 * Gets the active Satellite/Cable delivery descriptor of currently tuned
	 * service
	 *
	 * @throws TransportStreamException
	 *
	 * @return DeliveryDescriptor
	 *
	 */
	public abstract DeliveryDescriptor getActiveDeliveryDescriptor()
			throws TransportStreamException;

	/**
	 * Gets the ActiveTransportStreamInfo
	 *
	 *
	 * @return ActiveTransportStreamInfo
	 *
	 */

	public abstract ActiveTransportStreamInfo getActiveTransportStreamInfo();

	/**
	 * Gets the delivery descriptor element present in the given TsId and NwId.
	 * This can be either satellite or cable delivery descriptor. For region
	 * specific projects, delivery descriptor corresponds to the private
	 * delivery descriptor of that region's ID set in Smartcard.
	 * <p>
	 * NOTE: This method should not be used for hybrid boxes
	 * <p>
	 * @param TransportStreamException
	 *            INVALID_TRANSPORT_STREAM_TYPE - when the delivery descriptor
	 *            couldn't be retrieved. NO_DELIVERY_DESC_FOR_REGION - if there
	 *            is no private delivery descriptor that matches with the
	 *            regionID set in card.
	 * @throws IllegalArgumentException
	 *             if NetworkID or TransportStreamID is less than 0.
	 */
	public abstract DeliveryDescriptor getDeliveryDescriptor(int networkId,
			int transportStreamId) throws TransportStreamException;

	/**
	 * Gets the Buffer Level.
	 *
	 * @return bufferLevel.
	 */
	public abstract int getTSBufferLevel();

	/**
	 * This is the registration API for TS Buffer Threshold notification.
	 * Through this API application can register the TS Buffer Threshold
	 * listener.
	 *
	 * @param TSBufferThresholdListener
	 *            --- tsBufferThresholdListener object.
	 */
	public abstract void registerTSBufferThresholdListener(
			TSBufferThresholdListener tsBufferThresholdListener);

	/**
	 * This is the de-registration API for TS Buffer Threshold notification.
	 * Through this API application can de-register the TS Buffer Threshold
	 * listener.
	 *
	 * @param TSBufferThresholdListener
	 *            --- tsBufferThresholdListener object which application have
	 *            registered with.
	 */
	public abstract void deRegisterTSBufferThresholdListener(
			TSBufferThresholdListener tsBufferThresholdListener);

	/**
	 * <P>
	 * Method to add the supplementary network information for other network
	 * stored services. Supplementary section contains information of NIT table
	 * of other network as per DBV standard. It includes, all the
	 * Transportstream ID, Origional network ID, delivery descriptores of all
	 * the Transportstream etc. Once the method is called, native layer will
	 * prepare the supplementary NIT section by reading the stored services and
	 * set it with middleware.
	 * </P>
	 * [NOTE] : This method call will not have any effect if
	 * TransportStreamManager#selectTransportStream(byte tunerID,
	 * TransportStream TS) is being called after that, because middleware will
	 * throw the previously added supplementary section at this stage. Hence
	 * this method should be called only after selectTransportStream.
	 *
	 * @throws TransportStreamException -
	 *             This exception will be thrown if this method is unable to add
	 *             the supplementary section.
	 *
	 */

	public abstract void addSupplementaryNetworkInformation()
			throws TransportStreamException;


	/**
	 * <P>
	 * Method to register the Home TS with core, when Signal does not get locked on
	 * BAT time out. So that the Middleware can collect the EIT schedule for the home TS.
	 *
	 *</P>
	 *[NOTE] Default behaviour of Core, collects the EIT schedule for tuned TS. If the box
	 * boots up and tunes to third party services without tunning to home TS,Then EPG needs to register
	 * the home TS to collect the EIT Schedule for Home TS.
	 *
	 * @throws PersistentStoreException -
	 *             This exception will be thrown if this method is unable to get home TS information from
	 *				NVRAM to register the home TS with Core.
	 *
	 */


	public abstract void registerHomeTSForSIMonitoring()
			throws PersistentStoreException;

	/**
     * This interface is used to get the region code from the NIT/BAT descriptor. On tuning to transponder or acquiring new NIT/BAT
     * there can be change in region code.
     *The number of bytes returned may be less than or
     * equal to the number of bytes requested, depending on the number of bytes
     * actually fetched.
     *
	 * @deprecated please use new method {@link #getDescriptorInfo(int tableType,int descriptorTag)}
     * @param  descriptorTag   Project specific
     * @param  tableType       NIT/BAT.Currently region code can be acquired from NIT only
     * @return region code byte array.
     * @throws InvalidParameterException
     */

	public abstract byte[] getRegionCode(int tableType,int descriptorTag)
			throws InvalidParameterException,DataNotAvailableException;

        /**This interface is used to get the empty Transport Stream object with default values.
     * Application needs to fill it and use it accordingly
     *
     * @param transportStreamType :- The possible values are
     *             TransportStream.TS_TYPE_SATELLITE
     *             TransportStream.TS_TYPE_CABLE
     *             TransportStream.TS_TYPE_TERRESTRIAL
     *             TransportStream.TS_TYPE_TERRESTRIAL_2
     *             TransportStream.TS_TYPE_IP
     *
     * @throws IllegalArgumentException if input param is other than the above mentioned
     *
     * @return  Corresponding empty transport stream object with default values
     */

    public abstract TransportStream getTransportStream(int transportStreamType)
                    throws IllegalArgumentException;

	/**
	 * The method indicates EPG whether any service was found during Scan or
	 * not. API returns TRUE if atleast one service was found (Be it a duplicate
	 * service found after AutoScan or a new service altogether) during the
	 * scan, implying that the scan was successful. API returns FALSE when no
	 * service was found during the scan, implying scan was a failure
	 *
	 * Also,if EPG initiates any new search session then , this API will return
	 * that session value irrespective of search initialization was success or
	 * failure. When Engine/EPG does the HomeNetwork Scan on boot up, this API will
	 * be returning FALSE irrespective of Scan was success or failure.
	 *
	 * @return TRUE/FALSE (boolean) when services were found/ not found
	 *		   respectively.
	 */

	public abstract boolean isServiceFoundInLastScan();
	
	/**
	 * Sets satcr device and its correspoding network information to
	 * persistentstore. <br>
	 * NetworkConfiguration could be either HOME or Other network.
	 * {@link com.nds.epg.system.ClientProfile#getClientNetworkConfig(int)}
	 * 
	 * @param satcrIndex
	 *            device index for which NetworkConfiguration is set.
	 *            {@link com.nds.epg.system.ClientProfile#getClientMaxNumSATCRDevices()}
	 * 
	 * @params NetworkConfiguration NetworkConfiguration could be either HOME or
	 *         Other network.
	 *         {@link com.nds.epg.system.ClientProfile#getClientNetworkConfig(int)}
	 * 
	 * @throws PersistentStoreException
	 *             if set on persistantstore is failed.
	 * 
	 */
	public abstract void setSATCRConfig(int satcrIndex,
			NetworkConfig network) throws PersistentStoreException;

	/**
	 * Get satcr device's correspoding network information from persistentstore. <br>
	 * NetworkConfiguration could be either HOME or Other network.
	 * {@link com.nds.epg.system.ClientProfile#getClientNetworkConfig(int)}
	 * 
	 * @param satcrIndex
	 *            device index for which NetworkConfiguration is required.
	 *            {@link com.nds.epg.system.ClientProfile#getClientMaxNumSATCRDevices()}
	 * 
	 * 
	 * @throws PersistentStoreException
	 *             if get on persistantstore is failed.
	 */
	public abstract NetworkConfig getSATCRConfig(int satcrDeviceNumber)
			throws PersistentStoreException;

//[FEATURE_SWM_SUPPORT_START]//
	/**
	 * Method to initiate SWM (Single Wire Multiswitch) detection. Application
	 * has to start SWM detection when it selects lnb mode as
	 * {@link LNBMode#SWM} during LNB setup. Application has to register
	 * listener {@link #SwmStatusListener}to get the detection status.
	 */
	public abstract void startSwmDetection();

	/**
	 * Method to cancel SWM (Single Wire Multiswitch) detection. Application
	 * needs to call when changing LNB mode from {@link LNBMode#SWM} to others.
	 */
	public abstract void stopSwmDetection();

	/**
	 * SWM detection status listener registration function. Gives notification
	 * to registered listeners about SWM detection status on call to
	 * {@link #startSwmDetection()}
	 * 
	 * @param listener
	 *            Object of SwmDetectionStatusListener
	 * 
	 * @throws IllegalArgumentException
	 *             if listener is NULL
	 */
	public abstract void addSwmStatusListener(SwmStatusListener listener);

	/**
	 * SWM detection status listener de-registration function.
	 * 
	 * @param listener
	 *            Object of SwmDetectionStatusListener
	 * 
	 * @throws IllegalArgumentException
	 *             if listener is NULL.
	 */
	public abstract void removeSwmStatusListener(SwmStatusListener listener);
//[FEATURE_SWM_SUPPORT_END]//

//[FEATURE_AUTO_NETWORK_PORT_MAPPING_AND_INSTALLATION_START]//
	/**
	 * Method to start Network to  Port mapping scan. IN our case from the list of Satellites
	 * in the Client.h STB tries to lock to the diseqc ports.
	 * @param {@link NetworkSearchFilter}
	 * @param {@link NetworkInformation}
	 * @param flush - flag for clearing the previous data
	 * @throws IllegalArgumentException - if params are null or invalid.
	 * @throws TransportStreamException- This exception will be raised if the scanning couldn't be performed.
	 */
	public abstract void startNetworkPortMapping(NetworkSearchFilter filter, NetworkInformation networkInformation, boolean flush) throws TransportStreamException, IllegalArgumentException;

	/**
	 * Method to stop Network to Port mapping scan.
	 * @throws TransportStreamException - The Exception will be thrown ,If stopping scan failed.
	 */
	public abstract void stopNetworkPortMapping() throws TransportStreamException;

	/**
	 * This method will give Network to port mapping details which has the {@link NetworkInformation}} data
	 * @param NetworkInformation - Returns the {@link NetworkInformation}	List of mapped Network.
	 * @param index - to fetch the networkInfo index data.
	 * @throws TransportStreamException - Fetching Network Mapped data Failed
	 * @throws IllegalArgumentException - if networkInfoList is empty  it will throw exception.
	 */
	public abstract void getNetworkPortMappedInfo(int index, NetworkInformation networkInfo) throws TransportStreamException, IllegalArgumentException;

	/**
	 * This method will give Network to port mapped count
	 * @return Count of network mapped
	 */
	public abstract int getNetworkPortMappedCount();

//[FEATURE_AUTO_NETWORK_PORT_MAPPING_AND_INSTALLATION_END]//

	/**
	 * Gets the DCSS NIT PID from persistentstore.
	 *
	 * @return the value set in persitantstore.
	 *
	 * @throws PersistentStoreException
	 *			   if get from persistantstore is failed.
	 */
	public abstract int getDCSSNITPID() throws PersistentStoreException;

	/**
	 * Sets the DCSS NIT PID to persistentstore. This non standard NIT PID is
	 * used when current LNB mode is {@link LNBMode#SUPER_LNB_DEVICE} to acquire
	 * corresponding NIT table.
	 *
	 * @param nitPid - DCSS NIT PID to persist.
	 * @throws PersistentStoreException
	 *			   if set to persistantstore is failed.
	 */
	public abstract void setDCSSNITPID(int nitPid)
			throws PersistentStoreException;

	/**
	 * Gets the DCSS migration ID from persistentstore.
	 *
	 * @return the value set in persitantstore.
	 *
	 * @throws PersistentStoreException
	 *			   if get from persistantstore is failed.
	 */
	public abstract int getDCSSMigrationID() throws PersistentStoreException;

	/**
	 * Sets the DCSS migration ID to persistentstore. This migration ID will be
	 * used to know whether DCSS migraion status check required. 
	 *
	 * @param migId - DCSS migration ID to persist.
	 * @throws PersistentStoreException
	 *			   if set to persistantstore is failed.
	 */
	public abstract void setDCSSMigrationID(int migId)
			throws PersistentStoreException;
}

