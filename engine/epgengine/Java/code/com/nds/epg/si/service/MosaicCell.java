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
 *  File Name           :  MosaicCell.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $Author:   dipankard  $Date::   Apr 3, 2006 2:34:58 PM
 *
 ******************************************************************************/
package com.nds.epg.si.service;

import com.nds.epg.appbase.Locator;
import com.nds.epg.si.DataNotAvailableException;

/**
 * This interface represents a single Mosaic cell and contains all the
 * information of a Mosaic cell like x - position, y - position, width, height
 * etc.
 */
public interface MosaicCell {
	
	/**
	 * Undefined/hidden Cell, used for pagination
	 */
	public static final int PRESENTATION_TYPE_UNDEFINED=0x00;
	
	/**
	 * Video Cell, used for live service
	 */
	public static final int PRESENTATION_TYPE_VIDEO=0x01;
	
	/**
	 * Image Cell, used for other mosaic service
	 */
	public static final int PRESENTATION_TYPE_STILL_IMAGE=0x02;
	
	/**
	 * Graphical/Text Cell
	 */
	public static final int PRESENTATION_TYPE_TEXT_GRAPHICS=0x03;
	

	/**
	 * This Method is used to get the current cell's X position w.r.t block.
	 *
	 * @return current cell's X position w.r.t block.
	 *
	 */
	public byte getX();

	/**
	 * This Method is used to get the current cell's Y position w.r.t block.
	 *
	 * @return current cell's Y position w.r.t block.
	 */
	public byte getY();

	/**
	 * This Method is used to get the current cell's height w.r.t block.
	 *
	 * @return current cell's height w.r.t block.
	 */
	public byte getHeight();

	/**
	 * This Method is used to get the current cell's width w.r.t block.
	 *
	 * @return current cell's width w.r.t block.
	 */
	public byte getWidth();

	/**
	 * This Method is used to get the current cell's logical cell ID w.r.t block.
	 *
	 * @return current cell's logical cell ID w.r.t block.
	 */
	public int getLogicalCellID();

	/**
	 * This Method is used to get the linkage type for the given service
	 * locator.
	 *
	 * @return linkage type for the given service locator.
	 *
	 */
	public int getLinkageType();

	/**
	 * This Method is used to get the presentation info for the given service
	 * locator.
	 *
	 * @return presentation info for the given service locator.
	 */
	public int getPresentationType();

	/**
	 * This Method is used to get the current cell's Locator.
	 *
	 * @return the current cell's Locator
	 *
	 */
	public Locator getLocator();

	/**
	 * Method will replace current running service
	 * component(audio,video,subtitle...) with on focused component tag in
	 * current service. Focused Logical cell Index will be considered as
	 * component tag or pmt index based on the projects configuration.
	 *
	 * @throws DataNotAvailableException
	 *             - if component is unavailable
	 */
	public void onFocus() throws DataNotAvailableException;
}
