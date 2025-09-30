package com.cisco;

import java.util.Calendar;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class testRegEx {

	public static void main(String[] args) {
		// TODO Auto-generated method stub
		String line = "PT1H50M0S";
		String pattern = "\\d+";

		// Create a Pattern object
		Pattern r = Pattern.compile(pattern);

		// Now create matcher object.
		Matcher m = r.matcher(line);
		while(m.find()) {

			int s=m.start();
			int e=m.end();
			System.out.println("start(): "+s);
			System.out.println("end(): "+e);

			System.out.println("data " + line.substring(s,e));

		}

		String s="[16 VLS] Norman checks in a special guest at the motel. Dylan grapples with devastating news. Sam and Madeleine face a crossroads in their marriage. (S52 Ep6)";
		String p="S\\d+ Ep\\d+";
		Pattern r1 = Pattern.compile(p);
		Matcher m1 = r1.matcher(s);
		if(m1.find()){
			System.out.println(s.substring(m1.start(),m1.end()));
			String s1=s.substring(m1.start(),m1.end());
			String p1="S\\d+";
			r1 = Pattern.compile(p1);
		    m1 = r1.matcher(s1);
			if(m1.find()){
				int sN= Integer.parseInt(s1.substring(m1.start()+1,m1.end()));
				int ePN=Integer.parseInt(s1.substring(m1.end()+3));
				System.out.println(sN + " " + ePN);
			}
			
		}
	}




}
