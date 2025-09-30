package com.cisco;

import java.util.HashMap;

public class testHashMap {

	public static void main(String[] args) {
		
		HashMap<Integer, String> hmap = new HashMap<Integer, String>();
		hmap.put(10, "Ten");
		hmap.put(20, "Twenty");
		hmap.put(100, "Hundred");
		String result= getTitle(40,hmap.get(5),hmap.get(101),hmap.get(100));
		
		System.out.println("result " + result);
		

	}

	private static String getTitle(int maxLen, String... titles) {
		int i=0;
		for (i=0;i<titles.length;i++){
			if(titles[i] != null){
				if (titles[i].length()<=maxLen){
					return titles[i];
				}else {
					return titles[i].substring(0, maxLen);
				}
			}
		}
		return null;
	}

}
