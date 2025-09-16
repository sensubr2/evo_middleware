/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements the public function XDEBUG_Set_Levels_Osd,
  which creates a (maximum) 4 line OSD (based on a keystroke) that looks like,
  and acts like, a menu, to allow users to control XDEBUG.

  ===========================================================================

  \*****************************************************************************/

#define _XDEBUG_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xdebug_osd.h"
#if !defined(XDEBUG_STANDALONE)
#include "xtvser_common.h"
#endif											 /* !XDEBUG_STANDALONE */

#include "menu_keycodes.h"
#include "xporting.h"
#include "general.h"
#include "xsnprintf.h"
#if !defined(XDEBUG_STANDALONE)
#include "xtv1_037.h"
#endif											 /* !XDEBUG_STANDALONE */
#ifdef PDM_CONFIG_DEBUG_ON
#include "pdmapi.h"
#endif

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)
/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("skyplus_epg.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif

#define LEGACY_LINES_IN_MENU	3u								 /* Number of lines in OSD box */
#define SET_MENU(menu) do {Last_Menu = Cur_Menu; Cur_Menu = (XUCHAR) menu;} while(0)
/* Directions in the Menu */
#define GO_NONE 0u
#define GO_DOWN 1u
#define GO_UP   2u
#define GO_PG_DOWN 3u
#define GO_PG_UP 4u
#define NONE_TYPE			0u
#define MENU_TYPE			1u												 /* Contains a submenu */
#define CMD_TYPE			2u												 /* Does something (Do_Select->Do_Command functions) */
#define MASK_TYPE			3u												 /* Toggles a bit (only) (Do_Select function only) */
#define ENTRY_TYPE    4u												 /* brings up an numeric entry prompt */
#ifdef XDEBUG_CONFIG_NETWORKING
/* IP Entry menus */
#define IP_MENU 1u
#define NETMASK_MENU 2u
#define GATEWAY_MENU 3u
#define TARGET_MENU 4u
#define UDP_PORT_MENU 5u
#define TCP_PORT_MENU 6u
#define STATUS_MENU 7u
#endif											 /* XDEBUG_CONFIG_NETWORKING */
/* Help Screens */
#define HELP_INTRO 1u
#define HELP_BASIC 2u
#define HELP_BASIC_2 3u
#define HELP_ENTRY 4u
#define HELP_ENTRY_2 5u
#define HELP_LEVELS 6u
#define HELP_LEVELS_2 7u
#define HELP_LEVELS_3 8u
#define HELP_LAST 9u
/*****************************************************************************\
  \Constants
  \*****************************************************************************/
#if !defined(XTVSER_CONFIG_PROJECT_DIRECTV)
static const char *on = " ON ";
static const char *off = " OFF ";
static const char *non = " NON ";
static const char *na = " N/A ";
static const char *fld = " FLD";
static const char *lab = " LAB";
static const char *varied = " <mixed> ";
#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */

/*****************************************************************************\
  \Variables
  \*****************************************************************************/
extern const char *STB_SW_Version;
extern XULONG   Unit_Test_Code;
extern XULONG   Unit_Test_Sub_Code;
extern char     Unit_Test_Sub_Code_str[];

/* Main Menu */
typedef enum {
	NO_MENU_E,
	MAIN_MENU_E,
	FIXED_MENU_E,
	GROUP_MENU_E,
	TRACE_MENU_E,
	COMP_UT_MENU_E,
	UT_MENU_E,
	D2DFILES_MENU_E,
	LAST_MENU_E
} _MENUS;

typedef struct {
	XUCHAR          from_menu;	/* parent menu */
	XUCHAR          cur_point;	/* current selection */
	XUCHAR          cur_pos;	/* start of the current screen */
	XUSHORT         menu_size;	/* number of elements */
	GROUP_TYPE     *group_menu;	/* subitems */
} MENU_TABLE;

/* The Main Menu */
static GROUP_TYPE Main_Menu[] = {
	{MENU_TYPE, (XUCHAR) FIXED_MENU_E, "STB Logging Setup"},
	{MENU_TYPE, (XUCHAR) GROUP_MENU_E, "Set Customized (Comp) Levels"},
	{MENU_TYPE, (XUCHAR) TRACE_MENU_E, "Set Global Trace Levels"},
	{MENU_TYPE, (XUCHAR) COMP_UT_MENU_E, "Perform Component Unit Tests"},
	{MENU_TYPE, (XUCHAR) UT_MENU_E, "Perform Unit Tests"},
#ifdef XDEBUG_CONFIG_NETWORKING
	{MENU_TYPE, (XUCHAR) D2DFILES_MENU_E, "Display/DL D2D Files"}
#else
	{MENU_TYPE, (XUCHAR) D2DFILES_MENU_E, "Display D2D Files"}
#endif
};

/* The FIXED Menu */
static GROUP_TYPE Fixed_Menu[] = {
	{CMD_TYPE, 0u, "Default_Traces"},
	{CMD_TYPE, 0u, "No_Traces"},
	{CMD_TYPE, 0u, "PSC_Traces_Only"},
	{CMD_TYPE, 0u, "Post_Mortem"},
	{CMD_TYPE, 0u, "Short_Post_Mortem"},
	{CMD_TYPE, 0u, "Smart_Post_Mortem"},
	{CMD_TYPE, 0u, "Direct_to_UART"},
	{CMD_TYPE, 0u, "Abort_Disabled"},
	{CMD_TYPE, 0u, "Disable_Errors"},
	{CMD_TYPE, 0u, "Show_Lost_Msgs_Gap"},
	{CMD_TYPE, 0u, "Four_Min_RB"},
	{CMD_TYPE, 0u, "Enable_Serial_Prints_(D2D only)"}
};

/* The Group Menu. It's initialized at INIT, using the proper names */
static GROUP_TYPE Components[XDEBUG_MAX_COMPONENT];

/*The Level Menu */
/* Moved to runtime.c */

static GROUP_TYPE Comp_Unit_Tests[XDEBUG_MAX_COMPONENT];

/* Unit Test Menu */
static GROUP_TYPE Unit_Tests[] = {
	{CMD_TYPE, 0u, "XDEBUG_System_Info"},
#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
	{CMD_TYPE, 0u, "Dump Buffer"},
	{CMD_TYPE, 0u, "Dump_Buffer_(Smart)"},
#endif											 /* defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) */
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	{CMD_TYPE, 0u, "Switch D2S"},
	{CMD_TYPE, 0u, "Switch D2D"},
	{CMD_TYPE, 0u, "Switch None"},
#endif											 /* XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT && XDEBUG_CONFIG_SUPPORT_DISK_PRINT */
	{CMD_TYPE, 0u, "Component_Versions"},
	{CMD_TYPE, 0u, "Test_Long_Message"},
	{CMD_TYPE, 0u, "Test ASCII Characters (0-127)"},
	{CMD_TYPE, 0u, "Test All Characters (0-255)"},
	{CMD_TYPE, 0u, "Test_Fatal_Error"},
	{CMD_TYPE, 0u, "Test_Failed_Assert"},
	{CMD_TYPE, 0u, "Clear Asserts"},
	{CMD_TYPE, 0u, "Test_Serial_Out"},
	{CMD_TYPE, 0u, "Test_Stack_Check"},
	{CMD_TYPE, 0u, "Test_Error_Macros"},
	{CMD_TYPE, 0u, "Abnormal_STB_Kill"},
	{CMD_TYPE, 0u, "Test_XCOM_Interface"},
	{CMD_TYPE, 0u, "Display D2D Files"},
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	{CMD_TYPE, 0u, "Start a new D2D File"},
#endif
#if defined(XDEBUG_CONFIG_READ_D2D)
	{CMD_TYPE, 0u, "Read the last D2D File (complete)"},
	{CMD_TYPE, 0u, "Read the last D2D File (First 100 lines)"},
	{CMD_TYPE, 0u, "Read the last D2D File (Last 1MB)"},
#endif											 /* !XDEBUG_CONFIG_READ_D2D */
#ifdef XDEBUG_CONFIG_NETWORKING
	{CMD_TYPE, 0u, "Download D2D Files"},
#endif											 /* XDEBUG_CONFIG_NETWORKING */
	{CMD_TYPE, 0u, "Display Disk listing"},
	{CMD_TYPE, 0u, "Delete All D2D Files"}
#ifdef XDEBUG_CONFIG_NETWORKING
	,
		{CMD_TYPE, 0u, "Configure IP"},
		{CMD_TYPE, 0u, "Initialize IP"},
		{CMD_TYPE, 0u, "Refresh DHCP"},
		{CMD_TYPE, 0u, "Release DHCP"},
		{CMD_TYPE, 0u, "Flush TFTP Socket"},
		{CMD_TYPE, 0u, "Set RS-232"},
		{CMD_TYPE, 0u, "Set UDP"},
		{CMD_TYPE, 0u, "Set TCP"}
#ifdef XDEBUG_CONFIG_NETWORKING_CALLBACK
	,
		{CMD_TYPE, 0u, "Incident Report"}
#endif											 /* XDEBUG_CONFIG_NETWORKING_CALLBACK */
#endif											 /* XDEBUG_CONFIG_NETWORKING */
	,
		{CMD_TYPE, 0u, "Save Config to Disk"},
		{CMD_TYPE, 0u, "Load Config from Disk"},
		{CMD_TYPE, 0u, "Delete Config on Disk"}
#ifdef XDEBUG_CONFIG_SCRAMBLE
	,
		{CMD_TYPE, 0u, "Scramble PM (Full Area) (0.001)"},
		{CMD_TYPE, 0u, "Scramble PM (Buffer) (0.001)"}
#endif											 /* XDEBUG_CONFIG_SCRAMBLE */
};

/* The D2D Files Menu. It's initialized at Menu Load, using the proper info*/
static GROUP_TYPE D2DFiles[FILE_MAX];

/* The Main Menu structure */
MENU_TABLE      Menu_Table[LAST_MENU_E] = {
	{(XUCHAR) NO_MENU_E, 0u, 0u, 0u, NULL},
	{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (Main_Menu) / (XUSHORT) sizeof (GROUP_TYPE), Main_Menu}
	,
		{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (Fixed_Menu) / (XUSHORT) sizeof (GROUP_TYPE), Fixed_Menu}
	,
		{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (Components) / (XUSHORT) sizeof (GROUP_TYPE), Components}
	,
		{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (XDEBUG_levels) / (XUSHORT) sizeof (GROUP_TYPE), XDEBUG_levels}
	,
		{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (Comp_Unit_Tests) / (XUSHORT) sizeof (GROUP_TYPE), Comp_Unit_Tests}
	,
		{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (Unit_Tests) / (XUSHORT) sizeof (GROUP_TYPE), Unit_Tests}
	,
		{(XUCHAR) MAIN_MENU_E, 0u, 0u, (XUSHORT) sizeof (D2DFiles) / (XUSHORT) sizeof (GROUP_TYPE), D2DFiles}
};

/* Menu State */
#if !defined(XTVSER_CONFIG_PROJECT_DIRECTV)
static XUCHAR   Cur_Menu = (XUCHAR) MAIN_MENU_E;
static XUCHAR   Last_Menu = (XUCHAR) NO_MENU_E;
static unsigned int Cur_Cmd = 0u;
static XULONG   Cursor_Level = XDEBUG_LEVEL_FATAL;
/*A Place to store return strings...*/
static char     ret_val[32];
#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */

#ifdef XDEBUG_CONFIG_NETWORKING
/* IP Addresses */
extern char     ip_address[];
extern char     netmask[];
extern char     gateway[];
extern char     target[];
extern char     dbg_udp_port_str[];
extern char     dbg_tcp_port_str[];

static XBOOL    IP_mode;
static XULONG   IP_screen;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifndef XTVSER_CONFIG_PROJECT_DIRECTV

static XBOOL    Entry_Mode;
static XULONG   Entry_Screen;

static XBOOL    Help_Mode;
static XULONG   Help_Screen;

/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/
static void     Print_System_Info(char *osd_menu, XUCHAR num_lines, size_t osd_len);
static void     Print_Menu(char *osd_menu, XUCHAR num_lines, size_t osd_len, XUCHAR menu_id, XUCHAR up_down);
static char    *Group_Status(XUCHAR menu_id, XUCHAR group_id, XBOOL cur_row);
static XUCHAR   Do_Select(const GROUP_TYPE * group_p, XUCHAR cur_pos);
static XUCHAR   Do_Command(XUCHAR menu, XUCHAR pos);

#ifdef XDEBUG_CONFIG_NETWORKING
void            Print_IP_Menu(char *osd, XUCHAR num_lines, size_t osd_len, XULONG cur_key, XULONG screen);
#ifdef XDEBUG_CONFIG_NETWORKING_VXWORKS
void            GetIP(char *ip_address, char *netmask, char *gateway);
#endif											 /* XDEBUG_CONFIG_NETWORKING_VXWORKS */
#endif											 /* XDEBUG_CONFIG_NETWORKING */
void            Print_Entry_Menu(char *osd, XUCHAR num_lines, size_t osd_len, XULONG cur_key, XULONG screen);
void            Print_Help_Menu(char *osd, XUCHAR num_lines, size_t osd_len, XULONG cur_key, XULONG screen);

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_Set_Levels_Osd(XUSHORT cur_key, char *osd)
{
	XUSHORT         xdebug_key;
	XDEBUG_DEFINE_FUNC(XDEBUG_Set_Levels_Osd)
		;

	switch (cur_key) {
		case KEY_BLUE:
			xdebug_key = XDEBUG_KEY_BLUE;
			break;
		case KEY_YELLOW:
			xdebug_key = XDEBUG_KEY_YELLOW;
			break;
		case KEY_RED:
			xdebug_key = XDEBUG_KEY_RED;
			break;
		case KEY_GREEN:
			xdebug_key = XDEBUG_KEY_GREEN;
			break;
		case KEY_ZERO:
			xdebug_key = XDEBUG_KEY_ZERO;
			break;
		case KEY_ONE:
			xdebug_key = XDEBUG_KEY_ONE;
			break;
		case KEY_TWO:
			xdebug_key = XDEBUG_KEY_TWO;
			break;
		case KEY_THREE:
			xdebug_key = XDEBUG_KEY_THREE;
			break;
		case KEY_FOUR:
			xdebug_key = XDEBUG_KEY_FOUR;
			break;
		case KEY_FIVE:
			xdebug_key = XDEBUG_KEY_FIVE;
			break;
		case KEY_SIX:
			xdebug_key = XDEBUG_KEY_SIX;
			break;
		case KEY_SEVEN:
			xdebug_key = XDEBUG_KEY_SEVEN;
			break;
		case KEY_EIGHT:
			xdebug_key = XDEBUG_KEY_EIGHT;
			break;
		case KEY_NINE:
			xdebug_key = XDEBUG_KEY_NINE;
			break;
		case KEY_SELECT:
			xdebug_key = XDEBUG_KEY_SELECT;
			break;
		case KEY_STEP_RIGHT:
			xdebug_key = XDEBUG_KEY_STEP_RIGHT;
			break;
		case KEY_STEP_LEFT:
			xdebug_key = XDEBUG_KEY_STEP_LEFT;
			break;
		case KEY_STEP_DOWN:
			xdebug_key = XDEBUG_KEY_STEP_DOWN;
			break;
		case KEY_STEP_UP:
			xdebug_key = XDEBUG_KEY_STEP_UP;
			break;
		case KEY_INFO:
			xdebug_key = XDEBUG_KEY_INFO;
			break;
		case KEY_REWIND:
			xdebug_key = XDEBUG_KEY_REWIND;
			break;
		case KEY_FAST_FORWARD:
			xdebug_key = XDEBUG_KEY_FAST_FORWARD;
			break;
		case KEY_PAUSE:
			xdebug_key = XDEBUG_KEY_PAUSE;
			break;
		case KEY_CHANNEL_DOWN:
			xdebug_key = XDEBUG_KEY_CHANNEL_DOWN;
			break;
		case KEY_CHANNEL_UP:
			xdebug_key = XDEBUG_KEY_CHANNEL_UP;
			break;
		default:
			XDEBUG_WARNING_1(0u, "Invalid key pressed (%d)", cur_key);
			sprintf(osd, "OSD: Invalid key sent (%d)!", cur_key);
			return XSTATUS_ERROR;
	}
	XDEBUG_HIGH_REPORT_2(0u, "Key (OTV: %u) (XDebug: %u) pressed", cur_key, xdebug_key);
	return XDEBUG_GetOSD(xdebug_key, LEGACY_LINES_IN_MENU + 1u, 0xFFFFuL, osd);
}

void            StoreIPInPM(void);

PUBFUNC XSTATUS XDEBUG_GetOSD(XUSHORT cur_key, XUCHAR num_lines, XULONG osd_len, char *osd /* \XRPC OUT SIZENULL SIZEPARAM(osd_len) */ )
{
	XUCHAR          cur_point = 0u;	/* current selected element */
	XUCHAR          end_pos;	 /* last element on screen */
	XUCHAR          cur_pos;	 /* first element on screen */
	XUCHAR          select_key;	/* The numerical value of the CMD (0-9 only) */
	GROUP_TYPE     *group_p;	 /* The current GROUP_TYPE (aka submenu) */
	XUCHAR          local_ret_val = (XUCHAR) LAST_UNIT_TEST;

	XDEBUG_DEFINE_FUNC(XDEBUG_GetOSD)
		;

	Cur_Cmd = cur_key;

	/* Splash Screen */
	if (Cur_Cmd == XDEBUG_KEY_BLUE) {
		XULONG          cur_comp;
		XUCHAR          cur_file;
#ifdef XDEBUG_CONFIG_UI_FORMAT
		(void) xsnprintf(osd, (size_t) osd_len, "Welcome to XDEBUG v %s", XDEBUG_VERSION);
#else
		(void) xsnprintf(osd, (size_t) osd_len, "Welcome to XDEBUG v %s\nVer: %s", XDEBUG_VERSION, STB_SW_Version);
#endif
		/* We do this at runtime since we need the names from the RUNTIME_GetCompName API */
		memset(Components, 0, sizeof (Components));
		for (cur_comp = 0u; cur_comp < ((XULONG) sizeof (Components) / (XULONG) sizeof (GROUP_TYPE)); cur_comp++) {
			Components[cur_comp].entry_type = MASK_TYPE;
			Components[cur_comp].menu_id = 0u;
			RUNTIME_GetCompName((XUCHAR) cur_comp, &(Components[cur_comp].c_name));
		}

		memset(Comp_Unit_Tests, 0, sizeof (Comp_Unit_Tests));
		for (cur_comp = 0u; cur_comp < ((XULONG) sizeof (Comp_Unit_Tests) / (XULONG) sizeof (GROUP_TYPE)); cur_comp++) {
			Comp_Unit_Tests[cur_comp].entry_type = ENTRY_TYPE;
			Comp_Unit_Tests[cur_comp].menu_id = 0u;
			Comp_Unit_Tests[cur_comp].c_name = GET_COMP_NAME(cur_comp);
		}

#if	!defined(XDEBUG_STANDALONE)

		memset(D2DFiles, 0, sizeof (D2DFiles));
		for (cur_file = 0u; cur_file < ((XULONG) sizeof (D2DFiles) / (XULONG) sizeof (GROUP_TYPE)); cur_file++) {
			D2DFiles[cur_file].entry_type = CMD_TYPE;
			D2DFiles[cur_file].menu_id = 0u;
			RUNTIME_GetFileNameAndSize(cur_file, &(D2DFiles[cur_file].c_name));
		}
#endif 
		/* Error Handling */
		if (Cur_Menu >= (XUCHAR) LAST_MENU_E) {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "Cur_Menu set to invalid value (%d)!", Cur_Menu);
			Cur_Menu = (XUCHAR) MAIN_MENU_E;
		}

		if (Menu_Table[Cur_Menu].cur_point >= (XUCHAR) Menu_Table[Cur_Menu].menu_size) {
			XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "Cur_point set to invalid value (%d) in Cur_Menu %d", Menu_Table[Cur_Menu].cur_point, Cur_Menu);
			Menu_Table[Cur_Menu].cur_point = 0u;
		}

		if (Menu_Table[Cur_Menu].cur_pos >= (XUCHAR) Menu_Table[Cur_Menu].menu_size) {
			XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "Cur_pos set to invalid value (%d) in Cur_Menu %d", Menu_Table[Cur_Menu].cur_pos, Cur_Menu);
			Menu_Table[Cur_Menu].cur_pos = 0u;
		}

		/* Main Menu */
		SET_MENU(NO_MENU_E);
		return XSTATUS_OK;
	}

	/* Handle Special Cases (IP and "Entry") */
	/* TODO: Make IP a type of Entry Menu (5 screens in a row) */
#ifdef XDEBUG_CONFIG_NETWORKING
	if (IP_mode == XTRUE) {
		if ((Cur_Cmd == XDEBUG_KEY_STEP_RIGHT) || (Cur_Cmd == XDEBUG_KEY_FAST_FORWARD)) {
			IP_screen++;
			if (IP_screen >= STATUS_MENU) {
				IP_mode = XFALSE;
				/*
				   Menu_Table[MAIN_MENU_E].cur_point = 0;
				   Menu_Table[MAIN_MENU_E].cur_pos = 0;
				   Cur_Menu = MAIN_MENU_E;
				   */
				SET_MENU(NO_MENU_E);
#ifdef XDEBUG_CONFIG_NETWORKING_VXWORKS
				GetIP(ip_address, netmask, gateway);
#endif
				(void) xsnprintf(osd, (size_t) osd_len, "STB IP: %s (mask: %s)\nGateway: %s\nPC IP: %s:%s\\%s\nThank you", ip_address, netmask, gateway, target, dbg_udp_port_str, dbg_tcp_port_str);
				StoreIPInPM();
			} else {
				Print_IP_Menu(osd, num_lines, (size_t) osd_len, Cur_Cmd, IP_screen);
			}
			return XSTATUS_OK;
		} else if (Cur_Cmd == XDEBUG_KEY_REWIND) {
			IP_screen--;
#if defined(XDEBUG_CONFIG_NETWORKING_VXWORKS) || defined(XDEBUG_CONFIG_NETWORKING_LINUX)
			/* On VXWorks, Target is the first */
			if (IP_screen < TARGET_MENU)
#else												 /* !XDEBUG_CONFIG_NETWORKING_VXWORKS */
				if (IP_screen < IP_MENU)
#endif											 /* !XDEBUG_CONFIG_NETWORKING_VXWORKS */
				{
					IP_mode = XFALSE;
					Cur_Menu = (XUCHAR) UT_MENU_E;
					SET_MENU(NO_MENU_E);
				} else {
					Print_IP_Menu(osd, num_lines, (size_t) osd_len, Cur_Cmd, IP_screen);
					return XSTATUS_OK;
				}
		} else {
			Print_IP_Menu(osd, num_lines, (size_t) osd_len, Cur_Cmd, IP_screen);
			return XSTATUS_OK;
		}
	}
#endif											 /* XDEBUG_CONFIG_NETWORKING */
	if (Entry_Mode == XTRUE) {
		if ((Cur_Cmd == XDEBUG_KEY_STEP_RIGHT) || (Cur_Cmd == XDEBUG_KEY_FAST_FORWARD)) {
			Entry_Mode = XFALSE;
			/*
			   Menu_Table[MAIN_MENU_E].cur_point = 0;
			   Menu_Table[MAIN_MENU_E].cur_pos = 0;
			   */
			/*
			   Cur_Menu = MAIN_MENU_E;
			   */
			SET_MENU(NO_MENU_E);
			Unit_Test_Sub_Code = (XULONG) strtol(Unit_Test_Sub_Code_str, NULL, 10);
			if (Unit_Test_Sub_Code == 0u) {
				(void) xsnprintf(osd, (size_t) osd_len, "Invalid Unit Test Requested (%s)!\n\n\nPress Any Key to return", Unit_Test_Sub_Code_str);
			} else {
				Unit_Test_Code = Entry_Screen | (0x80000000uL);
				memset(Unit_Test_Sub_Code_str, 0, (size_t) 16);
				(void) xsnprintf(osd, (size_t) osd_len, "Running Unit Test\nComponent: %s, Test: %u\n\nPress Any Key to return", XDEBUG_component[Entry_Screen].c_name, (int) Unit_Test_Sub_Code);
				XDEBUG_Check_Unit_Test = XTRUE;
			}
			return XSTATUS_OK;
		} else if (Cur_Cmd == XDEBUG_KEY_REWIND) {
			Entry_Mode = XFALSE;
			SET_MENU(NO_MENU_E);
		} else {
			Print_Entry_Menu(osd, num_lines, (size_t) osd_len, Cur_Cmd, Entry_Screen);
			return XSTATUS_OK;
		}
	}

	if (Help_Mode == XTRUE) {
		if (Cur_Cmd == XDEBUG_KEY_STEP_RIGHT) {
			Help_Screen++;
			if (Help_Screen >= HELP_LAST) {
				Help_Mode = XFALSE;
				Menu_Table[MAIN_MENU_E].cur_point = 0u;
				Menu_Table[MAIN_MENU_E].cur_pos = 0u;
				Cur_Menu = (XUCHAR) MAIN_MENU_E;
				SET_MENU(NO_MENU_E);
				(void) xsnprintf(osd, (size_t) osd_len, "Thanks for Viewing the Help!\nContact Mike Miller for more information.\nReturning to the Main Menu...");
				return XSTATUS_OK;
			}
		}
		Print_Help_Menu(osd, num_lines, (size_t) osd_len, Cur_Cmd, Help_Screen);
		return XSTATUS_OK;
	}

	/* Normal Keystroke */
	switch (Cur_Menu) {
		/* No new menu */
		case NO_MENU_E:
			Cur_Menu = Last_Menu;
			Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
			break;
		default:
			switch (Cur_Cmd) {
				case XDEBUG_KEY_INFO:
					Help_Mode = XTRUE;
					Help_Screen = HELP_INTRO;
					Print_Help_Menu(osd, num_lines, (size_t) osd_len, 0u, Help_Screen);
					break;
				case XDEBUG_KEY_SELECT:
				case XDEBUG_KEY_ZERO:
				case XDEBUG_KEY_ONE:
				case XDEBUG_KEY_TWO:
				case XDEBUG_KEY_THREE:
				case XDEBUG_KEY_FOUR:
				case XDEBUG_KEY_FIVE:
				case XDEBUG_KEY_SIX:
				case XDEBUG_KEY_SEVEN:
				case XDEBUG_KEY_EIGHT:
				case XDEBUG_KEY_NINE:
					/* If we have a submenu... */
					if ((group_p = Menu_Table[Cur_Menu].group_menu) != NULL) {
						cur_point = Menu_Table[Cur_Menu].cur_point;
						if (Cur_Cmd != XDEBUG_KEY_SELECT) {
							select_key = (XUCHAR) Cur_Cmd - (XUCHAR) XDEBUG_KEY_ZERO;
							cur_pos = Menu_Table[Cur_Menu].cur_pos;

							if ((cur_pos + (num_lines - 1u)) < (XUCHAR) Menu_Table[Cur_Menu].menu_size) {
								end_pos = cur_pos + (num_lines - 1u);
							} else {
								end_pos = (XUCHAR) Menu_Table[Cur_Menu].menu_size;
							}
							/*Find the index of the intended key */
							/* Only process changes visible on screen */
							cur_point = (cur_pos / 10u) * 10u;
							if ((cur_pos % 10u) <= (end_pos % 10u)) {
								/* All have the same tens value */
								cur_point += select_key;
							} else {
								if ((cur_pos % 10u) <= select_key) {
									cur_point += select_key;
								} else {
									cur_point += 10u + select_key;
								}
							}
							if ((cur_point < cur_pos) || (cur_point > (end_pos - 1u))) {
								XDEBUG_WARNING_3(0u, "Select=%d is not in visible window range <%d - %d>, so ignoring!", Cur_Cmd - XDEBUG_KEY_ZERO, cur_pos, end_pos - 1u);
								cur_point = Menu_Table[Cur_Menu].cur_point;
							} else {
								local_ret_val = Do_Select(group_p, cur_point);
							}
						} else {																 /* XDEBUG_KEY_SELECT or XDEBUG_KEY_YELLOW */
							local_ret_val = Do_Select(group_p, cur_point);
						}																				 /* XDEBUG_KEY_SELECT */
					}																					 /* group_p != NULL */
					switch (local_ret_val) {
						/* Prepare to display the next menu */
						case LAST_UNIT_TEST:
							Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
							break;
						case XDEBUG_SYSTEM_INFO:
							/* Displayed as an OSD */
							Print_System_Info(osd, num_lines, (size_t) osd_len);
							break;
#ifdef XDEBUG_CONFIG_NETWORKING
						case CONFIGURE_IP:
							IP_mode = XTRUE;
#if defined(XDEBUG_CONFIG_NETWORKING_VXWORKS) || defined(XDEBUG_CONFIG_NETWORKING_LINUX)
							IP_screen = TARGET_MENU;
#else
							IP_screen = IP_MENU;
#endif
							Print_IP_Menu(osd, num_lines, (size_t) osd_len, 0u, IP_screen);
							break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */
						case COMP_UNIT_TEST:
							Entry_Mode = XTRUE;
							Entry_Screen = cur_point;
							Print_Entry_Menu(osd, num_lines, (size_t) osd_len, 0u, Entry_Screen);
							break;
						default:
							XDEBUG_WARNING_1(0u, "Invalid ret_val from Do_Select(%d)!", local_ret_val);
							Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
					}
					break;

				case XDEBUG_KEY_STEP_DOWN:
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_DOWN);
					break;

				case XDEBUG_KEY_STEP_UP:
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_UP);
					break;

				case XDEBUG_KEY_CHANNEL_DOWN:
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_PG_DOWN);
					break;

				case XDEBUG_KEY_CHANNEL_UP:
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_PG_UP);
					break;

				case XDEBUG_KEY_STEP_RIGHT:
					if ((group_p = Menu_Table[Cur_Menu].group_menu) != NULL) {
						cur_point = Menu_Table[Cur_Menu].cur_point;
						if (group_p[cur_point].entry_type == MENU_TYPE) {
							SET_MENU(group_p[cur_point].menu_id);
						}
					}
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
					break;

				case XDEBUG_KEY_STEP_LEFT:
					SET_MENU(Menu_Table[Cur_Menu].from_menu);
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
					break;
				case XDEBUG_KEY_GREEN:
				case XDEBUG_KEY_YELLOW:
				case XDEBUG_KEY_PAUSE:
				case XDEBUG_KEY_REWIND:
				case XDEBUG_KEY_FAST_FORWARD:
					if ((group_p = Menu_Table[Cur_Menu].group_menu) != NULL) {
						cur_point = Menu_Table[Cur_Menu].cur_point;
						local_ret_val = Do_Select(group_p, cur_point);
					}
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
					break;
				case XDEBUG_KEY_RED:
				#if	!defined(XDEBUG_STANDALONE)
					if (Cur_Menu == (XUCHAR) D2DFILES_MENU_E) {
						XUCHAR          cur_file;
						for (cur_file = 0u; cur_file < ((XULONG) sizeof (D2DFiles) / (XULONG) sizeof (GROUP_TYPE)); cur_file++) {
							D2DFiles[cur_file].entry_type = CMD_TYPE;
							D2DFiles[cur_file].menu_id = 0u;
							RUNTIME_GetFileNameAndSize(cur_file, &(D2DFiles[cur_file].c_name));
						}
					}
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
				#endif	
					break;
				default:
					Print_Menu(osd, num_lines, (size_t) osd_len, Cur_Menu, GO_NONE);
					break;
			}
			break;
	}

	return XSTATUS_OK;
}

#ifdef XDEBUG_CONFIG_NETWORKING
void Print_IP_Menu(char *osd, XUCHAR num_lines, size_t osd_len, XULONG cur_key, XULONG screen)
{
	char           *str;
	char            prompt[29];	/* Port message */
	XULONG          select_key;
	XDEBUG_DEFINE_FUNC(Print_IP_Menu)
		;

	if (num_lines < 4u) {
		XDEBUG_ERROR_1(0u, "Num_lines too small! (%u)", num_lines);
		return;
	}

	memset(prompt, 0, sizeof (prompt));
	switch (screen) {
		case IP_MENU:
			str = ip_address;
			strcat(prompt, "an IP address");
			break;
		case NETMASK_MENU:
			str = netmask;
			strcat(prompt, "a netmask");
			break;
		case GATEWAY_MENU:
			str = gateway;
			strcat(prompt, "a gateway");
			break;
		case TARGET_MENU:
			str = target;
			strcat(prompt, "the Target IP");
			break;
		case UDP_PORT_MENU:
			str = dbg_udp_port_str;
			strcat(prompt, "the Target UDP Port");
			break;
		case TCP_PORT_MENU:
			str = dbg_tcp_port_str;
			strcat(prompt, "the Target TCP Port");
			break;
		default:
			strcat(osd, "Error! Unknown Screen!");
			return;
	}

	/* Only allow new keypresses if we have room */
	if (strlen(str) < (size_t) 16) {
		switch (cur_key) {
			case XDEBUG_KEY_ZERO:
			case XDEBUG_KEY_ONE:
			case XDEBUG_KEY_TWO:
			case XDEBUG_KEY_THREE:
			case XDEBUG_KEY_FOUR:
			case XDEBUG_KEY_FIVE:
			case XDEBUG_KEY_SIX:
			case XDEBUG_KEY_SEVEN:
			case XDEBUG_KEY_EIGHT:
			case XDEBUG_KEY_NINE:
				select_key = cur_key - XDEBUG_KEY_ZERO;
				sprintf(str, "%s%d", str, (int) select_key);
				break;
			case XDEBUG_KEY_SELECT:
				sprintf(str, "%s.", str);
				break;
			default:
				break;
		}																						 /* select */
	}

	/* if */
	/* Process LEFT and RED even if we're full */
	if ((cur_key == XDEBUG_KEY_STEP_LEFT) && (strlen(str) > (size_t) 0)) {
		/* Clear the last value */
		str[strlen(str) - (size_t) 1] = '\0';
	}

	if (cur_key == XDEBUG_KEY_RED) {
		str[0] = '\0';
	}

	(void) xsnprintf(osd, osd_len, "Please Enter %s (select='.')\n%s\n\n'<<'-Back '<'-BS, RED-Clear, '>'/'>>'-Next", prompt, str);
	return;
}
#endif											 /* XDEBUG_CONFIG_NETWORKING */

void Print_Help_Menu(char *osd, XUCHAR num_lines, size_t osd_len, XULONG cur_key, XULONG screen)
{
	XDEBUG_DEFINE_FUNC(Print_Help_Menu)
		;

	/* Fixed prototype - unused parameter */
	(void) cur_key;
	(void) num_lines;

	switch (screen) {
		case HELP_INTRO:
			(void) xsnprintf(osd, osd_len, "Welcome to the XDebug Help Screen. These screens will teach you how to use the XDebug menu system. Press the Right Arrow to advance to the next screen.");
			break;
		case HELP_BASIC:
			(void) xsnprintf(osd, osd_len, "The menus allow you to configure XDebug. To descend into a submenu, press the Right Arrow. To return to the previous menu, press the Left Arrow.");
			break;
		case HELP_BASIC_2:
			(void) xsnprintf(osd, osd_len, "Options that can be toggled ON or OFF are changed using the Select key.");
			break;
		case HELP_ENTRY:
			(void) xsnprintf(osd, osd_len, "When prompted to enter a number (e.g., Unit Tests), use the number keys. Use the Left Arrow to backspace, or the Red button to clear the field.");
			break;
		case HELP_ENTRY_2:
			(void) xsnprintf(osd, osd_len, "The Select key can be used to insert a decimal point where applicable. The Right Arrow will proceed to the next screen.");
			break;
		case HELP_LEVELS:
			(void) xsnprintf(osd, osd_len, "When configuring the debug level per component, you can use the Yellow and Green keys to increase or decrease the level of Debug.");
			break;
		case HELP_LEVELS_2:
			(void) xsnprintf(osd, osd_len, "For a higher level of customization, you can also move the cursor with the FF/RW Keys, and use Pause to toggle a level ON or OFF.");
			break;
		case HELP_LEVELS_3:
			(void) xsnprintf(osd, osd_len, "Note that a component can be made inactive (press Select to turn it OFF) without erasing the stored configuration.");
			break;
		default:
			(void) xsnprintf(osd, osd_len, "How'd this happen?! Yikes?! Call for Service!");
			break;
	}
	return;
}

void Print_Entry_Menu(char *osd, XUCHAR num_lines, size_t osd_len, XULONG cur_key, XULONG screen)
{
	char           *str = Unit_Test_Sub_Code_str;
	char            prompt[64];
	XULONG          select_key;
	XDEBUG_DEFINE_FUNC(Print_Entry_Menu)
		;

	if (num_lines < 4u) {
		XDEBUG_ERROR_1(0u, "Num_lines too small! (%u)", num_lines);
		return;
	}

	if (XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + screen] == 0u) {
		(void) xsnprintf(osd, osd_len, "Error\nNo Unit Test Defined for %s\nPress Rewind to continue\n'<<'-Back", GET_COMP_NAME(screen));
	} else {
		(void) xsnprintf(prompt, (size_t) 64, "Please Enter a %s Unit Test", GET_COMP_NAME(screen));
		/* Only allow new keypresses if we have room */
		if (strlen(str) < (size_t) 16) {
			switch (cur_key) {
				case XDEBUG_KEY_ZERO:
				case XDEBUG_KEY_ONE:
				case XDEBUG_KEY_TWO:
				case XDEBUG_KEY_THREE:
				case XDEBUG_KEY_FOUR:
				case XDEBUG_KEY_FIVE:
				case XDEBUG_KEY_SIX:
				case XDEBUG_KEY_SEVEN:
				case XDEBUG_KEY_EIGHT:
				case XDEBUG_KEY_NINE:
					select_key = cur_key - XDEBUG_KEY_ZERO;
					sprintf(str, "%s%lu", str, select_key);
					break;
				default:
					break;
			}																					 /* select */
		}

		/* if */
		/* Process LEFT and RED even if we're full */
		if ((strlen(str) > (size_t)0) && (cur_key == XDEBUG_KEY_STEP_LEFT)) {
			/* Clear the last value */
			str[strlen(str) - (size_t) 1] = '\0';
		}

		if (cur_key == XDEBUG_KEY_RED) {
			str[0] = '\0';
		}
		(void) xsnprintf(osd, osd_len, "%s\n%s\n\n'<<'-Back '<'-BS, RED-Clear, '>'/'>>'-Run", prompt, str);
	}
	return;
}

/*===========================================================================*/
/*lint -save -esym(818,epg_sub_g_mask) *//* Can't be const */
PUBFUNC XSTATUS XDEBUG_getEPGDebugLevel(XULONG * epg_mask, XULONG * epg_sub_g_mask)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_getEPGDebugLevel)
		;

	/* Fixed prototype - unused parameter */
	(void) epg_sub_g_mask;

	if (epg_mask != NULL) {
		XBOOL           enabled;
		XUCHAR          comp_id = 0u;
		if (XSTATUS_OK == RUNTIME_GetCompId("EPG", &comp_id)) {
			if (XDEBUG_CK_MASK(comp_id, XDEBUG_API_group_mask_large)) {
				RUNTIME_GetCompLevels(comp_id, epg_mask, &enabled);
			} else {
				*epg_mask = XDEBUG_LEVEL_FATAL;
			}
		} else {
			XDEBUG_WARNING_0(0u, "EPG not registered!");
		}
	}

	return XSTATUS_OK;
}

/*lint -restore */
/*---------------------------------------------------------------------------*/
/** @brief  Creates an OSD containing a summary of XDEBUG
  @param[out] osd_menu The OSD
  @return void
  */
static void Print_System_Info(char *osd_menu, XUCHAR num_lines, size_t osd_len)
	/*---------------------------------------------------------------------------*/
{
	long            bytes_in_buffer;
	XULONG          OB;
	long            usage;
	XDEBUG_DEFINE_FUNC(Print_System_Info)
		;

	if (num_lines < 4u) {
		XDEBUG_ERROR_1(0u, "Num_lines too small! (%u)", num_lines);
		return;
	}

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		bytes_in_buffer = (long) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (long) XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];
		if (bytes_in_buffer < 0) {
			bytes_in_buffer += (long) XDEBUG_SERIAL_BUFFER_SIZE;
		}
		OB = XDEBUG_Memory_Flags[D2S_END_BUFFER_P_POS];
		usage = (bytes_in_buffer * 100) / (long) XDEBUG_SERIAL_BUFFER_SIZE;
	} else {
		bytes_in_buffer = (long) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - (long) XDEBUG_Memory_Flags[USED_BUFFER_POS];
		OB = XDEBUG_Memory_Flags[USED_BUFFER_POS];
		usage = (bytes_in_buffer * 100) / (long) XDEBUG_BUFFER_SIZE;
	}

	(void) xsnprintf(osd_menu, osd_len, "FM=0x%02lx, CM=0x%s, LM=0x%2lx\nIB=0x%08lx, OB=0x%08lx\nXT=%lu, CT=%lu\nBUF_USAGE=%ld%%, XS=%lu, UF=%u", XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS], LARGE_BITMASK2STR(&XDEBUG_API_group_mask_large), XDEBUG_API_level_flags_mask, XDEBUG_Memory_Flags[CUR_BUFFER_P_POS], OB, XDEBUG_last_run_time, XDEBUG_get_time_in_ms(), usage, XDEBUG_Memory_Flags[XDEBUG_STATE_POS], XDEBUG_uart_ready);
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief  Actually create the menu
  @param[out] osd_menu The OSD
  @param[in] menu_id Current Menu
  @param[in] up_down Which direction
  @return void
  */
static void Print_Menu(char *osd_menu, XUCHAR num_lines, size_t osd_len, XUCHAR menu_id, XUCHAR up_down)
	/*---------------------------------------------------------------------------*/
{
	XULONG          i;				 /* current row being drawn */
	size_t          len = (size_t) 0;
	XUCHAR          cur_pos;
	XUCHAR          end_pos;
	XUCHAR          cur_point;
	XDEBUG_DEFINE_FUNC(Print_Menu)
		;

	if (num_lines < 4u) {
		XDEBUG_ERROR_1(0u, "Num_lines too small! (%u)", num_lines);
		return;
	}

	cur_point = Menu_Table[menu_id].cur_point;
	cur_pos = Menu_Table[menu_id].cur_pos;

	if (up_down == GO_DOWN) {
		if ((cur_point + 1u) < (XUCHAR) Menu_Table[menu_id].menu_size) {
			cur_point++;
			if (cur_point >= (cur_pos + (num_lines - 1u))) {
				/* If we are in the next screen */
				cur_pos += (num_lines - 1u);
			}
		}
	}
	if (up_down == GO_UP) {
		if (cur_point) {
			cur_point--;
			if (cur_point < cur_pos) {
				if (XDEBUG_IF_CHECK(cur_pos >= (num_lines - 1u))) {
					/* If we are in the previous screen */
					cur_pos -= (num_lines - 1u);
				}
			}
		}
	}
	if (up_down == GO_PG_DOWN) {
		if ((cur_point + (num_lines - 1u)) < (XUCHAR) Menu_Table[menu_id].menu_size) {
			cur_point += (num_lines - 1u);
			cur_pos += (num_lines - 1u);
		} else {
			cur_point = (XUCHAR) Menu_Table[menu_id].menu_size - 1u;
			cur_pos = (((XUCHAR) Menu_Table[menu_id].menu_size - 1u) / (num_lines - 1u)) * (num_lines - 1u);
		}
	}
	if (up_down == GO_PG_UP) {
		if (cur_point >= (num_lines - 1u)) {
			cur_point -= (num_lines - 1u);
			cur_pos -= (num_lines - 1u);
		} else {
			cur_point = 0u;
			cur_pos = 0u;
		}
	}

	/* Do we have another full screen remaining or not? */
	if ((cur_pos + (num_lines - 1u)) < (XUCHAR) Menu_Table[menu_id].menu_size) {
		end_pos = cur_pos + (num_lines - 1u);
	} else {
		end_pos = (XUCHAR) Menu_Table[menu_id].menu_size;
	}

	if (end_pos > cur_pos) {
		Menu_Table[menu_id].cur_point = cur_point;
		Menu_Table[menu_id].cur_pos = cur_pos;
	} else {
		XDEBUG_ERROR_3(XDEBUG_NO_STACK_CK_FLAG, "In Menu %d, cur_pos (%d) <= end_pos (%d)!", menu_id, cur_pos, end_pos);
		/* Reset to the main menu */
		Menu_Table[MAIN_MENU_E].cur_point = 0u;
		Menu_Table[MAIN_MENU_E].cur_pos = 0u;
		Cur_Menu = (XUCHAR) MAIN_MENU_E;
		SET_MENU(NO_MENU_E);
		(void) xsnprintf(&osd_menu[len], osd_len - len, "Please BACKUP to exit");
		return;
	}

	/* Save the current state */
	Menu_Table[menu_id].cur_point = cur_point;
	Menu_Table[menu_id].cur_pos = cur_pos;

#ifdef XDEBUG_DEBUG1
	XDEBUG_HIGH_REPORT_5(XDEBUG_NO_STACK_CK_FLAG, "Print_Menu: menu_size=%d, menu_id=%d, cur_pos=%d, cur_point=%d, end_pos=%d", Menu_Table[menu_id].menu_size, menu_id, cur_pos, cur_point, end_pos);
#endif

	for (i = cur_pos; i < end_pos; i++) {

		/* Print pointer */
		if (i == cur_point) {
			len += (size_t) xsnprintf(&osd_menu[len], (size_t) osd_len - len, "=>");
		} else {
			len += (size_t) xsnprintf(&osd_menu[len], (size_t) osd_len - len, "--");
		}

		/* Print line number + text */
		if (Menu_Table[menu_id].group_menu[i].c_name) {
			len += (size_t) xsnprintf(&osd_menu[len], (size_t) osd_len - len, "%lu %s", i % 10u, Menu_Table[menu_id].group_menu[i].c_name);

			/* If there's a status, append it */
			/*lint -save -e960 *//* The inline ?: is cleaner than the alternative */
			len += (size_t) xsnprintf(&osd_menu[len], (size_t) osd_len - len, "%s", Group_Status(menu_id, (XUCHAR) i, ((XUCHAR) i == cur_point) ? XTRUE : XFALSE));
			/*lint -restore */
		}
		if ((len + (size_t) 1) < osd_len) {
			osd_menu[len++] = '\n';
		}
		if ((len + (size_t) 1) < osd_len) {
			osd_menu[len] = '\0';
		}
	}

	/* Replace spaces with underscores, to handle font irregularities */
	for (i = 0u; i < len; i++) {
		if (osd_menu[i] == ' ') {
			osd_menu[i] = '_';
		}
	}

	/* Add blank rows if we have less than num_lines-1 lines (end of a menu) */
	for (i = ((XULONG) num_lines - 1u); i > ((XULONG) end_pos - (XULONG) cur_pos); i--) {
		if ((len + (size_t) 2) < osd_len) {
			osd_menu[len++] = ' ';
			osd_menu[len++] = '\n';
		}
	}

	/*Add the common footer */
	(void) xsnprintf(&osd_menu[len], osd_len - len, "BACKUP-exit; SELECT-act; '<'-up menu; '^', 'v'");
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief  Return a string describing the status of the group
  @param[in] menu_id Current Menu
  @param[in] group_id Group
  @return string
  */
#define GET_STATUS(group_id, level, levelStr) \
	do { \
		RUNTIME_GetCompLevel(group_id,(XUCHAR) level, &stat); \
		if ((cur_row == XTRUE) && (Cursor_Level==level)) {\
			strcat (ret_val, "("); \
		} \
		if (stat == E_RUNTIME_CONFIG_ON) { \
			strcat (ret_val, #levelStr ); \
		} else { \
			strcat (ret_val, "-");\
		} \
		if ((cur_row == XTRUE) && (Cursor_Level==level)) {\
			strcat (ret_val, ")"); \
		} \
	} while(0)

static char    *Group_Status(XUCHAR menu_id, XUCHAR group_id, XBOOL cur_row)
	/*---------------------------------------------------------------------------*/
{
	RUNTIME_CONFIG  stat;
	XDEBUG_DEFINE_FUNC(Group_Status)
		;
	memset(ret_val, 0, sizeof (ret_val));
	switch (menu_id) {
		case FIXED_MENU_E:
#ifndef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
			if (group_id == (XUCHAR) POST_MORTEM_E) {
				strcat(ret_val, na);
			}
#endif
			RUNTIME_GetFixedStatus(group_id, &stat);
			if (stat == E_RUNTIME_CONFIG_ON) {
				strcat(ret_val, on);
			} else {
				strcat(ret_val, off);
			}
			break;
		case TRACE_MENU_E:
			RUNTIME_GetAllCompLevel(group_id, &stat);
			if (stat == E_RUNTIME_CONFIG_ON) {
				strcat(ret_val, on);
			} else if (stat == E_RUNTIME_CONFIG_OFF) {
				strcat(ret_val, off);
			} else {
				strcat(ret_val, varied);

			}
			break;
		case GROUP_MENU_E:
			memset(ret_val, 0, sizeof (ret_val));
			RUNTIME_GetCompCompiledLevel(group_id, &stat);
			if (stat == E_RUNTIME_CONFIG_LAB) {
				strcat(ret_val, lab);
			} else if (stat == E_RUNTIME_CONFIG_FLD) {
				strcat(ret_val, fld);
			} else if (stat == E_RUNTIME_CONFIG_NON) {
				strcat(ret_val, non);
			} else {
				strcat(ret_val, na);
			}

			RUNTIME_GetCompStatus(group_id, &stat);
			if (stat == E_RUNTIME_CONFIG_ON) {
				strcat(ret_val, on);
			} else {
				strcat(ret_val, off);
			}
#ifndef XDEBUG_CONFIG_UI_FORMAT
			GET_STATUS(group_id, XDEBUG_LEVEL_FATAL, F);
			GET_STATUS(group_id, XDEBUG_LEVEL_ERROR, E);
			GET_STATUS(group_id, XDEBUG_LEVEL_WARNING, W);
			GET_STATUS(group_id, XDEBUG_LEVEL_CAUTION, C);
			GET_STATUS(group_id, XDEBUG_LEVEL_MILESTONE, M);
			GET_STATUS(group_id, XDEBUG_LEVEL_LOW_REPORT, L);
			GET_STATUS(group_id, XDEBUG_LEVEL_HIGH_REPORT, H);
			GET_STATUS(group_id, XDEBUG_LEVEL_ALL_OLD, A);
			GET_STATUS(group_id, XDEBUG_LEVEL_MSG, M);
			GET_STATUS(group_id, XDEBUG_LEVEL_API, A);
			GET_STATUS(group_id, XDEBUG_LEVEL_EAPI, E);
			GET_STATUS(group_id, XDEBUG_LEVEL_EVN, V);
			GET_STATUS(group_id, XDEBUG_LEVEL_DEV, D);
#endif
			break;
		case COMP_UT_MENU_E:
			if (XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + group_id] == 0u) {
				strcat(ret_val, "_None");
			} else {
				(void) xsnprintf(ret_val, sizeof (ret_val), "%s_Test_(0x%lX)", ret_val, XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + group_id]);
			}
			break;
		default:
			strcat(ret_val, "");
			break;
	}
	return ret_val;
}

/*---------------------------------------------------------------------------*/
/** @brief  Handle a keypress (simple (generic) cases only)
  @param[in] group_type Which menu
  @param[in] cur_pos The selected entry
  @return status indicating what to do next
  */
static XUCHAR Do_Select(const GROUP_TYPE * group_p, XUCHAR cur_pos)
	/*---------------------------------------------------------------------------*/
{
	XUCHAR          local_ret_val = (XUCHAR) LAST_UNIT_TEST;
	XDEBUG_DEFINE_FUNC(Do_Select)
		;

	switch (group_p[cur_pos].entry_type) {

		case MENU_TYPE:
			SET_MENU(group_p[cur_pos].menu_id);
			break;
		case MASK_TYPE:
			if ((Cur_Menu == (XUCHAR) TRACE_MENU_E) && (cur_pos == XDEBUG_LEVEL_FATAL)) {
				XDEBUG_WARNING_0(0u, "Modify XDEBUG_LEVEL_FATAL is not allowed");
			} else {
				if (Cur_Menu == (XUCHAR) GROUP_MENU_E) {
					if (Cur_Cmd == XDEBUG_KEY_YELLOW) {
						XUCHAR          last_level;
						RUNTIME_GetLowestCompLevel(cur_pos, &last_level);
						if (last_level == XDEBUG_LEVEL_DEV) {
							last_level = (XUCHAR) XDEBUG_LEVEL_FATAL;
						} else {
							last_level++;
						}
						RUNTIME_SetLowestCompLevel(cur_pos, (XULONG) last_level);
					} else if (Cur_Cmd == XDEBUG_KEY_GREEN) {
						XUCHAR          last_level;
						RUNTIME_GetLowestCompLevel(cur_pos, &last_level);
						if (last_level == (XUCHAR) XDEBUG_LEVEL_FATAL) {
							last_level = (XUCHAR) XDEBUG_LEVEL_DEV;
						} else {
							last_level--;
						}
						RUNTIME_SetLowestCompLevel(cur_pos, (XULONG) last_level);
					} else if (Cur_Cmd == XDEBUG_KEY_PAUSE) {
						RUNTIME_CONFIG  stat;
						RUNTIME_GetCompLevel(cur_pos, (XUCHAR) Cursor_Level, &stat);
						if (stat == E_RUNTIME_CONFIG_ON) {
							RUNTIME_SetCompLevel(cur_pos, (XUCHAR) Cursor_Level, E_RUNTIME_CONFIG_OFF);
						} else {
							RUNTIME_SetCompLevel(cur_pos, (XUCHAR) Cursor_Level, E_RUNTIME_CONFIG_ON);
						}
					} else if (Cur_Cmd == XDEBUG_KEY_REWIND) {
						if (Cursor_Level == XDEBUG_LEVEL_FATAL) {
							Cursor_Level = XDEBUG_LEVEL_DEV;
						} else {
							Cursor_Level--;
						}
					} else if (Cur_Cmd == XDEBUG_KEY_FAST_FORWARD) {
						if (Cursor_Level == XDEBUG_LEVEL_DEV) {
							Cursor_Level = XDEBUG_LEVEL_FATAL;
						} else {
							Cursor_Level++;
						}
					} else {
						RUNTIME_CONFIG  stat;

						RUNTIME_GetCompStatus(cur_pos, &stat);
						if (stat == E_RUNTIME_CONFIG_ON) {
							RUNTIME_SetCompStatus(cur_pos, E_RUNTIME_CONFIG_OFF);
						} else {
							RUNTIME_SetCompStatus(cur_pos, E_RUNTIME_CONFIG_ON);
						}
					}
				} else if (Cur_Menu == (XUCHAR) TRACE_MENU_E) {
					RUNTIME_CONFIG  stat;

					RUNTIME_GetAllCompLevel(cur_pos, &stat);
					if (stat == E_RUNTIME_CONFIG_OFF) {
						RUNTIME_SetAllCompLevel(cur_pos, E_RUNTIME_CONFIG_ON);
					} else {
						/* If we had "varied" before, turn everything on now */
						RUNTIME_SetAllCompLevel(cur_pos, E_RUNTIME_CONFIG_OFF);
					}
				} else if (Cur_Menu == (XUCHAR) FIXED_MENU_E) {
					RUNTIME_CONFIG  stat;

					RUNTIME_GetFixedStatus(cur_pos, &stat);
					if (stat == E_RUNTIME_CONFIG_ON) {
						RUNTIME_SetFixedStatus(cur_pos, E_RUNTIME_CONFIG_OFF);
					} else {
						RUNTIME_SetFixedStatus(cur_pos, E_RUNTIME_CONFIG_ON);
					}
				} else {
					/* Nothing to do */
				}
			}
			break;

		case CMD_TYPE:
			local_ret_val = Do_Command(Cur_Menu, cur_pos);
			break;

		case ENTRY_TYPE:
			/* We know there's nothing to do here */
			local_ret_val = (XUCHAR) COMP_UNIT_TEST;
			break;

		default:
			XDEBUG_ERROR_2(0u, "Internal error, unknown entry type for cur_pos %d (%d)", cur_pos, group_p[cur_pos].entry_type);
	}
	RUNTIME_Status();
	return local_ret_val;
}

/*---------------------------------------------------------------------------*/
/** @brief  Handle a keypress (complex cases only)
  @param[in] menu which menu
  @param[in] pos The selected entry
  @return status indicating what to do next
  */
static XUCHAR Do_Command(XUCHAR menu, XUCHAR pos)
	/*---------------------------------------------------------------------------*/
{
	XUCHAR          local_ret_val = (XUCHAR) LAST_UNIT_TEST;
	XUCHAR          comp_id;
	XDEBUG_DEFINE_FUNC(Do_Command)
		;

	switch (menu) {

		case FIXED_MENU_E:

			switch (pos) {

				case DEFAULT_TRACE_E:
					RUNTIME_ResetDefaults(XTRUE, 0u);

					RUNTIME_SetFixedStatus((XUCHAR) NO_COMP_TRACE_E, E_RUNTIME_CONFIG_OFF);
					RUNTIME_SetFixedStatus((XUCHAR) DEFAULT_TRACE_E, E_RUNTIME_CONFIG_ON);
					RUNTIME_SetFixedStatus((XUCHAR) SET_ONLY_PSC_TRACE_E, E_RUNTIME_CONFIG_OFF);
					break;

				case NO_COMP_TRACE_E:
					RUNTIME_SetAllCompStatus(E_RUNTIME_CONFIG_OFF);
					if (XSTATUS_OK == RUNTIME_GetCompId("XDBG", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "XDBG component not registered!");
					}

					RUNTIME_SetFixedStatus((XUCHAR) NO_COMP_TRACE_E, E_RUNTIME_CONFIG_ON);
					RUNTIME_SetFixedStatus((XUCHAR) DEFAULT_TRACE_E, E_RUNTIME_CONFIG_OFF);
					RUNTIME_SetFixedStatus((XUCHAR) SET_ONLY_PSC_TRACE_E, E_RUNTIME_CONFIG_OFF);
					break;

				case SET_ONLY_PSC_TRACE_E:
					RUNTIME_SetAllCompStatus(E_RUNTIME_CONFIG_OFF);
					/* PSC Group */
					if (XSTATUS_OK == RUNTIME_GetCompId("PSC", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "PSC component not registered!");
					}
					if (XSTATUS_OK == RUNTIME_GetCompId("CTLG", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "CTLG component not registered!");
					}
					if (XSTATUS_OK == RUNTIME_GetCompId("XSET", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "XSET component not registered!");
					}
					if (XSTATUS_OK == RUNTIME_GetCompId("PVR", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "PVR component not registered!");
					}
					if (XSTATUS_OK == RUNTIME_GetCompId("PANL", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "PANL component not registered!");
					}
					if (XSTATUS_OK == RUNTIME_GetCompId("XTVP", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "XTVP component not registered!");
					}
					if (XSTATUS_OK == RUNTIME_GetCompId("XUTL", &comp_id)) {
						RUNTIME_SetCompStatus(comp_id, E_RUNTIME_CONFIG_ON);
					} else {
						XDEBUG_WARNING_0(0u, "XUTL component not registered!");
					}

					RUNTIME_SetFixedStatus((XUCHAR) NO_COMP_TRACE_E, E_RUNTIME_CONFIG_OFF);
					RUNTIME_SetFixedStatus((XUCHAR) DEFAULT_TRACE_E, E_RUNTIME_CONFIG_OFF);
					RUNTIME_SetFixedStatus((XUCHAR) SET_ONLY_PSC_TRACE_E, E_RUNTIME_CONFIG_ON);
					break;

				case POST_MORTEM_E:
#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
					{
						RUNTIME_CONFIG  stat;
						RUNTIME_GetFixedStatus(pos, &stat);
						if (stat == E_RUNTIME_CONFIG_ON) {
							RUNTIME_SetFixedStatus(POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
							/* Disable the Short and smart */
							RUNTIME_SetFixedStatus(SHORT_POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
							RUNTIME_SetFixedStatus(SMART_POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
						} else {
							RUNTIME_SetFixedStatus(POST_MORTEM_E, E_RUNTIME_CONFIG_ON);
						}
						break;
					}
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_SUPPORTED */
				case SHORT_POST_MORTEM_E:
#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
					{
						RUNTIME_CONFIG  stat;
						RUNTIME_GetFixedStatus(pos, &stat);
						if (stat == E_RUNTIME_CONFIG_ON) {
							/* switch off the SHORT */
							RUNTIME_SetFixedStatus(SHORT_POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
						} else {
							/* switch on the Short if OFF */
							RUNTIME_SetFixedStatus(SHORT_POST_MORTEM_E, E_RUNTIME_CONFIG_ON);
							RUNTIME_SetFixedStatus(POST_MORTEM_E, E_RUNTIME_CONFIG_ON);
							/* switch off the Smart */
							RUNTIME_SetFixedStatus(SMART_POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
						}
						break;

					}
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_SUPPORTED */
				case SMART_POST_MORTEM_E:
#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
					{
						RUNTIME_CONFIG  stat;
						RUNTIME_GetFixedStatus(pos, &stat);
						if (stat == E_RUNTIME_CONFIG_ON) {
							/* switch off the SMART */
							RUNTIME_SetFixedStatus(SMART_POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
						} else {
							/* switch on the SMART and PM if OFF */
							RUNTIME_SetFixedStatus(SMART_POST_MORTEM_E, E_RUNTIME_CONFIG_ON);
							RUNTIME_SetFixedStatus(POST_MORTEM_E, E_RUNTIME_CONFIG_ON);
							/* switch off the SHORT */
							RUNTIME_SetFixedStatus(SHORT_POST_MORTEM_E, E_RUNTIME_CONFIG_OFF);
						}
						break;
					}
#endif											 /* XDEBUG_CONFIG_POST_MORTEM_SUPPORTED */
#ifndef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
					break;
#endif
				case DIRECT_TO_UART_E:
				case ABORT_DISABLED_E:
				case DISABLE_ERRORS_E:
				case SHOW_LOST_MSGS_GAP_E:
				case ENABLE_RB_4MIN_E:
				case ENABLE_SERIAL_PRINTS_E:
					{
						RUNTIME_CONFIG  stat;
						RUNTIME_GetFixedStatus(pos, &stat);
						if (stat == E_RUNTIME_CONFIG_ON) {
							RUNTIME_SetFixedStatus(pos, E_RUNTIME_CONFIG_OFF);
						} else {
							RUNTIME_SetFixedStatus(pos, E_RUNTIME_CONFIG_ON);
						}
						break;
					}
				default:
					XDEBUG_ERROR_2(0u, "Unexepected XDEBUG_Perform_Cmd: menu=%d, pos=%d", menu, pos);
			}
			break;

		case UT_MENU_E:
			switch (pos) {

				/* In these two cases, do nothing (we handle it in the parent) */
#ifdef XDEBUG_CONFIG_NETWORKING
				case CONFIGURE_IP:
#endif											 /* XDEBUG_CONFIG_NETWORKING */
				case XDEBUG_SYSTEM_INFO:
					local_ret_val = pos;
					break;
				case TEST_FATAL_ERROR:
					XDEBUG_SERIAL_OUT("Sending a fatal message...\r\n");
					XDEBUG_FATAL_0(0u, "Testing Fatal error");
					break;
				case TEST_FAILED_ASSERT:
					XDEBUG_SERIAL_OUT("Testing a failed assertion...\r\n");
					/*lint -save -e506 *//* Deliberately pointless test */
					XDEBUG_ASSERT(XTRUE == XFALSE);
					/*lint -restore */
					break;
				case TEST_CLEAR_ASSERT:
					FirstAssert.halt = XFALSE;
					FirstAssert.printed = XFALSE;
					FirstAssert.line = 0;
					strcpy(FirstAssert.filename, "???");
					strcpy(FirstAssert.text, "?????");

					LatestAssert.halt = XFALSE;
					LatestAssert.printed = XFALSE;
					LatestAssert.line = 0;
					strcpy(LatestAssert.filename, "???");
					strcpy(LatestAssert.text, "?????");
					break;
				case TEST_SERIAL_OUT:
					XDEBUG_SERIAL_OUT("***\t***\tThis is a serial out\r\n");
					XDEBUG_SERIAL_OUT1("***\t***\tThis is a serial out %d \r\n", 1);
					XDEBUG_SERIAL_OUT2("***\t***\tThis is a serial out %d %d \r\n", 1, 2);
					break;
				default:
					/* The unit tests are run in the FlushMemMain thread -- we just set a value which it reads */
					Unit_Test_Code = pos;
					Unit_Test_Sub_Code = (XULONG) - 1;
					XDEBUG_MILESTONE_2(0u, "Will perform Unit_Test(%lu): %s", Unit_Test_Code, Menu_Table[Cur_Menu].group_menu[Unit_Test_Code].c_name);
					XDEBUG_Check_Unit_Test = XTRUE;
					break;
			}
			break;
		case D2DFILES_MENU_E:
#ifdef XDEBUG_CONFIG_NETWORKING
			Unit_Test_Code = (XULONG) DOWNLOAD_D2D_FILES;
			Unit_Test_Sub_Code = pos;
			XDEBUG_Check_Unit_Test = XTRUE;
#else
			XDEBUG_WARNING_0(XDEBUG_UART_MSG_FLAG, "Nothing to do with this file!");
#endif
			break;
		case MAIN_MENU_E:
		case GROUP_MENU_E:
		case TRACE_MENU_E:
		default:
			XDEBUG_ERROR_2(0u, "Unexepected XDEBUG_Perform_Cmd: menu=%d, pos=%d", menu, pos);

	}
	return local_ret_val;
}

#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */
#endif											 /* XDEBUG_FLD_COMPILE_LEVEL */
