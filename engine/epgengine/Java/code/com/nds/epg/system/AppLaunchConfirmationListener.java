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
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  AppLaunchConfirmationListener.Java
 *  Author              :  Saravanan KR
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system;


/**
 * Define the interface by which clients are notified just before the ITV
 * application gets launched. Using this application can control the ITV launch
 * synchronously.
 */
public interface AppLaunchConfirmationListener {

       /**
        * Notification than an ITV application has been initiated. Used to get
        * confirmation from the application whether it is in the launch state
        *
        * @param obj
        *           The object parameter contain the <code>URL</code> object
        *           but incase of future requirements, more info can be give
        *           by creating a different application properties object.
        *           The parameter has been kept <code>Object</code> as
        *           all the object will be derived from this class
        *
        * @return true - if ITV application is allowed to launch, false - if ITV
        *         application launch has to be blocked until next initiation
        */
       public boolean isAppLaunchState(Object  obj);
}
