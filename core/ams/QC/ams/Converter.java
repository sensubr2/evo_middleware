package ams;

import java.text.DecimalFormat;
import java.text.FieldPosition;
import java.text.NumberFormat;


/**
 * @author agolbert
 * A convenience class for convertions 
 */
/**
 * @author agolbert
 *
 */
/**
 * @author agolbert
 *
 */
public class Converter {
	
	/**
	 * take an int and return a 4 digit string representation. This method acts the same as fromNumtoString(num, 4)	
	 * @param num
	 * @return the 4 digit string representation
	 */
	public static String fromNumtoString(int num){
		return fromNumtoString(num,4);
	}
	
	
	/**
	 * Take an int and return a string representation. 
	 * @param num the given number
	 * @param numOfDigits how many digits to represent num as
	 * @return string representation.
	 */
	public static String fromNumtoString(int num, int numOfDigits){
		DecimalFormat f=new DecimalFormat();
		f.setMinimumIntegerDigits(numOfDigits);
		f.setGroupingSize(0);
		StringBuffer ret=new StringBuffer();
		f.format(num,ret,new FieldPosition(NumberFormat.INTEGER_FIELD));	
		f.setMinimumIntegerDigits(numOfDigits);
		return ret.toString();
	}

	
	/**
	 * Return a 4 digit String representation of the added value of 2 given strings
	 * @param time the first given number
	 * @param time2 teh second given number
	 * @return the addid value
	 */
	public static String addStrings(String time, String time2) {
		return fromNumtoString(Integer.parseInt(time)+Integer.parseInt(time2));
	}

	
	/**
	 * From number String to n digit String in Hex
	 * @param time the given String 
	 * @param n the length of the string to return
	 * @return Hex representation of time
	 */
	public static String fromDecToHex(String time, int n) {
		Integer temp=Integer.valueOf(time);
		return fromDecToHex(temp,n);
	}

	/**
	 * From decimal Integer to n digit String in Hex
	 * @param num the given number 
	 * @param n the length of the string to return
	 * @return Hex representation of num
	 */
	public static String fromDecToHex(Integer num, int n) {
		int temp=Integer.valueOf(num);
		StringBuffer hexString=new StringBuffer(Integer.toString(temp,16));
		for (int i=hexString.length(); i< n;i++){
			hexString.insert(0,"0");
		}
		return hexString.toString().toUpperCase();
	}

	
	/**
	 * return a string representation of the difference between the two fiven String-numbers
	 * @param consolTime the given numbers in Hex 
	 * @param time the given numbers in Dec
	 * @return the String representation of the defference in decimal format
	 */
	public static String subtract(String consolTime, String time) {
		return Integer.toString(Integer.parseInt(consolTime,10) - Integer.parseInt(time,16));
	}

	/**
	 * from hex representation to decimal 
	 * @param str the given hex string
	 * @return the decimal representation
	 */
	public static String fromHextoDec(String str) {
		return (Integer.toString(fromHextoInt(str)));
	}

	
	/**
	 * from hex representation to decimal int
	 * @param str the given hex representation 
	 * @return the decimal int value in 
	 */
	public static int fromHextoInt(String str) {
		return Integer.parseInt(str,16);
	}


		/**
		 * return a hex string representation of the difference between the two fiven String-numbers
		 * @param consolTime the given numbers in Hex 
		 * @param time the given numbers in Dec
		 * @return the String representation of the defference in decimal format
		 */
	public static String subtractHex(String time, String timeoffset) {
			return Integer.toHexString(Integer.parseInt(time,16) - Integer.parseInt(timeoffset,16)).toUpperCase();
		}

}