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
 *  File Name           :  MosaicIterator.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $Author:   dipankard  $Date::   Apr 3, 2006 2:37:47 PM
 *
 ******************************************************************************/
package com.nds.epg.si.service;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.Iterator;

/**
 * This interface provides a iteration over all the mosaic cells. Navigation can
 * be possible in four direction that is up, down, left and right.
 */
public interface MosaicIterator extends Iterator {

	/**
	 * This API returns the next Mosaic cell w.r.t current cell position.
	 * 
	 * @throws NoSuchElementException
	 *             ---- This exception will be thrown if this method unable to
	 *             create MosaicCell object of the next index position.
	 */
	public Object next() throws NoSuchElementException;

	/**
	 * This API returns the previous Mosaic cell w.r.t current cell position.
	 * 
	 * @throws NoSuchElementException
	 *             ---- This exception will be thrown if this method unable to
	 *             create MosaicCell object of the previous index position.
	 */
	public Object previous() throws NoSuchElementException;

	/**
	 * This API returns the top Mosaic cell w.r.t current cell position.
	 * 
	 * @throws NoSuchElementException
	 *             ---- This exception will be thrown if this method unable to
	 *             create MosaicCell object of the top index position.
	 */
	public Object up() throws NoSuchElementException;

	/**
	 * This API returns the bottom Mosaic cell w.r.t current cell position.
	 * 
	 * @throws NoSuchElementException
	 *             ---- This exception will be thrown if this method unable to
	 *             create MosaicCell object of the bottom index position.
	 */
	public Object down() throws NoSuchElementException;

	/**
	 * This API allows to set the current index position.
	 * 
	 * @throws IndexOutOfBoundsException
	 *             ---- While setting the index into the List, this exception
	 *             will be thrown if the index range specified is out of the
	 *             bounds.
	 * @param index -
	 *            index position of the MosaicCell.
	 */

	public void setCurrentIndex(int index) throws IndexOutOfBoundsException;

	/**
	 * This API returns the current Mosaic Cell
	 * 
	 * @throws NoSuchElementException
	 *             ---- This exception will be thrown if this method unable to
	 *             create MosaicCell object of the current index position.
	 */
	public Object getCurrentCell() throws NoSuchElementException;
}
