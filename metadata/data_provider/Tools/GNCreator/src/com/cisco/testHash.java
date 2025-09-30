package com.cisco;

import java.io.UnsupportedEncodingException;
import java.math.BigInteger;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

public class testHash {

	public static void main(String[] args) {
		// TODO Auto-generated method stub
		BigInteger  a;
		String input = "your string";
		MessageDigest digest = null;
		try {
			digest = MessageDigest.getInstance("MD5");
		} catch (NoSuchAlgorithmException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		try {
			digest.update(input.getBytes("UTF-8"));
		} catch (UnsupportedEncodingException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		byte[] hash = digest.digest();
		BigInteger b= new BigInteger(hash);
		long l = b.longValue();
		int i=b.intValue();
		System.out.println("len " + hash.length + " hash " + b.toString(16) + " long value " + Long.toHexString(l) + " int value " + Integer.toHexString(i));
	}

}
