/************************************************************************************
 *	Copyright (c)  : CISCO	Video technologies India Ltd.
 *
 *	P R O P R I E T A R Y		 C O N F I D E N T I A L
 *
 *	The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *	without whose prior written permission its contents must not be published,adapted
 *	or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *	Project Name		:  NDS Core EPG Engine - Core 4.2 Implementation
 *	Task/Module Name	:  com.nds.core.voice
 *	File Name			:  VoiceToTextProviderImpl.java
 *	Author				:  Amit Bhakuni
 *	Originated			:
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;


public class TranscriptionListImpl extends ListImpl implements
			TranscriptionList{

	private int size = 0;

	private ResultItemImpl[] resultItem = null;

	protected TranscriptionListImpl(final long sessionHdl) {
		createResultItems(sessionHdl);
	}

	private int createResultItems(long sessionHdl) {
		int retVal = NativeStatus.ERROR;
//[FEATURE_VOICE_RECOGNITION_START]//
		final int ret[] = natGetWordCount(sessionHdl);

		if (null != ret && ret.length > 0) {
			size = ret.length;
			resultItem = new ResultItemImpl[size];

			for (int i = 0; i < size; i++) {
				resultItem[i] = new ResultItemImpl();
			}
			if (null != this.resultItem)
			{
				retVal = natFillTranscriptionData(sessionHdl, size, this.resultItem);
			}
		}
//[FEATURE_VOICE_RECOGNITION_END]//
		return retVal;
	}

	public Object get(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size) {
			throw new IndexOutOfBoundsException("Invalid Index");
	}

		if (this.resultItem != null) {
			return resultItem[index];
		} else {
			return null;
		}
	}

	public int size() {
		return this.size;
	}

	public boolean contains(Object object) {
		throw new OperationNotSupportedException(
			OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean add(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void add(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object set(int index, Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object remove(int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean remove(Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}
	/* Native methods */
//[FEATURE_VOICE_RECOGNITION_START]//
	private native int[] natGetWordCount(long sessionHdl);
	private native int natFillTranscriptionData(long sessionHdl, int size, Object[] resultList);
//[FEATURE_VOICE_RECOGNITION_END]//
}
