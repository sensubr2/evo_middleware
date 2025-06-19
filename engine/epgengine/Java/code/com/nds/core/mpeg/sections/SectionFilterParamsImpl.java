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
 *  File Name           :  SectionFilterParamsImpl.java                         *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

class SectionFilterParamsImpl extends SectionFilterParams {

	private static final int SECTION_FILTER_BYTE_SUPPORTED = 12;

	private byte[] posFilterDef;
	private byte[] posFilterMask;
	private byte[] negFilterDef;
	private int pid;
	private int timeOut;
	private int filterType;
	private int numOfSection;

	SectionFilterParamsImpl() {
		pid = 0;
		timeOut = 0;
		filterType = SectionFilterType.SIMPLE;
		numOfSection = 1;
		posFilterDef = null;
		posFilterMask = null;
		negFilterDef = null;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setFilterType(int)
	 */
	public void setFilterType(final int filterType)
			throws IllegalArgumentException {
		if ((filterType < SectionFilterType.SIMPLE)
				&& (filterType > SectionFilterType.TABLE)) {
			throw new IllegalArgumentException();
		}
		this.filterType = filterType;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getFilterType()
	 */
	public int getFilterType() {
		return this.filterType;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setTimeOut(int)
	 */
	public void setTimeOut(final int timeOut) {
		if (timeOut < 0) {
			throw new IllegalArgumentException();
		}

		this.timeOut = timeOut;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getTimeout()
	 */
	public int getTimeOut() {
		return this.timeOut;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setPid(int)
	 */
	public void setPid(final int pid) {
		this.pid = pid;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getPid()
	 */
	public int getPid() {
		return pid;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setNumberOfSection(int)
	 */
	public void setNumberOfSection(final int numOfSection) {
		if (numOfSection < 0) {
			throw new IllegalArgumentException();
		}
		this.numOfSection = numOfSection;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getNumberOfSection()
	 */

	public int getNumberOfSection() {
		return numOfSection;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setPositionFilterMask(byte[])
	 */
	public void setPositionFilterMask(final byte[] posFilterMask)
			throws IllegalArgumentException {

		if ((posFilterMask == null)
				|| (posFilterMask.length != SECTION_FILTER_BYTE_SUPPORTED)) {
			throw new IllegalArgumentException();
		}

		this.posFilterMask = posFilterMask;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getPositionFilterMask()
	 */
	public byte[] getPositionFilterMask() {
		return posFilterMask;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setPositionFilterDef(byte[])
	 */
	public void setPositionFilterDef(final byte[] posFilterDef)
			throws IllegalArgumentException {
		if ((posFilterDef == null)
				|| (posFilterDef.length != SECTION_FILTER_BYTE_SUPPORTED)) {
			throw new IllegalArgumentException();
		}

		this.posFilterDef = posFilterDef;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getPositionFilterDef()
	 */
	public byte[] getPositionFilterDef() {
		return posFilterDef;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#setNegativeFilterDef(byte[])
	 */
	public void setNegativeFilterDef(final byte[] negFilterDef)
			throws IllegalArgumentException {
		if ((negFilterDef == null)
				|| (negFilterDef.length != SECTION_FILTER_BYTE_SUPPORTED)) {
			throw new IllegalArgumentException();
		}

		this.negFilterDef = negFilterDef;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.SectionFilterParams#getNegativeFilterDef()
	 */
	public byte[] getNegativeFilterDef() {
		return negFilterDef;
	}
}
