/*******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig.util								*
 *  File Name           :  ByteReader.java 										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class is not supposed to used by any			*
 *  					   application. This class is for internal use of OIG 	*
 *  					   Package and can be removed in future.				*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.util;

/**
 * This class is not supposed to used by any application. This class is for
 * internal use of OIG Package and can be removed in future.
 */

public final class ByteReader {
	private int offset;

	/* Instance reference to the byte array */
	private byte[] value;

	/**
	 * Create ByteReader used for reading data from array.
	 * 
	 * @param data
	 * @param index
	 */
	public ByteReader(final byte[] data, int index) {
		offset = 0;
		value = new byte[data.length - index];

		for (int i = 0, j = index; i < value.length; i++, j++) {
			value[i] = data[j];
		}
	}

	/**
	 * Create ByteReader used for reading data from array.
	 * 
	 * @param data
	 */
	public ByteReader(final byte[] data) {
		offset = 0;
		value = data;
	}

	/**
	 * Need to get the current index position of the byte array
	 * 
	 * @return track - position with in the byte array
	 */
	public int nextIndex() {
		return offset;
	}

	/**
	 * Reads four bytes from the byte array to construct an integer
	 * 
	 * @return returns an int
	 */
	public int readInt() {
		int iVal = ((value[offset++] & 0xff) << 24);
		iVal |= ((value[offset++] & 0xff) << 16);
		iVal |= ((value[offset++] & 0xff) << 8);
		iVal |= (value[offset++] & 0xff);

		return iVal;
	}

	/**
	 * Reads a byte from the byte array
	 * 
	 * @return returns a byte
	 */
	public byte readByte() {
		return value[offset++];
	}

	/**
	 * Reads two bytes from the byte array to construct a short
	 * 
	 * @return returns a short
	 */
	public short readShort() {
		int sVal = ((value[offset++] & 0xff) << 8);
		sVal |= ((value[offset++] & 0xff));

		return (short) sVal;
	}

	/**
	 * Read a block of data of length as value[].length from data
	 * 
	 * @param data -
	 *            byte array into which the data is read
	 */
	public void read(byte[] data) {
		for (int i = 0; i < data.length; i++) {
			data[i] = value[offset++];
		}
	}

	/**
	 * Moves to the specified position in the byte array
	 * 
	 * @param ptr -
	 *            position in the byte array
	 */
	public void seek(int ptr) {
		ptr = (ptr - nextIndex());

		for (int i = 0; i < ptr; i++) {
			readByte();
		}
	}

	/**
	 * Skips amount number of byte
	 * 
	 * @param amount
	 */
	public void skip(int amount) {
		for (int i = 0; i < amount; i++) {
			offset++;
		}
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//