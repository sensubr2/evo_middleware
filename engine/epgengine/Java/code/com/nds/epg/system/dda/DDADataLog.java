/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.epg.system.dda                                *
 *  File Name           : DDADataLog.java                                       *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :This class(Detect Distrupt Agent) exposes the interface*
 *                       to set all thedata required for logging sensor data    *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.system.dda;

public interface DDADataLog {

	/**
	 * Method to log/pass DDA related data with Middleware.
	 *
	 * @param object
	 *          DDAData object to be logged.

	 * @throws IllegalArgumentException
	 *             It throws exception if null params passed.
	 *
	 */
	public void logDDAData(DDAData data);
}

