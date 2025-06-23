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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.ServiceEnquiry object implementation
*  File Name           :  ServiceEnquiry.java
*  Author              :  James Wilson
*  Originated          :  JavaScript ServiceEnquiry object
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   sushovans  $$Date:   Feb 17 2006 12:30:36  $
*
******************************************************************************/

package com.nds.core;

import java.net.*;
import java.util.*;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;

/**
The ServiceEnquiry class returns information delivered to the Set Top Box
in the DVB SI. It enables the application to enquire on the services
available and their associated information.
<BR>The actual configuration of certain data fields will be dependent on
the configuration used by the particular broadcaster.
*/
public class ServiceEnquiry
{
    /* IMPORTANT: DO NOT CHANGE THE ORDER OF THESE STATIC CLASS FIELDS
       AS THE NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN*.
       STATIC CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER STATIC
       CLASS FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE
       REGARDLESS OF THE ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE
       REFLECTS THE ACTUAL LAYOUT IN THE NATIVE STRUCTURE. */
    private static ComponentStatusListener eventListener = null;
    private static EventHandlerEx eventHandlerEx = null;
    private static EventHandler handler = null;

    /* These static class fields are set by native */
    private static boolean returnBool;

    public static final int SRVC_TYPE_NDS_ALL_TYPES    = 0x0;
    public static final int SRVC_TYPE_DIGITAL_TV       = 0x1;
    public static final int SRVC_TYPE_DIGITAL_RADIO    = 0x2;
    public static final int SRVC_TYPE_TELETEXT         = 0x3;
    public static final int SRVC_TYPE_NVOD_REFERENCE   = 0x4;
    public static final int SRVC_TYPE_NVOD_TIME_SHIFT  = 0x5;
    public static final int SRVC_TYPE_MOSAIC           = 0x6;
    public static final int SRVC_TYPE_PAL_CODED        = 0x7;
    public static final int SRVC_TYPE_SECAM_CODED      = 0x8;
    public static final int SRVC_TYPE_D_D2_MAC_CODED   = 0x9;
    public static final int SRVC_TYPE_FM_RADIO         = 0xA;
    public static final int SRVC_TYPE_NTSC_CODED       = 0xB;
    public static final int SRVC_TYPE_DATA_BROADCAST   = 0xC;
    public static final int SRVC_TYPE_PURE_INTERACTIVE = 0x82;

    /* Entity IDs for use with native interface */
    private static final int ENTITY_VIDEO_COMPONENT     = 0x1;
    private static final int ENTITY_AUDIO_COMPONENT     = 0x2;
    private static final int ENTITY_DSMCC_COMPONENT     = 0x3;
    private static final int ENTITY_DATA_COMPONENT      = 0x4;
    private static final int ENTITY_SUBTITLES_COMPONENT = 0x5;
    private static final int ENTITY_TELETEXT_COMPONENT  = 0x6;

    /* Action IDs (left shifted by 16 bits) for use with native interface */
    private static final int ACTION_GET_COMPONENT_STATUS = 0x10000;
    private static final int ACTION_GET_SERVICE_STATUS   = 0x20000;
    private static final int ACTION_ENABLE_COMPONENT     = 0x30000;
    private static final int ACTION_DISABLE_COMPONENT    = 0x40000;
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//

    
    /* Service subscription status */
    public static final int SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED = 0x0;
    
    public static final int SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED = 0x1;
    
    public static final int SERVICE_SUBSCRIPTION_STATUS_UNKNOWN = 0x2;

    private static native void enableBookingReminders(boolean enable);
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    /**
     * Video component type
     */
    public static final int CT_VIDEO     = 0;

    /**
     * Audio component type
     */
    public static final int CT_AUDIO     = 1;

    /**
     * DSMCC component type. Not applicable for Fusion.
     */
    public static final int CT_DSMCC     = 2;

    /**
     * Data component type
     */
    public static final int CT_DATA      = 3;

    /**
     * Subtitles component type. Not applicable for Fusion.
     */
    public static final int CT_SUBTITLES = 4;

    /**
     * Teletext component type. Not applicable for Fusion.
     */
    public static final int CT_TELETEXT  = 5;

    /**
     * OK running status.  Service/component is available and running.
     */
    public static final int RS_OK      = 0;

    /**
     * Waiting running status.  Service/component exists but is unable to
     * run at this time.
     */
    public static final int RS_WAITING = 1;

    /**
     * Error running status.  Service/component not found or unavailable.
     */
    public static final int RS_ERROR   = 2;


     /**
      * Timeout status. Service/component not found or unavailable.
      */
     public static final int RS_TIMEOUT = 3;

    /*
    *********************************************************************************
    Implementation note : The layout of the fields of this class are assumed by
    native code. If for any reason the order changes, also change the native code!!
    *********************************************************************************
    */

    /**
    The name of the service
    */
    public java.lang.String name;

    /**
    The service provider name
    */
    public java.lang.String provider;

    /**
    The service type. Values for this field are given by the SRVC_TYPE_* values defined
    in this class.
    */
    public int serviceType;

    /**
    The present/following flag associated with this service
    */
    public int eitPfFlag;

    /**
    The SC flag associated with this service
    */
    public int eitScFlag;

    /**
    Identifies a pay-per-view (PPV) event that is currently in
    free preview
    */
    public int freeCaMode;

    /* implementation - native code will fill in the nat_url_string field. Java code then
       creates the proper java.net.URL based on this string */
    private java.lang.String nat_url_string;

    /**
    The DVB URL which represents this service
    */
    public java.net.URL url;

    /**
    The DVB network name of this service
    */
    public java.lang.String networkName;

    /**
    The logical channel number associated with this service
    */
    public int pseudoChannelNumber;

    /**
    Identifies service subscription status
    */
    public int subscriptionStatus;

    /* channel: Pseudo channel to get details of. channel has special cases as follows:
    -1 fill with current service details
    -2 fill with details of next pseudo channel numbers service same type
    -3 fill with details of previous pseudo channel numbers service same type
    -4 fill with details of last EPG service.
    -5 fill with details of next pseudo channel numbers service any type
    -6 fill with details of previous pseudo channel numbers service any type
    return values :
    0 OK
    */
    private native int natGetServiceDetails(int channel);

    /*
       Generic interface for requesting that a particular action be performed
       by the native implementation of this class.

       Arguments : action - action to perform. The top 16 bits of this integer
                            specify an action ID - this describes the type of
                            action to perform. The bottom 16 bits of this
                            integer specify an entity ID (if applicable) - this
                            indicates an entity that should be associated with
                            the action.
       Returns   : An integer value (if a value is to be returned) or -1 if
                   unsuccessful

       The following entity IDs are supported:

       Entity              | Entity ID
       --------------------|----------
       Video component     | 0x01
       Audio component     | 0x02
       DSMCC component     | 0x03
       Data component      | 0x04
       Subtitles component | 0x05
       Teletext component  | 0x06

       The following action IDs are supported:

       Action                     | Action ID | Entity IDs applicable for action
       ---------------------------|-----------|-----------------------------------
       Get component status       | 0x01      | 0x01, 0x02, 0x03, 0x04, 0x05, 0x06
       Get current service status | 0x02      | N/A
       Enable a component         | 0x03      | 0x01, 0x02, 0x03, 0x04, 0x05, 0x06
       Disable a component        | 0x04      | 0x01, 0x02, 0x03, 0x04, 0x05, 0x06

       NOTE: Do not change existing action and entity IDs. IDs should only be added.
     */
    private static native int doNativeAction(int action);

    private static native void setCallback(Object e);

	/********************************************************/
	/**** Start of component status change event handler ****/
	/********************************************************/
	static class EventHandler {
		/*
		 * The componentStatusEvent() method must be the first method in this
		 * class to enable the event handling mechanism to work. DO NOT CHANGE -
		 * or suffer the consequences!
		 */
		void componentStatusEvent(int componentType, int componentStatus) {
			/* Use the component status listener that has been installed */
			if (eventListener != null) {
				eventListener.componentStatusChanged(componentType,
						componentStatus);
			}
		}

		/*
		 * Empty constructor just to keep the magic event handling mechanism
		 * working - otherwise we cannot invoke the method above from native
		 */
		EventHandler() {
			/* Default Constructor */
		}
	}

    /********************************************************/
    /**** Start of component status change ex event handler ****/
    /********************************************************/
    static class EventHandlerEx {
        /**
         * Vector that maintains the notifications for component state events
         */
        private static Vector notifyComponentStatusEventList = null;

        /**
         * Variable that maintains the state of the handler.
         */
        private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

        /*
         * The componentStatusEvent() method must be the first method in this
         * class to enable the event handling mechanism to work. DO NOT CHANGE -
         * or suffer the consequences!
         */
        void componentStatusEvent(int componentType, int componentStatus) {
            /* Use the component status listener that has been installed */

            handlerState = AbstractListenerUtil.STATE_ACTIVE;

            for (int i = 0; i < notifyComponentStatusEventList.size(); i++) {

                // Notify the EPG only if the listener state is STATE_ALIVE
                if (((AbstractListener) (notifyComponentStatusEventList
                        .elementAt(i))).getState() == AbstractListener.STATE_ALIVE) {
                    // Notification to state that the stream state has been
                    // changed
                    (((ComponentStatusListener) ((AbstractListener) (notifyComponentStatusEventList
                            .elementAt(i))).getListener()))
                            .componentStatusChanged(componentType,
                                    componentStatus);
                }
            }

            if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
                AbstractListenerUtil
                        .synchronize(notifyComponentStatusEventList);

                if (notifyComponentStatusEventList.size() == 0) {
                    setCallback(null);
                }
            }

            handlerState = AbstractListenerUtil.STATE_INACTIVE;

        }

        /**
         * Constructor that constructs a component status handle object
         */
        public EventHandlerEx() {
            notifyComponentStatusEventList = new Vector(0, 5);
        }

        /**
         * Method to register the listener for handling component status events.
         */
        public void addComponentStatusListener(ComponentStatusListener listener) {
            AbstractListener AbstractListener = null;

            if (notifyComponentStatusEventList.size() == 0) {
                setCallback(this);
            }

            // add abstract listener object to the list of listeners registered
            if (null == (AbstractListenerUtil.getAbstractListener(
                    notifyComponentStatusEventList, listener))) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                    || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        // If a listener is added in same notification callback contest
                        // mark the sate as STATE_TO_ADD
                        AbstractListener = new AbstractListener(listener,
                                AbstractListener.STATE_TO_ADD);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        AbstractListener = new AbstractListener(listener,
                                AbstractListener.STATE_ALIVE);
                    }
                notifyComponentStatusEventList.addElement(AbstractListener);
            }
        }

        /**
         * Method to deregister the listener for handling component status
         * events
         *
         */
        public void removeComponentStatusListener(
                ComponentStatusListener listener) {

            if (notifyComponentStatusEventList.size() > 0) {

            	final AbstractListener obj = AbstractListenerUtil
                        .getAbstractListener(notifyComponentStatusEventList,
                                listener);
                if (obj != null) {
                    if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
                            || (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
                        // Listner should not be removed in same notification
                        // callback contest. It will be removed only after the
                        // notification is over
                        obj.setState(AbstractListener.STATE_TO_REMOVE);
                        this.handlerState = AbstractListenerUtil.STATE_DIRTY;
                    } else {
                        // remove listener object from the list of listeners
                        // registered
                        notifyComponentStatusEventList.removeElement(obj);
                    }
                }

                if (notifyComponentStatusEventList.size() == 0) {
                    setCallback(null);
                }
            }
        }

    }

    /**
     * Method to register the listener for handling component status events.
     *
     * @param listener
     *            Listener to register.
     *
     * @throws  IllegalArgumentException
     *              if listener is null
     */
    public static void addComponentStatusListener(
            ComponentStatusListener listener) throws IllegalArgumentException {

        if (listener == null) {
            throw new IllegalArgumentException();
        }
        if (eventHandlerEx == null) {
            eventHandlerEx = new EventHandlerEx();
        }
        eventHandlerEx
                .addComponentStatusListener(listener);
    }

    /**
     * Method to deregister the listener for handling component status events
     *
     * @param listener
     *            Listener to deregister.
     *
     * @throws  IllegalArgumentException
     *              if listener is null
     */
    public static void removeComponentStatusListener(
            ComponentStatusListener listener) throws IllegalArgumentException {
        if (listener == null) {
            throw new IllegalArgumentException();
        }
        if (eventHandlerEx != null) {
            eventHandlerEx
                    .removeComponentStatusListener(listener);
        }
    }

    /**
     * Register a listener to handle any change in component status.
     *
     * @param   listener    Listener to register.
     *
     * @return  <CODE>true</CODE> if this listener replaces a previously
     *          installed listener.
     */
    public static boolean installComponentStatusHandler(ComponentStatusListener listener)
    {
        boolean rc = false;

        if (listener == null)
        {
            /* Remove the Handler from Native */
            setCallback(null);
            handler = null;
        }
        else
        {
            /* Register the Handler in Native */
            if (handler == null)
            {
                handler = new EventHandler();
                setCallback(handler);
            }
        }

        if (eventListener != null)
        {
            rc = true;
        }
        eventListener = listener;

        return rc;
    }
    /********************************************/
    /**** End of CA status handler mechanism ****/
    /********************************************/

    /**
     * Get the running status of the current service.
     *
     * @return  A running status constant. The following values are supported:
     *          {@link #RS_OK},
     *          {@link #RS_WAITING},
     *          {@link #RS_ERROR}
     *
     * @throws  NoServiceInformationException if an error occurred
     */
    public static int getCurrentServiceStatus() throws NoServiceInformationException
    {
        int serviceStatus;
        final int action = ACTION_GET_SERVICE_STATUS;

        serviceStatus = doNativeAction(action);

        if (serviceStatus == -1)
        {
            throw new NoServiceInformationException();
        }
        return serviceStatus;
    }

    /**
     * Get the running status of a particular component on the current service.
     *
     * @param   componentType   Type of component (
     *                          {@link #CT_VIDEO},
     *                          {@link #CT_AUDIO},
     *                          {@link #CT_DSMCC}
     *                          {@link #CT_DATA},
     *                          {@link #CT_SUBTITLES},
     *                          {@link #CT_TELETEXT}
     *
     * @return  A running status constant. The following values are supported:
     *          {@link #RS_OK},
     *          {@link #RS_WAITING},
     *          {@link #RS_ERROR}
     *
     * @throws  NoServiceInformationException if an error occurred
     */
    public static int getCurrentComponentStatus(int componentType) throws NoServiceInformationException
    {
        int componentStatus = -1;
        final short entityId = getEntityIdFromComponentType(componentType);

        if (entityId != -1)
        {
            int action = ACTION_GET_COMPONENT_STATUS;

            action |= (int)entityId;

            componentStatus = doNativeAction(action);
        }

        if (componentStatus == -1)
        {
            throw new NoServiceInformationException();
        }
        return componentStatus;
    }

    /**
     * Enable/disable a component on the current service.
     *
     * @param   componentType   Type of component (
     *                          {@link #CT_VIDEO},
     *                          {@link #CT_AUDIO},
     *                          {@link #CT_DSMCC}
     *                          {@link #CT_DATA},
     *                          {@link #CT_SUBTITLES},
     *                          {@link #CT_TELETEXT}
     *                          <P><I>NOTE: Requests to disable the Video or DSMCC components
     *                          will be ignored.</I></P>
     * @param   enable          Flag indicating whether the specified component
     *                          should be enabled.
     */
    public static void enableComponent(int componentType, boolean enable)
    {
        short entityId;

        if ((componentType != ServiceEnquiry.CT_DSMCC) &&
            (componentType != ServiceEnquiry.CT_VIDEO))
        {
            entityId = getEntityIdFromComponentType(componentType);

            if (entityId != -1)
            {
                int action = enable ? ACTION_ENABLE_COMPONENT : ACTION_DISABLE_COMPONENT;

                action |= (int)entityId;

                doNativeAction(action);
            }
        }
    }

    /**
     * A private constructor used in fromLastEPGService(), to create a blank
     * object ready for filling. The parameters are not used, just there to
     * make this signature unique from the public ones.
     */
    private
    ServiceEnquiry( boolean flagToMakeThisSignatureUnique )
    {
    }

    /**
     * Create an instance of the ServiceEnquiry class, which describes the last
     * valid service selected by the EPG before launching interactive.
     * @return  On success, a new ServiceEnquiry() object.
     * @throws NoServiceInformationException - failed to gather information.
     */
    public static
    ServiceEnquiry fromLastEPGService() throws NoServiceInformationException
    {
    	final ServiceEnquiry rc = new ServiceEnquiry(true);   /* use private constructor to get a null object */
        if ( rc != null )
        {
            int ret = rc.natGetServiceDetails(-4);
            if ( ret == 0 )
            {
                try
                {
                    rc.url = new URL(rc.nat_url_string);
                } catch( MalformedURLException mue )
                {
                    ret = -1;
                }
            }

            if ( ret != 0 )
            {
                throw new NoServiceInformationException();
            }

        }
        return rc;
    }

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /* Determines whether the current service is blocked and sets the class field
       returnBool accordingly.  Returns 0 if successful. */
    private static native int getCurrentServiceBlockStatus();

    /**
     * Is the current service blocked.  A blocked service will require a successful
     * call to {@link com.nds.core.iVideoGuard.UserProfile#checkPin} to override
     * the block.
     * @return <CODE>true</CODE> if the current service is blocked or <CODE>false</CODE>
     *         otherwise.
     * @throws NoServiceInformationException If service information is not available.
     */
    public static boolean isCurrentServiceBlocked() throws NoServiceInformationException
    {
    	final int ret = getCurrentServiceBlockStatus();

        if (ret != 0)
        {
            throw new NoServiceInformationException();
        }
        return returnBool;
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
    Create a new instance of the ServiceEnquiry class and initialise it
    with the currently tuned service.
    @throws NoServiceInformationException If service information is not available.
    */
    public ServiceEnquiry() throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(-1);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

    /**
    Create a new instance of the ServiceEnquiry class and initialise it
    with the details of the service, with the provided pseudo channel number.
    @param channel The pseudo channel number to initialise this instance from
    @throws NoServiceInformationException If service information is not available.
    */
    public ServiceEnquiry (int channel) throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(channel);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

    /**
    Reinitialise the object with the next logical channel of the same type
    @throws NoServiceInformationException If service information is not available. In this
    case the system will not be able to enquire on the next channel
    */
    public void next() throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(-2);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

    /**
    Reinitialise the object with the previous logical channel of the same type
    @throws NoServiceInformationException If service information is not available. In this
    case the system will not be able to enquire on the previous channel
    */
    public void previous() throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(-3);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

    /**
    Reinitialise the object with the next logical channel of any type
    @throws NoServiceInformationException If service information is not available. In this
    case the system will not be able to enquire on the next channel
    */
    public void nextInBouquet() throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(-5);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

    /**
    Reinitialise the object with the previous logical channel of any type
    @throws NoServiceInformationException If service information is not available. In this
    case the system will not be able to enquire on the previous channel
    */
    public void previousInBouquet() throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(-6);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /* Fill in the service objects fields with details of the first
       service of the specified type.
       return 0 on success */
    private native int natGetFirstOfType(int type);

    /**
    Reinitialise the object from a new service reference derived from the
    first service in the bouquet of the given type.
    @throws NoServiceInformationException If service information is not available.
    */
    public void setFromFirstOfType (int type) throws NoServiceInformationException
    {
        int ret;
        ret = natGetFirstOfType(type);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

    /**
    Reinitialise the object to relate to a new service based on the specified
    pseudo channel number
    @param ch The new pseudo channel number
    @throws NoServiceInformationException If service information is not available.
    */
    public void setFromPseudoChannelNumber(int ch) throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(ch);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }

    /**
    Reinitialise the object to relate to a new service derived from the current service
    @throws NoServiceInformationException If service information is not available.
    */
    public void setFromCurrent() throws NoServiceInformationException
    {
        int ret;
        ret = natGetServiceDetails(-1);
        if (ret == 0)
        {
            try
            {
                this.url = new URL(this.nat_url_string);
            }
            catch (MalformedURLException mue)
            {
                throw new NoServiceInformationException();
            }
        }
        else
        {
            throw new NoServiceInformationException();
        }
    }
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
    Reinitialise the object to relate to a new service derived from the supplied ServiceEvent
    @throws NoServiceInformationException If service information is not available.
    */
    public void setFromServiceEvent(ServiceEvent theEvent) throws NoServiceInformationException
    {
        setFromPseudoChannelNumber(theEvent.pseudoChannelNumber);
    }
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    /* IMPLEMENTATION - a private class that gets passed to the native code. We use this
       as the native code cannot easily construct a java.util.Date object.
    */
    private class natServiceEvent
    {
        java.lang.String name;
        java.lang.String description;
        long date;   // seconds since epoch. use a long here as int is signed, hence only
                     // 31 bits for calculation. 32 bit second count runs out in 2038. 31 bit
                     // in 2004!!
        int rating;
        int genre;
        int content;
        int seconds;
    }

    /*donot use, donot modify and donot delete above native function*/
    /*above native function is kept to support compatibility for non-incremental fdrs built against vmengine 2.0.7A or earlier*/
    /*
    @param pseudoChannelNumber - channel to enquire about event on
    @param next - true=get next event, false=get current event
    @param eventObj - the natServiceEvent object to be filled in
    @param secsSinceEpoch - the date of the event to get
    */
    private static native int  natGetEventInformation(int pseudoChannelNumber,
                                                      boolean next,
                                                      natServiceEvent eventObj,
                                                      long secsSinceEpoch);
    /*donot use, donot modify and donot delete above native function*/
    /*above native function is kept to support compatibility for non-incremental fdrs built against vmengine 2.0.7A or earlier*/

    /*
    @param pseudoChannelNumber - channel to enquire about event on
    @param next - true=get next event, false=get current event
    @param eventObj - the natServiceEvent object to be filled in
    @param secsSinceEpoch - the date of the event to get
    @param natEventID - the eventID of the event that was acquired
    */
    private static native int  natGetEventInformationWithID(int pseudoChannelNumber,
                                                            boolean next,
                                                            natServiceEvent eventObj,
                                                            long secsSinceEpoch,
                                                            Integer natEventID,
                                                            Long natContentIdentifier);
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
    Creates a new ServiceEvent object which describes either the current event or
    the next one for this service.
    @param next Set to true to get information on the next event. Set to false to get
    information on the current event.
    @throws NoEventInformationException If event information is not available for the
    service being enquired on
    */
    public ServiceEvent getEventInformation(boolean next) throws NoEventInformationException
    {
        int ret;
        final Integer natEventID = new Integer(0);
        final Long natContentIdentifier = new Long(0);
        ServiceEvent se = null;
        final natServiceEvent nse = new natServiceEvent();
        // calling Date() will create a date initalised with current date&time
        // Date.getTime() gives milliseconds since epoch. Div by 1000 to give seconds as an int
        ret = natGetEventInformationWithID (this.pseudoChannelNumber, next, nse, new Date().getTime()/1000, natEventID, natContentIdentifier);
        if (ret == 0)
        {
            // fill in a new ServiceEvent object based on the object filled in from the native code
            se = new ServiceEvent();
            se.name = nse.name;
            se.description = nse.description;
            se.rating = nse.rating;
        se.genre = nse.genre;
            se.content = nse.content;
            se.seconds = nse.seconds;
            // Date constructor takes long as milliseconds since epoch.
            se.date = new Date((long)nse.date * 1000);
            se.pseudoChannelNumber = this.pseudoChannelNumber;
            se.eventID = natEventID.intValue();
            se.contentIdentifier = natContentIdentifier.longValue();
        }
        else
        {
            throw new NoEventInformationException();
        }
        return se;
    }

    /**
    Creates a new ServiceEvent object which describes either the current event or
    the next one for this service at the date specified.
    @param next Set to true to get information on the next event. Set to false to get
    information on the current event.
    @param date The date and time of the event to enquire about.
    @throws NoEventInformationException If event information is not available for the
    service being enquired on
    */
    public ServiceEvent getEventInformation (boolean next, Date date) throws NoEventInformationException
    {
        int ret;
        ServiceEvent se = null;
        final Integer natEventID = new Integer(0);
        final Long natContentIdentifier = new Long(0);
        final natServiceEvent nse = new natServiceEvent();
        // Date.getTime gives milliseconds since epoch. Div by 1000 to give seconds as an int
        ret = natGetEventInformationWithID (this.pseudoChannelNumber, next, nse, date.getTime()/1000, natEventID, natContentIdentifier);
        if (ret == 0)
        {
            // fill in a new ServiceEvent object based on the object filled in from the native code
            se = new ServiceEvent();
            se.name = nse.name;
            se.description = nse.description;
            se.rating = nse.rating;
            se.genre = nse.genre;
            se.content = nse.content;
            se.seconds = nse.seconds;
            // Date constructor takes long as milliseconds since epoch.
            se.date = new Date((long)nse.date * 1000);
            se.pseudoChannelNumber = this.pseudoChannelNumber;
            se.eventID = natEventID.intValue();
            se.contentIdentifier = natContentIdentifier.longValue();
        }
        else
        {
            throw new NoEventInformationException();
        }
        return se;
    }
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    /* Converts a component type to an entity ID used by the doNativeAction() interface */
    private static short getEntityIdFromComponentType(int componentType)
    {
        short entityId;

        switch(componentType)
        {
            case CT_VIDEO:
                entityId = ENTITY_VIDEO_COMPONENT;
                break;

            case CT_AUDIO:
                entityId = ENTITY_AUDIO_COMPONENT;
                break;

            case CT_DSMCC:
                entityId = ENTITY_DSMCC_COMPONENT;
                break;

            case CT_DATA:
                entityId = ENTITY_DATA_COMPONENT;
                break;

            case CT_SUBTITLES:
                entityId = ENTITY_SUBTITLES_COMPONENT;
                break;

            case CT_TELETEXT:
                entityId = ENTITY_TELETEXT_COMPONENT;
                break;

            default:
                entityId = -1;
                break;
        }
        return entityId;
    }
    //[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * Register a listener for booking reminders
     *
     * @param   listener    Listener to register.
     *
     * @return  <CODE>true</CODE> if this listener replaces a previously
     *          installed listener.
     */
    public static boolean installBookingReminderListener(BookingReminderListener listener)
    {
        boolean rc = false;

        rc = BookingReminderHelper.setBookingListener(listener);

        if (listener != null)
        {
            enableBookingReminders(true);
        }
        else
        {
            enableBookingReminders(false);
        }

        return rc;
    }
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}
