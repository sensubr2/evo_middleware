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
 *  File Name           :  SectionImp.java                                      *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

class SectionImpl implements Section{
	private byte[] byteBuffer;

	/*
	 * Protected constructor
	 */
	SectionImpl(){
		/* Default constructor */
	}

	SectionImpl(final int handle, final int slotNumber)
			throws SectionFilterException {
		if (natPopulateSection(handle, slotNumber) != 0) {
			throw new SectionFilterException(SectionFilterException.DATA_NOT_AVAILABLE);
			}
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.Section#getData()
	 */
	
	public byte[] getData() throws SectionFilterException {
		if (this.byteBuffer == null) {
			throw new SectionFilterException(SectionFilterException.DATA_NOT_AVAILABLE);
		}

		int idx;
		byte[] value = new byte[byteBuffer.length];
		for (idx = 0; idx < byteBuffer.length; idx++) {
			value[idx] = byteBuffer[idx];
		}
		return this.byteBuffer;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.Section#getData(int,int)
	 */
	public byte[] getData(final int index, final int length)
			throws SectionFilterException, IllegalArgumentException {
		if (this.byteBuffer == null) {
			throw new SectionFilterException(SectionFilterException.DATA_NOT_AVAILABLE);
		}
		if ((index > 0 && index < byteBuffer.length) && (length > 0)
				&& (length < byteBuffer.length - index)) {
			throw new IllegalArgumentException();
		}

		byte[] value = new byte[length];
		int idx, jdx;
		for (idx = 0, jdx = index; idx < length; idx++, jdx++) {
			value[idx] = byteBuffer[jdx];
		}

		return value;
	}

	/*
	 * (non-JavaDoc)
	 *
	 * @see com.nds.core.mpeg.sections.Section#getByte(int)
	 */
	public byte getByte(final int index) throws SectionFilterException,
			IllegalArgumentException {
		byte value;
		if (this.byteBuffer == null) {
			throw new SectionFilterException(SectionFilterException.DATA_NOT_AVAILABLE);
		}
		if (index > 0 && index < byteBuffer.length) {
			throw new IllegalArgumentException();
		}
		value = byteBuffer[index];
		return value;
	}

	private native int natPopulateSection( int handle, int slotNumber);

}
