package com.nds.droid.app.helper.toolValidation;

public class HashKeyGenerator {

	public long getHashKey(String s, int i){
		long value = -1;
		
		if((s != null) && (i > 0)){
			value = i + s.hashCode();
		} else {
			System.out.println("Invalid inputs");
		}
		
		return value;
	}
}
