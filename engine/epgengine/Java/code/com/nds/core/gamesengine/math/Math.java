//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine.math;

import java.awt.Point;
import com.nds.core.gamesengine.GamesEngineException;
/**
 * Math class used for complex mathematical operations
 * @author joelj
 *
 */
public class Math {
	/**
	 * Determine the sine value for a given angle.
	 * @param degree Angle expressed in degrees
	 * @return sine value for the angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int sine(int degree) throws GamesEngineException;
	
	/**
	 * Determine the cosine value for a given angle.
	 * @param degree Angle expressed in degrees
	 * @return cosine value for the angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int cosine(int degree) throws GamesEngineException;
	
	/**
	 * Determine the tangent value for a given angle.
	 * @param degree Angle expressed in degrees
	 * @return tangent value for the angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int tangent(int degree) throws GamesEngineException;
	
	/**
	 * Determine  the inverse sine angle for a given value.
	 * @param sineValue sine value
	 * @return corresponding angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int iSine(int sineValue) throws GamesEngineException;
	
	/**
	 * Determine the inverse cosine angle for a given value.
	 * @param cosValue cosine value
	 * @return corresponding angle
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int iCosine(int cosValue) throws GamesEngineException;
	
	/**
	 * Determine  the inverse tangent angle for a given value.
	 * @param tanValue tangent value
	 * @return corresponding angle
	 * @throws GamesEngineException if native call fails.
	 */
    public native static int iTangent(int tanValue) throws GamesEngineException;
    
    /**
     * Used for conversion from degrees to radians.The input to be given in fixed point form and the resulting
     * output is also in fixed point form.
     * @param degree value of angle in degrees(fixed point form)
     * @return value of angle in radians(fixed point form)
     * @throws GamesEngineException if native call fails.
     */
    public native static int degToRad(int degree) throws GamesEngineException;
    
    /**
     * Used for conversion from radians to degrees.The input to be given in fixed point form and the resulting
     * output is also in fixed point form. Using integers may result in less than accurate results.
     * @param radian value of angle in radians(fixed point form)
     * @return value of angle in degrees(fixed point form)
     * @throws GamesEngineException if native call fails.
     */
	public native static int radTodeg(int radian) throws GamesEngineException;
    
	/**
	 * Used for conversion of integer to fixed math number. Using integers may result in less than accurate results.
	 *A value of a fixed-point data type is essentially an integer that is scaled by a specific factor.The scaling factor used here is 1/256.
	 * @param num integer value
	 * @return a fixed math value
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int intToFix(int num) throws GamesEngineException;
	
	/**
	 * Used for conversion of fixed math number to an integer
	 * A value of a fixed-point data type is essentially an integer that is scaled by a specific factor.The scaling factor used here is 1/256.
	 * @param num fixed math number
	 * @return integer value
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int fixToInt(int num) throws GamesEngineException;
    
	/**
	 * Multiplication of two fixed math numbers
	 * @param i First fixed math number
	 * @param j Second fixed math number
	 * @return product of the two fixed math numbers, as a fixed math number
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int fixMul(int i,int j) throws GamesEngineException;
	
	/**
	 * Division of one fixed math number by the other. 
	 * Using two extremely large number the product of which can exceed 2^32 could result in wrong results.
	 * @param i First fixed math number (dividend)
	 * @param j Second fixed math number (divisor)
	 * @return Division of the first number by the second as a fixed math number(quotient)
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int fixDiv(int i ,int j) throws GamesEngineException;
    
	/**
	 * Fixed exponentials
	 * @param number Fixed math value to be exponentiated
	 * @param power Degree of exponentiation
	 * @return result as a fixed math number
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int fixPow(int number,int power) throws GamesEngineException;
	
	/**
	 * Fixed Square root determination
	 * @param number Number value
	 * @return Result as a fixed math number
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int fixSquareRoot(int number) throws GamesEngineException;
    
	/**
	 * Integer exponentiation
	 * @param number Integer value to be exponentiated
	 * @param power Degree of exponentiation
	 * @return result as an integer
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int pow(int number,int power) throws GamesEngineException;
	
	/**
	 * Logarithm values
	 * @param number Number of which log is to be determined
	 * @param base Base for log determination
	 * @return Log value
	 */
//	public native static int logFix(int number,int base);
	
	/**
	 * Anti logarithm values
	 * @param logValue Log of which the anti-log is to be determined
	 * @param base Base for the anti log determination
	 * @return Antilog value
	 */
//	public native static int aLogFix(int logValue,int base);
    
	/**
	 * Calculate angle between two points
	 * @param p1 Point 1, origin of the line
	 * @param p2 Point 2, end of the line
	 * @return angle in radians
	 * @throws GamesEngineException if native call fails.
	 */
	public native static int getAngle(Point p1,Point p2) throws GamesEngineException;
}

//[FEATURE_GAMESENGINE_END]//

