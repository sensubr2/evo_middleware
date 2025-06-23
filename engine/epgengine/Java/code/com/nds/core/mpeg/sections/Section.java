/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *  Project Name        :  Section Filter                                           *
 *  Task/Module Name    : com.nds.core.mpeg.sections                            *
 *  File Name           :  Section.java                             *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

/**
 * <code>Section</code> Interface is be used for mapping all MPEG-2 tables and
 * SI tables into TS packets.<br>
 * 
 * <p>
 * In other words, Sections are logical data containers transmitted over TS
 * packets. They are defined in the MPEG2 systems specification.<br>
 * A section is usually used to transmit metadata for already existent audio and
 * video elementary streams in the TS.
 * </p>
 * 
 * @see SectionFilterManager
 * @see SectionFilter
 * @see SectionFilterListener
 */
public interface Section {

	/**
	 * This method returns complete section data from the filtered data 
	 * including the section header. <br>
	 * Each call to this method results in a new a copy of the section data.
	 * 
	 * @throws SectionFilterException
	 *             if no valid data is available.
	 */
	public byte[] getData() throws SectionFilterException;

	/**
	 * This method returns the specified part of the filtered data.<br>
	 * Each call to this method results in a new a copy of the section data.
	 * 
	 * @param index
	 *            defines within the filtered section the index of the first
	 *            byte of the data to be retrieved. 
	 * @param length
	 *            defines the number of consecutive bytes from the filtered
	 *            section to be retrieved.
	 * 
	 * @throws SectionFilterException
	 *             if no valid data is available.
	 *             
	 * @throws IllegalArgumentException
	 *             if any part of the filtered data requested would be outside
	 *             the range of data in the section.
	 */
	public byte[] getData(int index, int length) throws SectionFilterException,
			IllegalArgumentException;

	/**
	 * This method returns one byte from the filtered section data.
	 * 
	 * @param index
	 *            defines within the filtered section the index of the byte to
	 *            be retrieved.
	 * 
	 * @throws SectionFilterException
	 *             if no valid data is available.
	 *             
	 * @throws IllegalArgumentException
	 *             if the byte requested would be outside the range of data in
	 *             the section.
	 */
	public byte getByte(int index) throws SectionFilterException,
			IllegalArgumentException;

}
