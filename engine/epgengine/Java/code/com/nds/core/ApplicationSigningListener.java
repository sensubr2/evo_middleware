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
 *  Task/Module Name    :  com.nds.core.ApplicationSigningListener interface
 *  File Name           :  ApplicationSigningListener.java
 *  Author              :  Vinod Mishra
 *  Originated          :  Vinod Mishra
 *
 ******************************************************************************/

 package com.nds.core;

/**
 * Listener interface for handling application signing events
 */
public interface ApplicationSigningListener
{	 
    /**
     * Invoked when the application is found to be invalid during validation.
     * 
     * @return  <CODE>true</CODE> if this listener handled the event
     *           or <CODE>false</CODE> otherwise
     */
    public boolean invalidApplication(int errorCode);
}