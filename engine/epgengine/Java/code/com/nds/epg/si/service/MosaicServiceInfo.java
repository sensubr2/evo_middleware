/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  package com.nds.epg.si;
 *  File Name           :  MosaicInfo.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.5  $Author:   dipankard  $Date::   Apr 3, 2006 2:36:29 PM
 *
 ******************************************************************************/
package com.nds.epg.si.service;

/**
 * MosaicServiceInfo interface has methods to obtain the physical attributes of
 * a Mosaic viz: number of blocks in the horizontal, vertical direction etc.This
 * object is obtained from the either of DVBService or SIManager.
 */
public interface MosaicServiceInfo {

	/**
	 * This Method is used to get the total number of horizontal blocks (cells)
	 * in a row.
	 * 
	 * @return total number of horizontal blocks (cells) in a row.
	 */
	public byte getNumberOfHorizontalCells();

	/**
	 * This Method is used to get the total number of vertical blocks (cells) in
	 * a row.
	 * 
	 * @return total number of vertical blocks (cells) in a row.
	 */
	public byte getNumberOfVerticalCells();

	/**
	 * This Method is used to get if this mosaic service is the entry point
	 * mosaic when multiple mosaic services are linked
	 * 
	 * @return TRUE/FALSE
	 */
	public boolean isEntryPoint();

	/**
	 * This Method is used to get a iterator to iterate through each of the
	 * logical cells in Mosaic
	 * 
	 * @throws InvalidServiceException
	 *             ---- This exception can be thrown if this method unable to
	 *             create the mosaic cell list of the current DVB service.
	 */
	public MosaicCellList getMosaicCellList() throws InvalidServiceException;
}
