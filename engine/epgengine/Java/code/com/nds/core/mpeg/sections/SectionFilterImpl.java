/********************************************************************************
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
 *  File Name           :  SectionFilterImpl.java                               *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;


   class SectionFilterImpl implements SectionFilter{

	/*This is one to one mapping from native define value*/
	private final static int ILLEGAL_HANDLE = 0x00;
	private final static int ALL_SLOTS = 0xFFFF;

	private SectionFilterParams filterParams;
	private SectionFilterHandler sectionFilterHandler;
	/*
	 * Section handle
	 */
	private int handle;

	SectionFilterImpl(final SectionFilterParams filterParams,
			final SectionFilterListener listener) {
		this.filterParams = filterParams;
		this.sectionFilterHandler = new SectionFilterHandler(listener);
		this.handle = ILLEGAL_HANDLE;
	}

	/*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.core.mpeg.sections.SectionFilter#start()
	 */
	public void start() throws SectionFilterException {
		if (handle != ILLEGAL_HANDLE) {
			throw new SectionFilterException(
					SectionFilterException.ILLEGAL_OPERATION);
		}
		if (natStart() < 0) {
			this.handle = ILLEGAL_HANDLE;
			throw new SectionFilterException(
					SectionFilterException.OPERATION_FAILED);
		}
	}

	/*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.core.mpeg.sections.SectionFilter#stop()
	 */
	public void stop() throws SectionFilterException {
		if (handle == ILLEGAL_HANDLE) {
			throw new SectionFilterException(
					SectionFilterException.FILTERING_NOT_STARTED_PREVIOUSLY);
		}
		if (natStop() > 0) {
			throw new SectionFilterException(
					SectionFilterException.OPERATION_FAILED);
		}
	}

	/*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.core.mpeg.sections.SectionFilter#freeSections()
	 */
	public void freeSections() throws SectionFilterException {
		if (handle == ILLEGAL_HANDLE) {
			throw new SectionFilterException(
					SectionFilterException.FILTERING_NOT_STARTED_PREVIOUSLY);
		}
		if (natFreeSection(ALL_SLOTS) > 0) {
			throw new SectionFilterException(
					SectionFilterException.OPERATION_FAILED);
		}
	}

	/*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.core.mpeg.sections.SectionFilter#freeSection()
	 */
	public void freeSection(final int slotNumber) throws SectionFilterException {
		if (handle == ILLEGAL_HANDLE) {
			throw new SectionFilterException(
					SectionFilterException.FILTERING_NOT_STARTED_PREVIOUSLY);
		}
		if (natFreeSection(slotNumber) > 0) {
			throw new SectionFilterException(
					SectionFilterException.OPERATION_FAILED);
		}
	}

	/*
	 * (non-JavaDoc)
	 * 
	 * @see com.nds.core.mpeg.sections.SectionFilter#stop()
	 */
	public Section getSectionData(final int slotNumber)
			throws SectionFilterException {
		if (handle == ILLEGAL_HANDLE) {
			throw new SectionFilterException(
					SectionFilterException.FILTERING_NOT_STARTED_PREVIOUSLY);
		}

		return new SectionImpl(this.handle, slotNumber);
	}

	private native int natStart();

	private native int natStop();

	private native int natFreeSection(int slotNumber);

	private class SectionFilterHandler {

		private SectionFilterListener listener = null;

		public void notifyStatus(final int status, final int slotNumber) {

			if (listener != null) {
				switch (status) {
				case FilterStatus.SECTION_ACQUIRED:
				case FilterStatus.TIMED_OUT:
				case FilterStatus.END_OF_ACQUISITION:
				case FilterStatus.INVALID:
					final FilterStatus filterStatus = new FilterStatusImpl(status,
							slotNumber);
					listener.notifySectionFilterUpdate(filterStatus);
					break;

				default:
					break;
				}
			}
		}

		 SectionFilterHandler(final SectionFilterListener listener) {
			this.listener = listener;
		}
	}
}
