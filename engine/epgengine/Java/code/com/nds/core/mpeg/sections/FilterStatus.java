/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *  Project Name        :  Section Filter                                       *
 *  Task/Module Name    :  com.nds.core.mpeg.sections                           *
 *  File Name           :  FilterStatus.java                                    *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

/**
 * <code>FilterStatus</code> Interface which provide information of various filter status
 * including slot number of the section acquired.
 */
public interface FilterStatus {

	/**
	 * Constant indicates single section is acquired completely (i.e.
	 * acquisition successful ). <br>
	 * Section Filter can initiated by application using
	 * {@link SectionFilter#start()}.
	 */
	public static final int SECTION_ACQUIRED = 0X01;
	
	/**
	 * Constant indicates section has timed out (i.e. acquisition successful ). <br>
	 * Application can set the time out value for the {@link SectionFilter}
	 * through {@link SectionFilterParams} <br>
	 * by using the method {@link SectionFilterParams#setTimeOut(int)}.
	 */
	public static final int TIMED_OUT = 0X02;

	/**
	 * Constant indicates all the section has acquired (i.e. acquisition
	 * complete)
	 */
	public static final int END_OF_ACQUISITION = 0X03;

	/**
	 * Constant indicates invalid constants
	 */
	public static final int INVALID = 0X04;


	/**
	 * Method to get Filter status
	 * 
	 * @return value could be {@link #INVALID}
	 *         {@link #SECTION_ACQUIRED}
	 *         {@link #TIMED_OUT}
	 *         {@value #END_OF_ACQUISITION}
	 * */
	public int getStatus();

	/**
	 * Method to get slot number for respective section
	 * <P>
	 * Once the Application received {@link SECTION_ACQUIRED},
	 * Application should query the section data <br>
	 * through {@link SectionFilter#getSectionData(int)} by passing the
	 * slot number and free the section data <br>
	 * from from slot through {@link SectionFilter#freeSection(int) }
	 * </P>
	 * 
	 * @return slot number
	 */
	public int getSlotNumber();
}
