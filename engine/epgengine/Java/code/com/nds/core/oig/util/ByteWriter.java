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
 *  File Name           :  ByteWriter.java 										*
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

import java.io.ByteArrayOutputStream;
import java.io.IOException;

/**
 * This class is not supposed to used by any application.
 * This class is for internal use of OIG Package and can be removed in future.
 */

public final class ByteWriter {
	private int offset;

	private ByteArrayOutputStream outData;

	/**Creates ByteWriter object.
	 * 
	 */
	public ByteWriter() {
		offset = 0;
		outData = new ByteArrayOutputStream();
	}

	/** Write byte in output stream.
	 * 
	 * @param b
	 */
	public void writeByte(byte b) {
		byte[] data = new byte[1];
		data[0] = (byte) (b & 0xff);
		try {
			outData.write(data, 0, 1);
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		offset++;
	}

	/** Write short in output stream.
	 * 
	 * @param b
	 */
	public void writeShort(short b) {
		byte[] data = new byte[2];
		data[0] = (byte) ((b >>> 8) & 0xff);
		data[1] = (byte) (b & 0xff);

		try {
			outData.write(data, 0, 2);
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		offset += 2;
	}

	/** Write 3 bytes in output stream.
	 * 
	 * @param b
	 */
	public void write3ByteInt(int b) {
		byte[] data = new byte[3];
		data[0] = (byte) ((b >>> 16) & 0xff);
		data[1] = (byte) ((b >>> 8) & 0xff);
		data[2] = (byte) (b & 0xff);
		try {
			outData.write(data, 0, 3);
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		offset += 3;
	}

	/** Write int in output stream.
	 * 
	 * @param b
	 */
	public void writeInt(int b) {
		byte[] data = new byte[4];
		data[0] = (byte) ((b >>> 24) & 0xff);
		data[1] = (byte) ((b >>> 16) & 0xff);
		data[2] = (byte) ((b >>> 8) & 0xff);
		data[3] = (byte) (b & 0xff);
		try {
			outData.write(data, 0, 4);
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		offset += 4;
	}

	/** Writes byte array to output stream.
	 * 
	 * @param b
	 * @param len
	 */
	public void writeBytes(byte[] b, int len) {
		try {
			outData.write(b, 0, len);
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		offset += len;
	}

	/** Gives next index of output stream.
	 * 
	 * @return
	 */
	public int nextIndex() {
		return offset;
	}

	/** Get all bytes from output stream.
	 * 
	 * @return
	 */
	public byte[] getBytes() {
		return outData.toByteArray();
	}

	/** Close output stream.
	 * 
	 */
	public void close() {
		try {
			outData.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
