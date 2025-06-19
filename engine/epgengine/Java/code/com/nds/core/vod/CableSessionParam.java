/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.CableSessionParam class
 *  File Name           :  CableSessionParam.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 *
 ******************************************************************************/

package com.nds.core.vod;

import java.util.Vector;

/**
 * This class is used to hold the session related parameter that are specific to
 * Cable network scenario.
 */
public class CableSessionParam extends SessionParameters {

	/**
	 * Group ID acquisation source is VOD barker transport stream.
	 */
	public static final int GROUP_ID_SOURCE_ACQ_VODBARKER_TS = 0;

	/**
	 * Group ID acquisation source is DHCP private parameters.
	 */
	public static final int GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM = 1;

	/**
	 * Group ID acquisation status is OK
	 */
	public static final int GROUP_ID_ACQ_STATUS_OK = 0;

	/**
	 * Group ID acquisation status is not ok.
	 */
	public static final int GROUP_ID_ACQ_STATUS_NOT_OK = 1;

	/* macro for error case */
	private static final int ERROR = -1;

	/* macro for OK case */
	private static final int OK = 0;

	/*
	 * VOD Group ID Event handler in case of STATUS_ASYNCHRONOUS
	 */
	private static VODGroupIDStatusEventHandler groupIDListenerHandler = null;

	/*
	 * VODGroupInfo Event handler in case of acquireVODGroupIDInfo
	 */
	private static VODGroupIDInfoEventHandler groupIDInfoListenerHandler = null;

	/*
	 * Native Call For service Group ID Discovery for VOD [This will contains
	 * GroupID status and barker TS id]
	 */
	private static native int natGetCurrentVODGroupID(int groupIDAcqSource,
			Integer Object);

	// asynchronous call
	private static native int natAcquireVODGroupID(int groupIDAcqSource);

	private static native void natSetVODGroupIDEventCallback(
			VODGroupIDStatusEventHandler groupIDListenerObj);

	private static native int natSetGroupIDwithSNMP(long groupID);

	/*
	 * Native Call For service Group ID Discovery for VOD [This will contains
	 * GroupID status ,VOD service group id and linkage service URL]
	 */
	// Asynchronous call for VODGroupIDInfo event
	private static native void natSetVODGroupIDInfoEventCallback(
			VODGroupIDInfoEventHandler groupIDInfoListenerObj);

	/* Native Call For service Group ID information */
	private static native int natGetCurrentVODGroupIDInfo(int groupIDAcqSource,
			GroupIDInfo Object);

	// asynchronous call
	private static native int natAcquireVODGroupIDInfo(int groupIDAcqSource);

	public CableSessionParam() {

		/*
		 * call the base class constructor to check whether the Feature VOD is
		 * supported or not. Base class throws FeatureNotSupportedException
		 */
		super();

		this.groupID = 0;
	}

	/**
	 * @deprecated : replaced by
	 *             {@link CableSessionParam#getCurrentGroupIDInfo(int)}
	 * 
	 *             This STATIC method returns the group id information to the
	 *             caller. This method works synchronously take input parameter
	 *             acquisition source.
	 * 
	 *             Returns the VOD service group ID as a long.
	 * 
	 * @param groupIDAcqSource
	 * @return Object - a long contains VOD group ID
	 * 
	 */
	public static int getCurrentVODGroupID(int groupIDAcqSource)
			throws VODException {

		if ((groupIDAcqSource != GROUP_ID_SOURCE_ACQ_VODBARKER_TS)
				&& (groupIDAcqSource != GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM)) {
			throw new IllegalArgumentException();
		} else {
			final Integer objGroupID = new Integer(0);
			int errorCode;

			errorCode = natGetCurrentVODGroupID(groupIDAcqSource, objGroupID);

			if (errorCode != 0) {
				switch (errorCode) {

				case VODException.STATUS_GROUP_ID_NOT_ACQUIRED_YET:
					throw new VODException(
							VODException.STATUS_GROUP_ID_NOT_ACQUIRED_YET);

				case VODException.STATUS_NETWORK_CONNECTIVITY_LOST:
					throw new VODException(
							VODException.STATUS_NETWORK_CONNECTIVITY_LOST);

				case VODException.STATUS_ASYNCHRONOUS:
					throw new VODException(VODException.STATUS_ASYNCHRONOUS);

				case VODException.STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS:
					throw new VODException(
							VODException.STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS);

				default:
					throw new VODException(
							VODException.STATUS_GROUP_ID_ACQ_ERROR);

				}
			}
			return objGroupID.intValue();
		}
	}

	/**
	 * @deprecated : replaced by
	 *             {@link CableSessionParam#acquireVODGroupIDInfo(int)}
	 * 
	 *             This STATIC method returns the status information to the
	 *             caller. This method works Asynchronously take input parameter
	 *             acquisition source. Application has to register the VOD group
	 *             ID listener before makeing a call to this method. Listener
	 *             object to handle the service group ID.
	 * 
	 *             Returns the VOD status of service group ID.
	 * 
	 * @param groupIDAcqSource
	 *            : source to be use for group ID acquisation.
	 * @return Returns the VOD status of service group ID.
	 */
	public static int acquireVODGroupID(int groupIDAcqSource) {

		if ((groupIDAcqSource != GROUP_ID_SOURCE_ACQ_VODBARKER_TS)
				&& (groupIDAcqSource != GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM)) {
			throw new IllegalArgumentException();
		}
		final int errorCode = natAcquireVODGroupID(groupIDAcqSource);
		return errorCode;
	}

	/**
	 * Static Method to set the VOD group ID with middleware.Middleware will use
	 * the same for SNMP client. SNMP client will send all these information to
	 * head end for diagnostics purpose. VOD Group ID will help to identify the
	 * STB region. Its VOD barker transport stream ID.
	 * 
	 * @param groupID
	 *            VOD group ID.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed groupID is in nagative range.
	 * @throws VODException
	 *             If failed to set VOD groupID ID with lower layer.
	 */
	public static void setGroupIDwithSNMP(long groupID) throws VODException,
			IllegalArgumentException {
		int ret;
		if (groupID < 0) {
			throw new IllegalArgumentException();
		}
		ret = natSetGroupIDwithSNMP(groupID);
		if (ret != OK) {
			throw new VODException(VODException.VOD_SNMP_SET_FAILED);
		}
	}

	/**
	 * @deprecated : replaced by
	 *             {@link CableSessionParam#addGroupIDInfoListener(GroupIDInfoListener)}
	 *             Register to listenr for VOD group ID.
	 *             <p/>
	 *             User will be notified in the following two cases: <br>
	 *             1. If the Group ID acquired at boot-up <br>
	 *             2. If the there is change in VOD group ID.
	 * 
	 * @param listener
	 *            The VODGroupIDListener object is registered to get the
	 *            notification about the data that is requested.
	 * 
	 */
	public static void registerVODGroupIDEventListener(
			VODGroupIDListener listener) throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (groupIDListenerHandler == null) {
			groupIDListenerHandler = new VODGroupIDStatusEventHandler();
			groupIDListenerHandler.notifyVODGroupIDEventListenerList = new Vector(
					0, 5);
		}
		if (groupIDListenerHandler.notifyVODGroupIDEventListenerList.size() == 0) {
			if (groupIDListenerHandler != null) {
				natSetVODGroupIDEventCallback(groupIDListenerHandler);
			}
		}
		if (groupIDListenerHandler.notifyVODGroupIDEventListenerList
				.contains(listener) == false) {
			groupIDListenerHandler.notifyVODGroupIDEventListenerList
					.addElement(listener);
		}
	}

	/**
	 * @deprecated : replaced by
	 *             {@link CableSessionParam#removeGroupIDInfoListener(GroupIDInfoListener)}
	 *             Deregister to listener for VOD group ID.
	 *             <p/>
	 * 
	 */
	/* Handler De Register functions */
	public static void deRegisterVODGroupIDEventListener(
			VODGroupIDListener listener) {
		if (groupIDListenerHandler.notifyVODGroupIDEventListenerList.size() > 0) {
			groupIDListenerHandler.notifyVODGroupIDEventListenerList
					.removeElement(listener);
			if (groupIDListenerHandler.notifyVODGroupIDEventListenerList.size() == 0) {
				natSetVODGroupIDEventCallback(null);
			}
		}
	}

	// /////////////////////////////////////////////////////////////////////////
	// //////////////////////// Inner classes //////////////////////////////////
	// /////////////////////////////////////////////////////////////////////////

	/**
	 * private internal class for VOD ServiceGROUP ID status event handler.
	 */
	private static class VODGroupIDStatusEventHandler {

		/**
		 * Vector for VOD service group ID event listener.
		 */
		private Vector notifyVODGroupIDEventListenerList = null;

		/* call back method for the native layer */
		public void event(int status, int groupID) {

			for (int i = 0; i < notifyVODGroupIDEventListenerList.size(); i++) {
				((VODGroupIDListener) notifyVODGroupIDEventListenerList
						.elementAt(i)).notifyVODGroupID(status, groupID);
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public VODGroupIDStatusEventHandler() {
			/* Default constructor */
		}

	}

	// /////////////////////////////////////////////////////////////////////////
	// //////////////////////// Inner classes //////////////////////////////////
	// /////////////////////////////////////////////////////////////////////////

	/**
	 * private internal class for VOD ServiceGroupID information event handler.
	 */
	private static class VODGroupIDInfoEventHandler {

		/**
		 * Vector for VOD service group IDInfo event listener.
		 */
		private Vector notifyVODGroupIDInfoEventListenerList = null;

		/* call back method for the native layer */
		public void event(int status, int groupID, int barkerTSID,
				String serviceURL) {

			final GroupIDInfo infoObject = new GroupIDInfo(groupID, barkerTSID,
					serviceURL);
			final GroupIDEvent event = new GroupIDEvent(status, infoObject);

			for (int i = 0; i < notifyVODGroupIDInfoEventListenerList.size(); i++) {
				((GroupIDInfoListener) notifyVODGroupIDInfoEventListenerList
						.elementAt(i)).eventReceived(event);
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public VODGroupIDInfoEventHandler() {
			/* Default constructor */
		}

	}

	/**
	 * This Static method returns the group id information object to the caller.
	 * This method works synchronously and takes input parameter acquisition
	 * source and returns the VOD service group ID information object. Group id
	 * inside the GroupIDInfo object is actual group id that is being calculated
	 * using BarkerTS ID along with the service mask got as a part of linkage
	 * descriptor from NIT. This service group id has to be supplied during the
	 * VOD session creation process, for the head-end to identify the VOD
	 * service group the STB belongs to and thereby determine the resources that
	 * can be used for the VOD session.
	 * 
	 * @param groupIDAcqSource
	 *            : It should be either
	 *            {@link #GROUP_ID_SOURCE_ACQ_VODBARKER_TS} or
	 *            {@link #GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM}.
	 * @return GroupIDInfo - object that contains VOD group ID information.
	 * @throws IllegalArgumentException
	 *             if paased input groupIDAcqSource is wrong.
	 * @throws VODException
	 *             if not able to get the current group id information.
	 *             {@link com.nds.core.vod.VODException #STATUS_GROUP_ID_NOT_ACQUIRED_YET}
	 *             ,
	 *             {@link com.nds.core.vod.VODException #STATUS_NETWORK_CONNECTIVITY_LOST}
	 *             , {@link com.nds.core.vod.VODException #STATUS_ASYNCHRONOUS},
	 *             {@link com.nds.core.vod.VODException #STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS}
	 *             , {@link VODException#STATUS_GROUP_ID_ACQ_ERROR}
	 * 
	 */
	public static GroupIDInfo getCurrentGroupIDInfo(int groupIDAcqSource)
			throws VODException, IllegalArgumentException {
		GroupIDInfo objGroupIDInfo = null;
		int errorCode = ERROR;
		if ((groupIDAcqSource != GROUP_ID_SOURCE_ACQ_VODBARKER_TS)
				&& (groupIDAcqSource != GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM)) {
			throw new IllegalArgumentException();
		} else {
			objGroupIDInfo = new GroupIDInfo();
			errorCode = natGetCurrentVODGroupIDInfo(groupIDAcqSource,
					objGroupIDInfo);

			if (errorCode != OK) {
				switch (errorCode) {

				case VODException.STATUS_GROUP_ID_NOT_ACQUIRED_YET:
					throw new VODException(
							VODException.STATUS_GROUP_ID_NOT_ACQUIRED_YET);

				case VODException.STATUS_NETWORK_CONNECTIVITY_LOST:
					throw new VODException(
							VODException.STATUS_NETWORK_CONNECTIVITY_LOST);

				case VODException.STATUS_ASYNCHRONOUS:
					throw new VODException(VODException.STATUS_ASYNCHRONOUS);

				case VODException.STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS:
					throw new VODException(
							VODException.STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS);

				default:
					throw new VODException(
							VODException.STATUS_GROUP_ID_ACQ_ERROR);

				}
			}
		}
		return objGroupIDInfo;
	}

	/**
	 * This static method returns the status information to the caller. This
	 * method works Asynchronously take input parameter acquisition source.
	 * Application has to register the group ID info listener [using
	 * CableSessionParams.addGroupIDInfoListener] before makeing a call to this
	 * method. Listener object will be invoked with GroupIDInfo object. Group id
	 * inside the GroupIDInfo is actual group id that is being calculated using
	 * BarkerTS ID along with the service mask got as a part of linkage
	 * descriptor from NIT. This service group id has to be supplied during the
	 * VOD session creation process, for the head-end to identify the VOD
	 * service group the STB belongs to and thereby determine the resources that
	 * can be used for the VOD session. Before calling this API application has
	 * to register listener Before calling this A PI application has to register
	 * listener <code>GroupIDInfoListener</code> use
	 * {@link CableSessionParam#addGroupIDInfoListener(GroupIDInfoListener) }
	 * 
	 * @param groupIDAcqSource
	 *            : It should be either
	 *            {@link CableSessionParam#GROUP_ID_SOURCE_ACQ_VODBARKER_TS} or
	 *            {@link CableSessionParam#GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM}
	 *            .
	 * 
	 * @return status of service group ID acquisation. following status are
	 *         supported:
	 *         {@link com.nds.core.vod.CableSessionParam#GROUP_ID_ACQ_STATUS_OK}
	 *         ,
	 *         {@link com.nds.core.vod.CableSessionParam#GROUP_ID_ACQ_STATUS_NOT_OK}
	 *         ,
	 *         {@link com.nds.core.vod.VODException #STATUS_GROUP_ID_NOT_ACQUIRED_YET}
	 *         ,
	 *         {@link com.nds.core.vod.VODException #STATUS_NETWORK_CONNECTIVITY_LOST}
	 *         , {@link com.nds.core.vod.VODException #STATUS_ASYNCHRONOUS},
	 *         {@link com.nds.core.vod.VODException #STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS}
	 *         ,
	 * @throws IllegalArgumentException
	 *             if paased input groupIDAcqSource is wrong.
	 */
	public static int acquireVODGroupIDInfo(int groupIDAcqSource)
			throws IllegalArgumentException {
		if ((groupIDAcqSource != GROUP_ID_SOURCE_ACQ_VODBARKER_TS)
				&& (groupIDAcqSource != GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARAM)) {
			throw new IllegalArgumentException();
		}
		final int status = natAcquireVODGroupIDInfo(groupIDAcqSource);
		return status;
	}

	/**
	 * Add the listenr for VOD group ID information.
	 * <p/>
	 * User will be notified in the following two cases: <br>
	 * 1. If the Group ID acquired at boot-up <br>
	 * 2. If the there is change in VOD group ID.
	 * 
	 * @param listener
	 *            The <code>GroupIDInfoListener</code> object is registered to
	 *            get the notification about the data that is requested.
	 * @see {@link #acquireVODGroupIDInfo(int) }
	 * @throws IllegalArgumentException
	 *             : If passed listener object is NULL.
	 */
	public static void addGroupIDInfoListener(GroupIDInfoListener listener)
			throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		if (groupIDInfoListenerHandler == null) {
			groupIDInfoListenerHandler = new VODGroupIDInfoEventHandler();
			groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList = new Vector(
					0, 5);
		}
		if (groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList
				.size() == 0) {
			if (groupIDInfoListenerHandler != null) {
				natSetVODGroupIDInfoEventCallback(groupIDInfoListenerHandler);
			}
		}
		if (groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList
				.contains(listener) == false) {
			groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList
					.addElement(listener);
		}
	}

	/**
	 * Static method to remove the <code>GroupIDInfoListener</code> for VOD
	 * group ID info.
	 * 
	 * @param listener
	 *            The <code>GroupIDInfoListener</code> object to be deregistered
	 *            to stop the notification about the GroupID Infomartion.
	 * 
	 */
	public static void removeGroupIDInfoListener(GroupIDInfoListener listener) {
		if (groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList
				.size() > 0) {
			groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList
					.removeElement(listener);
			if (groupIDInfoListenerHandler.notifyVODGroupIDInfoEventListenerList
					.size() == 0) {
				natSetVODGroupIDInfoEventCallback(null);
			}
		}
	}
}
