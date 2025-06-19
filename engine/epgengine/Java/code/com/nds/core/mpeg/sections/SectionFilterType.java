/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *  Project Name        :  MPEG                                                 *
 *  Task/Module Name    :  com.nds.core.mpeg.sections                           *
 *  File Name           :  SectionFilterType.java                               *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

/**
 * <code>SectionFilterType</code> Interface gives types of section filter. 
 * Application set respective filter type depending on the requirement<br> through below methods 
 * 
 * @see  SectionFilterParams#setFilterType(int)
 * @see  SectionFilterParams#getFilterType()
 */
public interface SectionFilterType {

	/**
	 * Simple filter is simply a one-shot filter that filters a single section
	 * before stopping.
	 * <p>
	 * When a section is matched, filtering stops and application is notified
	 * through {@link SectionFilterListener}.<br>
	 * An application may then get a reference to the filtered section by
	 * calling the {@link SectionFilter#getSectionData(int)} method
	 * </p>
	 * 
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * <NOTE> A simple section filter must be restarted every time a section is
	 * filtered if the application wishes to filter more than one section.
	 * </ol>
	 * </p>
	 */
	public static final int SIMPLE = 0;

	/**
	 * Ring filter provides a circular buffer of sections(where the size of the
	 * buffer is specified <br>
	 * when the filter is created @link
	 * {@link SectionFilterParams#setNumberOfSection(int)}) <br>
	 * and where more than one section can be stored before the filter will
	 * stop.
	 * 
	 * <p>
	 * Whenever a new section is matched, it is placed in the next free slot in
	 * the buffer and an application is notified through<br>
	 * {@link SectionFilterListener}. An application may then read the buffer
	 * using the {@link SectionFilter#getSectionData(int)} <br>
	 * method. Before a slot in the buffer can be re-used, the
	 * {@link SectionFilter#freeSection(int)} method must be called on the <br>
	 * section that occupies that slot. When no more slots in the buffer are
	 * available, filtering will stop.
	 * </p>
	 * 
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * Application should free section by  {@link SectionFilter#freeSection(int)} as soon as<br>
	 * possible after the section is received.
	 * </ol>
	 * <p>
	 */
	public static final int RING = 1;
	/**
	 * Table filter allows applications to filter out entire service information
	 * tables easily. <br>
	 * <p>
	 * It automatically defines  big enough buffer to contain the entire table.
	 * Application is notified through <br>
	 * {@link SectionFilterListener} every new section is received. When the
	 * entire table has been received, <br>
	 * filtering will stop. Unlike the Ring Filter, however, the application
	 * doesn't need to call free section as soon as <br>
	 * possible after a section is received.
	 * </p>
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * In this case even new version of a table is broadcasted while it's being
	 * filtered, only the first version of any table <br>
	 * will be filtered.
	 * </ol>
	 * </p>
	 */
	public static final int TABLE = 2;
}
