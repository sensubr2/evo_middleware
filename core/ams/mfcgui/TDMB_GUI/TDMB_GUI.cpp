// TDMB_GUI.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <conio.h>

#include "ams.h"
#include "amsEvents.h"
#include "CA_API.h"

const char mainMenu[] = "\n1. Program Open\n2. Program Close\n3. Immediate Forward\n0. Exit\n>>";
void sendEvent(int flag);
const char immFwEv[] = {IMMEDIATE_CALLBACK};

int _tmain(int argc, _TCHAR* argv[])
{
	int ret = 0;
	CA_Init(NULL,0);	
	while (ret != '0')
	{
		printf(mainMenu);
		ret = _getch();
		switch(ret)
		{
			case '0':
				AMS_Close();
				break;
			case '1':
				sendEvent(1);
				break;
			case '2':
				sendEvent(2);
				break;
			case '3':
				AMS_Event((void*)&immFwEv);
				break;
			default:
				printf("\nInvalid Key!!!\n");
				break;
		}
	}
	return 0;
}

void sendEvent(int flag)
{
	AMSDesc_TDMBProgramOpen ev;
	char mySid[5] = "6789";
	if (1 == flag) {
		ev.descriptor_tag = AMSDescTag_TDMBProg_open;
	}
	else {
		ev.descriptor_tag = AMSDescTag_TDMBProg_off;
	}
	
	strcpy((char*)ev.Sid,mySid);
	ev.SCIdS = 6;
	AMS_Event((void*)&ev);
}

