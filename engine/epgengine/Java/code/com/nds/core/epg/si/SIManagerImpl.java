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
 *  Task/Module Name    :  com.nds.core.epg.si									*
 *  File Name           :  SIManagerImpl.java                                  	*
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
 *  $Revision:   1.16  $$Author:   raghug  $$Date:   Feb 16 2007 17:49:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.si;

import java.util.Vector;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.si.event.DVBEventListImpl;
import com.nds.core.epg.si.event.GridSIQueryResponseImpl;
import com.nds.core.epg.si.metadata.SIMetadataProviderImpl;
//[FEATURE_MULTI_OFFER_START]//
import com.nds.core.epg.si.offer.MultiOfferSiQueryResponseImpl;
import com.nds.core.epg.si.offer.PPVOfferListImpl;
//[FEATURE_MULTI_OFFER_END]//
import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.DVBServiceListImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.si.service.LinkageServiceImpl;
//[FEATURE_MOSAIC_START]//
import com.nds.core.epg.si.service.MosaicServiceInfoImpl;
//[FEATURE_MOSAIC_END]//
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.BroadcasterNetworkTuneListener;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.MonitorUnAuthorizeSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.SIQueryException;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.SIQueryListener;
import com.nds.epg.si.SIQueryRequest;
import com.nds.epg.si.SIQueryResponse;
import com.nds.epg.si.SIQueryStatus;
import com.nds.epg.si.SITableIdentifiers;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
import com.nds.epg.si.UpdateQueryType;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EITStorageStatusListener;
import com.nds.epg.si.event.EITscScanStatusListener;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.metadata.SIMetadataProvider;
import com.nds.epg.si.offer.PPVOfferFilter;
import com.nds.epg.si.offer.PPVOfferList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.MosaicServiceInfo;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.appbase.JNI;
//[FEATURE_CHANNEL_SEGMENTATION_START]//
import com.nds.epg.si.service.SwitchedServiceInfo;
import com.nds.epg.si.service.ServiceTunebackStatusListener;
import com.nds.epg.si.PromoTextInfo;
//[FEATURE_CHANNEL_SEGMENTATION_END]//


/**
 * <p>
 * <code>SIManagerImpl</code> is the Mangerial implementation class for the SI
 * information broadcating.
 * </p>
 *
 * @see SIManager <code>SIManager</code> for more information.
 */
public class SIManagerImpl extends SIManager {

	/**
	 * SI table engine monitoring listener handler.
	 */
	private SITableStatusListenerHandler tableStatusListenerHandler = null;

	/**
	 * unauthorize SI table engine listener handler.
	 */
	private UnAuthorizeSITableStatusListenerHandler UnAuthorizeSItableListenerHandler = null;

	/**
	 * Broadcaster Network tune back listener handler
	 */
	private BroadcasterNetworkTuneListenerHandler broadcasterNetworkTuneListenerHandler = null;

	private EITscScanStatusListenerHandler eitscScanStatusListenerHandler = null;

	//[FEATURE_EIT_CACHE_IN_FLASH_START]//
	private EITStorageStatusListenerHandler eitStorageStatusListenerHandler = null;
	//[FEATURE_EIT_CACHE_IN_FLASH_END]//

	/**
	 *SI Query Listener handler
	 */
	private SIQueryListenerHandler siQueryListenerHandler = null;

	/*
	 *Service list update handler
	 */
	private ServiceListUpdateHandler serviceListUpdateHandler = null;

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	/**
	 * Handler for Service tuneback status listener.
	 */
	private ServiceTunebackStatusListenerHandler serviceTunebackStatusListenerHandler = null;
//[FEATURE_CHANNEL_SEGMENTATION_END]//

	public static final boolean featureEnabled = true;

	private static final int LINKAGE_BUFFER_LENGTH = 256;

	private static SIMetadataProvider siMetadataProviderInstance = null;
	private static final int MAX_LINKAGE_TYPE = 255;
	
	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.si.SIManager#getServiceListUpdateEvent(int)
	 */
	public ServiceListUpdateEvent getServiceListUpdateEvent(final int source) {
		if (source != ServiceListUpdateEvent.SOURCE_HOME_NETWORK) {
			throw new IllegalArgumentException();
		}
		
		final ServiceListUpdateEvent event = new ServiceListUpdateEventImpl();
		natGetServiceListUpdateStatus(event,
				source);
		return event;
	}
	
	/**
	 * SI table engine monitoring listener class.
	 */
	private class SITableStatusListener {
		private int monitorSITableIdMask = NONE_TABLE_ID_MASK;

		private MonitorSITableStatusListener monitorSITableListener = null;

		public SITableStatusListener(final int siTableIdMask,
				final MonitorSITableStatusListener objListener) {
			monitorSITableIdMask = siTableIdMask;
			monitorSITableListener = objListener;
		}

	}

	/**
	 * SI table engine un authorize monitoring listener class.
	 */
	private class UnAuthorizeSITableStatusListener {
		private int UnAuthorizeSITableIdMask = NONE_TABLE_ID_MASK;

		private MonitorUnAuthorizeSITableStatusListener UnAuthorizeSITableListener = null;

		public UnAuthorizeSITableStatusListener(final int siTableIdMask,
				final MonitorUnAuthorizeSITableStatusListener objListener) {
			UnAuthorizeSITableIdMask = siTableIdMask;
			UnAuthorizeSITableListener = objListener;
		}
	}

	/**
	 * SI table engine monitoring listener handler class.
	 */
	private class SITableStatusListenerHandler {
		/**
		 * SI table engine monitoring listener Vector.
		 */
		private Vector notifySITableStatusListenerList = null;

		/**
		 * CallBack function for native SI Table change event.
		 *
		 * @param tableId
		 *            is the table id of the native SI Table change event.
		 * @param batNitCompId
		 *            is the network/boquet id of the native SI Table change
		 *            event.
		 * @param tId
		 *            is the transport stream id of the native SI Table change
		 *            event.
		 * @param sId
		 *            is the service id of the native SI Table change event.
		 * @param numEitSchDays
		 *            is the schedule depth value in the EIT table change event.
		 */
		public void SITableStatusEvent(final int tableId, final int batNitCompId, final int tId,
				final int sId, final int numEitSchDays) 
		{
			SITableStatusListener tableStatusListener;
			int tableIdMask = NONE_TABLE_ID_MASK;
			DVBServiceLocator loc = null;
			Vector objList = null;

			for (int i = 0; i < notifySITableStatusListenerList.size(); i++) {

				tableStatusListener = (SITableStatusListener) (notifySITableStatusListenerList
						.elementAt(i));
				tableIdMask = getSITableIdMask(tableId);

				if (((tableStatusListener.monitorSITableIdMask) & tableIdMask) == tableIdMask) {
					switch (tableId) {
					case MonitorSITableStatusListener.NIT_TABLE_ID:
						objList = new Vector(1, 1);
						objList.addElement(new Integer(batNitCompId));
						break;
					case MonitorSITableStatusListener.BAT_TABLE_ID:
						objList = new Vector(1, 1);
						objList.addElement(new Integer(batNitCompId));
						break;
					case MonitorSITableStatusListener.SDT_TABLE_ID:
						try {
							loc = new DVBServiceLocatorImpl(
									Locator.LOCATOR_TYPE_DVB_SERVICE, sId, tId,
									batNitCompId);
						} catch (InvalidLocatorException e) {
						}
						objList = new Vector(1, 1);
						objList.addElement(loc);
						break;
					case MonitorSITableStatusListener.EIT_PF_TABLE_ID:
						try {
							loc = new DVBServiceLocatorImpl(
									Locator.LOCATOR_TYPE_DVB_SERVICE, sId, tId,
									batNitCompId);
						} catch (InvalidLocatorException e) {
						}
						objList = new Vector(1, 1);
						objList.addElement(loc);
						break;
					case MonitorSITableStatusListener.EIT_SCH_TABLE_ID:
						try {
							loc = new DVBServiceLocatorImpl(
									Locator.LOCATOR_TYPE_DVB_SERVICE, sId, tId,
									batNitCompId);
						} catch (InvalidLocatorException e) {
						}
						objList = new Vector(1, 1);
						objList.addElement(loc);
						break;
					case MonitorSITableStatusListener.EIT_REF_TABLE_ID:
						try {
							loc = new DVBServiceLocatorImpl(
									Locator.LOCATOR_TYPE_DVB_SERVICE, sId, tId,
									batNitCompId);
						} catch (InvalidLocatorException e) {
						}
						objList = new Vector(1, 1);
						objList.addElement(loc);
						break;
					case MonitorSITableStatusListener.TDT_TABLE_ID:
						break;
					case MonitorSITableStatusListener.TOT_TABLE_ID:
						break;
					//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//
					case MonitorSITableStatusListener.PDT_TABLE_ID_001:
						objList = new Vector(1, 1);
						objList.addElement(new Integer(batNitCompId));
						break;
					//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//
					default:
						break;
					}
					tableStatusListener.monitorSITableListener.siTableAquired(
							tableId, objList);
				}
			}
		}

		/**
		 * SI table engine monitoring listener handler constructor.
		 *
		 */
		public SITableStatusListenerHandler() {
			notifySITableStatusListenerList = new Vector(0, 5);
		}

		/**
		 * Function register the engine table monitor listener for the
		 * application table monitor request.
		 *
		 * @param SITableMonitorIdsMask
		 * @see SIManager <code>SIManager</code> for more information.
		 * @param listener
		 * @see SIManager <code>SIManager</code> for more information.
		 */
		public void registerSITableStatusMonitor(final int SITableMonitorIdsMask,
				final MonitorSITableStatusListener listener) {
			SITableStatusListener listenerObject = null;
			boolean addNewListener = false;

			if (notifySITableStatusListenerList.size() == 0) {
				natSetSITableStatusListenerHandlerCallBack(tableStatusListenerHandler);
				addNewListener = true;
			} else {
				// search the listener.
				listenerObject = getListenerFromAppListener(listener);
				if (listenerObject == null) {
					addNewListener = true;
				} else {
					listenerObject.monitorSITableIdMask |= SITableMonitorIdsMask;
				}
			}
			if (addNewListener == true) {
				listenerObject = new SITableStatusListener(
						SITableMonitorIdsMask, listener);
				notifySITableStatusListenerList.addElement(listenerObject);
			}
		}

		/**
		 * Function un register the engine table monitor listener for the
		 * application table monitor clear request.
		 *
		 * @param SITableMonitorIdsMask
		 * @see SIManager <code>SIManager</code> for more information.
		 * @param listener
		 * @see SIManager <code>SIManager</code> for more information.
		 */
		public void deRegisterSITableStatusMonitor(final int SITableMonitorIdsMask,
				final MonitorSITableStatusListener listener) {
			SITableStatusListener listenerObject = getListenerFromAppListener(listener);
			if (listenerObject != null) {
				listenerObject.monitorSITableIdMask &= ~SITableMonitorIdsMask;
				if (listenerObject.monitorSITableIdMask == NONE_TABLE_ID_MASK) {
					notifySITableStatusListenerList
							.removeElement(listenerObject);
					if (notifySITableStatusListenerList.size() == 0) {
						natSetSITableStatusListenerHandlerCallBack(null);
					}
				}
			}
		}

		/**
		 * Get the engine handler listener from the appplication listener.
		 *
		 * @param listener
		 *            of the application to monitor the SI table.
		 * @return the engine listener.
		 */
		private SITableStatusListener getListenerFromAppListener(
				final MonitorSITableStatusListener listener) {
			SITableStatusListener listenerObject = null;
			for (int i = 0; i < notifySITableStatusListenerList.size(); i++) {
				listenerObject = (SITableStatusListener) (notifySITableStatusListenerList
						.elementAt(i));
				if (listenerObject.monitorSITableListener == listener) {
					break;
				} else {
					listenerObject = null;
				}
			}
			return listenerObject;
		}

		/**
		 * Get the the table id mask from the table id.
		 *
		 * @param tableId
		 *            of the table for which table mask is required.
		 * @return a table mask corresponding to the table id.
		 */
		private int getSITableIdMask(final int tableId) {
			int maskValue = NONE_TABLE_ID_MASK;
			switch (tableId) {
			case MonitorSITableStatusListener.NIT_TABLE_ID:
				maskValue = NIT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.BAT_TABLE_ID:
				maskValue = BAT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.SDT_TABLE_ID:
				maskValue = SDT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.EIT_PF_TABLE_ID:
				maskValue = EIT_PF_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.EIT_SCH_TABLE_ID:
				maskValue = EIT_SCH_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.EIT_REF_TABLE_ID:
				maskValue = EIT_REF_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.TDT_TABLE_ID:
				maskValue = TDT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.TOT_TABLE_ID:
				maskValue = TOT_TABLE_ID_MASK;
				break;
			//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//
			case MonitorSITableStatusListener.PDT_TABLE_ID_001:
				maskValue = PDT_TABLE_ID_MASK_001;
				break;
			//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//
			default:
				break;
			}
			return maskValue;
		}
	}

	/**
	 * SI table engine monitoring listener handler class.
	 */
	private class UnAuthorizeSITableStatusListenerHandler {
		/**
		 * SI table engine monitoring listener Vector.
		 */
		private Vector notifyUnAuthorizeSITableStatusListenerList = null;

		/**
		 * CallBack function for native SI Table change event.
		 *
		 * @param tableId
		 *            is the table id of the native SI Table change event.
		 * @param batNitId
		 *            is the network/boquet id of the native SI Table change
		 *            event.
		 * @param tId
		 *            is the transport stream id of the native SI Table change
		 *            event.
		 * @param sId
		 *            is the service id of the native SI Table change event.
		 */
		public void UnAuthorizeSITableEventNotification(final int tableId, final int batNitId, final int tId,
				final int sId ) {
			UnAuthorizeSITableStatusListener tableStatusListener;
			int tableIdMask = NONE_TABLE_ID_MASK;
			Vector objList = null;
			boolean invalidTable = false;

			for (int i = 0; i < notifyUnAuthorizeSITableStatusListenerList.size(); i++)
			{
				invalidTable = false;

				tableStatusListener = (UnAuthorizeSITableStatusListener) (notifyUnAuthorizeSITableStatusListenerList
						.elementAt(i));

				tableIdMask = getSITableIdMask(tableId);

				if (((tableStatusListener.UnAuthorizeSITableIdMask) & tableIdMask) == tableIdMask)
				{
					objList = new Vector(1, 1);
					if(objList != null)
					{
						switch (tableId)
						{
						case MonitorUnAuthorizeSITableStatusListener.NIT_TABLE_ID:
							objList.addElement(new Integer(batNitId));
							break;
						default:
							invalidTable = true;
						}

						if(invalidTable == true)
						{
							break;
						}
						tableStatusListener.UnAuthorizeSITableListener.UnAuthorizeSITableAquired(
								tableId, objList);
					}
				}
			}
		}

		/**
		 * SI table engine Unauthorize listener handler constructor.
		 *
		 */
		public UnAuthorizeSITableStatusListenerHandler() {
			notifyUnAuthorizeSITableStatusListenerList = new Vector(0, 5);
		}

		/**
		 * Function register the un authorize engine table listener for the
		 * application.
		 *
		 * @param SITableMonitorIdsMask
		 * @see SIManager <code>SIManager</code> for more information.
		 * @param listener
		 * @see SIManager <code>SIManager</code> for more information.
		 */
		public void registerUnAuthorizeSITableStatusMonitor(final int SITableIdsMask,
				final MonitorUnAuthorizeSITableStatusListener listener) {
			UnAuthorizeSITableStatusListener listenerObject = null;
			boolean addNewListener = false;

			if (notifyUnAuthorizeSITableStatusListenerList.size() == 0) {
				natSetUnAuthorizeSITableListenerHandlerCallBack(UnAuthorizeSItableListenerHandler);
				addNewListener = true;
			} else {
				// search the listener.
				listenerObject = getListenerFromAppListener(listener);
				if (listenerObject == null) {
					addNewListener = true;
				} else {
					listenerObject.UnAuthorizeSITableIdMask |= SITableIdsMask;
				}
			}
			if (addNewListener == true) {
				listenerObject = new UnAuthorizeSITableStatusListener(
						SITableIdsMask, listener);
				notifyUnAuthorizeSITableStatusListenerList.addElement(listenerObject);

			}
		}

		/**
		 * Function un register the unauthorize engine table monitor listener for the
		 * application.
		 *
		 * @param SITableMonitorIdsMask
		 * @see SIManager <code>SIManager</code> for more information.
		 * @param listener
		 * @see SIManager <code>SIManager</code> for more information.
		 */
		public void deRegisterUnAuthorizeSITableStatusMonitor(final int SITableIdsMask,

				final MonitorUnAuthorizeSITableStatusListener listener) {
			UnAuthorizeSITableStatusListener listenerObject = getListenerFromAppListener(listener);
			if (listenerObject != null) {
				listenerObject.UnAuthorizeSITableIdMask &= ~SITableIdsMask;
				if (listenerObject.UnAuthorizeSITableIdMask == NONE_TABLE_ID_MASK) {
					notifyUnAuthorizeSITableStatusListenerList
							.removeElement(listenerObject);
					if (notifyUnAuthorizeSITableStatusListenerList.size() == 0) {
						natSetUnAuthorizeSITableListenerHandlerCallBack(null);
					}
				}
			}
		}

		/**
		 * Get the engine handler listener from the appplication listener.
		 *
		 * @param listener
		 *            of the application to monitor the SI table.
		 * @return the engine listener.
		 */
		private UnAuthorizeSITableStatusListener getListenerFromAppListener(
				final MonitorUnAuthorizeSITableStatusListener listener) {
			UnAuthorizeSITableStatusListener listenerObject = null;
			for (int i = 0; i < notifyUnAuthorizeSITableStatusListenerList.size(); i++) {

				listenerObject = (UnAuthorizeSITableStatusListener) (notifyUnAuthorizeSITableStatusListenerList
						.elementAt(i));
				if (listenerObject.UnAuthorizeSITableListener == listener) {
					break;
				} else {
					listenerObject = null;
				}
			}
			return listenerObject;
		}

		/**
		 * Get the the table id mask from the table id.
		 *
		 * @param tableId
		 *            of the table for which table mask is required.
		 * @return a table mask corresponding to the table id.
		 */
		private int getSITableIdMask(final int tableId) {
			int maskValue = NONE_TABLE_ID_MASK;
			switch (tableId) {
			case MonitorSITableStatusListener.NIT_TABLE_ID:
				maskValue = NIT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.BAT_TABLE_ID:
				maskValue = BAT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.SDT_TABLE_ID:
				maskValue = SDT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.EIT_PF_TABLE_ID:
				maskValue = EIT_PF_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.EIT_SCH_TABLE_ID:
				maskValue = EIT_SCH_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.EIT_REF_TABLE_ID:
				maskValue = EIT_REF_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.TDT_TABLE_ID:
				maskValue = TDT_TABLE_ID_MASK;
				break;
			case MonitorSITableStatusListener.TOT_TABLE_ID:
				maskValue = TOT_TABLE_ID_MASK;
				break;
			default:
				break;
			}
			return maskValue;
		}
	}
	
	private class BroadcasterNetworkTuneListenerHandler {
		/* */
		private Vector notifyBroadcasterNetworkTuneListenerList = null;

		/**
		 * Callback from native
		 */
		public void notifyTuneToBroadcasterNetwork() {
			for (int i = 0; i < notifyBroadcasterNetworkTuneListenerList.size(); i++) {
				((BroadcasterNetworkTuneListener) notifyBroadcasterNetworkTuneListenerList
						.elementAt(i)).tuneToBroadcasterNetwork();
			}
		}

		public BroadcasterNetworkTuneListenerHandler() {
			notifyBroadcasterNetworkTuneListenerList = new Vector(0, 1);
		}

		public void registerBroadcasterNetworkTuneListener(
				final BroadcasterNetworkTuneListener tuneBackListener) {
			if (notifyBroadcasterNetworkTuneListenerList.size() == 0) {
				notifyBroadcasterNetworkTuneListenerList
						.addElement(tuneBackListener);
				natSetBroadcasterNetworkTuneListenerHandlerCallback(broadcasterNetworkTuneListenerHandler);

			} else if (notifyBroadcasterNetworkTuneListenerList
					.contains(tuneBackListener) == false) {
				notifyBroadcasterNetworkTuneListenerList
						.addElement(tuneBackListener);
			}
		}

		public void deRegisterBroadcasterNetworkTuneListener(
				final BroadcasterNetworkTuneListener tuneBackListener) {
			if (notifyBroadcasterNetworkTuneListenerList.size() > 0) {
				notifyBroadcasterNetworkTuneListenerList
						.removeElement(tuneBackListener);
				if (notifyBroadcasterNetworkTuneListenerList.size() == 0) {
					natSetBroadcasterNetworkTuneListenerHandlerCallback(null);
				}
			}
		}
	}


	//[FEATURE_EIT_CACHE_IN_FLASH_START]//
	private class EITStorageStatusListenerHandler {
		/* */
		private Vector notifyEITStorageStatusListenerList = null;

		/**
		 * Callback from native
		 */
		public void notifyEITStorageStatus(final int status) {
			for (int i = 0; i < notifyEITStorageStatusListenerList.size(); i++) {
				((EITStorageStatusListener) notifyEITStorageStatusListenerList
						.elementAt(i)).notifyEITStorageStatus(status);
			}
		}

		public EITStorageStatusListenerHandler() {
			notifyEITStorageStatusListenerList = new Vector(0, 1);
		}

		public void registerEITStorageStatusListener(
				final EITStorageStatusListener listener) {
			if (notifyEITStorageStatusListenerList.size() == 0) {
					notifyEITStorageStatusListenerList
							.addElement(listener);
				natSetEITStorageStatusListenerHandlerCallback(eitStorageStatusListenerHandler);

				} else if (notifyEITStorageStatusListenerList
						.contains(listener) == false) {
					notifyEITStorageStatusListenerList
							.addElement(listener);
			}
		}

		public void derRegisterEITStorageStatusListener(
				final EITStorageStatusListener listener) {
			if (notifyEITStorageStatusListenerList.size() > 0) {
					notifyEITStorageStatusListenerList
							.removeElement(listener);
				if (notifyEITStorageStatusListenerList.size() == 0) {
					natSetEITStorageStatusListenerHandlerCallback(null);
				}
			}
		}
	}

	//[FEATURE_EIT_CACHE_IN_FLASH_END]//

	private class EITscScanStatusListenerHandler {
		/* */
		private Vector notifyEITscScanStatusListenerList = null;

		/**
		 * Callback from native
		 */
		public void notifyEITscScanStatus(final int status, final int error) {
			for (int i = 0; i < notifyEITscScanStatusListenerList.size(); i++) {
				((EITscScanStatusListener) notifyEITscScanStatusListenerList
						.elementAt(i)).notifyEITscScanStatus(status, error);
			}
		}

		public EITscScanStatusListenerHandler() {
			notifyEITscScanStatusListenerList = new Vector(0, 1);
		}

		public void registerEITscScanStatusListener(
				final EITscScanStatusListener listener) {
			if (notifyEITscScanStatusListenerList.size() == 0) {
				notifyEITscScanStatusListenerList.addElement(listener);
				natSetEITscScanStatusListenerHandlerCallback(eitscScanStatusListenerHandler);

                }
            else if (notifyEITscScanStatusListenerList.contains(listener) == false) {
				notifyEITscScanStatusListenerList.addElement(listener);
			}
		}

		public void deRegisterEITscScanStatusListener(
				final EITscScanStatusListener listener) {
			if (notifyEITscScanStatusListenerList.size() > 0) {
				notifyEITscScanStatusListenerList.removeElement(listener);
				if (notifyEITscScanStatusListenerList.size() == 0) {
					natSetEITscScanStatusListenerHandlerCallback(null);
				}
			}
		}
	}

//[FEATURE_CHANNEL_SEGMENTATION_START]//

	/* private internal class for service tuneback status */
	private class ServiceTunebackStatusListenerHandler {
		/**
		 * Vector for ServiceTunebackStatus listener.
		 */
		private Vector serviceTunebackStatusListenerList = null;

		/* call back method for the native layer */
		public void notifyServiceTunebackStatus(final int locType, final int svId,
				final int tsId, final int onId) {
			ServiceLocator serviceLocator;
			try {
				serviceLocator = new DVBServiceLocatorImpl(locType, svId, tsId, onId);
				for (int count = 0; count < serviceTunebackStatusListenerList.size(); count++) {
					((ServiceTunebackStatusListener) serviceTunebackStatusListenerList
					.elementAt(count)).notifyServiceTunebackStatus(serviceLocator);
				}
			} catch (InvalidLocatorException e) {

			}
		}

		/**
		 * Default constructor.
		 *
		 */
		public ServiceTunebackStatusListenerHandler() {
			serviceTunebackStatusListenerList = new Vector(0, 1);
		}

		/**
		 * Method to register the listener for handling Service Tuneback Status
		 */
		public void addServiceTunebackStatusListener(
			final ServiceTunebackStatusListener serviceTunebackStatusListener) {
			if (serviceTunebackStatusListener != null) {
				if (serviceTunebackStatusListenerList.size() == 0) {
					serviceTunebackStatusListenerList.addElement(serviceTunebackStatusListener);
					natSetServiceTunebackStatusListenerHandlerCallback(serviceTunebackStatusListenerHandler);
				}
			}
		}

		/**
		 * Method to de-register the listener for Service Tuneback Status
		 */
		public void removeServiceTunebackStatusListener(
			final ServiceTunebackStatusListener serviceTunebackStatusListener) {
			if (serviceTunebackStatusListenerList.size() > 0) {
				serviceTunebackStatusListenerList.removeElement(serviceTunebackStatusListener);
				if (serviceTunebackStatusListenerList.size() == 0) {
					natSetServiceTunebackStatusListenerHandlerCallback(null);
				}
			}
		}
	}
//[FEATURE_CHANNEL_SEGMENTATION_END]//


	/**
	 * Default constructor of the SI Manager Implementation class.
	 *
	 */
	public SIManagerImpl() {
		this.tableStatusListenerHandler = new SITableStatusListenerHandler();
		this.UnAuthorizeSItableListenerHandler = new UnAuthorizeSITableStatusListenerHandler();
		this.broadcasterNetworkTuneListenerHandler = new BroadcasterNetworkTuneListenerHandler();
		//[FEATURE_EIT_CACHE_IN_FLASH_START]//
		this.eitStorageStatusListenerHandler = new EITStorageStatusListenerHandler();
		//[FEATURE_EIT_CACHE_IN_FLASH_END]//
		this.eitscScanStatusListenerHandler = new EITscScanStatusListenerHandler();
		//[FEATURE_CHANNEL_SEGMENTATION_START]//
		this.serviceTunebackStatusListenerHandler = new ServiceTunebackStatusListenerHandler();
		//[FEATURE_CHANNEL_SEGMENTATION_END]//
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void monitorSITableStatus(final int SITableMonitorIdsMask,
			final MonitorSITableStatusListener listener) {
		tableStatusListenerHandler.registerSITableStatusMonitor(
				SITableMonitorIdsMask, listener);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void clearSITableStatusMonitor(final int SITableMonitorIdsMask,
			final MonitorSITableStatusListener listener) {
		tableStatusListenerHandler.deRegisterSITableStatusMonitor(
				SITableMonitorIdsMask, listener);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */

	public void registerUnAuthorizeSITableStatusMonitor(final int UnAuthorizeSITableIdsMask,
			final MonitorUnAuthorizeSITableStatusListener listener)
	{
		if(listener != null)
		{
			UnAuthorizeSItableListenerHandler.registerUnAuthorizeSITableStatusMonitor(
					UnAuthorizeSITableIdsMask,
					listener );
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void deRegisterUnAuthorizeSITableStatusMonitor(final int UnAuthorizeSITableIdsMask,
			final MonitorUnAuthorizeSITableStatusListener listener)
	{
		UnAuthorizeSItableListenerHandler.deRegisterUnAuthorizeSITableStatusMonitor(
			UnAuthorizeSITableIdsMask,
			listener );
	}

	public boolean getSITableLoadStatus(final int siTableId) {
		boolean isLoaded = false;
		final int ret = natGetSITableLoadStatus(siTableId);

		if (ret == JNI.TRUE) {
			isLoaded = true;
		}

		return isLoaded;
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void registerEITStorageStatusListener(
			final EITStorageStatusListener listener) {
		//[FEATURE_EIT_CACHE_IN_FLASH_START]//
		if (featureEnabled) {
			eitStorageStatusListenerHandler.registerEITStorageStatusListener(listener);
		} else
		//[FEATURE_EIT_CACHE_IN_FLASH_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EIT_CACHE_IN_FLASH);
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void deRegisterEITStorageStatusListener(
			final EITStorageStatusListener listener) {
		//[FEATURE_EIT_CACHE_IN_FLASH_START]//
		if (featureEnabled) {
			eitStorageStatusListenerHandler.derRegisterEITStorageStatusListener(listener);
		} else
		//[FEATURE_EIT_CACHE_IN_FLASH_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EIT_CACHE_IN_FLASH);
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
    public void registerEITscScanStatusListener(
    		final EITscScanStatusListener listener) {
            eitscScanStatusListenerHandler.registerEITscScanStatusListener(listener);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void deRegisterEITscScanStatusListener(
			final EITscScanStatusListener listener) {
            eitscScanStatusListenerHandler.deRegisterEITscScanStatusListener(listener);
	}

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	/**
	 * @see <code>SIManager</code> for more information.
	 */
	public void registerServiceTunebackStatusListener(
			final ServiceTunebackStatusListener serviceTunebackStatusListener){
		if (serviceTunebackStatusListener != null) {
			serviceTunebackStatusListenerHandler.addServiceTunebackStatusListener(
			serviceTunebackStatusListener);
		}
	}

	/**
	 * @see <code>SIManager</code> for more information.
	 */
	public void deRegisterServiceTunebackStatusListener(
			final ServiceTunebackStatusListener serviceTunebackStatusListener) {
		if (serviceTunebackStatusListener != null) {
			serviceTunebackStatusListenerHandler.removeServiceTunebackStatusListener(
			serviceTunebackStatusListener);
		}
	}

	/**
	 * @see <code>SIManager</code> for more information.
	 */
	public void setSwitchedServiceData(final SwitchedServiceInfo switchSerInfo) {
		if (switchSerInfo == null) {
			throw new IllegalArgumentException(
					"switchSerInfo object is null");
		}
		natSetSwitchedServiceData(switchSerInfo);
	}

	/**
	 * @see <code>SIManager</code> for more information.
	 */
	public PromoTextInfo getPromoTextInfo() throws DataNotAvailableException {
		return new PromoTextInfoImpl();
	}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void registerBroadcasterNetworkTuneListener(
			final BroadcasterNetworkTuneListener listener) {
		broadcasterNetworkTuneListenerHandler
				.registerBroadcasterNetworkTuneListener(listener);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void deRegisterBroadcasterNetworkTuneListener(
			final BroadcasterNetworkTuneListener listener) {
		broadcasterNetworkTuneListenerHandler
				.deRegisterBroadcasterNetworkTuneListener(listener);

	}

	private class SIQueryListenerHandler {
		/* */
		private Vector notifySIQueryListenerList = null;

		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * Callback from native
		 */
		public void queryResponseAvailable(final int queryHandle, final int status) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < notifySIQueryListenerList.size(); i++) {
				final SIQueryStatus siQueryStatus = new SIQueryStatus(queryHandle,
						status);

				if (((AbstractListener) (notifySIQueryListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					(((SIQueryListener) ((AbstractListener) (notifySIQueryListenerList
							.elementAt(i))).getListener()))
							.notifySIQueryResponseAvailable(siQueryStatus);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifySIQueryListenerList);
				if (notifySIQueryListenerList.size() == 0) {
					natSetSIQueryListenerHandlerCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		public SIQueryListenerHandler() {
			notifySIQueryListenerList = new Vector(0, 5);
		}

		public void registerSIQueryListener(final SIQueryListener extInfoListener) {
			AbstractListener abstractListenerObj = null;
			if (notifySIQueryListenerList.size() == 0) {
				natSetSIQueryListenerHandlerCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(extInfoListener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(extInfoListener,
						AbstractListener.STATE_ALIVE);
			}

			final AbstractListener listenerObj = AbstractListenerUtil.getAbstractListener(
										notifySIQueryListenerList, extInfoListener);
			
			// add listener object to the list of listeners registered
			if (null == listenerObj) {
				notifySIQueryListenerList.addElement(abstractListenerObj);
			}
			/**
			 * Its to handle the cases where in same callback context 
			 * EPG remove and add the same listener again. 
			 */			
			else { 
				if ( AbstractListener.STATE_TO_REMOVE == listenerObj.getState()) {
					listenerObj.setState(AbstractListener.STATE_TO_ADD);
				}
			}	
		}

		public void deRegisterSIQueryListener(final SIQueryListener extInfoListener) {
			if (notifySIQueryListenerList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(notifySIQueryListenerList,
								extInfoListener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj
								.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifySIQueryListenerList
								.removeElement(abstractListenerObj);
					}
				}

				if (notifySIQueryListenerList.size() == 0) {
					natSetSIQueryListenerHandlerCallback(null);
				}
			}
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void registerSIQueryListener(final SIQueryListener listener) {
		if (listener != null) {
			if (siQueryListenerHandler == null) {
				siQueryListenerHandler = new SIQueryListenerHandler();
			}
			siQueryListenerHandler.registerSIQueryListener(listener);
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void deRegisterSIQueryListener(final SIQueryListener listener) {
		if (listener != null) {
			if (siQueryListenerHandler != null) {
				siQueryListenerHandler.deRegisterSIQueryListener(listener);
			}
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public PPVOfferList getOfferList(final PPVOfferFilter filter) {
		//[FEATURE_MULTI_OFFER_START]//
		if (featureEnabled) {
			return new PPVOfferListImpl(filter);
		} else
		//[FEATURE_MULTI_OFFER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MULTI_OFFER);
		}
	}

	public SIQueryStatus sendSIQuery(final SIQueryRequest queryObj)
			throws DataNotAvailableException {
		final SIQueryStatus siQueryStatus = new SIQueryStatus();
		final int status = natSendSIQueryRequest((SIQueryFilterImpl) queryObj
				.getSIQueryFilter(), siQueryStatus);

		if (status == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Data Not Available");
		}

		return siQueryStatus;
	}

	/**
	 * @see SIManager for more information.
	 */
	public SIQueryResponse getSIQueryResponse(final int queryType, final int queryHandle)
			throws SIQueryException {
		SIQueryResponse resp = null;
		switch (queryType) {
		case SIQueryFilter.QUERY_TYPE_OFFER:
			//[FEATURE_MULTI_OFFER_START]//
			if(featureEnabled)
			{
				resp = new MultiOfferSiQueryResponseImpl(queryHandle);
				break;
			}
			else
			//[FEATURE_MULTI_OFFER_END]//
			{
				throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_MULTI_OFFER);
			}
		case SIQueryFilter.QUERY_TYPE_GRID:
		case SIQueryFilter.QUERY_TYPE_EVENT:
		case SIQueryFilter.QUERY_TYPE_EVENT_LIST:
			resp = new GridSIQueryResponseImpl(queryHandle);
			break;
		default:
			throw new SIQueryException(SIQueryException.INVALID_QUERY_TYPE);
		}

		return resp;
	}

	/**
	 * @see SIManager#cancelAllSIQueries(int) for more information
	 */
	public void cancelAllSIQueries(final int queryType) throws SIQueryException {
		if (queryType < SIQueryFilter.QUERY_TYPE_OFFER
				|| queryType > SIQueryFilter.QUERY_TYPE_GRID) {
			throw new SIQueryException(SIQueryException.INVALID_QUERY_TYPE);
		}
		if (natCancelSIQuery(queryType, 0) == JNI.ERROR) {
			throw new SIQueryException(
					SIQueryException.UNABLE_TO_CANCEL_REQUEST);
		}
	}

	/**
	 * @see SIManager#cancelSIQuery(SIQueryResponse) for more information
	 */
	public void cancelSIQuery(final int queryType, final int queryHandle)
			throws SIQueryException {
		if (queryType < SIQueryFilter.QUERY_TYPE_OFFER
				|| queryType > SIQueryFilter.QUERY_TYPE_GRID) {
			throw new SIQueryException(SIQueryException.INVALID_QUERY_TYPE);
		}
		if (queryHandle == 0) {
			throw new SIQueryException(
					SIQueryException.INVALID_QUERY_HANDLE_PASSED_TO_CANCEL_REQUEST);
		}
		if (natCancelSIQuery(queryType, queryHandle) == JNI.ERROR) {
			throw new SIQueryException(
					SIQueryException.UNABLE_TO_CANCEL_REQUEST);
		}
	}

	public ServiceList getServiceList(final ServiceFilter filter)
			throws InvalidServiceFilterException {
		return new DVBServiceListImpl(filter);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public Service getService(final ServiceFilter filter)
			throws InvalidServiceFilterException {
		final DVBServiceList dvbSvList = new DVBServiceListImpl(filter);
		DVBServiceImpl dvbSvc = null;
		if (dvbSvList != null) {
			try {
				dvbSvc = (DVBServiceImpl) (dvbSvList.elementAt(0));
			} catch (IndexOutOfBoundsException e) {
				throw new InvalidServiceFilterException(0, "No service found");
			}
		}
		return dvbSvc;
	}

	public Service getService(final int channelNumber)
			throws ServiceNotFoundException {
			return new DVBServiceImpl(channelNumber,SIManager.SOURCE_ALL, false);
	}

	public Service getService(final int channelNumber, final int sourceType)
			throws ServiceNotFoundException {
		return new DVBServiceImpl(channelNumber, sourceType, false);
	}

	public Service getService(final int channelNumber, final int sourceType,
			final boolean findNearestService) throws ServiceNotFoundException {
		return new DVBServiceImpl(channelNumber, sourceType,
				findNearestService);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public ServiceLocator getServiceLocator(final int channelNumber)
			throws InvalidParameterException {
		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl();
		final int ret = natGetServiceLocatorFromChannelNumber(channelNumber, SIManager.SOURCE_ALL, false, svcLoc);
		if (ret == JNI.ERROR) {
			throw new InvalidParameterException(0,
					"Service not found exception");
		}
		return svcLoc;
	}

	public ServiceLocator getServiceLocator(final int channelNumber, final int sourceType)
			throws InvalidParameterException {
		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl();
		final int ret = natGetServiceLocatorFromChannelNumber(channelNumber,
				sourceType, false, svcLoc);
		if (ret == JNI.ERROR) {
			throw new InvalidParameterException(0,
					"Service not found exception");
		}
		return svcLoc;
	}

	public ServiceLocator getServiceLocator(final int channelNumber, final int sourceType,
			final boolean findNearestService) throws ServiceNotFoundException {
		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl();
		final int ret = natGetServiceLocatorFromChannelNumber(channelNumber,
				sourceType, findNearestService, svcLoc);

		if (ret == JNI.ERROR) {
			throw new ServiceNotFoundException(ServiceNotFoundException.UNABLE_TO_FIND_SERVICE);
		}
		return svcLoc;
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public Service getService(final ServiceLocator svcLoc)
			throws InvalidLocatorException {
		DVBServiceImpl dvbSvc = null;
		try {
			dvbSvc = new DVBServiceImpl(svcLoc);
		} catch (ServiceNotFoundException e) {
			throw new InvalidLocatorException(0, "Service not found");
		}
		return dvbSvc;
	}


	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public EventList getServiceEventList(final ServiceLocator svcLoc,
			final EventFilter filter) throws InvalidLocatorException,
			InvalidEventFilterException {
		EventList dvbEvtList = null;

		try {
			dvbEvtList = (new DVBServiceImpl(svcLoc))
					.getServiceEventList(filter);
		} catch (InvalidServiceException e) {
			throw new InvalidLocatorException(0, "Invalid locator");
		} catch (ServiceNotFoundException e) {
			throw new InvalidLocatorException(0, "No service found");
		}
		return dvbEvtList;
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public Event getServiceEvent(final ServiceLocator svcLoc, final EventFilter filter)
			throws InvalidLocatorException, InvalidEventFilterException {
		DVBServiceImpl svc = null;
		DVBEventListImpl evtList = null;
		DVBEventImpl evt = null;

		try {
			svc = new DVBServiceImpl((ServiceLocator) svcLoc);
			evtList = (DVBEventListImpl) (svc.getServiceEventList(filter));
			if (evtList != null && evtList.size() > 0) {
				evt = (DVBEventImpl) (evtList.elementAt(0));
			}
		} catch (ServiceNotFoundException e) {
			throw new InvalidLocatorException(0, "Invalid locator");
		} catch (InvalidServiceException e) {
			throw new InvalidLocatorException(0, "Invalid locator");
		} catch (IndexOutOfBoundsException e) {
			throw new InvalidLocatorException(0, "Invalid locator");
		}

		return evt;
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public Event getServiceEvent(final EventLocator evtLoc)
			throws InvalidLocatorException {
		DVBEventImpl dvbEvt = null;
		try {
			dvbEvt = new DVBEventImpl(evtLoc);
		} catch (InvalidLocatorException e) {
			throw new InvalidLocatorException(0, "Invalid locator");
		} catch (EventNotFoundException e) {
			throw new InvalidLocatorException(0, "Event nof found");
		}
		return dvbEvt;
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public MosaicServiceInfo getMosaicServiceInfo(final ServiceLocator svcLoc)
			throws InvalidLocatorException {
		//[FEATURE_MOSAIC_START]//
		if (featureEnabled) {
			return new MosaicServiceInfoImpl(svcLoc);
		} else
		//[FEATURE_MOSAIC_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_MOSAIC);

		}
	}

	/**
	 * This method gives the locator of the service of the linkage type and
	 * table type specified.
	 *
	 * @param tableType -
	 *            TABLE_TYPE_BAT only supported
	 * @param linkageType
	 * @return
	 * @throws ServiceNotFoundException
	 * @throws InvalidParameterException
	 */
	public Locator getLinkageService(final int tableType, final int linkageType)
			throws ServiceNotFoundException, InvalidParameterException {

		if ((linkageType < 0) || (linkageType > MAX_LINKAGE_TYPE)
				|| (tableType < TABLE_TYPE_BAT) || (tableType > TABLE_TYPE_NIT)) {
			throw new InvalidParameterException(0);
		}

		final Locator serviceLocator = new DVBServiceLocatorImpl();
		final byte[] linkageDescriptor = natGetLinkageService(tableType,
				linkageType, serviceLocator);

		if (linkageDescriptor != null) {
			return serviceLocator;
		} else {
			throw new ServiceNotFoundException(0);
		}
	}

	/*
	 * This method gives the list of <code>LinkageServices</code> of the
	 * requested Service , linkage type and table type specified.
	 */

	public LinkageService[] getLinkageServices(final Object linkageRequestInfo,
			final int tableID, final int linkageType) throws ServiceNotFoundException,
			IllegalArgumentException {
		{
			LinkageService[] linkageServiceArray = null;
			int ret = 0;
			if ((linkageType < 0) || (linkageType > MAX_LINKAGE_TYPE)
					|| (null == linkageRequestInfo)) {
				throw new IllegalArgumentException();
			}
			// Validate the linkageRequestInfo based on the Table ID.
			switch (tableID) {
			case SITableIdentifiers.NIT_TABLE_ID:
			case SITableIdentifiers.BAT_TABLE_ID:
				if (!(linkageRequestInfo instanceof Integer)) {
					throw new IllegalArgumentException();
				}

				break;
			case SITableIdentifiers.SDT_TABLE_ID:
				if (!(linkageRequestInfo instanceof DVBServiceLocator)) {
					throw new IllegalArgumentException();
				}
				break;
			case SITableIdentifiers.EIT_PF_TABLE_ID:
				if (!(linkageRequestInfo instanceof DVBEventLocator)) {
					throw new IllegalArgumentException();
				}
				break;
			default: {
				throw new IllegalArgumentException();
			}
			}

			// Create the linkage service array.
			ret = natCreateLinkageServicesCache(linkageRequestInfo, tableID,
					linkageType);

			if (ret == 0) {
				throw new ServiceNotFoundException(
						ServiceNotFoundException.LINKAGE_SERVICE_NOT_AVAILABE);
			} else if (ret == JNI.ERROR) {
				throw new ServiceNotFoundException(
						ServiceNotFoundException.UNABLE_TO_GET_LINKAGE_SERVICE);
			}
			linkageServiceArray = new LinkageServiceImpl[ret];
			for (int i = 0; i < ret; i++) {
				linkageServiceArray[i] = new LinkageServiceImpl();
			}

			ret = natGetLinkageServices(linkageRequestInfo, tableID,
					linkageType, linkageServiceArray, ret);

			if (ret != JNI.OK) {
				throw new ServiceNotFoundException(
						ServiceNotFoundException.UNABLE_TO_GET_LINKAGE_SERVICE);
			}
			return linkageServiceArray;
		}
	}

	/*
	 * This method gives the list of <code>LinkageService</code> of the
	 * requested linkage type and table type specified.
	 */

	public LinkageService[] getLinkageServices(int tableType, final int linkageType)
			throws ServiceNotFoundException, IllegalArgumentException {
		{

			if ((linkageType < 0) || (linkageType > MAX_LINKAGE_TYPE)
					|| (tableType < TABLE_TYPE_BAT)
					|| (tableType > TABLE_TYPE_NIT)) {
				throw new IllegalArgumentException();
			}
			LinkageService[] linkageServiceArray = null;
			int ret = 0;
			// Convert from Table type to Table ID as Native call takes only
			// Table ID.
			if (TABLE_TYPE_NIT == tableType) {
				tableType = SITableIdentifiers.NIT_TABLE_ID;
			} else if (TABLE_TYPE_BAT == tableType) {
				tableType = SITableIdentifiers.BAT_TABLE_ID;
			}
			// Create the linkage service array.
			/**
			 * To extend the Linkage Service info for SDT and EIT new argument
			 * linkageRequestInfo is added. For Legacy Code NULL will be passed
			 * for this variable
			 */
			ret = natCreateLinkageServicesCache(null, tableType, linkageType);
			if (ret == 0) {
				throw new ServiceNotFoundException(
						ServiceNotFoundException.LINKAGE_SERVICE_NOT_AVAILABE);
			} else if (ret == JNI.ERROR) {
				throw new ServiceNotFoundException(
						ServiceNotFoundException.UNABLE_TO_GET_LINKAGE_SERVICE);
			}
			linkageServiceArray = new LinkageServiceImpl[ret];
			for (int i = 0; i < ret; i++) {
				linkageServiceArray[i] = new LinkageServiceImpl();
			}
			/**
			 * To extend the Linkage Service info for SDT and EIT new argument
			 * linkageRequestInfo is added. For Legacy Code NULL will be passed
			 * for this variable
			 */
			ret = natGetLinkageServices(null, tableType, linkageType,
					linkageServiceArray, ret);
			if (ret != JNI.OK) {
				throw new ServiceNotFoundException(
						ServiceNotFoundException.UNABLE_TO_GET_LINKAGE_SERVICE);
			}
			return linkageServiceArray;
		}
	}

	public byte[] getLinkageDescriptor(final int tableType, final int linkageType)
			throws ServiceNotFoundException, IllegalArgumentException {

		if ((linkageType < 0) || (linkageType > 255)
				|| (tableType < TABLE_TYPE_BAT) || (tableType > TABLE_TYPE_NIT)) {
			throw new IllegalArgumentException("Invalid input parameters");
		}

		final Locator serviceLocator = new DVBServiceLocatorImpl();

		final byte[] linkageDescriptor = natGetLinkageService(tableType, linkageType,
				serviceLocator);

		if ((linkageDescriptor != null) && (linkageDescriptor.length > 0)) {
			return linkageDescriptor;
		} else {
			throw new ServiceNotFoundException(0);
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void resetUpdateStatus(final int type) throws InvalidParameterException {
		if (!((type == UpdateQueryType.BAT_SERVICE_LIST) ||
	    (type == UpdateQueryType.BROADCASTER_SERVICE_LIST))) {
			throw new InvalidParameterException(0);
		}

		natHandleUpdateStatus(false, type);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public boolean getUpdateStatus(final int type) throws InvalidParameterException {

		if ((type < UpdateQueryType.BAT_SERVICE_LIST) ||
		    (type > UpdateQueryType.BROADCASTER_SERVICE_LIST)){
			throw new InvalidParameterException(0);
		}
		return natHandleUpdateStatus(true, type);
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public void initiateEITStorage() {
		//[FEATURE_EIT_CACHE_IN_FLASH_START]//
		if (featureEnabled) {
			natInitiateEITStorage();
		} else
		//[FEATURE_EIT_CACHE_IN_FLASH_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EIT_CACHE_IN_FLASH);
		}
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public int startEitScScan() {
		return natEITscScanStart();
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public int stopEitScScan() {
		return natEITscScanStop();
	}

	/**
	 * @see SIManager <code>SIManager</code> for more information.
	 */
	public Service getFirstBroadcasterNetworkService(final int serviceType)
			throws ServiceNotFoundException {
		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl();
		DVBServiceImpl dvbService = null;


		if (natGetFirstBroadcasterNetworkService(svcLoc, serviceType) == JNI.ERROR) {
			throw new ServiceNotFoundException(0,
					"The first Home network service is not found of type "
							+ serviceType);
		}

		try {
			dvbService = new DVBServiceImpl(svcLoc);
		} catch (InvalidLocatorException e) {
			throw new ServiceNotFoundException(0,
					"The first Home network service is not found of type "
							+ serviceType);
		}

		return dvbService;
	}

	public Service getBroadcasterNetworkService(final int tableId, final int serviceType,
			final int index) throws InvalidParameterException,
			ServiceNotFoundException {

		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl();
		DVBServiceImpl dvbService = null;

		if ((index < 0) || (tableId > SITableIdentifiers.TOT_TABLE_ID)
				|| (tableId < SITableIdentifiers.NIT_TABLE_ID)) {
			throw new InvalidParameterException(0);
		}

		if (natGetBroadcasterNetworkService(svcLoc, serviceType, tableId, index) == JNI.ERROR) {
			throw new ServiceNotFoundException(0,
					"The Home network service locator is not found of type "
							+ serviceType);
		}

		try {
			dvbService = new DVBServiceImpl(svcLoc);
		} catch (InvalidLocatorException e) {
			throw new ServiceNotFoundException(0,
					"The first Home network service is not found of type "
							+ serviceType);
		}

		return dvbService;
	}
	
	public boolean isServiceListAvailable(final int frontEndType) {
		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL)) {
			throw new IllegalArgumentException();
		}

		return natIsServiceListAvailable(frontEndType);
	}
	
	/* ******************************************************* */
	/* Service List Update Handler */
	/* ******************************************************* */
	/*
	 * The <code>ServiceListUpdateHandler</code> handles all registrations and
	 * deregistrations with the Native for callbacks related change in the
	 * service list.
	 */
	private class ServiceListUpdateHandler {
		/*
		 * Vector that maintains the notifications for service list update events
		 */
		private Vector notifyServiceListUpdateEventList = null;

		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * Call back method for the native layer. Called when service list
		 * update event is received. Notification whenever there is a change in
		 * the service list. NOTE: On receiving this notification event EPG
		 * shall destroy all cached service list and recreate.
		 *
		 * STATUS_SUCCESS notification is sent, when service list is created
		 * successfully. STATUS_TIME_OUT notification is sent, when project is
		 * not depended on BAT.
		 *
		 * @param source type of the source (SOURCE_HOME_NETWORK or
		 * SOURCE_OTHER_NETWORK)
		 *
		 * @param status status of the service list (STATUS_SUCCESS or
		 * STATUS_TIME_OUT)
		 * 
		 * @param tableMask tableMask for the table type	
		 * {@link com.nds.epg.si.SIManager#NIT_TABLE_ID_MASK} or 
	     * {@link com.nds.epg.si.SIManager#BAT_TABLE_ID_MASK}
	     *
		 */
		public void notifyServiceListUpdate(final int source, final int status, final int tableMask) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;
			for (int i = 0; i < notifyServiceListUpdateEventList.size(); i++) {
				final ServiceListUpdateEvent event = new ServiceListUpdateEventImpl(
						source, status, tableMask);
				// Notification to EPG that service list has been updated.
				if (((AbstractListener) (notifyServiceListUpdateEventList
						.elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
					(((ServiceListUpdateListener) ((AbstractListener) (notifyServiceListUpdateEventList
							.elementAt(i))).getListener()))
							.notifyServiceListUpdate(event);
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil
						.synchronize(notifyServiceListUpdateEventList);
				if (notifyServiceListUpdateEventList.size() == 0) {
					natSetServiceListUpdateCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/*
		 * Constructor that constructs a service list update handler object.
		 */
		public ServiceListUpdateHandler() {
			notifyServiceListUpdateEventList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for handling service list update
		 * events.
		 */
		public void addServiceListUpdateListener(
				final ServiceListUpdateListener listener) {
			AbstractListener abstractListenerObj = null;

			if (notifyServiceListUpdateEventList.size() == 0) {
				natSetServiceListUpdateCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyServiceListUpdateEventList, listener))) {
				notifyServiceListUpdateEventList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to deregister the listener for handling service list update
		 * events.
		 */
		public void removeServiceListUpdateListener(
				final ServiceListUpdateListener listener) {

			if (notifyServiceListUpdateEventList.size() > 0) {
				// remove listener object from the list of listeners registered
				final AbstractListener abstractListenerObj = AbstractListenerUtil
						.getAbstractListener(notifyServiceListUpdateEventList,
								listener);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifyServiceListUpdateEventList.removeElement(abstractListenerObj);
					}
				}

				if (notifyServiceListUpdateEventList.size() == 0) {
					natSetServiceListUpdateCallback(null);
				}
			}
		}
	}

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
	public short getStreamContent(final Object requestInfoObject,
			final int tableID) throws DataNotAvailableException {
		short ret = JNI.ERROR;
		if (tableID != SITableIdentifiers.SDT_TABLE_ID) {
			throw new FeatureNotSupportedException();
		}
		// validate RequestInfoObject based on the Table ID.
		else if (!(requestInfoObject instanceof DVBService)) {
			throw new IllegalArgumentException();
		}

		ret = natGetStreamContent(((DVBServiceLocatorImpl) ((DVBService) requestInfoObject)
				.getServiceLocator()));
		if (ret == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Data Not Available");
		}
		return ret;
	}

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
	public short getComponentType(final Object requestInfoObject,
			final int tableID) throws DataNotAvailableException {
		short ret = JNI.ERROR;
		if (tableID != SITableIdentifiers.SDT_TABLE_ID) {
			throw new FeatureNotSupportedException();
		}
		// validate RequestInfoObject based on the Table ID.
		else if (!(requestInfoObject instanceof DVBService)) {
			throw new IllegalArgumentException();
		}
		ret = natGetComponentType(((DVBServiceLocatorImpl) ((DVBService) requestInfoObject)
				.getServiceLocator()));
		if (ret == JNI.ERROR) {
			throw new DataNotAvailableException(0, "Data Not Available");
		}
		return ret;
	}

	/*
	 * Method will add the Service List update listener. The listener will be
	 * notified upon update of Service list. Note: Engine will notify service
	 * list update, considering the tables (Only NIT,BAT & NIT Both) based on
	 * Client configuration.
	 */
	public void addServiceListUpdateListener(final ServiceListUpdateListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException(
					"ServiceListUpdateListener object is null");
		}
		if (serviceListUpdateHandler == null) {
			serviceListUpdateHandler = new ServiceListUpdateHandler();
		}
		serviceListUpdateHandler.addServiceListUpdateListener(listener);
	}

	/*
	 * Method will remove the Service List Update listener.
	 */
	public void removeServiceListUpdateListener(
			final ServiceListUpdateListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException(
					"ServiceListUpdateListener object is null");
		}
		if (serviceListUpdateHandler != null) {
			serviceListUpdateHandler.removeServiceListUpdateListener(listener);
		}
	}

	public SIMetadataProvider getSIMetadataProvider() {
		if (siMetadataProviderInstance == null) {
			siMetadataProviderInstance = new SIMetadataProviderImpl();
		}
		return siMetadataProviderInstance;
	}

	/**
	 * Native method to register the engine SI table monitor listener class.
	 *
	 * @param listener
	 *            of engine SI table monitor.
	 */
	private static native void natSetSITableStatusListenerHandlerCallBack(
			SITableStatusListenerHandler listener);

	/**
	 * Native method to register the engine for un authorize SI table monitor
	 * listener class.
	 *
	 *
	 * @param listener
	 *            of engine SI table monitor.
	 */
	private static native void natSetUnAuthorizeSITableListenerHandlerCallBack(
			UnAuthorizeSITableStatusListenerHandler listener);

	/**
	 * Native method to register the tune back listener handler callback
	 *
	 * @param listener
	 */
	private static native void natSetBroadcasterNetworkTuneListenerHandlerCallback(
			BroadcasterNetworkTuneListenerHandler listener);

	private static native void natSetSIQueryListenerHandlerCallback(
			SIQueryListenerHandler listener);

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	private static native void natSetServiceTunebackStatusListenerHandlerCallback(
			ServiceTunebackStatusListenerHandler listener);

	private static native void natSetSwitchedServiceData(SwitchedServiceInfo switchSerInfo);
//[FEATURE_CHANNEL_SEGMENTATION_END]//

	/**
	 * Native method to get the service locator from the channel number.
	 *
	 * @param channelNumber
	 *            of the service.
	 * @param findNearestService
	 * @param loc
	 *            is the service locator corresponding to the channel number.
	 * @return
	 */
	private static native int natGetServiceLocatorFromChannelNumber(
			int channelNumber, int sourceType, boolean findNearestService,
			DVBServiceLocatorImpl loc);

	/**
	 *
	 *
	 * @param siTableId
	 * @return
	 */
	private static native int natGetSITableLoadStatus(int siTableId);

	private static native int natSendSIQueryRequest(
			SIQueryFilterImpl filterImpl, SIQueryStatus status);

	/**
	 *
	 * @param linkageType
	 * @param service
	 * @return sucessful or not.
	 */
	private static native byte[] natGetLinkageService(int tableType,
			int linkageType, Locator serviceLocator);

	/**
	 *
	 * @param queryType
	 * @param resp
	 * @return
	 */

	private static native int natCancelSIQuery(int queryType, int queryHandle);

	private native static boolean natHandleUpdateStatus(boolean mode, int type);


	//[FEATURE_EIT_CACHE_IN_FLASH_START]//
	private static native void natSetEITStorageStatusListenerHandlerCallback(
			EITStorageStatusListenerHandler listener);

	private static native void natInitiateEITStorage();

	//[FEATURE_EIT_CACHE_IN_FLASH_END]//

	private static native int natGetFirstBroadcasterNetworkService(
			DVBServiceLocatorImpl dvbSvcLoc, int serviceType);

	private static native int natEITscScanStart();

	private static native int natEITscScanStop();

	private static native void natSetEITscScanStatusListenerHandlerCallback(
			EITscScanStatusListenerHandler listener);

	private static native int natGetBroadcasterNetworkService(
			DVBServiceLocatorImpl dvbSvcLoc, int serviceType, int tableId,
			int index);




	/* Native methods to get the linkage services */
	/* To extend the Linkage Service info for SDT and EIT new argument linkageRequestInfo is added. For Legacy Code NULL will be passed for this variable */


	private static native int natGetLinkageServices(Object linkageRequestInfo, int tableType,
			int linkageType, LinkageService linkageServiceArray[], int numOfLinkageServices);

	private static native int natCreateLinkageServicesCache(Object linkageRequestInfo,int tableID,
			int linkageType);


	private static native void natSetServiceListUpdateCallback(
			ServiceListUpdateHandler serviceListUpdateHandler);
	
	private static native int natGetServiceListUpdateStatus(
			ServiceListUpdateEvent event, int source);
	
	private static native boolean natIsServiceListAvailable(int frontEndType);		
		
	private static native short natGetStreamContent(ServiceLocator locator);
	
	private static native short natGetComponentType(ServiceLocator locator);
}
