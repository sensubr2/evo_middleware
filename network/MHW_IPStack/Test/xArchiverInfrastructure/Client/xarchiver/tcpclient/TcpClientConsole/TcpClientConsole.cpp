// TcpClientConsole.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

#include <stdio.h>
#include <string.h>
#include <iostream>
#include <conio.h>
using namespace xArchiver;
using std::cout;

int main(int argc, char* argv[])
{
	TcpFileTransfer *fileTransfer = new TcpFileTransfer();
	
	//Server on STB

	//int res1 = fileTransfer->sendFile("test2.zip","test5.zip","10.63.15.205",1500 );
	//cout << "send file result is : " << res1 << "\n";

	int res2 = fileTransfer->recieveFile("test5.zip","test6.zip","10.63.15.205",1500 );
	cout << "receive file result is : " << res2 << "\n";

	/*
	//Server on PC	

	int res1 = fileTransfer->sendFile("test2.zip","test3.zip","10.63.14.35",1500 );
	cout << "send file result is : " << res1 << "\n";

	int res2 = fileTransfer->recieveFile("test3.zip","test4.zip","10.63.14.35",1500 );
	cout << "receive file result is : " << res2 << "\n";
*/
	
	//Server on another PC	(computer name : ilts)
/*
	int res1 = fileTransfer->sendFile("test2.zip","test3.zip","10.63.7.17",2000 );
	cout << "send file result is : " << res1 << "\n";

	int res2 = fileTransfer->recieveFile("test3.zip","test4.zip","10.63.7.17",2000 );
	cout << "receive file result is : " << res2 << "\n";
*/

	/*fileTransfer->recieveFile("test2.zip","test3.zip","10.63.14.35",1500);
	fileTransfer->sendFile("test3.zip","test4.zip","10.63.14.35",1500);*/
	cout << "\n\------------------------------------------------\n";
	getch();

	/*
	fileTransfer->sendFile("test2.zip","test2.zip","10.63.14.35",1500);
	fileTransfer->recieveFile("test2.zip","localtest2.zip","10.63.14.35",1500);
	cout << "\n\------------------------------------------------\n";
	getch();

	fileTransfer->sendFile("test2.zip","test2.zip","10.63.14.35",1500);
	fileTransfer->recieveFile("test2.zip","localtest2.zip","10.63.14.35",1500);
	cout << "\n\------------------------------------------------\n";
	getch();

	fileTransfer->sendFile("test2.zip","test2.zip","10.63.14.35",1500);
	fileTransfer->recieveFile("test2.zip","localtest2.zip","10.63.14.35",1500);
	cout << "\n\------------------------------------------------\n";
	getch();

	fileTransfer->sendFile("test2.zip","test2.zip","10.63.14.35",1500);
	fileTransfer->recieveFile("test2.zip","localtest2.zip","10.63.14.35",1500);
	cout << "\n\------------------------------------------------\n";
*/
	delete fileTransfer;

	cout << "\n\npress any key to exit\n";
	getch();
	return 0;
}

