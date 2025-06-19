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

package com.nds.core.epg.system.persistentstore;

import com.nds.epg.system.persistentstore.NvramVersionInfo;

public class NvramVersionInfoImpl implements NvramVersionInfo  {

	private int prevFormatVersion;	
	private int prevUpdateVersion;	
	private int formatVersion;	
	private int updateVersion;	

	/**
	 * Constructor, it makes a native call and populates the
	 * <code>DisplayControl</code> object
	 */
	public NvramVersionInfoImpl() {
		prevFormatVersion = 0;
		prevUpdateVersion = 0;
		formatVersion = 0;	
		updateVersion = 0;	
	}
	/**
	 * Get the current Nvram Format version number.
	 * 
	 * @return Current Nvram Format version number
	 */
	public int getFormatVersion(){
		return formatVersion;
	}
	
	/**
	 * Get the current Nvram Update version number.
	 * 
	 * @return Current Nvram Update version number
	 */
	public int getUpdateVersion(){
		return updateVersion;
	}
	
	/**
	 * Get the Previous Nvram Format version number.
	 * 
	 * @return Previous Nvram Format version number
	 */
	public int getPreviousFormatVersion(){
		return prevFormatVersion;
	}
	
	/**
	 * Get the Previous Nvram Update version number.
	 * 
	 * @return Previous Nvram Update version number
	 */
	public int getPreviousUpdateVersion(){
		return prevUpdateVersion;
	}

	/**
	 * Get the status of the flag, which says whether nvram version changed has happened or not.
	 * 
	 * @return TRUE, if there is a Previous & current Nvram version is same, else FALSE 
	 */
	public boolean isVersionTransitionOccurred(){
		boolean transitionOccured = false;

		transitionOccured = (!((formatVersion == prevFormatVersion) && (updateVersion == prevUpdateVersion)));
		
		return transitionOccured;
	}
}

