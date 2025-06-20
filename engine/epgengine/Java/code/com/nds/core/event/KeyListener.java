/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  com.nds.core.event
*  File Name           :  KeyListener.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*  Description         :  Registered with the native code by the EventManager.
*                         The native code calls the 1st method in this object
*                         which in turn fires off the app supplied event handler.
*                         This class is totally specific to the CORE event 
*                         handling mechanism and the callback mechanism in the VM.
*                         and should therefore not be used elsewhere.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CoulS  $$Date:   Sep 26 2002 12:01:28  $
*
******************************************************************************/

package com.nds.core.event;

/** The interface for receiving keyboard/Remote key events. */

public class KeyListener {
    protected CoreKeyEventListener app_listener;

    /* Called "magically" by native code. This method must be 
       the first method defined in this class */
    private void KeyPressed(int key)
    {
        // call the DVB event listener with a new UserEvent object
    	final CoreKeyEvent cke = new CoreKeyEvent(key);
        app_listener.eventReceived (cke);
    }
    
	/** The interface for receiving keyboard/Remote key events. */
    protected KeyListener(CoreKeyEventListener listener)
    {
	      app_listener = listener;  
    }

}
