/* ****************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems            *
 *                                                                            *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L             *
 ******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.      *
 * without whose prior written permission its contents must not be published, *
 * adapted or reproduced in any form or disclosed or issued to any third party*
 ******************************************************************************
 *                                                                            *
 *  Project Name        :  VMEngine                                           *
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream            *
 *  File Name           :  TransportStreamManagerImpl.java                    *
 *  Author              :  Raghu G                                            *
 *  Originated          :                                                     *
 *                                                                            *
 *  Description         :  Interface to deal with various TransportStream     *
 *                         module                                             *
 *                      :                                                     *
 *                                                                            *
 ******************************************************************************
 *                                                                            *
 *  Last Modification  (Ref. PVCS for Modification History)                   *
 *  -------------------------------------------------------                   *
 *  $Revision:   1.13  $$Author:   pramodk  $$Date:   Jul 05 2007 20:57:26  $ *
 *                                                                            *
 *****************************************************************************/

package com.nds.core.epg.system.transportstream;

import java.util.Vector;

//[FEATURE_SWM_SUPPORT_START]//
import com.nds.core.epg.diagnostics.TunerStateInfoImpl;
//[FEATURE_SWM_SUPPORT_END]//
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.core.epg.user.OtherNetworkServicesListImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SITableIdentifiers;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.ActiveTransportStreamInfo;
import com.nds.epg.system.transportstream.CableNetworkInformation;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.DiSeqcConfig;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.IPAddressDescriptor;
import com.nds.epg.system.transportstream.IPHostNameDescriptor;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.LNBConfigList;
import com.nds.epg.system.transportstream.LNBConnectionConfig;
import com.nds.epg.system.transportstream.LNBMode;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.NetworkConfigList;
import com.nds.epg.system.transportstream.NetworkInfo;
import com.nds.epg.system.transportstream.NetworkInfoList;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;
import com.nds.epg.system.transportstream.NetworkScanStatusEvent;
import com.nds.epg.system.transportstream.NetworkScanStatusListener;
import com.nds.epg.system.transportstream.NetworkSearchFilter;
import com.nds.epg.system.transportstream.SignalInformationEvent;
import com.nds.epg.system.transportstream.SignalInformationListener;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.SignalQualityExListener;
import com.nds.epg.system.transportstream.SignalQualityListener;
import com.nds.epg.system.transportstream.TransportStreamFilter;
//[FEATURE_SWM_SUPPORT_START]//
import com.nds.epg.system.transportstream.SwmStatusListener;
//[FEATURE_SWM_SUPPORT_END]//
import com.nds.epg.system.transportstream.TSBufferThresholdListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.UserBandConfig;
import com.nds.epg.system.transportstream.UserBandConfigList;
import com.nds.epg.user.User;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.Locator;
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * TransportStreamManagerImpl class
 * </p>
 * singletone class for creating object of subclass of TransponderList
 */
public class TransportStreamManagerImpl extends TransportStreamManager {

	/**
	 * Locator cache type DVB FTA Search.
	 */
	private static final int LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH = 1;

	/**
	 * Signal monitoring by tuner id.
	 */
	private static final int SIGNAL_MONITOR_TYPE_NONE = 0x00;

	/**
	 * Signal monitoring by locator information.
	 */
	private static final int SIGNAL_MONITOR_TYPE_LOCATOR = 0x01;

	/**
	 * Signal strength event handler
	 */
	private SignalStrengthHandler signalStrengthHandler = null;

	/**
	 * Signal strength extended event handler
	 */
	private SignalStrengthExHandler signalStrengthExHandler = null;

	/**
	 * Signal information event handler for Live or tuner
	 */
	private SignalInformationHandler signalInformationHandler = null;

	/**
	 * Signal Lock event handler
	 */
	private SignalLockHandler signalLockHandler = null;

	/**
	 * Network Scan Hanlder
	 */
	private NetworkScanHandler networkScanHandler = null;

	/**
	 * TS Buffer Threshold handler.
	 */
	private TSBufferThresholdHandler tsBufferThresholdHandler = null;

//[FEATURE_SWM_SUPPORT_START]//
	/**
	 * SWM detection status handler.
	 */
	private SwmStatusHandler swmStatusHandler = null;
//[FEATURE_SWM_SUPPORT_END]//

	/**
	 * Method to Set the LNB Connection Configuration into PersistentStore.
	 */
	public void setLNBConnectionConfig(
			final LNBConnectionConfig connectionConfig)
			throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setLNBConnectionConfiguration(connectionConfig);
	}

	/**
	 * Method to Get the LNB Connection Configuration from PersistentStore.
	 */
	public LNBConnectionConfig getLNBConnectionConfig()
			throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getLNBConnectionConfiguration();
	}

//[FEATURE_SWM_SUPPORT_START]//
	public void startSwmDetection() {
		natStartSwmDetection();
	}

	public void stopSwmDetection() {
		natStopSwmDetection();
	}

	public void addSwmStatusListener(final SwmStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		if (swmStatusHandler == null) {
			swmStatusHandler = new SwmStatusHandler();
		}
		swmStatusHandler.registerSwmStatusListener(listener);
	}

	public void removeSwmStatusListener(final SwmStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}
		if (swmStatusHandler != null) {
			swmStatusHandler.deRegisterSwmStatusListener(listener);
		}
	}
//[FEATURE_SWM_SUPPORT_END]//

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startNetworkScan(final NetworkSearchFilter[] networkFilters,
			final NetworkInformation[] networkInformations, final boolean flush)
			throws TransportStreamException {
		int ret = JNI.ERROR;
		if ((networkFilters == null) || (networkInformations == null)
				|| (networkFilters.length == 0)
				|| (networkInformations.length == 0)
				|| (networkFilters.length != networkInformations.length)) {
			throw new IllegalArgumentException();
		}

		for (int i = 0; i < networkInformations.length; i++) {
			if (networkInformations[i] instanceof CableNetworkInformation) {
				long startFreq, endFreq;
				CableNetworkInformation cableNwInfo;
				cableNwInfo = (CableNetworkInformation) networkInformations[i];
				startFreq = cableNwInfo.getStartFrequency();
				endFreq = cableNwInfo.getEndFrequency();

				if (endFreq < startFreq) {
					throw new IllegalArgumentException();
				}
			}
		}

		ret = natStartNetworkScan(networkFilters, networkInformations, flush);
		if (ret == JNI.ERROR) {
			throw new TransportStreamException(0,
					"Unable to perform that search");
		}
	}

	/**
	 * Wrapper class for the signal strength listener.
	 *
	 */
	private class TunerListener {
		public SignalQualityListener listener = null;

		public int tunerID = JNI.ERROR;

		public TunerListener() {
			listener = null;
			tunerID = JNI.ERROR;
		}

		public TunerListener(final int tunerID,
				final SignalQualityListener signalListener) {
			this.listener = signalListener;
			this.tunerID = tunerID;
		}
	}

	/**
	 * Wrapper class for the signal Lock listener.
	 *
	 */
	private class TunerLockListener {
		public SignalLockStatusListener listener = null;

		public int tunerID = JNI.ERROR;

		public TunerLockListener() {
			listener = null;
			tunerID = JNI.ERROR;
		}

		public TunerLockListener(final int tunerID,
				final SignalLockStatusListener signalListener) {
			this.listener = signalListener;
			this.tunerID = tunerID;
		}
	}

	/**
	 * Wrapper class for the signal strength extended listener.
	 *
	 */
	private class TunerListenerEx {
		public SignalQualityExListener listener = null;

		public int tunerID = JNI.ERROR;

		public TunerListenerEx() {
			listener = null;
			tunerID = JNI.ERROR;
		}

		public TunerListenerEx(final int tunerID,
				final SignalQualityExListener signalListener) {
			this.listener = signalListener;
			this.tunerID = tunerID;
		}
	}

	/**
	 * Wrapper class for Signal Information listener.
	 *
	 */
	private class SignalInfoListener {

		public SignalInformationListener listener = null;

		public int signalSource = JNI.ERROR;

		public SignalInfoListener() {
			listener = null;
			signalSource = JNI.ERROR;
		}

		public SignalInfoListener(final int signalSource,
				final SignalInformationListener listener) {
			this.listener = listener;
			this.signalSource = signalSource;
		}
	}

	/**
	 * This private internal class handles the Signal Quality calls
	 *
	 */
	private class SignalStrengthHandler {
		/*
		 * Vector that maintains the notifications for signal strength events
		 */
		private Vector notifySignalStrengthEventList = null;

		/*
		 * call back method for the native layer. Called when signal quality
		 * event is received
		 */
		public void SignalStrengthHandlerEvent(final int tunerID,
				final int bitErrorRate, final int signalStrength,
				final int signalQuality) {

			TunerListener tunerListener = null;

			for (int i = 0; i < notifySignalStrengthEventList.size(); i++) {
				tunerListener = (TunerListener) (notifySignalStrengthEventList
						.elementAt(i));
				if (tunerListener.tunerID == tunerID) {
					tunerListener.listener.signalQuality(tunerID, bitErrorRate,
							signalStrength, signalQuality);
				}
			}
		}

		public SignalStrengthHandler() {
			notifySignalStrengthEventList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for handling signal strength events.
		 */
		public void addSignalStrengthListener(final int tunerID,
				final SignalQualityListener listener) {
			TunerListener tunerListener = getListener(tunerID, listener);

			if (tunerListener == null) {
				tunerListener = new TunerListener(tunerID, listener);
				if (notifySignalStrengthEventList.size() == 0) {
					natSetSignalQualityCallback(this);
				}
				notifySignalStrengthEventList.addElement(tunerListener);
			}
		}

		/*
		 * Method to deregister the listener for handling signal strength events
		 */
		public void removeSignalStrengthListener(final byte tunerID,
				final SignalQualityListener listener) {
			TunerListener tunerListener = null;

			if (notifySignalStrengthEventList.size() > 0) {
				tunerListener = getListener(tunerID, listener);
				if (tunerListener != null) {
					notifySignalStrengthEventList.removeElement(tunerListener);
					if (notifySignalStrengthEventList.size() == 0) {
						natSetSignalQualityCallback(null);
					}
				}
			}
		}

		/*
		 * Checks if the given signal quality is already being monitored for the
		 * given tuner
		 */
		private TunerListener getListener(final int tunerID,
				final SignalQualityListener listener) {

			boolean found = false;
			TunerListener tunerListener = null;

			for (int i = 0; ((i < notifySignalStrengthEventList.size()) && (found == false)); i++) {
				tunerListener = (TunerListener) notifySignalStrengthEventList
						.elementAt(i);
				found = ((listener == tunerListener.listener) && (tunerID == tunerListener.tunerID));
			}

			if (found != true) {
				tunerListener = null;
			}
			return tunerListener;
		}
	}

	/**
	 * This private internal class handles the Signal Quality Extended calls
	 *
	 */
	private class SignalStrengthExHandler {
		/*
		 * Vector that maintains the notifications for signal strength extended
		 * events
		 */
		private Vector notifySignalStrengthExEventList = null;

		/*
		 * Call back method for the native layer. Called when signal quality
		 * extended event is received
		 */
		public void SignalStrengthExHandlerEvent(final int tunerID,
				final int bitErrorRate, final int signalStrength,
				final int signalQuality, final int carrierNoiseRatio, final int transportStreamId) {

			TunerListenerEx tunerListener = null;

			for (int i = 0; i < notifySignalStrengthExEventList.size(); i++) {
				tunerListener = (TunerListenerEx) (notifySignalStrengthExEventList
						.elementAt(i));
				if (tunerListener.tunerID == tunerID) {
					tunerListener.listener.signalQualityEx(tunerID,
							bitErrorRate, signalStrength, signalQuality,
							carrierNoiseRatio,transportStreamId);
				}
			}
		}

		public SignalStrengthExHandler() {
			notifySignalStrengthExEventList = new Vector(0, 1);
		}

		/*
		 * Method to register the listener for handling signal strength extended
		 * events.
		 */
		public void addSignalStrengthExListener(final int tunerID,
				final SignalQualityExListener listener) {
			TunerListenerEx tunerListener = getListener(tunerID, listener);

			if (tunerListener == null) {
				tunerListener = new TunerListenerEx(tunerID, listener);
				if (notifySignalStrengthExEventList.size() == 0) {
					natSetSignalQualityExCallback(this);
				}
				notifySignalStrengthExEventList.addElement(tunerListener);
			}
		}

		/*
		 * Method to deregister the listener for handling signal strength
		 * extended events
		 */
		public void removeSignalStrengthExListener(final byte tunerID,
				final SignalQualityExListener listener) {
			TunerListenerEx tunerListener = null;

			if (notifySignalStrengthExEventList.size() > 0) {
				tunerListener = getListener(tunerID, listener);
				if (tunerListener != null) {
					notifySignalStrengthExEventList
							.removeElement(tunerListener);
					if (notifySignalStrengthExEventList.size() == 0) {
						natSetSignalQualityExCallback(null);
					}
				}
			}
		}

		/*
		 * Checks if the given signal quality extended is already being
		 * monitored for the given tuner
		 */
		private TunerListenerEx getListener(final int tunerID,
				final SignalQualityExListener listener) {

			boolean found = false;
			TunerListenerEx tunerListener = null;

			for (int i = 0; ((i < notifySignalStrengthExEventList.size()) && (found == false)); i++) {
				tunerListener = (TunerListenerEx) notifySignalStrengthExEventList
						.elementAt(i);
				found = ((listener == tunerListener.listener) && (tunerID == tunerListener.tunerID));
			}

			if (found != true) {
				tunerListener = null;
			}
			return tunerListener;
		}
	}

	/**
	 * This private internal class handles the Signal information monitoring
	 * information. This handler is based on tuner or live stream.
	 */
	private class SignalInformationHandler {

		/**
		 * Vector that maintains list of signal information listener
		 */
		private Vector notifySignalInformationList = null;

		/*
		 * Call back method for the native layer. Called when Signal Information
		 * extended event is received
		 */

		public void signalInformationHandlerEvent(final int signalSource,
				final int bitErrorRate, final int signalStrength,
				final int signalQuality, final int carrierNoiseRatio) {
			SignalInfoListener signalListener = null;
			final SignalInformationEvent signalInformation = new SignalInformationEventImpl(
					signalSource, bitErrorRate, signalStrength, signalQuality,
					carrierNoiseRatio);
			for (int i = 0; i < notifySignalInformationList.size(); i++) {
				signalListener = (SignalInfoListener) (notifySignalInformationList
						.elementAt(i));
				if (signalSource == signalListener.signalSource) {
					signalListener.listener
							.signalInfoStatusChanged(signalInformation);
				}
			}
		}

		public SignalInformationHandler() {
			notifySignalInformationList = new Vector(0, 6);
		}

		/*
		 * Method to register the listener for handling Signal Information
		 * extended events.
		 */
		public void addSignalInformationListener(final int signalSource,
				final SignalInformationListener listener) {

			SignalInfoListener signalListener = null;
			signalListener = getListener(signalSource, listener);

			if (notifySignalInformationList.size() == 0) {
				natSetSignalInformationCallback(this);
			}
			if (signalListener == null) {
				signalListener = new SignalInfoListener(signalSource, listener);
				notifySignalInformationList.addElement(signalListener);
			}

		}

		/*
		 * Method to deregister the listener for handling Signal Information
		 * extended events
		 */
		public void removeSignalInformationListener(final int signalSource,
				final SignalInformationListener listener) {

			SignalInfoListener signalListener = null;

			if (notifySignalInformationList.size() > 0) {
				signalListener = getListener(signalSource, listener);
				if (signalListener != null) {
					notifySignalInformationList.removeElement(signalListener);
				}
			}
			if (notifySignalInformationList.size() == 0) {
				natSetSignalInformationCallback(null);
			}
		}

		/**
		 * Checks if the given listener is already being monitored for the
		 * Signal Information
		 *
		 * @param vector
		 * @param listener
		 * @return
		 */
		private SignalInfoListener getListener(final int signalSource,
				final SignalInformationListener listener) {

			boolean found = false;
			SignalInfoListener signalListener = null;

			for (int i = 0; ((i < notifySignalInformationList.size()) && (found == false)); i++) {
				signalListener = (SignalInfoListener) notifySignalInformationList
						.elementAt(i);
				found = ((listener == signalListener.listener) && (signalSource == signalListener.signalSource));
			}

			if (found != true) {
				signalListener = null;
			}
			return signalListener;
		}
	}

	/**
	 * private internal class for signal lock.
	 *
	 */
	private class SignalLockHandler {
		/*
		 * Vector that maintains the notifications for signal lock events
		 */
		private Vector notifySignalLockEventList = null;

		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * call back method for the native layer. Called when signal quality
		 * event is received
		 */
		public void signalLockEvent(final int tunerID, final int isLocked) {

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < notifySignalLockEventList.size(); i++) {
				if ((((AbstractListener) (notifySignalLockEventList.elementAt(i)))
					.getState() == AbstractListener.STATE_ALIVE) &&
					(((AbstractListener)(notifySignalLockEventList.elementAt(i))).getListenerData() == tunerID)) {
					((SignalLockStatusListener) ((AbstractListener)(notifySignalLockEventList.elementAt(i))).getListener()).signalLockStatus(tunerID, isLocked);
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
					AbstractListenerUtil.synchronize(notifySignalLockEventList);
				if (notifySignalLockEventList.size() == 0) {
						natSetSignalLockCallback((byte)tunerID, null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		public SignalLockHandler() {
			notifySignalLockEventList = new Vector(0, 5);
		}

		/*
		 * Method to register the listener for handling signal lock events.
		 */
		public void addSignalLockStatusListener(final byte tunerID,
				final SignalLockStatusListener listener) {

			AbstractListener abstractListenerObj = null;

			if (notifySignalLockEventList.size() == 0) {
				natSetSignalLockCallback(tunerID, this);
			}

			// add listener object to the list of listeners registered
			if (null == (AbstractListenerUtil.getAbstractListener(
					notifySignalLockEventList, listener, tunerID))) {
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD, tunerID);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE, tunerID);
				}
				notifySignalLockEventList.addElement(abstractListenerObj);
			}
		}

		/*
		 * Method to deregister the listener for handling signal lock events.
		 */
		public void removeSignalLockStatusListener(final byte tunerID,
				final SignalLockStatusListener listener) {

			if (notifySignalLockEventList.size() > 0) {
				// remove listener object from the list of listeners registered
				AbstractListener abstractListenerObj = AbstractListenerUtil
					.getAbstractListener(notifySignalLockEventList,listener, tunerID);
				if (abstractListenerObj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						abstractListenerObj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifySignalLockEventList.removeElement(abstractListenerObj);
					}
				}
				if (notifySignalLockEventList.size() == 0) {
					natSetSignalLockCallback(tunerID, null);
				}
			}
		}

		/**
		 * Checks if the given tuner is already being monitored for the signal
		 * lock
		 *
		 * @param vector
		 * @param listener
		 * @return
		 */
		private TunerLockListener getListener(final int tunerID,
				final SignalLockStatusListener listener) {

			boolean found = false;
			TunerLockListener tunerListener = null;

			for (int i = 0; ((i < notifySignalLockEventList.size()) && (found == false)); i++) {
				tunerListener = (TunerLockListener) notifySignalLockEventList
						.elementAt(i);
				found = ((listener == tunerListener.listener) && (tunerID == tunerListener.tunerID));
			}

			if (found != true) {
				tunerListener = null;
			}
			return tunerListener;
		}
	}

	/**
	 * private internal class for network scan using which callbacks can be
	 * received from the native layer.
	 */
	private class NetworkScanHandler {

		private Vector networkScanListener = null;
		private Vector networkScanListenerType = null;

		/**
		 * Callback from native
		 */
		public void notifyServiceSearchStatus(final int status,
				final int networkType, final int locType, final int svId,
				final int tsId, final int onId, final int maxTS,
				final int curTSindex) {
			DVBServiceLocatorImpl svcLoc = null;
			NetworkScanStatusEvent scaninfo = null;
			try {
				svcLoc = new DVBServiceLocatorImpl(locType, svId, tsId, onId);
				svcLoc.setCacheType(TransportStreamManagerImpl.LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH);
				if (networkScanListener != null) {
					if (status != NetworkScanStatusListener.SEARCH_TS_SIGNAL_INFORMATION) {
						scaninfo = new NetworkScanStatusEventImpl(svcLoc,
								status, networkType, maxTS, curTSindex);
					} else {
						/*
						 * We need to pass the signal information and lock
						 * status only in case of SEARCH_TS_SIGNAL_INFORMATION.
						 */
						
						DeliveryDescriptor delDescriptor = null;
						try {
							delDescriptor = getScanDeliveryDescriptor();
						} catch (TransportStreamException e) {
						} 						
						
						
						SignalInformationEvent curTsSignalInformation = new SignalInformationEventImpl(
								SignalInformationListener.TUNER_ID_1);
						natGetSearchSignalInformation(curTsSignalInformation);
						final int curTsLockStatus = natGetSearchTSLockStatus();
						scaninfo = new NetworkScanStatusEventImpl(svcLoc,
								status, networkType, maxTS, curTSindex,
								curTsLockStatus, curTsSignalInformation, delDescriptor);
					}

					for (int i = 0; i < networkScanListener.size(); i++) {

						final int type = ((Integer) (networkScanListenerType
								.elementAt(i))).intValue();

						if (type == TransportStreamManager.REGISTER_ALL_NOTICIATIONS
								|| type == status) {
							((NetworkScanStatusListener) networkScanListener
									.elementAt(i))
									.notifyNetworkScanStatus(scaninfo);
						}
					}
				}

			} catch (InvalidLocatorException e) {
			}
		}

		/**
		 * Gives the currently scanning Transport stream delivery descriptor.
		 * 
		 * @return object DeliveryDescriptor.
		 */
		private DeliveryDescriptor getScanDeliveryDescriptor()
				throws TransportStreamException {

			int deliveryTag = natGetSearchDeliveryDescTag();
			
			DeliveryDescriptor scanDescriptor;
			int retValue = JNI.ERROR;

			switch (deliveryTag) {
			case TransportStream.TS_TYPE_SATELLITE:
				scanDescriptor = new SatelliteDeliveryDescriptorImpl();
				break;
			case TransportStream.TS_TYPE_IP: {
				final Integer addrType = new Integer(0);
				final Integer addrProtocol = new Integer(0);
				
				scanDescriptor = new IPDeliveryDescriptorImpl();
				retValue = natGetSearchIPDescriptorInfo(addrProtocol, addrType);
				if (retValue != JNI.OK) {
					throw new TransportStreamException(0,
							"Unable to get delivery descriptor");
				}
				if (addrType.intValue() == IPDeliveryDescriptorImpl.DESCRIPTOR_TYPE_ADDRESS) {
					((IPDeliveryDescriptorImpl)scanDescriptor).setIPDescriptor(new IPAddressDescriptor(addrProtocol.intValue()));
				} else if (addrType.intValue() == IPDeliveryDescriptorImpl.DESCRIPTOR_TYPE_HOSTNAME) {
					((IPDeliveryDescriptorImpl)scanDescriptor).setIPDescriptor(new IPHostNameDescriptor());
				}
			}
				break;

			default:
				throw new TransportStreamException(0, "Invalid transportStreamType");
			}
			retValue = natGetSearchDeliveryDesc(scanDescriptor);

			if (retValue == TransportStreamException.NO_DELIVERY_DESC_FOR_REGION) {
				throw new TransportStreamException(
						TransportStreamException.NO_DELIVERY_DESC_FOR_REGION);
			} else if (retValue != JNI.OK) {
				throw new TransportStreamException(0,
						"Unable to get delivery descriptor");
			}
			return scanDescriptor;
		}

		public NetworkScanHandler() {
			networkScanListener = new Vector(0, 1);
			networkScanListenerType = new Vector(0, 1);
		}

		public void registerNetworkScanListener(
				final NetworkScanStatusListener listener, final int type) {

			if (networkScanListener.size() == 0) {
				natSetNetworkScanCallback(this);
			}

			if (networkScanListener.contains(listener) == false) {
				networkScanListener.addElement(listener);
				networkScanListenerType.addElement(new Integer(type));
			}
		}

		public void deRegisterNetworkScanListener(
				final NetworkScanStatusListener listener) {
			if (networkScanListener.size() > 0) {
				final int index = networkScanListener.indexOf(listener);
				if (index >= 0) {
					networkScanListener.removeElement(listener);
					networkScanListenerType.removeElementAt(index);
				}
				if (networkScanListener.size() == 0) {
					natSetNetworkScanCallback(null);
				}
			}
		}
	}

	/**
	 * Constructor
	 */
	public TransportStreamManagerImpl() {
		signalStrengthHandler = new SignalStrengthHandler();
		signalStrengthExHandler = new SignalStrengthExHandler();
		signalInformationHandler = new SignalInformationHandler();
		signalLockHandler = new SignalLockHandler();
		networkScanHandler = new NetworkScanHandler();
	}

	/**
	 * Method to register the listener for handling signal lock events.
	 */
	public void registerSignalListener(final byte tunerID,
			final SignalLockStatusListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}
		signalLockHandler.addSignalLockStatusListener(tunerID, listener);

	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void deRegisterSignalListener(final byte tunerID,
			final SignalLockStatusListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}
		signalLockHandler.removeSignalLockStatusListener(tunerID, listener);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void registerSignalListener(final byte tunerID,
			final SignalQualityListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0,
					"Null SignalQualityListener Object");
		}
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}
		signalStrengthHandler.addSignalStrengthListener(tunerID, listener);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void deRegisterSignalListener(final byte tunerID,
			final SignalQualityListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}
		signalStrengthHandler.removeSignalStrengthListener(tunerID, listener);
	}

	/**
	 * Method to register the listener for monitoring the Signal Information on
	 * live
	 */
	public void addSignalInformationListener(final int signalSource,
			final SignalInformationListener listener)
			throws InvalidParameterException {

		int retValue = JNI.ERROR;
		if (listener == null) {

			throw new InvalidParameterException(0, "Invalid listener");
		}
		retValue = natCheckSignalSourceMask(signalSource);

		if (retValue != JNI.OK) {

			throw new InvalidParameterException(0,
					"In valid signalSource mask value");
		}
		if (signalInformationHandler == null) {
			signalInformationHandler = new SignalInformationHandler();
		}
		signalInformationHandler.addSignalInformationListener(signalSource,
				listener);

	}

	/**
	 * Method to register the listener for monitoring the Signal Information on
	 * live
	 */
	public void removeSignalInformationListener(final int signalSource,
			final SignalInformationListener listener)
			throws InvalidParameterException {
		int retValue = JNI.ERROR;

		if (listener == null) {
			throw new InvalidParameterException(0, "Invalid listener");
		}
		retValue = natCheckSignalSourceMask(signalSource);

		if (retValue != JNI.OK) {
			throw new InvalidParameterException(0,
					"In valid signalSource mask value");
		}
		signalInformationHandler.removeSignalInformationListener(signalSource,
				listener);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void registerSignalListener(final byte tunerID,
			final SignalQualityExListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0,
					"Null SignalQualityExListener Object");
		}
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}
		signalStrengthExHandler.addSignalStrengthExListener(tunerID, listener);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void deRegisterSignalListener(final byte tunerID,
			final SignalQualityExListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null Object");
		}
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}
		signalStrengthExHandler.removeSignalStrengthExListener(tunerID,
				listener);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startSignalQualityMonitoring(final byte tunerID)
			throws TransportStreamException, InvalidParameterException {

		int ret = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}

		ret = natEnableSignalQualityMonitoring(tunerID, true);

		if (ret != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_QUALITY_MONITORING_FAILED);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void stopSignalQualityMonitoring(final byte tunerID)
			throws TransportStreamException, InvalidParameterException {

		int ret = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}

		ret = natEnableSignalQualityMonitoring(tunerID, false);

		if (ret != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_QUALITY_MONITORING_FAILED);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startSignalQualityExMonitoring(final byte tunerID)
			throws TransportStreamException, InvalidParameterException {

		int ret = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}

		ret = natEnableSignalQualityExMonitoring(tunerID, true);

		if (ret != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_QUALITY_EX_MONITORING_FAILED);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void stopSignalQualityExMonitoring(final byte tunerID)
			throws TransportStreamException, InvalidParameterException {

		int ret = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner");
		}

		ret = natEnableSignalQualityExMonitoring(tunerID, false);

		if (ret != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_QUALITY_EX_MONITORING_FAILED);
		}
	}

	/**
	 * Start signal information monitoring on stream or tuner
	 *
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startSignalInformationMonitoring(final int signalSource)
			throws TransportStreamException, InvalidParameterException {

		int retValue = JNI.ERROR;

		retValue = natCheckSignalSourceMask(signalSource);
		if (retValue != JNI.OK) {
			throw new InvalidParameterException(0,
					"In valid signalSource mask value");
		}
		if (signalInformationHandler != null) {
			retValue = natEnableSignalInformationMonitoring(signalSource,
					SIGNAL_MONITOR_TYPE_NONE, null);
		} else {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_INFORMATION_MONITORING_FAILED);
		}
		if (retValue != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_INFORMATION_MONITORING_FAILED);
		}

	}

	public void startSignalInformationMonitoring(final int signalSource,
			final Locator locator) throws TransportStreamException,
			IllegalArgumentException {

		int retValue = JNI.ERROR;

		if (locator == null
				|| locator.getType() != Locator.LOCATOR_TYPE_DVB_SERVICE) {
			throw new IllegalArgumentException();
		}

		retValue = natCheckSignalSourceMask(signalSource);

		if (retValue != JNI.OK) {
			throw new IllegalArgumentException();
		}

		if (signalInformationHandler == null) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_INFORMATION_MONITORING_FAILED);
		} else {
			retValue = natEnableSignalInformationMonitoring(signalSource,
					SIGNAL_MONITOR_TYPE_LOCATOR, locator);
		}

		if (retValue != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_INFORMATION_MONITORING_FAILED);
		}
	}

	public void startSignalInformationMonitoring(final int signalSource,
			final DeliveryDescriptor deliveryDescriptor)
			throws TransportStreamException, IllegalArgumentException {
		/*
		 * this method has to be implemented when core supports delivery
		 * descriptor based monitoring
		 */
	}

	/**
	 * Stop signal information monitoring on stream or tuner
	 */
	public void stopSignalInformationMonitoring(final int signalSource)
			throws TransportStreamException, InvalidParameterException {

		int retValue = JNI.ERROR;

		retValue = natCheckSignalSourceMask(signalSource);
		if (retValue != JNI.OK) {
			throw new InvalidParameterException(0,
					"In valid signalSource mask value");
		}
		if (signalInformationHandler != null) {
			retValue = natDisableSignalInformationMonitoring(signalSource);
		} else {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_INFORMATION_MONITORING_FAILED);
		}
		if (retValue != JNI.OK) {
			throw new TransportStreamException(
					TransportStreamException.SIGNAL_INFORMATION_MONITORING_FAILED);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public int getTunerStatus(final byte tunerID)
			throws TransportStreamException, InvalidParameterException {
		int retValue = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		retValue = natGetTunerStatus(tunerID);
		if (retValue < JNI.OK) {
			throw new TransportStreamException(2, "tuner status not available");
		}
		return retValue;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public int getCurrentTunerStatus() throws TransportStreamException {
		int retValue = JNI.ERROR;

		retValue = natGetCurrentTunerStatus();
		if (retValue < JNI.OK) {
			throw new TransportStreamException(2);
		}
		return retValue;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void selectTransportStream(final byte tunerID,
			final TransportStream transportStream)
			throws InvalidParameterException, TransportStreamException {
		int retValue = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		if (transportStream == null) {
			throw new InvalidParameterException(0, "Null TransportStreamObject");
		}
		retValue = natTuneToTransportStream(tunerID,
				(TransportStreamImpl) transportStream);
		if (retValue == JNI.ERROR) {
			throw new TransportStreamException(0, "signal select unsuccessful");
		}
		if (retValue == JNI.PARAM_ERROR) {
			throw new InvalidParameterException(0, "Invalid tuning parameters");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void registerSecondaryTransportStream(final TransportStream transportStream)
			throws IllegalArgumentException, TransportStreamException {
//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			int retValue = JNI.ERROR;

			if (transportStream == null) {
				throw new IllegalArgumentException("Null TransportStreamObject");
			}

			retValue = natRegisterSecondaryTransportStream((TransportStreamImpl) transportStream);

			if (retValue == JNI.ERROR) {
				throw new TransportStreamException(0,
						"Ts registration unsuccessful");
			}
		} else
//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void selectLNBConfig(final byte tunerID, final LNBConfig lnbConfig)
			throws InvalidParameterException, TransportStreamException {
		int retValue = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		if (lnbConfig == null) {
			throw new InvalidParameterException(0, "Null TransportStreamObject");
		}
		retValue = natTuneToLNBConfig(tunerID, (LNBConfigImpl) lnbConfig);
		if (retValue < JNI.OK) {
			throw new TransportStreamException(0, "signal select unsuccessful");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void selectDiSeqcConfig(final byte tunerID,
			final DiSeqcConfig diseqcConfig) throws InvalidParameterException,
			TransportStreamException {
		int retValue = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		if (diseqcConfig == null) {
			throw new InvalidParameterException(0, "Null TransportStreamObject");
		}
		retValue = natTuneToDiSeqcConfig(tunerID,
				(DiSeqcConfigImpl) diseqcConfig);
		if (retValue < JNI.OK) {
			throw new TransportStreamException(0, "signal select unsuccessful");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void selectNetworkInfo(final byte tunerID,
			final NetworkInfo networkInfo) throws InvalidParameterException,
			TransportStreamException {
		int retValue = JNI.ERROR;
		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		if (networkInfo == null) {
			throw new InvalidParameterException(0, "Null TransportStreamObject");
		}
		retValue = natTuneToNetworkInfo(tunerID, (NetworkInfoImpl) networkInfo);
		if (retValue < JNI.OK) {
			throw new TransportStreamException(0, "signal select unsuccessful");
		}
	}

	/*
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public TransportStream getDefaultTransportStream(final byte tunerID)
			throws PersistentStoreException, InvalidParameterException {

		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		final int frontEndType = getFrontEndType();

		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDefaultTransportStream(frontEndType);
	}

	public TransportStream getDefaultTransportStream(final int frontEndType)
			throws PersistentStoreException, IllegalArgumentException {
		TransportStream tsObj = null;
		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL)) {
			throw new IllegalArgumentException("Invalid front end type");
		}
		try {
			tsObj = ((PersistentStoreManagerImpl) PersistentStoreManager
					.getInstance()).getDefaultTransportStream(frontEndType);
		} catch (InvalidParameterException e) {
			throw new IllegalArgumentException("Invalid front end type");
		}
		return tsObj;
	}

	/*
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public int getDefaultTransportStreamIndex(final byte tunerID)
			throws PersistentStoreException, InvalidParameterException {

		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}
		final int frontEndType = getFrontEndType();

		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDefaultTransportStreamIndex(frontEndType);
	}

	/*
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public int getDefaultTransportStreamIndex(final int frontEndType,
			final int entryPointListSrc) throws PersistentStoreException,
			IllegalArgumentException {

		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL)) {
			throw new IllegalArgumentException("Invalid front end type");
		}
		if ((entryPointListSrc < TransportStreamManager.ENTRY_POINT_LIST_SRC_NVRAM)
				|| (entryPointListSrc > TransportStreamManager.ENTRY_POINT_LIST_SRC_CLIENT)) {
			throw new IllegalArgumentException(
					"Invalid entry point list source");
		}

		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDefaultTransportStreamIndex(frontEndType,
				entryPointListSrc);
	}

	/*
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void setDefaultTransportStream(final byte tunerID, final int index,
			final TransportStream transportStream)
			throws PersistentStoreException, InvalidParameterException {

		if ((tunerID < TransportStreamManager.TUNER_1)
				|| (tunerID >= TransportStreamManager.MAX_TUNERS)) {
			throw new InvalidParameterException(0, "Invalid Tuner ID");
		}

		if (transportStream == null) {
			throw new InvalidParameterException(0, "Null TransportStreamObject");
		}
		final int frontEndType = getFrontEndType();

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setDefaultTransportStream(index, frontEndType, transportStream);
	}

	public void setDefaultTransportStream(final int index,
			final int frontEndType, final TransportStream transportStream)
			throws PersistentStoreException, IllegalArgumentException {

		//[FEATURE_HYBRID_SERVICE_LIST_START]//
		if (frontEndType == FrontEndType.IP) {
			throw new IllegalArgumentException("IP front end is not supported");
		}
		//[FEATURE_HYBRID_SERVICE_LIST_END]//
		if (((frontEndType < FrontEndType.SATELLITE) || (frontEndType > FrontEndType.TERRESTRIAL))
				|| (transportStream == null)) {
			throw new IllegalArgumentException(
					"Invalid frontEndType or transportStream obj is null");
		}
		final byte tsType = transportStream.getTransportStreamType();

		if (!(((frontEndType == FrontEndType.SATELLITE) && (tsType == TransportStream.TS_TYPE_SATELLITE))
				|| ((frontEndType == FrontEndType.CABLE) && (tsType == TransportStream.TS_TYPE_CABLE))
				|| ((frontEndType == FrontEndType.IP) && (tsType == TransportStream.TS_TYPE_IP)) || ((frontEndType == FrontEndType.TERRESTRIAL) && ((tsType == TransportStream.TS_TYPE_TERRESTRIAL) || (tsType == TransportStream.TS_TYPE_TERRESTRIAL_2)
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
                || (tsType == TransportStream.TS_TYPE_TERRESTRIAL)
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//
				)))) {
			throw new IllegalArgumentException(
					"Mismatched Front end type & Transport stream type");
		}
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setDefaultTransportStream(index, frontEndType, transportStream);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public TransportStreamList getTransportStreamList()
			throws PersistentStoreException {
		return new TransportStreamListImpl();
	}

	/**
	 * @throws TransportStreamException
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public TransportStreamList getTransportStreamList(
			TransportStreamFilter tsFilter) throws IllegalArgumentException, TransportStreamException {
		if (tsFilter == null) {
			throw new IllegalArgumentException();
		}

		return new TransportStreamListImpl(tsFilter);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public LNBConfigList getLNBConfigList() throws PersistentStoreException {
		return new LNBConfigListImpl();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public NetworkConfigList getNetworkConfigList()
			throws PersistentStoreException {
		return new NetworkConfigListImpl();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public NetworkInfoList getNetworkInfoList() throws PersistentStoreException {
		return new NetworkInfoListImpl();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public NetworkInformationList getNetworkInformationList(
			final int networkInfoType) throws PersistentStoreException {
		return new NetworkInformationListImpl(networkInfoType);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void commit(final int index, final LNBConfig lnbConfig)
			throws PersistentStoreException, InvalidParameterException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setLNBConfigSettings(index, lnbConfig);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void commit(final int index, final NetworkConfig networkConfig)
			throws PersistentStoreException, InvalidParameterException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setNetworkConfigSettings(index, networkConfig);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void commit(final int index, final NetworkInfo networkInfo)
			throws PersistentStoreException, InvalidParameterException {
		if (networkInfo != null) {
			((SatelliteNetworkInformationImpl) ((NetworkInfoImpl) networkInfo)
					.getSatelliteNetworkInfo()).setNetworkInfoIndex(index);
			((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
					.setNetworkInfoSettings(index,
							((NetworkInfoImpl) networkInfo)
									.getSatelliteNetworkInfo());
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void commit(final int index, final NetworkInformation networkInfo)
			throws PersistentStoreException, InvalidParameterException {
		if (networkInfo == null) {
			throw new InvalidParameterException(0, "Invalid parameter");
		}
		if (((NetworkInformationImpl) networkInfo).networkInfoType == NetworkInformation.NETWORK_INFO_TYPE_SATELLITE) {
			((SatelliteNetworkInformationImpl) networkInfo)
					.setNetworkInfoIndex(index);
			((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
					.setNetworkInfoSettings(index, networkInfo);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void commit(final int index, final TransportStream transportStream)
			throws PersistentStoreException, InvalidParameterException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setTransportStream(index, transportStream);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startNetworkScan(final NetworkSearchFilter filter,
			final NetworkInformation networkInfo, final boolean flush)
			throws TransportStreamException, InvalidParameterException {
		int ret = JNI.ERROR;
		if ((filter == null) || (networkInfo == null)) {
			throw new InvalidParameterException(0, "Invalid Parameters");
		}
		NetworkSearchFilter[] networkFilter = new NetworkSearchFilter[1];
		NetworkInformation[] networkInformation = new NetworkInformation[1];

		if (networkInfo instanceof CableNetworkInformation) {
			long startFreq, endFreq;
			CableNetworkInformation cableNwInfo;
			cableNwInfo = (CableNetworkInformation) networkInfo;
			startFreq = cableNwInfo.getStartFrequency();
			endFreq = cableNwInfo.getEndFrequency();

			if (endFreq < startFreq) {
				throw new InvalidParameterException(0, "Invalid Parameters");
			}
		}
		networkFilter[0] = filter;
		networkInformation[0] = networkInfo;

		ret = natStartNetworkScan(networkFilter, networkInformation, flush);
		if (ret == JNI.ERROR) {
			throw new TransportStreamException(0,
					"Unable to perform that search");
		}
	}

	public void deRegisterNetworkScanStatusListener(
			final NetworkScanStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException(
					"Invalid Network Scan Listener Param");
		}
		networkScanHandler.deRegisterNetworkScanListener(listener);
	}

	public void registerNetworkScanStatusListener(final int notificationType,
			final NetworkScanStatusListener listener) {
		if (listener == null) {
			throw new IllegalArgumentException(
					"Invalid Network Scan Listener Param");
		}

		networkScanHandler.registerNetworkScanListener(listener,
				notificationType);
	}

	public void startNetworkScan(final NetworkSearchFilter filter,
			final int networkInfoType, final boolean flush)
			throws TransportStreamException {
		int ret = JNI.ERROR;

		if (filter == null) {
			throw new IllegalArgumentException("Invalid Filter Parameter");
		}

		ret = natStartNetworkScanOnNIT(filter, networkInfoType, flush);
		if (ret == JNI.ERROR) {
			throw new TransportStreamException(
					TransportStreamException.UNABLE_START_NW_SCAN_ON_NIT_DELIVERY);
		}
	}

	public boolean isNetworkScanInProgress() {
		boolean isScanInProgress = false;
		int retCode = JNI.ERROR;

		retCode = natIsNetworkScanInProgress();
		if (retCode == JNI.OK) {
			isScanInProgress = true;
		}
		return isScanInProgress;
	}

	public boolean isHomeNetworkFound() {
		boolean isFound = false;
		int retCode = JNI.ERROR;

		retCode = natIsHomeNetworkFound();
		if (retCode == JNI.OK) {
			isFound = true;
		}
		return isFound;
	}

/*	public ServiceLocator getHomeTSServiceLocator()
			throws TransportStreamException {
		final DVBServiceLocatorImpl svcLoc = new DVBServiceLocatorImpl();

		final int ret = natGetHomeTSServiceLocator(svcLoc);
		if (ret == JNI.ERROR) {
			throw new TransportStreamException(
					TransportStreamException.HOME_TS_SERVICE_REF_NOT_FOUND);
		}
		return svcLoc;
	}*/

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void stopOtherNetworkServiceSearch() throws TransportStreamException {
		natStopNetworkSearch();
	}

	public ServiceList getOtherNetworkServicesSearchList(
			final DVBServiceFilter filter)
			throws InvalidServiceFilterException, TransportStreamException {
		return (ServiceList) new OtherNetworkServicesListImpl(
				OtherNetworkServicesListImpl.SEARCH_LIST_TYPE, filter,
				User.USER_SERVICE_LIST_TYPE_AUTO);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startHomeNetworkAutoSearch(final int index)
			throws TransportStreamException, InvalidParameterException {

		int ret = JNI.ERROR;

		if (index < 0) {
			throw new InvalidParameterException(0, "Invalid Parameters");
		}

		ret = natStartHomeNetworkAutoSearch(index);
		if (ret < 0) {
			throw new TransportStreamException(0,
					"Unable to perform that search");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void stopHomeNetworkAutoSearch() throws TransportStreamException {
		natStopNetworkSearch();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public LNBConfig getLNBConfig() throws TransportStreamException {
		return new LNBConfigImpl();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public NetworkInformation getNetworkInformation(final int networkInfoType) {
		NetworkInformationImpl networkInfo = null;
		switch (networkInfoType) {

		case NetworkInformation.NETWORK_INFO_TYPE_SATELLITE:
			networkInfo = new SatelliteNetworkInformationImpl();
			break;

		case NetworkInformation.NETWORK_INFO_TYPE_CABLE:
			networkInfo = new CableNetworkInformationImpl();
			break;

		case NetworkInformation.NETWORK_INFO_TYPE_CABLE_PRESET:
			networkInfo = new PreSetCableNetworkInformationImpl();
			break;

		case NetworkInformation.NETWORK_INFO_TYPE_TERRESTRIAL:
			networkInfo = new TerrestrialNetworkInformationImpl();
			break;

		case NetworkInformation.NETWORK_INFO_TYPE_ISDB_TERRESTRIAL:
			networkInfo = new ISDBTNetworkInformationImpl();
			break;

//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_START]//
		case NetworkInformation.NETWORK_INFO_TYPE_ATSC_TERRESTRIAL:
			networkInfo = new ATSCTerrestrialNetworkInformationImpl();
			break;
//[FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT_END]//

		case NetworkInformation.NETWORK_INFO_TYPE_IP:
			networkInfo = new IPNetworkInformationImpl();
			break;
            
		default:
			break;
		}

		return networkInfo;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public TransportStream getTransportStream(final int transportStreamType)
			throws IllegalArgumentException {
		TransportStreamImpl transportStream = new TransportStreamImpl(0);
		DeliveryDescriptor deliveryDescriptor = null;
		switch (transportStreamType) {
		case TransportStream.TS_TYPE_SATELLITE:
			deliveryDescriptor = new SatelliteDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_CABLE:
			deliveryDescriptor = new CableDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL:
			deliveryDescriptor = new TerrestrialDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_TERRESTRIAL_2:
			deliveryDescriptor = new Terrestrial2DeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_IP:
			deliveryDescriptor = new IPDeliveryDescriptorImpl();
			break;

		default:
			break;
		}
		try {
			transportStream.setDeliveryDescriptorEx(deliveryDescriptor);
		} catch (InvalidParameterException e) {
			transportStream = null;
			throw new IllegalArgumentException(
					"Transport Stream type is invalid");
		}
		return transportStream;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public NetworkConfig getNetworkConfig() throws TransportStreamException {
		return new NetworkConfigImpl(constructEmptyTransportStream());
	}

	public TransportStreamImpl constructEmptyTransportStream() {
		TransportStreamImpl ts = new TransportStreamImpl(0);
		DeliveryDescriptor dd = null;
		switch (((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getEntryType()) {
		case TransportStream.TS_TYPE_SATELLITE:
			dd = new SatelliteDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_CABLE:
			dd = new CableDeliveryDescriptorImpl();
			break;
		default:
			break;
		}
		try {
			ts.setDeliveryDescriptorEx(dd);
		} catch (InvalidParameterException e) {
			ts = null;
		}

		return ts;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public DiSeqcConfig getDiSeqcConfig() throws TransportStreamException {
		return new DiSeqcConfigImpl();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public NetworkConfigList getClientNetworkConfigList()
			throws TransportStreamException {
		return new NetworkConfigListImpl(true);
	}

	public NetworkConfigList getClientNetworkConfigList(final String country)
			throws IllegalArgumentException {
		NetworkConfigListImpl networkConfigList = null;

		if (country == null) {
			throw new NullPointerException();
		}
		networkConfigList = new NetworkConfigListImpl(true, country);
		return networkConfigList;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public TransportStreamList getClientNetworkTransportStreamList(
			final int networkId) throws InvalidParameterException,
			TransportStreamException {
		final TransportStreamListImpl transportStreamList = new TransportStreamListImpl(
				true, networkId);
		return transportStreamList;
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public String getNetworkName() {
		return natGetNetworkName();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public String getNetworkName(final DVBDeliveryDescriptor deliveryDesc)
			throws InvalidParameterException {
		if (deliveryDesc == null) {
			throw new InvalidParameterException(0,
					"Null DVBDeliveryDescriptor object");
		}
		return natGetSatelliteName(deliveryDesc);
	}

	/**
	 * Gets the user band Configurations of the given SATCR device
	 */
	public UserBandConfigList getUserBandConfigList()
			throws PersistentStoreException {
		final int satcrIdx = 0;
		return new UserBandConfigListImpl(LNBMode.SATCR_DEVICE_1, satcrIdx);
	}

	/**
	 * Gets the list of SatCR user band of the given SATCR device
	 */
	public UserBandConfigList getUserBandConfigList(final int satcrDevice)
			throws PersistentStoreException {
		final int satcrIdx = 0;

		return new UserBandConfigListImpl(satcrDevice, satcrIdx);
	}

	public UserBandConfigList getUserBandConfigList(final int satcrDevice,
			final int satcrIndex) throws PersistentStoreException {

		return new UserBandConfigListImpl(satcrDevice, satcrIndex);
	}

	/**
	 * Sets the LNBMode to Universal or SatCR type
	 */
	public void setLNBMode(final int lnbMode) throws InvalidParameterException,
			PersistentStoreException {
			
		if ((lnbMode < LNBMode.UNIVERSAL) || (lnbMode > LNBMode.SUPER_SATCR_EN50607)) {
			throw new InvalidParameterException(0, "Invalid Parameters");
		}
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setLNBModeType(lnbMode);
	}

	/**
	 * Gets the curent LNBMode
	 */
	public int getLNBMode() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getLNBModeType();
	}

	/**
	 * Sets the satCR Config UB Set
	 */
	public void setSatCRConfigUBSet(final int satCRConfigUBSet)
			throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setSatCRConfigUBSet(satCRConfigUBSet);
	}

	/**
	 * Gets the satCR Config UB Set
	 */
	public int getSatCRConfigUBSet() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getSatCRConfigUBSet();
	}

	public void setSwitchModes(final int[] mode)
			throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setSwitchModes(mode);
	}

	public int[] getSwitchModes() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
					.getInstance()).getSwitchModes();
	}

	public void setActiveNumOfLnbs(final int numOfLnb)
			throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setActiveNumOfLnbs(numOfLnb);
	}

	public int getActiveNumOfLnbs() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getActiveNumOfLnbs();
	}

	/**
	 * Sets the UserBand for particular tuner
	 */
	public void setActiveUserband(final int tunerId,
			final UserBandConfig userbandConfig)
			throws InvalidParameterException, PersistentStoreException {
		final int satcrIdx = 0;
		if (userbandConfig == null || tunerId < TUNER_1
				|| tunerId >= MAX_TUNERS) {
			throw new InvalidParameterException(0, "Invalid Params");
		}

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setActiveUserbandInfo(tunerId, userbandConfig, satcrIdx);
	}

	public void setActiveUserband(final int tunerId, final int satcrIndex,
			final UserBandConfig userBandConfig)
			throws IllegalArgumentException, PersistentStoreException{
		if (userBandConfig == null || tunerId < TUNER_1
				|| tunerId >= MAX_TUNERS) {
			throw new IllegalArgumentException();
		}

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setActiveUserbandInfo(tunerId, userBandConfig, satcrIndex);
	}

	/**
	 * Gets the current active UserBand for particular tuner
	 */
	public UserBandConfig getActiveUserband(final int tunerId)
			throws PersistentStoreException {
		final int satcrIdx = 0;
		final UserBandConfig userbandConfig = this.getActiveUserband(tunerId,
				satcrIdx);
		return userbandConfig;
	}

	/**
	 * Gets the current active UserBand for particular tuner
	 */
	public UserBandConfig getActiveUserband(final int tunerId,
			final int satcrIdx) throws PersistentStoreException {

		final UserBandConfig userbandConfig = new UserBandConfigImpl();

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.getActiveUserbandInfo(tunerId, userbandConfig, satcrIdx);

		return userbandConfig;
	}

	public void setSATCRConfig(final int index, final NetworkConfig info)
			throws PersistentStoreException {

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setSatCrConfig(index, info);
	}

	public NetworkConfig getSATCRConfig(final int index)
			throws PersistentStoreException {
		final NetworkConfig info = new NetworkConfigImpl();

		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.getSatCrConfig(index, info);

		return info;
	}

	public void setDCSSNITPID(final int nitPid)
			throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setDCSSNITPID(nitPid);
	}

	public int getDCSSNITPID() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDCSSNITPID();
	}

	public void setDCSSMigrationID(final int migId)
			throws PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setDCSSMigrationID(migId);
	}

	public int getDCSSMigrationID() throws PersistentStoreException {
		return ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getDCSSMigrationID();
	}
	public ActiveTransportStreamInfo getActiveTransportStreamInfo() {
		return new ActiveTransportStreamInfoImpl();
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public DeliveryDescriptor getActiveDeliveryDescriptor()
			throws TransportStreamException {
		DeliveryDescriptor activeDescriptor;
		ActiveTransportStreamInfo activeTsInfo;

		final TransportStreamManager tsManager = TransportStreamManager
				.getInstance();
		activeTsInfo = tsManager.getActiveTransportStreamInfo();
		activeDescriptor = activeTsInfo.getActiveDeliveryDescriptor();

		return activeDescriptor;

	}

	/**
	 * @ see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public DeliveryDescriptor getDeliveryDescriptor(final int networkId,
			final int transportStreamId) throws TransportStreamException {
		int retValue = JNI.ERROR;
		DeliveryDescriptor deliveryDesc;
		if ((networkId <= 0) || (transportStreamId <= 0)) {
			throw new IllegalArgumentException(
					"Invalid Params to retrieve Delivery Descriptor");
		}

		final int type = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getEntryType();

		switch (type) {
		case TransportStream.TS_TYPE_SATELLITE:
			deliveryDesc = new SatelliteDeliveryDescriptorImpl();
			break;
		case TransportStream.TS_TYPE_CABLE:
			deliveryDesc = new CableDeliveryDescriptorImpl();
			break;
		default:
			throw new TransportStreamException(0, "Invalid transportStreamType");
		}
		retValue = natGetDeliveryDescFromTransportStream(networkId,
				transportStreamId, deliveryDesc);

		if (retValue != JNI.OK) {
			if (retValue == TransportStreamException.NO_DELIVERY_DESC_FOR_REGION) {
				throw new TransportStreamException(
						TransportStreamException.NO_DELIVERY_DESC_FOR_REGION);
			} else {
				throw new TransportStreamException(0,
						"Unable to get delivery descriptor");
			}
		}

		return deliveryDesc;
	}

	/**
	 * Gets the Buffer Level Status.
	 *
	 * @return bufferLevelStatus.
	 * @throws TransportStreamException
	 *             if unable to get buffer level status
	 */
	public int getTSBufferLevel() {
		final int bufferLevel = natGetTSBufferLevel();
		return (bufferLevel);
	}

	class TSBufferThresholdHandler {
		private Vector notifyTSBufferThresholdListenerList = null;

		/**
		 * Call back method for the native layer
		 *
		 * @param byte threshold
		 */
		public void notifyTSBufferThresholdReached(final byte threshold) {
			for (int i = 0; i < notifyTSBufferThresholdListenerList.size(); i++) {
				((TSBufferThresholdListener) notifyTSBufferThresholdListenerList
						.elementAt(i)).TSBufferThresholdReached(threshold);
			}
		}

		public TSBufferThresholdHandler() {
			notifyTSBufferThresholdListenerList = new Vector(0, 1);
		}

		public void registerTSBufferThresholdListener(
				final TSBufferThresholdListener tsBufferThresholdListener) {
			if (notifyTSBufferThresholdListenerList.size() == 0) {
				natSetTSBufferThresholdCallback(tsBufferThresholdHandler);
			}
			if (!notifyTSBufferThresholdListenerList
					.contains(tsBufferThresholdListener)) {
				notifyTSBufferThresholdListenerList
						.addElement(tsBufferThresholdListener);
			}
		}

		public void deRegisterTSBufferThresholdListener(
				final TSBufferThresholdListener tsBufferThresholdListener) {
			if (notifyTSBufferThresholdListenerList.size() > 0) {
				notifyTSBufferThresholdListenerList
						.removeElement(tsBufferThresholdListener);
				if (notifyTSBufferThresholdListenerList.size() == 0) {
					natSetTSBufferThresholdCallback(null);
					tsBufferThresholdHandler = null;
				}
			}

		}
	}

	/**
	 * See com.nds.epg.system.transportstream,transportstreammanager# for more
	 * information
	 */
	public void registerTSBufferThresholdListener(
			final TSBufferThresholdListener tsBufferThresholdListener) {
		if (tsBufferThresholdHandler == null) {
			tsBufferThresholdHandler = new TSBufferThresholdHandler();
		}
		tsBufferThresholdHandler
				.registerTSBufferThresholdListener(tsBufferThresholdListener);
	}

	/**
	 * See com.nds.epg.system.transportstream,transportstreammanager# for more
	 * information
	 */
	public void deRegisterTSBufferThresholdListener(
			final TSBufferThresholdListener tsBufferThresholdListener) {
		if (tsBufferThresholdHandler != null) {
			tsBufferThresholdHandler
					.deRegisterTSBufferThresholdListener(tsBufferThresholdListener);
		}
	}

	/**
	 * @see TransportStreamManager#addSupplementaryNetworkInformation() for more
	 *      information
	 */
	public void addSupplementaryNetworkInformation()
			throws TransportStreamException {
		if (natAddSupplementaryNetworkInformation() == JNI.ERROR) {
			throw new TransportStreamException(
					TransportStreamException.UABLE_TO_ADD_SUPPLEMENTARY_NETWORK_INFORMATION);
		}
	}

	/**
	 * @see TransportStreamManager#registerHomeTsForSiMonitoring() for more
	 *      information
	 */
	public void registerHomeTSForSIMonitoring() throws PersistentStoreException {
		if (natRegisterHomeTSForSIMonitoring() == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
	}

	public byte[] getRegionCode(final int tableType, final int descriptorTag)
			throws InvalidParameterException, DataNotAvailableException {

		byte[] regionCode = null;

		if ((tableType > SITableIdentifiers.TOT_TABLE_ID)
				|| (tableType < SITableIdentifiers.NIT_TABLE_ID)) {
			throw new InvalidParameterException(0);
		}
		regionCode = natGetRegioncode(tableType, descriptorTag);
		if (regionCode == null) {
			throw new DataNotAvailableException(0);
		}
		return regionCode;
	}

//[FEATURE_AUTO_NETWORK_PORT_MAPPING_AND_INSTALLATION_START]//
	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void startNetworkPortMapping(NetworkSearchFilter filter, NetworkInformation networkInfo, boolean flush) throws TransportStreamException , IllegalArgumentException {
		int retValue = JNI.ERROR;
		if ((filter == null) || (networkInfo == null)) {
			throw new IllegalArgumentException("Invalid Arguement");
		}
		NetworkSearchFilter[] networkFilter = new NetworkSearchFilter[1];
		NetworkInformation[] networkInformation = new NetworkInformation[1];

		networkFilter[0] = filter;
		networkInformation[0] = networkInfo;
		/* Nat call for starting the network port mapping scan*/
		retValue = natStartNetworkPortMapping(networkFilter, networkInformation, flush);
		if (JNI.OK != retValue) {
			throw new TransportStreamException(TransportStreamException.NETWORK_PORT_MAPPING_FAILED,"Unable to perform Network port mapping search");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void stopNetworkPortMapping() throws TransportStreamException {
		int retValue = JNI.ERROR;
		/* Nat call for Stoping the network port mapping scan*/
		retValue = natStopNetworkSearch();
		if (JNI.OK != retValue) {
			throw new TransportStreamException(TransportStreamException.NETWORK_PORT_MAPPING_FAILED, "Unable to Stop the Network Port Mapping");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public void getNetworkPortMappedInfo(final int index ,final NetworkInformation networkInfo) throws TransportStreamException , IllegalArgumentException {
		int retValue = JNI.ERROR;
		if(null == networkInfo) {
			throw new IllegalArgumentException(" NetworkInformation is NULL ");
		}
		/* get the networkinformation data by sending the index */
		retValue = natGetNetworkPortMappedInfo(index, networkInfo);
		if (JNI.OK != retValue) {
			throw new TransportStreamException(TransportStreamException.NETWORK_PORT_MAPPING_FAILED, "Fetching Network Mapped data Failed");
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamManager
	 */
	public int getNetworkPortMappedCount() {
		return natGetNetworkPortMappedCount();
	}

//[FEATURE_AUTO_NETWORK_PORT_MAPPING_AND_INSTALLATION_END]//

//[FEATURE_SWM_SUPPORT_START]//
	/* private internal class to notify SWM detection status */
	private class SwmStatusHandler {

		private static final int SWM = 0;
		private static final int TUNER = 1;
		private TunerStateInfoImpl tunerState = null;

		/**
		 * Vector for SWM detection listener.
		 */
		private Vector swmStatusListenerList = null;
		/**
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/**
		 * call back method for the native layer
		 */
		public void swmStatusNotification(final int device, final int status,
				final int tunerId, final int channelFrequency) {
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < swmStatusListenerList.size(); i++) {
				if (((AbstractListener) (swmStatusListenerList.elementAt(i)))
						.getState() == AbstractListener.STATE_ALIVE) {
					if (SWM == device) {
						((SwmStatusListener) ((AbstractListener) (swmStatusListenerList
								.elementAt(i))).getListener())
								.notifySwmDetectionStatus(status);
					} else if (TUNER == device) {
						tunerState = new TunerStateInfoImpl(tunerId, status,
								channelFrequency);
						((SwmStatusListener) ((AbstractListener) (swmStatusListenerList
								.elementAt(i))).getListener())
								.notifyTunerRegistrationStatus(tunerState);
					}
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(swmStatusListenerList);

				if (swmStatusListenerList.size() == 0) {
					natSetSwmStatusCallback(null);
				}
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/**
		 * Default constructor.
		 *
		 */
		public SwmStatusHandler() {
			final int increment = 5;
			swmStatusListenerList = new Vector(0, increment);
		}

		/*
		 * Method to register the listener for Subscription Expiration
		 * notification.
		 */
		public void registerSwmStatusListener(final SwmStatusListener listener) {
			AbstractListener abstractListenerObj = null;

			if (swmStatusListenerList.contains(listener) == false) {
				if (swmStatusListenerList.size() == 0) {
					natSetSwmStatusCallback(swmStatusHandler);
				}
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					// If a listener is added in same notification callback
					// contest
					// mark the sate as STATE_TO_ADD
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE);
				}

				if (null == (AbstractListenerUtil.getAbstractListener(
						swmStatusListenerList, listener))) {
					swmStatusListenerList.addElement(abstractListenerObj);
				}
			}
		}

		/*
		 * Method to de-register the listener for Subscription Expiration
		 * notification.
		 */
		public void deRegisterSwmStatusListener(final SwmStatusListener listener) {
			if (swmStatusListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(swmStatusListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						// If a should not be removed in same notification
						// callback contest. It will be removed only after the
						// notification is over
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						swmStatusListenerList.removeElement(obj);
					}
				}
				if (swmStatusListenerList.size() == 0) {
					natSetSwmStatusCallback(null);
				}
			}
		}
	}
//[FEATURE_SWM_SUPPORT_END]//

	public int getFrontEndType() {
		return natGetFrontEndType();
	}

	public boolean isServiceFoundInLastScan() {
		return natIsServiceFoundInLastScan();
	}

	/* Native functions */
	private static native int natSetSignalQualityCallback(
			SignalStrengthHandler handlerObject);

	private static native int natSetSignalQualityExCallback(
			SignalStrengthExHandler handlerObject);

	private static native int natSetSignalInformationCallback(
			SignalInformationHandler handlerObject);

	private static native void natSetSignalLockCallback(byte tunerID,
			SignalLockHandler handlerObject);

	private static native int natEnableSignalQualityMonitoring(byte tunerID,
			boolean enable);

	private static native int natEnableSignalQualityExMonitoring(byte tunerID,
			boolean enable);

	private static native int natEnableSignalInformationMonitoring(
			int signalSourceMask, int signalMonType, Object signalMonParam);

	private static native int natDisableSignalInformationMonitoring(
			int SignalSourceMask);

	private static native int natCheckSignalSourceMask(int SignalSourceMask);

	private static native int natGetTunerStatus(byte tunerID);

	private static native int natGetCurrentTunerStatus();

	private static native int natTuneToTransportStream(byte tunerID,
			TransportStreamImpl TSObj);

	private static native int natTuneToLNBConfig(byte tunerID,
			LNBConfigImpl lnbConfig);

	private static native int natTuneToDiSeqcConfig(byte tunerID,
			DiSeqcConfigImpl diseqcConfig);

	private static native int natTuneToNetworkInfo(byte tunerID,
			NetworkInfoImpl networkInfo);

	private static native int natSetNetworkScanCallback(Object handlerObject);

	private static native int natStartHomeNetworkAutoSearch(int index);

	private static native int natStopNetworkSearch();

	private static native String natGetNetworkName();

	private static native String natGetSatelliteName(
			DVBDeliveryDescriptor deliveryDesc);

	private static native int natGetDeliveryDescFromTransportStream(
			int networkId, int transportStreamId,
			DeliveryDescriptor deliveryDesc);

	private static native int natStartNetworkScan(NetworkSearchFilter[] filter,
			NetworkInformation[] networkInfo, boolean flush);

	private static native int natStartNetworkScanOnNIT(
			NetworkSearchFilter filter, int nwType, boolean flush);

	private static native int natIsHomeNetworkFound();

	private static native int natGetTSBufferLevel();

	private static native void natSetTSBufferThresholdCallback(
			TSBufferThresholdHandler tsBufferThresholdHandler);

	private static native int natIsNetworkScanInProgress();

	private static native int natAddSupplementaryNetworkInformation();

	private static native int natRegisterHomeTSForSIMonitoring();

	private static native byte[] natGetRegioncode(int tableType,
			int descriptorTag);

	/*private static native int natGetHomeTSServiceLocator(
			DVBServiceLocatorImpl loc);*/

	/* Native method to get the front end type */
	private static native int natGetFrontEndType();

	private static native boolean natIsServiceFoundInLastScan();

//[FEATURE_SWM_SUPPORT_START]//
	private static native void natStartSwmDetection();

	private static native void natStopSwmDetection();

	private static native void natSetSwmStatusCallback(
			SwmStatusHandler swmDetectionHandler);
//[FEATURE_SWM_SUPPORT_END]//

//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
	private static native int natRegisterSecondaryTransportStream(
			TransportStreamImpl TSObj);
//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
	
	private static native int natGetSearchTSLockStatus();
	
	private static native int natGetSearchSignalInformation(SignalInformationEvent jSignalInformation);
	
	private static native int natGetSearchIPDescriptorInfo(Integer jAddrProtocol, Integer jAddrType);
	
	private static native int natGetSearchDeliveryDescTag();

	private static native int natGetSearchDeliveryDesc(DeliveryDescriptor jSearchDeliveryDesc);

//[FEATURE_AUTO_NETWORK_PORT_MAPPING_AND_INSTALLATION_START]//

	private static native int natStartNetworkPortMapping(NetworkSearchFilter[] filter,NetworkInformation[] networkInfo, boolean flush);

	private static native int natGetNetworkPortMappedInfo(int index, NetworkInformation networkInfo);

	private static native int natGetNetworkPortMappedCount();

//[FEATURE_AUTO_NETWORK_PORT_MAPPING_AND_INSTALLATION_END]//

}
