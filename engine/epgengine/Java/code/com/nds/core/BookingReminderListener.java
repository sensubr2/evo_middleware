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
*  Project Name        :  
*  Task/Module Name    :  com.nds.core.BookingEventListener object implementation
*  File Name           :  BookingEventListener.java
*  Author              :  Chris Jones
*  Originated          :  Chris Jones
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   jonesch  $$Date:   Dec 07 2005 10:15:48  $
*
******************************************************************************/

package com.nds.core;


/**
 * An object that implements this interface is used by an application to receive
 * asynchronous booking reminder events.
 */

public interface BookingReminderListener extends java.util.EventListener {

    /**
     * Invoked when a booking reminder has occured
     *
     * @param   bookedEvent	The event that this booking reminder is for.
     *
     * @param	flags Flags giving information about the recieved booking 
     *              reminder event. Can contain any number of the following
     *              values:
     *              {@link com.nds.core.ServiceEvent#BOOKING_PREFER_AUTO_TUNE}
     *              {@link com.nds.core.ServiceEvent#BOOKING_PPV_EVENT}
     */
    public void bookingEventReceived(ServiceEvent bookedevent, int flags);
}