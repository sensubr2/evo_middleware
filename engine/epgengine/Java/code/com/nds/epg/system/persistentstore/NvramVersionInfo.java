/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  com.nds.epg.system.persistentstore
 *  File Name           :  NvramVersionInfo.java
 *  Author              :  barathirajab
 *  Originated          :
 *  Description         :  Deals with the Nvram Version transition information	
 ******************************************************************************/

package com.nds.epg.system.persistentstore;

public interface NvramVersionInfo {

	/**
	 * Get the current Nvram Format version number.
	 * 
	 * @return Current Nvram Format version number
	 */
	public int getFormatVersion();
	
	/**
	 * Get the current Nvram Update version number.
	 * 
	 * @return Current Nvram Update version number
	 */
	public int getUpdateVersion();
	
	/**
	 * Get the Previous Nvram Format version number.
	 * 
	 * @return Previous Nvram Format version number
	 */
	public int getPreviousFormatVersion();
	
	/**
	 * Get the Previous Nvram Update version number.
	 * 
	 * @return Previous Nvram Update version number
	 */
	public int getPreviousUpdateVersion();

	/**
	 * Get the status of the flag, which says whether nvram version changed has happened or not.
	 * 
	 * @return TRUE, if there a Previous & current Nvram version is same, else FALSE 
	 */
	public boolean isVersionTransitionOccurred();
}

