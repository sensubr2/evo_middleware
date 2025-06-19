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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name 		:  com.nds.epg.diagnostics
 *  File Name           	:  SIDiagnostics.java
 *  Author             		:  SHIV KEDIA
 *  Originated              :
 *
 ******************************************************************************
 *
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventLocator;

/**
 * The <code>SIDiagnostics</code> interface provides the diagnostics
 * information related to service information.
 */
public interface SIDiagnostics {

	/**
	 * SUB Table Type - NIT
	 */
	public static final byte SUB_TABLE_TYPE_NIT = 0;

	/**
	 * SUB Table Type - BAT
	 */
	public static final byte SUB_TABLE_TYPE_BAT = 1;

	/**
	 * Get the number of transport stream in different sub tables[NIT/BAT].
	 * 
	 * @param tableType
	 *            Input the table type for that information is required.
	 *            {@link  com.nds.epg.diagnostics.SIDiagnostics#SUB_TABLE_TYPE_NIT} or 
	 *            {@link  com.nds.epg.diagnostics.SIDiagnostics#SUB_TABLE_TYPE_BAT}
	 * @return  number of transport stream available in the passed table
	 *         type.
	 * @throws InvalidParameterException
	 *             when the table type is invalid [ other then
	 *             SUB_TABLE_TYPE_NIT/SUB_TABLE_TYPE_BAT ].
	 * 
	 */
	public int getNumberOfTSinTable(byte tableType)
			throws InvalidParameterException, DiagnosticsException;

	/**
	 * Get the table version for different sub tables[NIT/BAT]. *
	 * 
	 * @param tableType
	 *            Input the table type for that information is required.
	 *            {@link  com.nds.epg.diagnostics.SIDiagnostics#SUB_TABLE_TYPE_NIT} or 
	 *            {@link  com.nds.epg.diagnostics.SIDiagnostics#SUB_TABLE_TYPE_BAT}
	 * 
	 * @return  table version int.
	 * 
	 * @throws InvalidParameterException
	 *             when the table type is invalid [ other then
	 *             SUB_TABLE_TYPE_NIT/SUB_TABLE_TYPE_BAT ].
	 * @throws DiagnosticsException
	 *             when table version is not retrieved successfully.
	 */
	public int getTableVersion(byte tableType, EventLocator evtLoc)
			throws InvalidParameterException, DiagnosticsException;
}
