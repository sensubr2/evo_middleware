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
 *  File Name           :  SectionFilterParams.java                             *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

public abstract class SectionFilterParams {

	/**
	 * Method to get the <code>SectionFilterParams</code> object with default
	 * values.
	 *
	 * @return <code>SectionFilterParams</code> object.
	 */
	public static SectionFilterParams getSectionFilterParams() {
		return new SectionFilterParamsImpl();
	}

	/**
	 * Method to set the filter type
	 * 
	 * @param filterType
	 *            type filter type can be {@link SectionFilterType#SIMPLE}
	 *            {@link SectionFilterType#RING} {@link SectionFilterType#TABLE}
	 * 
	 * @throws IllegalArgumentException
	 *             if the input param are not valid
	 */
	public abstract void setFilterType(int filterType)
			throws IllegalArgumentException;

	/**
	 * Method to get the filter type .
	 * 
	 * @return filter type filter type can be 
	 * 		   {@link SectionFilterType#SIMPLE}
	 *         {@link SectionFilterType#RING}
	 *         {@link SectionFilterType#TABLE}
	 */
	public abstract int getFilterType();

	/**
	 * Method to set the time out value in Mili secs <br>
	 * <STRONG> time out value cannot be negative </STRONG>
	 * 
	 * @param timeOut
	 *           -value to filter for incoming sections.
	 * 
	 * @throws IllegalArgumentException
	 *             if the input param are not valid
	 */
	public abstract void setTimeOut(int timeOut);
	
	/**
	 * Method to get the timeout value .
	 * 
	 * @return time out value in milisecs
	 */
	public abstract int getTimeOut();

	/**
	 * Method to set PID to filter for incoming sections
	 * 
	 * @param pid
	 *            the value of the PID .
	 */
	public abstract void setPid(int pid);

	/**
	 * Method to get the Pid value set by the application
	 * 
	 * @return pid value
	 */
	public abstract int getPid();

	/**
	 * Method to set the number of section required
	 * <p>
	 * Application the set number of section depending on the filter Type If the
	 * filter type is set as
	 * <li> {@link SectionFilterType#SIMPLE} : numOfSection should be 1.</li>
	 * <li> {@link SectionFilterType#RING } : numOfSection should be 20
	 * (MAX_SECTIONS_PER_RING_SECTION_REQUEST)
	 * <li>  {@link SectionFilterType#TABLE }: no of section is configured by
	 * middleware . <>
	 * </p>
	 * 
	 * @param numOfSection
	 *            -number of section required 
	 * 
	 * @throws IllegalArgumentException
	 *             if the input param are not valid
	 */
	public abstract void setNumberOfSection(int numOfSection);

	/**
	 * Method to get the no of section set by the application
	 * 
	 * @return no of section
	 */
	public abstract int getNumberOfSection();

	/**
	 * Method to set position filter mask. <br>
	 * A bit mask indicating which bits in the section should be matched to the
	 * filter definition
	 * 
	 * @param posFilterMask
	 *            values to match for bits in the section
	 * 
	 * @throws IllegalArgumentException
	 *             if the input param are not valid
	 */
	public abstract void setPositionFilterMask(byte[] posFilterMask)
			throws IllegalArgumentException ;
	
	/**
	 * Method to get position filter mask set by the application
	 * 
	 * @return byte[] position filter mask
	 */
	public abstract byte[] getPositionFilterMask();

	/**
	 * 
	 * Method to set Positive filter values which the filter should match.
	 * <p>
	 * The exact parts of the value that are considered important are determined
	 * by the filter mask. A positive filter is triggered when the parts of the
	 * filter definition that are enabled by the filter mask match the contents
	 * of the section, starting at the appropriate offset into the section.
	 * </p>
	 * 
	 * <table border="1">
	 * <tr>
	 * <td><b>Section Filter Byte</b></td>
	 * <td><b>MPEG Section Byte</b></td>
	 * </tr>
	 * <tr>
	 * <td>0</td>
	 * <td>0</td>
	 * </tr>
	 * <tr>
	 * <td>1</td>
	 * <td>3</td>
	 * </tr>
	 * <td>2</td>
	 * <td>4</td>
	 * </tr>
	 * <tr>
	 * <td>3</td>
	 * <td>5</td>
	 * </tr>
	 * <td>4</td>
	 * <td>6</td>
	 * </tr>
	 * <tr>
	 * <td>5</td>
	 * <td>7</td>
	 * </tr>
	 * <td>6</td>
	 * <td>8</td>
	 * </tr>
	 * <tr>
	 * <td>7</td>
	 * <td>9</td>
	 * </tr>
	 * <td>8</td>
	 * <td>10</td>
	 * </tr>
	 * <tr>
	 * <td>9</td>
	 * <td>11</td>
	 * </tr>
	 * <td>10</td>
	 * <td>12</td>
	 * </tr>
	 * <tr>
	 * <td>11</td>
	 * <td>13</td>
	 * </tr> 
	 * </table>
	 *
	 * @param posFilterDef
	 * 
	 * @throws IllegalArgumentException
	 *             if the input param are not valid
	 */
	public abstract void setPositionFilterDef(byte[] posFilterDef)
			throws IllegalArgumentException;
	
	/**
	 * Method to get position filter value set by the application
	 * 
	 * @return byte[] position filter mask
	 */
	public abstract byte[] getPositionFilterDef();

	/**
	 * Method to set negative filter bit mask for negative section filtering.
	 * <p>
	 * This serves the same purpose as the positive filter mask, but is applied
	 * to the negative filter definition instead.
	 * </p>
	 * 
	 * @param mask
	 *            defines which bits in the section are to be compared against
	 *            the values specified in the posFilterDef parameter
	 *            
	 * @throws IllegalArgumentException
	 *             if the input param are not valid
	 */
	public abstract void setNegativeFilterDef(byte[] mask)
			throws IllegalArgumentException;
	
	/**
	 * Method to get negative filter mask set by the application
	 * 
	 * @return byte[] negative filter mask
	 */
	public abstract byte[] getNegativeFilterDef();
}
