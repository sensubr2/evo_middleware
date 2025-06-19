/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VmEngine
 *  Task/Module Name    :  Random
 *  File Name           :  Random.java
 *  Author              :  Steve Coul
 *  Originated          :  uchai
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.3  $$Author:   CoulS  $$Date:   Nov 28 2002 16:45:18  $
 *
 ******************************************************************************/

package java.util;

/**
 * This class provides a pseduo random number generator.
 */
public class Random {
	/**
	 * Create a new random number generator object, seeding the sequence with a
	 * default value ( the current system time in milliseconds.
	 */
	public Random() {
		this(System.currentTimeMillis());
	}

	/**
	 * Create a new random number generator object, seeding with the long value
	 * provided.
	 * 
	 * @param seed
	 *            The seed value to use.
	 */
	public Random(long seed) {
		setSeed(seed);
	}

	/**
	 * Change the seed value to be used for this class.
	 * 
	 * @param seed
	 *            The seed value to use.
	 */
	public synchronized void setSeed(long seed) {
		this.seed = (seed ^ a) & (m - 1);
	}

	/**
	 * Get the next 'n' bit integer number.
	 * 
	 * @param bits
	 *            number of bits to use.
	 * @return value.
	 */
	protected synchronized int next(int bits) {
		seed = (a * seed + c) & (m - 1);
		return (int) (seed >> (48 - bits));
	}

	/**
	 * Get the next 32 bit 'int' number.
	 * 
	 * @return value.
	 */
	public int nextInt() {
		// return the next random integer
		return next(32);
	}

	/**
	 * Get the next 64 bit 'long' number.
	 * 
	 * @return value.
	 */
	public long nextLong() {
		// get 2 random integers and stick them together
		return ((long) (next(32)) << 32) + next(32);
	}

	// standard magic numbers for the Linear Congruential Method
	private static final long m = 1L << 48; // the modulus;
	// 0 < m.
	private static final long a = 0x5deece66dL; // the multiplier;
	// 0 <= a < m.
	private static final long c = 0xbL; // the increment;
	// 0 <= c < m.
	private long seed; // the starting value;
	// 0 <= seed <= m.

}
