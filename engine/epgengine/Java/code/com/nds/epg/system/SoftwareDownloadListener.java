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
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  com.nds.epg.system
*  File Name           :  SoftwareDownloadListener.java
*  Author              :  Saravanaa
*  Originated          :
*  Description         :  Interface to handle software downloads.
*
******************************************************************************/

package com.nds.epg.system;


/**
 * <p><CODE>SoftwareDownloadListener</CODE> interface for handling changes related to software
 * downloads. This interface must be installed using <CODE>SystemMannager</CODE></p>
 */
public interface SoftwareDownloadListener
{
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever there is a download scheduled to happen. User can 
	 * proceed to download the software or cancel the download. 
	 *
	 */
	public void downloadSoftware();
}

