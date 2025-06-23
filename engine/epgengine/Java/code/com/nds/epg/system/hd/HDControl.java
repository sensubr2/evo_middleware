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
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  HDControl.Java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;


/**
 * <p>
 * HDControl interface provides API's for getting the list of available
 * ports. It is also used to get/set screen horizontal and vertical offset
 * used for display
 * </p>
 */

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

public interface HDControl {
	
	/**
	 * Get the available out put ports supported by the STB.
	 * 
	 * @return HDPortList List iterator object for port list
	 * @throws HDException when unable to retrieve the port list
	 */
	public HDPortList getAvailablePorts() throws HDException;

	/**
	 * Get the horizontal offset of the displayed image to compensate for non
	 * centered image.
	 * 
	 * @return The screen horizontal offset
	 * @throws PersistentStoreException when data retrieval from the NVRAM
	 *          has failed
	 */
	public int getScreenHorizontalOffset();

	/**
	 * Get the vertical offset of the displayed image to compensate for non
	 * centered image.
	 * 
	 * @return The screen vertical offset
	 * @throws PersistentStoreException when data retrieval from the NVRAM
	 *          has failed
	 */
	public int getScreenVerticalOffset();

	/**
	 * Set the horizontal offset of the displayed image to compensate for non
	 * centered image.It is not commited in the NVRAM.
	 * 
	 * @param pixelToShift The number of pixels by which displayed image is
	 *                     moved horizontally. 
	 * @throws InvalidParameterException when the pixelToShift is less than 0
	 */
	public void setScreenHorizontalOffset(int pixelToShift) throws InvalidParameterException;

	/**
	 * Set the vertical offset of the displayed image to compensate for non
	 * centered image.It is not commited to the NVRAM
	 * 
	 * @param pixelToShift The number of pixels by which displayed image is
	 *                     moved vertically. 
	 * @throws InvalidParameterException when the pixelToShift is less than 0 
	 */
	public void setScreenVerticalOffset(int pixelToShift) throws InvalidParameterException;
	
	
	/**
	 * If application wants to store the offsets in the NVRAM which has been to HDControl,
	 * they have to call this API. Otherwise Engine will not remember the last
	 * settings after the Box restarted
	 * @throws PersistentStoreException when storing the data in the 
	 *         NVRAM has failed
	 */
	public void commit() throws PersistentStoreException;
	
}
