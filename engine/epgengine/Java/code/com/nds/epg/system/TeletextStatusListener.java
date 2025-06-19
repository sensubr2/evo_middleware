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
*  Project Name        :  NDS EPG Engine
*  Task/Module Name    :  com.nds.epg.system
*  File Name           :  TeletextStatusListener.java
*  Author              :  Kalyanasundaram G
*  Originated          :
*  Description         :  Interface to handle the teletext magazine status.
*
******************************************************************************/

package com.nds.epg.system;


/**
 * <p><CODE>TeletextStatusListener</CODE> interface to handling the
 * teletext magazine state changes. when the teletext magazine stop by low level
 * component,the application needs to comeout from teletext magazine mode. hence,
 * the application has to register this listener.
 * This interface must be installed using <CODE>SystemManager</CODE></p>
 */
public interface TeletextStatusListener
{
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever there is a teletext magazine state changed.
	 * @param
	 *      {@link com.nds.epg.system.SystemManager.TTEXT_MAGAZINE_STARTED},
	 *      {@link com.nds.epg.system.SystemManager.TTEXT_MAGAZINE_STOPPED}
	 */
	public void teletextStatus(int teletextMagazineState);
}


