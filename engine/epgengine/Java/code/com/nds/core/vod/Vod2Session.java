//[FEATURE_CABLE_VOD_START] || [FEATURE_IP_VOD_START]//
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
*  Project Name        :  Cable VOD 2 Session
*  Task/Module Name    :  Vod
*  File Name           :  Vod2session.java
*  Author              :  senapathy T
*
******************************************************************************
*
*  Last Modification
*  -----------------
*
******************************************************************************/

package com.nds.core.vod;

import java.util.Vector;


/**
 * To support VOD2 Metadata structures, Session class is exteded as Vod2session
 * </p>
 *
 * The Vod2session class enables the application to create a session for <br>
 * streaming over IP / Cable by a VOD server. For creating a session the <br>
 * applicatoin needs to supply the Vod2Asset object. <br>
 * </p>
 *
 * Successful creation of a Session object does not mean that a session <br>
 * has been really created with the server. Creation of a session is <br>
 * an asyhnchronous activity and is notified via the sessionCreated() method <br>
 * of the SessionListener object registered by the application. The application <br>
 * should attempt to tune to the stream ONLY when the method sessionCreated() <br>
 * of the listener registered has been invoked. <br>
 * </p>
 *
 * For more information see {@link com.nds.core.vod.SessionListener}
 * , {@link com.nds.core.vod.Vod2Asset} & {@link com.nds.core.vod.Stream}. <br>
 * </p>
 * 
 * 
 */


public class Vod2Session extends Session{

    /**
     * VOD SERVICE GROUP ID Acquisation Source. The service group can be
     * supplied to the STB by different mechanisms depending upon the head-end
     * setup.
     * </p>
     * The various means available presently are </br>
     * 1) DHCP private field </br>
     * 2) VOD Barker TS. </br>
     * </p>
     * By means (1) the group id is sent via one of the DHCP
     * private fields. So, the STB gets the group id when the STB acquires IP
     * address via DHCP. Some broadcasters have their IP network and broadcast
     * infrastructure separately maintained, mostly with greater possibility of
     * IP networks maintained by third parties, which makes synchronisation
     * difficult. So, option 2) comes into picture.
     * </p>
     * By means (2) the STB needs to tune to a specific TS called the VOD barker TS,
     * filter the PAT & read the transport stream id, where the group id is signalled.
     * The tuning parameters for the VOD barker TS are specified by a special descriptor
     * in the Network Information Table (NIT). This mechanism has its disadvantages
     * in that it requires a tuner for acquiring group id and is slower than the
     * DHCP option. But, it addresses the problems with the DHCP option. The STB
     * needs to acquire the group id by tuning to VOD barker TS once at boot up &
     * then on failure cases, which means that whenever a VOD session fails
     * because of invalid group id, which means that there is a change in group-id.
     * 
     */
    public static final int GROUP_ID_SOURCE_ACQ_VODBARKER_TS = 0;

    public static final int GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARA = 1;

	public static final int GROUP_ID_ACQ_STATUS_OK = 0;

    private static final int ERROR = -1;
    
    private static final int OK = 0;

	/**
	 * Used to get the DVB URL.
	 */
    public final static int EVENT_REFERENCE = 1;

    
    /*
     * VOD Group ID Event handler in case of STATUS_ASYNCHRONOUS
     */
    private static VODGroupIDStatusEventHandler groupIDListenerHandler = null;

	/* Native Call For service Group ID Discovery for VOD */
    private static native int natGetCurrentVODGroupID(int groupIDAcqSource,
              Integer Object);
	
	// asynchronous call
	private static native int natAcquireVODGroupID(int groupIDAcqSource);
	

    private static native void natSetVODGroupIDEventCallback(
            VODGroupIDStatusEventHandler groupIDListenerObj);
    
	private native String natGetSessionParameters();

    // asynchronous call
	private native int vod2createSession(Object callBackObj, Asset asset); 

    private static native int natSetVODGroupID(long groupID);

    private native void natSessionFinalizer();
	/**
	 * Returns the DVB URL as a string.
	 * 
	 * @param paramType
	 *            EVENT_REFERENCE, to get the DVB URL.  See also
     *            com.nds.core.ServiceSelection for DVB URL format
	 * @return Object - a string object that has the details of DVB URL.
     * 
     *
     * 
	 */
	public Object getSessionParam(int paramType) throws VODException {

		String StrSessionParam = null;

		if (paramType != Vod2Session.EVENT_REFERENCE) {
			throw new VODException(VODException.VOD_ERROR_UNKNOWN,
					"Error in setting parameter type");
		}

		StrSessionParam = natGetSessionParameters();
		
        if (StrSessionParam == null){
			throw new VODException(VODException.VOD_ERROR_UNKNOWN,
					"Error in getting session Parameters");
        }

		return StrSessionParam;
	}
                              
	/**
	 * Creates a new session using the same session object. Only one VOD session
	 * can be active at any one time. Calling this method whilst there is
	 * already an active session will stop playback of that session. A
	 * successful call to this method will cause the sessionCreated() method of
	 * the installed SessionListener to be invoked. If the session could not be
	 * created, the error would be notified by a call to sessionError() of the
	 * listener.
	 * 
	 * @param asset
	 *            asset object of the VOD program for which the session is
	 *            created
	 */
	public void startSession(Vod2Asset asset) throws VODException {
		int errorCode = 0;

		if (sessionActive) {
			// if there is already an active session then first stop that one
			stopSession();
            throw new VODException(errorCode, "Error in session creation - ACTIVE session exists already");
		}

		if (asset != null) {
			errorCode = vod2createSession(sessionListenerObj, asset);
			
            if (errorCode != OK) {
                throw new VODException(errorCode, "Error creating session");
            }
		} else {
			throw new IllegalArgumentException("Vod2Asset Object is NULL");
		}

	}

	/**
	 * This STATIC method returns the group id information to the caller. This method
	 * works synchronously take input parametr acquisition source.
	 *
	 * Returns the VOD service group ID as a long.
	 *
	 * @param  groupIDAcqSource
     * @return Object - a long contains VOD group ID
     *
	 */
	public static int getCurrentVODGroupID(int groupIDAcqSource)
			throws VODException{

		if ((groupIDAcqSource != GROUP_ID_SOURCE_ACQ_VODBARKER_TS)
				&& (groupIDAcqSource != GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARA)) {
			throw new IllegalArgumentException(
					"Invalid Group ID Acquisation Source");
		} else {
			final Integer objGroupID = new Integer(0);
            int errorCode;
            
            errorCode = natGetCurrentVODGroupID(groupIDAcqSource, objGroupID);

            if(errorCode != 0)
            {
                switch (errorCode) {

		        case VODException.STATUS_GROUP_ID_NOT_ACQUIRED_YET:
			        throw new VODException(VODException.STATUS_GROUP_ID_NOT_ACQUIRED_YET);
		
		        case VODException.STATUS_NETWORK_CONNECTIVITY_LOST:
			        throw new VODException(VODException.STATUS_NETWORK_CONNECTIVITY_LOST);
			
		        case VODException.STATUS_ASYNCHRONOUS:
			        throw new VODException(VODException.STATUS_ASYNCHRONOUS);

                        case VODException.STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS:
			        throw new VODException(VODException.STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS);
			    		
		        default:
			        throw new VODException(VODException.STATUS_GROUP_ID_ACQ_ERROR);

		        }
            }
			return objGroupID.intValue();
		}
	}

	/**
	 * This STATIC method returns the status information to the caller. This method
	 * works Asynchronously take input parametr acquisition source and Listener
	 * object to handle the service group ID.
	 *
	 * Returns the VOD status of service group ID.
	 * @param groupIDAcqSource
	 * @param  listener  VODGroupIDListener object to handle the Asynchronous event that have group ID.
     * @return  Returns the VOD status of service group ID.
	 */
	public static int acquireVODGroupID(int groupIDAcqSource,
			VODGroupIDListener listener){

        if ((groupIDAcqSource != GROUP_ID_SOURCE_ACQ_VODBARKER_TS)
				&& (groupIDAcqSource != GROUP_ID_SOURCE_ACQ_DHCP_PRIVATE_PARA)) {
			throw new IllegalArgumentException("Invalid Group ID Acquisation Source");
		}else {
		        if (groupIDListenerHandler == null) {

                    groupIDListenerHandler = new VODGroupIDStatusEventHandler();
			        groupIDListenerHandler.notifyVODGroupIDEventListenerList = new Vector(
					0, 5);
		            }
                groupIDListenerHandler.listenerObj = listener;
		        groupIDListenerHandler.registerVODGroupIDEventListener(listener);
		 
		        final int errorCode = natAcquireVODGroupID(groupIDAcqSource);
			return errorCode;
		}
	}

	/**
	 * @deprecated replaced by
	 *             {@link #CableSessionParam.setGroupIDwithSNMP(long)}
	 * <p>
	 * Static Method to set the VOD group ID with middleware.Middleware will
	 * use the same for SNMP client.
	 * SNMP client will send all these information to head end for diagnostics purpose. 
	 * VOD Group ID will help to identify the STB region. Its VOD barker transport stream ID.
	 * </p>
	 *
	 * @param groupID
	 *            VOD group ID.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed groupID is in nagative range.
	 * @throws VODException
	 *             If failed to set VOD groupID ID with lower layer.
	 */
	public static void setVODGroupID(long groupID) throws VODException,
			IllegalArgumentException {
		int ret;
		if (groupID < 0) {
			throw new IllegalArgumentException("Invalid VOD GROUP ID");
		}
		ret = natSetVODGroupID(groupID);
		if (ret != OK) {
			throw new VODException(VODException.VOD_SNMP_SET_FAILED);
		}
	}

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// Inner classes
	// //////////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////

	/**
	 * private internal class for VOD ServiceGROUP ID status event handler.
	 */
	private static class VODGroupIDStatusEventHandler {

		/**
		 * Vector for VOD service group ID event listener.
		 */
		private Vector notifyVODGroupIDEventListenerList = null;

          VODGroupIDListener listenerObj = null;
		/* call back method for the native layer */
		public void event(int status, int groupID) {

			for (int i = 0; i < notifyVODGroupIDEventListenerList.size(); i++) {
				((VODGroupIDListener) notifyVODGroupIDEventListenerList
						.elementAt(i)).notifyVODGroupID(status, groupID);
			}
            deRegisterVODGroupIDEventListener(listenerObj);
		}

		/**
		 * Default constructor.
		 *
		 */
		public VODGroupIDStatusEventHandler() {
			/* Default constructor */
		}

		/* Handler Register functions */
		private void registerVODGroupIDEventListener(
				VODGroupIDListener listener) {
			if (notifyVODGroupIDEventListenerList.size() == 0) {
				if (groupIDListenerHandler != null) {
					natSetVODGroupIDEventCallback(this);
				}
			}
			if (notifyVODGroupIDEventListenerList.contains(listener) == false) {
				notifyVODGroupIDEventListenerList.addElement(listener);
			}
		}

		/* Handler De Register functions */
		private void deRegisterVODGroupIDEventListener(
				VODGroupIDListener listener) {
			if (notifyVODGroupIDEventListenerList.size() > 0) {
				notifyVODGroupIDEventListenerList.removeElement(listener);
				if (notifyVODGroupIDEventListenerList.size() == 0) {
					natSetVODGroupIDEventCallback(null);
					groupIDListenerHandler = null;
				}
			}
		}
	}

	protected void finalize()
	{
		natSessionFinalizer();
	}
}
//[FEATURE_CABLE_VOD_END]//
