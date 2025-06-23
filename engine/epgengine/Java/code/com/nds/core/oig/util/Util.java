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
 *  File Name           :  Util.java 											*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class is not supposed to used by any			*
 *  					   application. This class is for internal use of OIG 	*
 *  					   Package and can be removed in future.				*	
 *******************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.util;

import java.io.ByteArrayOutputStream;
import java.io.IOException;

/**
 * This class is not supposed to used by any application. This class is for
 * internal use of OIG Package and can be removed in future.
 */
public final class Util {
	/**
	 * This method creates and returns the byte array of length 'numberOfBytes'
	 * with all the array elements values set to 'val'.
	 * 
	 * @param val
	 * @param numberOfBytes
	 * @return
	 */
	public static byte[] createPaddingArray(int val, int numberOfBytes) {
		byte[] byteArray = new byte[numberOfBytes];
		for (int i = 0; i < numberOfBytes; i++) {
			byteArray[i] = (byte) (val);
		}
		return byteArray;
	}

	/**
	 * This method adds the padding bytes to writer if required. The decision to
	 * pad number of bytes depends on the 'bits' param. For example if bits
	 * param value is 24 then the size of writer should be in mulptiples of 24
	 * bits.
	 * 
	 * @param writer
	 *            writer that contains the bytes
	 * @param bytes -
	 *            size of writer in 'bits' multiple
	 */
	public static void padIfRequired(ByteArrayOutputStream writer, int bytes) {
		if (writer != null && bytes > 0) {
			// Calculate the current size of the writer in bytes
			final int size = writer.size();
			// System.out.println("Size before padding " + size);
			// Divide the size with bits to check whether padding is required
			// not
			final int padding = (bytes - size % bytes);
			// System.out.println("Padding required " + padding);
			if (padding > 0) {

				for (int i = 0; i < padding; i++) {
					try {
						writer.write((byte) 0xFF);
					} catch (IOException e) {
						// TODO Auto-generated catch block
						e.printStackTrace();
					}
				}
				// // Calculate number of bytes to pad
				// int bytesToPad = (bytes - padding) / 8;
				// // Create padding byte array
				// byte paddingBytes[] = createPaddingArray(255, bytesToPad);
				// // Write it to writer
				// try {
				// writer.write(paddingBytes);
				// } catch (IOException e) {
				// e.printStackTrace();
				// }
			}
		}
	}

	/**
	 * This method adds the padding bytes to writer if required. The decision to
	 * pad number of bytes depends on the 'bits' param. For example if bits
	 * param value is 24 then the size of writer should be in mulptiples of 24
	 * bits.
	 * 
	 * @param writer
	 *            writer that contains the bytes
	 * @param bits -
	 *            size of writer in 'bits' multiple
	 */
	public static void padIfRequired(ByteWriter writer, int bytes) {
		if (writer != null && bytes > 0) {
			// Calculate the current size of the writer in bytes
			final int size = writer.nextIndex();
			// Divide the size with bits to check whether padding is required
			// not
			final int padding = (bytes - size % bytes);
			// System.out.println("Number of padding bytes " + padding);
			if (padding > 0) {
				for (int i = 0; i < padding; i++) {
					writer.writeByte((byte) 0xFF);
				}
				// // Calculate number of bytes to pad
				// int bytesToPad = (bytes - padding) / 8;
				// // Create padding byte array
				// byte paddingBytes[] = createPaddingArray(255, bytesToPad);
				// // Write it to writer
				// try {
				// writer.write(paddingBytes);
				// } catch (IOException e) {
				// e.printStackTrace();
				// }
			}
		}
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//