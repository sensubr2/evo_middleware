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
 *  File Name           :  SectionFilterManagerImp.java                         *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

import com.nds.core.mpeg.TableType;

class SectionFilterManagerImpl extends SectionFilterManager {

	/*
	 * Protected constructor
	 */
	protected SectionFilterManagerImpl() {
		/* Default constructor */
	}

	/*
	 * (non-JavaDoc)
	 * @see com.nds.core.mpeg.sections.SectionFilterManager#getSectionFilter()
	 */
	public SectionFilter getSectionFilter(
			final SectionFilterParams filterPrams,
			final SectionFilterListener listener)
			throws IllegalArgumentException {

		if ((filterPrams == null) || (listener == null)) {
			throw new IllegalArgumentException();
		}
		return new SectionFilterImpl(filterPrams, listener);
	}

	/*
	 * (non-JavaDoc)
	 * @see com.nds.core.mpeg.sections.SectionFilterManager#disposeAllSectionFilter()
	 */
	public void disposeAllSectionFilter() {
		natDisposeAllSectionFilter();
	}

	/*
	 * (non-JavaDoc)
	 * @see com.nds.core.mpeg.sections.SectionFilterManager#getSections(int)
	 */
	public Section[] getSections(final int tableType)
			throws SectionFilterException {
		if (tableType != TableType.PAT) {
			throw new SectionFilterException(
					SectionFilterException.ILLEGAL_OPERATION);
		}

		Section[] section = null;

		int ret = natGetNumberOfSection(tableType);

		if (ret > 0) {
			section = new Section[ret];
			for (int i = 0; i < section.length; i++) {

				section[i] = new SectionImpl();
			}

			ret = natPopulateSectionData(tableType, section);
			if (ret != 0) {
				throw new SectionFilterException(
						SectionFilterException.OPERATION_FAILED);
			}

		}
		else {
			throw new SectionFilterException(
					SectionFilterException.OPERATION_FAILED);
		}

		return section;
	}

	private static native void natDisposeAllSectionFilter();

	private static native int natGetNumberOfSection(int tableType);

	private static native int natPopulateSectionData(int tableType,Section[] section);
}
