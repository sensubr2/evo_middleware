// xdebug_osd.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "windows.h"
#include "conio.h"
extern "C" {
#include "xtvser_common.h"
#include "menu_keycodes.h"
#include "xrpc.h"
#include "xremotemsg.h"
#include "xdebug_osd.h"
}

static const char * XDEBUG_OSD_VersionString = XTVSER_VERSION_STRING("XDEBUG_OSD", "1.0.0");
void get_available_serial(XULONG * bitmask);
XSTATUS get_otv_keypress(XUSHORT * key);
void display_menu(char * osd);

int _tmain(int argc, _TCHAR* argv[])
{
	XULONG available_serial = 0u;
	int requested_serial = 0;
	XSTATUS stat;
	char osd[1024];
	XUSHORT key;

	get_available_serial(&available_serial);

	system("cls");

	printf("Welcome to the RPC XDebug OSD Menu\n%s\n",XDEBUG_OSD_VersionString);
	printf("======================\n");
	printf("Available Serial Ports\n");
	for (XUCHAR cur_serial = 0u; cur_serial < 32u; cur_serial++) {
		if (available_serial & (0x1u << cur_serial)) {
			printf("COM%d\n",cur_serial+1);
		}
	}
	printf("Please choose a port: ");
	scanf("%d",&requested_serial);
	if ( (requested_serial < 1)  || (requested_serial > 32)) {
		printf("Error: serial port should be between 1 and 32!\n");
		exit(1);
	}

	printf("Attempting to connect to COM%d...",requested_serial);

	stat = (XSTATUS) XRemoteMsg_Init(requested_serial);
	if (stat != XSTATUS_OK)
	{
		printf("Error Initializing Serial Port!\n");
		exit(1);
	}
	stat = (XSTATUS) XRPC_Init();
	if (stat != XSTATUS_OK)
	{
		printf("Error Initializing XRPC!\n");
		exit(1);
	}
	stat = (XSTATUS) XRPC_MODULES_Init();
	if (stat != XSTATUS_OK)
	{
		printf("Error Initializing XRPC Modules\n");
		exit(1);
	}

	/* Start by showing the help screen */
	stat = (XSTATUS_ERROR+1);
	sprintf(osd,"No OSD Loaded Yet...\n");
	while(XTRUE)
	{
		if (stat == XSTATUS_OK) {
			memset(osd,0,sizeof(osd));
			XDEBUG_Set_Levels_Osd(key, osd);
			display_menu(osd);
		} else {
			printf("\nInvalid key pressed!");
		}
		printf("\nNumber keys = numbers. Arrows = arrows. ChUp/ChDown = PgUp/PgDown.\nSelect = Space. RW,Pause,FF = Z,X,C. Colors = B,G,Y,R."); 

		stat = get_otv_keypress(&key);
	}
	return 0;
}

void get_available_serial(XULONG * bitmask)
{
	*bitmask = 0;
	HANDLE hCom;
	char comStr[11];

	for(int i=1;i<32;i++)
	{
		sprintf(comStr, "\\\\.\\COM%d", i);
		hCom = CreateFile(comStr,GENERIC_READ | GENERIC_WRITE, 0,NULL,OPEN_EXISTING,0,NULL);
		if (hCom != INVALID_HANDLE_VALUE)
		{
			*bitmask |= (0x1u << (XUCHAR) (i-1));
			CloseHandle(hCom);
		}
	}
	return;
}

XSTATUS get_otv_keypress(XUSHORT * key)
{
	int raw_key;
	raw_key = getch();
	if((raw_key == 0x0) || (raw_key == 0xE0)) {
		/* Extended keys in windows return either 0 or 0xE0 (224) */
		raw_key = 0x80000000 | getch();
	}

	switch (raw_key) {
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			*key = (raw_key - '0') + KEY_ZERO;
			break;
		case 0x80000000 | 72: /* up */
			*key = KEY_STEP_UP;
			break;
		case 0x80000000 | 80: /* down */
			*key = KEY_STEP_DOWN;
			break;
		case 0x80000000 | 75: /* left */
			*key = KEY_STEP_LEFT;
			break;
		case 0x80000000 | 77: /* right */
			*key = KEY_STEP_RIGHT;
			break;
		case 0x80000000 | 73: /* PgUp */
			*key = KEY_CHANNEL_UP;
			break;
		case 0x80000000 | 81: /* PgDown */
			*key = KEY_CHANNEL_DOWN;
			break;
		case 'i':
		case 'I':
			*key = KEY_INFO;
			break;
		case ' ':
			*key = KEY_SELECT;
			break;
		case 'h':
		case 'H':
			/* Internal help */
			return XSTATUS_ERROR+1;
			break;
		case 'z':
		case 'Z':
			*key = KEY_REWIND;
			break;
		case 'x':
		case 'X':
			*key = KEY_PAUSE;
			break;
		case 'c':
		case 'C':
			*key = KEY_FAST_FORWARD;
			break;
		case 'b':
		case 'B':
			*key = KEY_BLUE;
			break;
		case 'g':
		case 'G':
			*key = KEY_GREEN;
			break;
		case 'y':
		case 'Y':
			*key = KEY_YELLOW;
			break;
		case 'r':
		case 'R':
			*key = KEY_RED;
			break;
		case 'Q':
			exit(0);
		default:
			return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}

void display_menu(char * osd)
{
	system("cls");
	printf("\n/==================== XDEBUG Menu =================\\\n");
	printf("%s\n",osd);
	printf("\\==================================================/\n");
	printf("\n\n?");
}