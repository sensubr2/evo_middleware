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
 *  File Name           :  SectionFilter.java                                   *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/

package com.nds.core.mpeg.sections;

/**
 * This class is the base class which describes section filters with different
 * characteristics of life cycle and buffering.
 * 
 * <p>
 * Section filters are used to extract a specific section or a series of
 * sections from the TS. The filter specifies table id <br>
 * and a specific bit pattern for the section to be identified with. The first
 * section matching the filter in the TS is copied <br>
 * and returned. There are many versions of filters {@link SectionFilterType}
 * for getting complete tables or other series of sections.
 * </p>
 * 
 * <p>
 * <ol>
 * <li>Application can start/stop the section acquisition using {@link #start()}
 * and {@link #stop()} methods.</li>
 * <li>Application can free the section filter data by calling
 * {@link #freeSections()} and {@link #freeSection(int)}</li>
 * <li>Application will be notified with SUCCESS/FAILURE using
 * {@link SectionFilterListener}</li>
 * <li>Application can get section data using {@link #getSectionData(int)} on
 * section acquired notification through {@link SectionFilterListener}</li>
 * </ol>
 * </p>
 *
 * * <p>
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 *
 * <pre>
 * // If application want to filter the EIT SC section data by providing advanced
 * // params,
 * // like if they want to filter on EIT SC section for the particular service.
 * // Application gets the SectionFilterParams object and fill it with required
 * // parameters.
 * SectionFilterParams filterPrams = SectionFilterParams.getSectionFilterParams();;
 *	filterPrams.setFilterType(SectionFilterType.SIMPLE);     // simple
 *	filterPrams.setNumberOfSection(1);                            // No of section required
 *	filterPrams.setTimeOut(50000);                                  // Time out value in milisecs
 *	filterPrams.setPid(0x0012);   				         // Pid for these EITSC from DVB specs 
 *
 * //Fills the advanced criteria
 *	byte[] value = new byte[SECTION_FILTER_CONFIG_BYTE];   // SECTION_FILTER_CONFIG_BYTE as 12 ;
 *	byte[] mask = new byte[SECTION_FILTER_CONFIG_BYTE];
 * 	byte[] mode = new byte[SECTION_FILTER_CONFIG_BYTE];
 *
 * // Sheduling for EITSC for open filtering,  So only table id for EITSC 
 * // should be set at bit 0 and enable mask for bit 0
 *
 *	value[0] = (byte)0x60;
 *    mask[0] = (byte)0xFF;
 *
 * // if the EIT Sc should be acquired for particaul sevrice the Service Id need to set 
 * //at  bit 3 and 4 and proper mask need to enable  
 *
 * filterPrams.setPositionFilterDef(value); 		// value .
 * filterPrams.setNegativeFilterDef(mode); 		// mode .
 * filterPrams.setPositionFilterMask(mask);     	// mask 
 *
 * //Get the section filter object.st
 * SectionFilter sectnFilter = SectionFilterManager.getInstance().getSectionFilter(
 *					filterPrams, this);;
 *
 * // EPG start the section filtering
 * sectnFilter.start();
 *
 * // Engine sets filter with middleware and then wait for notification when
 * // section data is retrived or time out .
 * // Once available, Engine notifies EPG with the filter status  as SECTION_ACQUIRED along with 
 * // slot number for section acquired.
 * listener.notifySectionFilterUpdate(FilterStatus filterStatus);
 * 
 * // EPG can now call the section Filter  method to fetch the sections .
 * Section sectn = sectnFilter.getSectionData(filterStatus.getSlotNumber());
 *
 * //EPG can get section data .
 * byte[] data = sectn.getData();
 *
 * // Apllication can free the slot for the section after acquiring the data 
 * sectnFilter.freeSections()
 *
 * // The list is an iteration and hence Application can iterate through the section fetching
 * // the section data.
 *    
 * //If at any instant of time, if EPG want to stop the on going section acquitition
 * // Middleware free the all the section once stop method is called.
 * sectnFilter.stop();
 *
 * </pre>
 * </p>
 */
public interface SectionFilter {

	/**
	 * Start the section filtering only for sections matching a specified filter
	 * pattern <br>
	 * (<code>SectionFilterParams</code> set by the Application). Middle ware
	 * will notify once <br>
	 * the section acquired through <code>SectionFilterListener<code>
	 *  
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * <li> The application shall explicitly call {@link #stop()} to stop
	 * the filtering. </li>
	 * <li> Once stopped, application cannot restart the filtering again.</li>
	 * <li> If a timeout is not provided then the filtering  will
	 * continue until <br> an explicit call to {@link #stop()} is made or all the slot are filled. </li><br>
	 * </ol>
	 * </p>
	 * 
	 * @throws SectionFilterException
	 *             If the start operation fails.<br>
	 */
	public void start() throws SectionFilterException;

	/**
	 * Method to stop section filtering
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * <li>One Stop method is called. Middle ware will free all the resources
	 * including section data.</li>
	 * <li>Application should not take any action on section Filter object.</li>
	 * <li>If Application need to start filtering again ,then it should be done
	 * on new section filter</li>
	 * </ol>
	 * </p>
	 * 
	 * @throws SectionFilterException
	 *             If the stop operation fails.<br>
	 */
	public void stop() throws SectionFilterException;

	/**
	 * This method will clear all the section data attached with section filter.
	 * <p>
	 * Once the data is retrieved ,application should call this method to free <br>
	 * all the the sections . In case of Ring/Table filter, it will clear all
	 * the slots for respective filter. But in case of simple filter it will
	 * clear only one section.
	 * <p>
	 * 
	 * @throws SectionFilterException
	 *             If the free section operation fails.<br>
	 * */
	public void freeSections() throws SectionFilterException;

	/**
	 * This method will clear section data attached slot passed.
	 * <p>
	 * This method gives the flexibility to application to flush the section
	 * data for respective slot.<br>
	 * In case of ring filter, multiple slots are allocated to acquire sections.
	 * <br>
	 * Application can read a single slot and free the respective slot..
	 * </p>
	 * 
	 * @throws SectionFilterException
	 *             If the section free operation fails.<br>
	 * 
	 * */
	public void freeSection(int slotNumber) throws SectionFilterException;

	/**
	 * This method is used to get the section data from the given slot
	 * 
	 * <p>
	 * <li>A single buffer is used to provide the in case
	 * {@link SectionFilterType#SIMPLE}.</li>
	 * <li>Multiple section buffer is maintained in case
	 * {@link SectionFilterType#RING} and {@link SectionFilterType#TABLE} <br>
	 * depending Filter params
	 * {@link SectionFilterParams#setNumberOfSection(int)}. Once all slots
	 *  are full,<br> Middle ware will keep ignoring further data .</li>
	 * </p>
	 * 
	 * <B>[IMPORTANT]</B> Once {@link SectionFilterListener} is notified,
	 * Application must read the section and free the slot <br>
	 * otherwise once all the slot are occupied. Middleware will keep dropping further
	 * data coming from the stream .
	 * 
	 * @throws SectionFilterException
	 *             If the get data operation fails.<br>
	 */
	public Section getSectionData(int slotNumber) throws SectionFilterException;
}
