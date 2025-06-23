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
*  Task/Module Name    :  com.nds.core.ServiceEvent object implementation
*  File Name           :  ServiceEvent.java
*  Author              :  James Wilson
*  Originated          :  JavaScript ServiceEvent object
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   sushovans  $$Date:   Feb 17 2006 12:30:30  $
*
******************************************************************************/

package com.nds.core;

/**
The ServiceEvent class returns information delivered to the Set-Top-Box in the DVB-SI Event
Information Table for Present-Following (EIT-PF). It enables an application to enquire on
the current and next program event on a specific service.
<BR>The actual content of certain data fields will be dependent on the configuration used by the
particular broadcaster.
*/

public class ServiceEvent
{
    private native int natStartEPGBookingProcess(int pseudoChannelNumber, int eventID);
    private native boolean natAcceptBookingReminder(int action, int pseudoChannelNumber, int eventID);
    
    /**
    Reject the reminder
    */
    public static final int BOOKING_REJECT = 0;

    /**
    Accept the reminder. When the program starts, it will automatically be tuned to 
    (which will terminate the interactive application).
    */
    public static final int BOOKING_ACCEPT_AND_AUTO_TUNE = 1;

    /**
    Accept the reminder but don't automatically tune to it when it starts. This means the 
    interactive application is responsible for doing the tuning
    */
    public static final int BOOKING_ACCEPT_NO_AUTO_TUNE = 2;

    /**
     * User preferences are to auto tune anyway if a booking reminder is ignored
     */
    public static final int BOOKING_PREFER_AUTO_TUNE = 1;

    /**
     * This is a Pay Per View event
     */
    public static final int BOOKING_PPV_EVENT = 2;

    /**
    The name of the event
    */
    public java.lang.String name;

    /**
    The description of the event
    */
    public java.lang.String description;

    /**
    The Parental Control information field of the event
    */
    public int rating;

    /**
    The genre information field of the event
    */
    public int genre;
    
    /**
    The content information field of the event
    */
    public int content;

    /**
    The start date and time of the event
    */
    public java.util.Date date;

    /**
    The duration in seconds of the event
    */
    public int seconds;

    /**
    The DVB Event ID of the event
    */
    public int eventID;

    /**
    The logical channel number associated with this event
    */
    public int pseudoChannelNumber;

    /**
    The information field for content identifier
    */
    public long contentIdentifier;

    /**
    Proceed to book this event using the EPG booking process.
    This will cause immediate exit of the VM Engine and navigate
    to the EPG booking process

    @throws NoEventInformationException If a problem occurs whilst trying to book this event.
    */
    public void startEPGBookingProcess() throws NoEventInformationException
    {
        int ret;
        ret = natStartEPGBookingProcess(this.pseudoChannelNumber, this.eventID);
        if (ret != 0)
        {
            throw new NoEventInformationException();
        }
    }

    /**
    * Called to accept or reject the booking reminder that this ServiceEvent represents.
    * If this service event does not represent a booking reminder, then this method will do nothing.
    * @param action The action to take. This will be one of the following values:
    *               {@link #BOOKING_REJECT}
    *               {@link #BOOKING_ACCEPT_AND_AUTO_TUNE}
    *               {@link #BOOKING_ACCEPT_NO_AUTO_TUNE}
    */
    public boolean acceptBookingReminder(int action)
    {
        /* Wrap the native method with a java method because java 
        * can get class memebers so much more nicely */
        return natAcceptBookingReminder(action, this.pseudoChannelNumber, this.eventID);
    }
}