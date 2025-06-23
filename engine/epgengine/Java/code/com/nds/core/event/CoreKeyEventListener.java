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
*  Task/Module Name    :  com.nds.core.event
*  File Name           :  CoreEventListener.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*  Description         :  
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   kings  $$Date:   May 08 2003 10:40:46  $
*
******************************************************************************/

package com.nds.core.event;

/**
    Applications should implement this interface to create a
    system key event listener.
*/
public interface CoreKeyEventListener extends java.util.EventListener
{
    /**
    An application object that implements this interface must provide an implementation of
    this method.
    The method will be called whenever any of the events that the listener registered interest
    in occurs. Check the <code>e.code</code> value to determine which event actually occurred.
    <P>
    Note that if multiple listeners are registered on a single event then the
    decision to route the event any further is taken based on the return of the
    last listener invoked by the system.
    @param e The system key event that has occurred.
    @return The implementation of this method should return true if it has completely
    handled the event, otherwise it should return false. If this method returns false,
    the system will route the event to other software modules, such as the
    EPG/navigator.
    If this method returns true, the event is not routed any further.
    <p>For FUSION: after return from this method, the system will NOT route the event to any
    other software module.
    @see com.nds.core.event.CoreEventManager#addCoreKeyEventListener
    @see com.nds.core.event.CoreEventManager#removeCoreKeyEventListener
    */
    public boolean eventReceived(com.nds.core.event.CoreKeyEvent e);
}