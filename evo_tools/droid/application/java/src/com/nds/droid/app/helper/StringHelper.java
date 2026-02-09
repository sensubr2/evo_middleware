/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Test Framework - String Utilities
 *  File Name           :  StringHelper.java
 *  Description         :  Helper class for string manipulation and hex conversion
 *                         Java 1.3 compatible utility methods
 *  Author              :  L3 Test Framework
 */

package com.nds.droid.app.helper;

/**
 * StringHelper - Utility class for string manipulation and hex conversion
 * 
 * Provides Java 1.3 compatible helper methods for:
 * - String splitting (no String.split() in Java 1.3)
 * - Long to hex string conversion (no Long.toHexString() in Java 1.3)
 * - Int to hex string conversion (no Integer.toHexString() in Java 1.3)
 * - Hex string parsing with "0x" prefix support
 * 
 * All methods are static and thread-safe.
 */
public class StringHelper {

    /**
     * Split string by delimiter (Java 1.3 compatible - no String.split())
     * 
     * @param str The string to split
     * @param delimiter The delimiter character
     * @return Array of strings split by delimiter
     */
    public static String[] splitString(String str, char delimiter) {
        // Count occurrences of delimiter
        int count = 1;
        for (int i = 0; i < str.length(); i++) {
            if (str.charAt(i) == delimiter) {
                count++;
            }
        }
        
        // Create result array
        String[] result = new String[count];
        int start = 0;
        int index = 0;
        
        for (int i = 0; i < str.length(); i++) {
            if (str.charAt(i) == delimiter) {
                result[index++] = str.substring(start, i);
                start = i + 1;
            }
        }
        result[index] = str.substring(start);
        
        return result;
    }
    
    /**
     * Convert long to hexadecimal string (Java 1.3 compatible)
     * 
     * @param value The long value to convert
     * @return Hexadecimal string representation (lowercase)
     */
    public static String longToHexString(long value) {
        if (value == 0) {
            return "0";
        }
        
        StringBuffer result = new StringBuffer();
        
        // Treat the long value as an unsigned 64-bit quantity, similar to Long.toHexString().
        // We avoid negation so that Long.MIN_VALUE is handled correctly.
        while (value != 0) {
            int digit = (int) (value & 0xF);
            if (digit < 10) {
                result.insert(0, (char) ('0' + digit));
            } else {
                result.insert(0, (char) ('a' + digit - 10));
            }
            value >>>= 4;
        }
        
        return result.toString();
    }
    
    /**
     * Convert int to hexadecimal string (Java 1.3 compatible)
     * 
     * @param value The int value to convert
     * @return Hexadecimal string representation (lowercase)
     */
    public static String intToHexString(int value) {
        if (value == 0) {
            return "0";
        }
        
        StringBuffer result = new StringBuffer();
        
        // Treat the int value as an unsigned 32-bit quantity, similar to Integer.toHexString().
        // We avoid negation so that Integer.MIN_VALUE is handled correctly.
        while (value != 0) {
            int digit = value & 0xF;
            if (digit < 10) {
                result.insert(0, (char) ('0' + digit));
            } else {
                result.insert(0, (char) ('a' + digit - 10));
            }
            value >>>= 4;
        }
        
        return result.toString();
    }
    
    /**
     * Parse hexadecimal long value (Java 1.3 compatible)
     * Handles "0x" or "0X" prefix
     * 
     * @param hexStr Hexadecimal string (with or without "0x" prefix)
     * @return Long value
     * @throws NumberFormatException if string is not valid hexadecimal
     */
    public static long parseHexLong(String hexStr) throws NumberFormatException {
        if (hexStr.startsWith("0x") || hexStr.startsWith("0X")) {
            hexStr = hexStr.substring(2);
        }
        return Long.parseLong(hexStr, 16);
    }
    
    /**
     * Parse hexadecimal int value (Java 1.3 compatible)
     * Handles "0x" or "0X" prefix
     * 
     * @param hexStr Hexadecimal string (with or without "0x" prefix)
     * @return Int value
     * @throws NumberFormatException if string is not valid hexadecimal
     */
    public static int parseHexInt(String hexStr) throws NumberFormatException {
        if (hexStr.startsWith("0x") || hexStr.startsWith("0X")) {
            hexStr = hexStr.substring(2);
        }
        return Integer.parseInt(hexStr, 16);
    }
}
