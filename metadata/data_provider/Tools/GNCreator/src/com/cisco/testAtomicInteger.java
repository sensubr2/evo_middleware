package com.cisco;

import java.util.concurrent.atomic.AtomicInteger;

public class testAtomicInteger {

	public static void main(String[] args) {
		// TODO Auto-generated method stub
		AtomicInteger ai= new AtomicInteger(1);
		for (int i=0;i<5;i++){
			System.out.println(ai.getAndIncrement());
		}
	}

}
