/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

 ==============================================================================
  Module Name   : tex.c
  Author		: Amatzia Tov
  Date			: 15/07/2004
  Version	    : 3.0
 ==============================================================================
  Implementation Details:

  General API for tools application extensions.

 \******************************************************************************/

/******************************************************************************\
  Included files
\******************************************************************************/

#include "tex.h"

#ifdef TEX_GENESIS

#include "env.h"
#include "mp.ih"
#include "tmr.ih"
#include <stdlib.h>

#endif

#ifdef TEX_IENGINE

#include "HtmlAPI.h"

#endif

#ifdef TEX_PSC

#include "PSC_common.h"

#endif

#ifdef TEX_SKY

#include "classes.h"
#include "md.h"

#endif

/******************************************************************************\
  Random number and CRC generator definitions
\******************************************************************************/

#define N_RAND					624
#define M_RAND					397
#define MATRIX_A				0x9908b0df   /* constant vector a */
#define UPPER_MASK				0x80000000 /* most significant w-r bits */
#define LOWER_MASK				0x7fffffff /* least significant r bits */
#define TEMPERING_MASK_B		0x9d2c5680
#define TEMPERING_MASK_C		0xefc60000
#define CRCCCITT				0x1021
#define TEX_TIMER_ID			57

#define TEMPERING_SHIFT_U(y)	(y >> 11)
#define TEMPERING_SHIFT_S(y)	(y << 7)
#define TEMPERING_SHIFT_T(y)	(y << 15)
#define TEMPERING_SHIFT_L(y)	(y >> 18)

/******************************************************************************\
  Macros
\******************************************************************************/

#ifdef TEX_OCODE

#define TEXDBG(str,args...)\
{\
	TEX_PRINT("TEX: "str, ## args);\
	TEX_PRINT("\n");\
}

#else

#define STBPDBG printf

#endif

/******************************************************************************\
  Globals
\******************************************************************************/

unsigned int ptgfsr[N_RAND];

unsigned short crc16_table_rev[256] =
  {0x0000, 0xc0c1, 0xc181, 0x0140, 0xc301, 0x03c0, 0x0280, 0xc241,
   0xc601, 0x06c0, 0x0780, 0xc741, 0x0500, 0xc5c1, 0xc481, 0x0440,
   0xcc01, 0x0cc0, 0x0d80, 0xcd41, 0x0f00, 0xcfc1, 0xce81, 0x0e40,
   0x0a00, 0xcac1, 0xcb81, 0x0b40, 0xc901, 0x09c0, 0x0880, 0xc841,
   0xd801, 0x18c0, 0x1980, 0xd941, 0x1b00, 0xdbc1, 0xda81, 0x1a40,
   0x1e00, 0xdec1, 0xdf81, 0x1f40, 0xdd01, 0x1dc0, 0x1c80, 0xdc41,
   0x1400, 0xd4c1, 0xd581, 0x1540, 0xd701, 0x17c0, 0x1680, 0xd641,
   0xd201, 0x12c0, 0x1380, 0xd341, 0x1100, 0xd1c1, 0xd081, 0x1040,
   0xf001, 0x30c0, 0x3180, 0xf141, 0x3300, 0xf3c1, 0xf281, 0x3240,
   0x3600, 0xf6c1, 0xf781, 0x3740, 0xf501, 0x35c0, 0x3480, 0xf441,
   0x3c00, 0xfcc1, 0xfd81, 0x3d40, 0xff01, 0x3fc0, 0x3e80, 0xfe41,
   0xfa01, 0x3ac0, 0x3b80, 0xfb41, 0x3900, 0xf9c1, 0xf881, 0x3840,
   0x2800, 0xe8c1, 0xe981, 0x2940, 0xeb01, 0x2bc0, 0x2a80, 0xea41,
   0xee01, 0x2ec0, 0x2f80, 0xef41, 0x2d00, 0xedc1, 0xec81, 0x2c40,
   0xe401, 0x24c0, 0x2580, 0xe541, 0x2700, 0xe7c1, 0xe681, 0x2640,
   0x2200, 0xe2c1, 0xe381, 0x2340, 0xe101, 0x21c0, 0x2080, 0xe041,
   0xa001, 0x60c0, 0x6180, 0xa141, 0x6300, 0xa3c1, 0xa281, 0x6240,
   0x6600, 0xa6c1, 0xa781, 0x6740, 0xa501, 0x65c0, 0x6480, 0xa441,
   0x6c00, 0xacc1, 0xad81, 0x6d40, 0xaf01, 0x6fc0, 0x6e80, 0xae41,
   0xaa01, 0x6ac0, 0x6b80, 0xab41, 0x6900, 0xa9c1, 0xa881, 0x6840,
   0x7800, 0xb8c1, 0xb981, 0x7940, 0xbb01, 0x7bc0, 0x7a80, 0xba41,
   0xbe01, 0x7ec0, 0x7f80, 0xbf41, 0x7d00, 0xbdc1, 0xbc81, 0x7c40,
   0xb401, 0x74c0, 0x7580, 0xb541, 0x7700, 0xb7c1, 0xb681, 0x7640,
   0x7200, 0xb2c1, 0xb381, 0x7340, 0xb101, 0x71c0, 0x7080, 0xb041,
   0x5000, 0x90c1, 0x9181, 0x5140, 0x9301, 0x53c0, 0x5280, 0x9241,
   0x9601, 0x56c0, 0x5780, 0x9741, 0x5500, 0x95c1, 0x9481, 0x5440,
   0x9c01, 0x5cc0, 0x5d80, 0x9d41, 0x5f00, 0x9fc1, 0x9e81, 0x5e40,
   0x5a00, 0x9ac1, 0x9b81, 0x5b40, 0x9901, 0x59c0, 0x5880, 0x9841,
   0x8801, 0x48c0, 0x4980, 0x8941, 0x4b00, 0x8bc1, 0x8a81, 0x4a40,
   0x4e00, 0x8ec1, 0x8f81, 0x4f40, 0x8d01, 0x4dc0, 0x4c80, 0x8c41,
   0x4400, 0x84c1, 0x8581, 0x4540, 0x8701, 0x47c0, 0x4680, 0x8641,
   0x8201, 0x42c0, 0x4380, 0x8341, 0x4100, 0x81c1, 0x8081, 0x4040
};

/******************************************************************************\
  Global structures
\******************************************************************************/

typedef struct map_entry
{
	short code;
	char name[MAX_NAME_SIZE];
}   map_entry;

/******************************************************************************\
  Translation tables
\******************************************************************************/

#define NUM_OF_TYPES		3

static map_entry m_types[] =
{
	{TEX_TYPE_KEY_UP,		"Up"},
	{TEX_TYPE_KEY_DOWN,		"Down"},
	{TEX_TYPE_KEY_REPEAT,	"Repeat"}
};

#define NUM_OF_KEYS			47

static map_entry m_keys[] =
{
	{TEX_KEY_HELP,			"Help"},
	{TEX_KEY_INFO,			"Info"},
	{TEX_KEY_LEFT,			"Left"},
	{TEX_KEY_RIGHT,			"Right"},
	{TEX_KEY_DOWN,			"Down"},
	{TEX_KEY_UP,			"Up"},
	{TEX_KEY_SELECT,		"Select"},
	{TEX_KEY_BACK_UP,		"Back Up"},
	{TEX_KEY_STOP,			"Stop"},
	{TEX_KEY_PLAY,			"Play"},
	{TEX_KEY_PAUSE,			"Pause"},
	{TEX_KEY_REC,			"Record"},
	{TEX_KEY_FAV_PLUS,		"Fav +"},
	{TEX_KEY_FAV_MINUS,		"Fav -"},
	{TEX_KEY_FAV_PLUS,		"Language"},
	{TEX_KEY_F1,			"F1"},
	{TEX_KEY_RED,			"Red"},
	{TEX_KEY_GREEN,			"Green"},
	{TEX_KEY_BLUE,			"Blue"},
	{TEX_KEY_YELLOW,		"Yellow"},
	{TEX_KEY_PP,			"PP"},
	{TEX_KEY_AT,			"@"},
	{TEX_KEY_0,				"0"},
	{TEX_KEY_1,				"1"},
	{TEX_KEY_2,				"2"},
	{TEX_KEY_3,				"3"},
	{TEX_KEY_4,				"4"},
	{TEX_KEY_5,				"5"},
	{TEX_KEY_6,				"6"},
	{TEX_KEY_7,				"7"},
	{TEX_KEY_8,				"8"},
	{TEX_KEY_9,				"9"},
	{TEX_KEY_ASTERISK,      "*"},
	{TEX_KEY_MATAV,			"Matav"},
	{TEX_KEY_FAV,			"Favorites"},
	{TEX_KEY_RW,			"Rewind"},
	{TEX_KEY_FF,			"Fast Forward"},
	{TEX_KEY_MOSAIC,		"Mosaic"},
	{TEX_KEY_CHANNEL_DOWN,	"Channel Down"},
	{TEX_KEY_CHANNEL_UP,	"Channel Up"},
	{TEX_KEY_F2,			"F2"},
	{TEX_KEY_TV_GUIDE,		"TV Guide"},
	{TEX_KEY_VOOM,			"Voom"},
	{TEX_KEY_BOX_OFFICE,	"Box Office"},
	{TEX_KEY_SERVICES,		"Services"},
	{TEX_KEY_WATCH,			"Watch"},
	{TEX_KEY_INTERACTIVE,	"Interactive"}
};

/******************************************************************************\
  Forward declarations
\******************************************************************************/

char* get_entry_name(int code, map_entry *entries, int num_of_entries);

short get_entry_code(char* name, map_entry *entries, int num_of_entries);

/******************************************************************************\
  Implementation
\******************************************************************************/

/*============================================================================*\

  Description: Setting initial seeds to ptgfsr[N_RAND] using the generator
               Line 25 of Table 1 in [KNUTH 1981, The Art of Computer
			   Programming Vol. 2 (2nd Ed.), pp102]
  Returns    : void
  Paremeters : seed, should not be 0.

\*============================================================================*/

void TEX_Set_rand(unsigned int seed)
{
	int k;

	ptgfsr[0]= seed & 0xffffffff;

	for (k=1; k<N_RAND; k++)
	{
		ptgfsr[k] = (69069 * ptgfsr[k-1]) & 0xffffffff;
	}
}

/*============================================================================*\

  Description: Generate a random number
  Returns    : A random number
  Paremeters : void

\*============================================================================*/

unsigned int TEX_Rand(void)
{
  unsigned int y;
  static int k = 1;
  static unsigned int mag01[2]={0x0, MATRIX_A};

  if(k == N_RAND){
	int kk;
	for (kk=0;kk<N_RAND-M_RAND;kk++) {
	  y = (ptgfsr[kk]&UPPER_MASK)|(ptgfsr[kk+1]&LOWER_MASK);
	  ptgfsr[kk] = ptgfsr[kk+M_RAND] ^ (y >> 1) ^ mag01[y & 0x1];
	}
	for (;kk<N_RAND-1;kk++) {
	  y = (ptgfsr[kk]&UPPER_MASK)|(ptgfsr[kk+1]&LOWER_MASK);
	  ptgfsr[kk] = ptgfsr[kk+(M_RAND-N_RAND)] ^ (y >> 1) ^ mag01[y & 0x1];
	}
	y = (ptgfsr[N_RAND-1]&UPPER_MASK)|(ptgfsr[0]&LOWER_MASK);
	ptgfsr[N_RAND-1] = ptgfsr[M_RAND-1] ^ (y >> 1) ^ mag01[y & 0x1];

	k = 0;
  }

  y = ptgfsr[k++];
  y ^= TEMPERING_SHIFT_U(y);
  y ^= TEMPERING_SHIFT_S(y) & TEMPERING_MASK_B;
  y ^= TEMPERING_SHIFT_T(y) & TEMPERING_MASK_C;
  y &= 0xffffffff;
  y ^= TEMPERING_SHIFT_L(y);

  return y;
}

/*============================================================================*\

  Description: Compute CRC value of input buffer.
  Returns    : CRC value
  Paremeters : Input buffer, input buffer length

\*============================================================================*/

unsigned short TEX_Slow_sign(char input_bytes[], unsigned short num_of_input_bytes)
{
   unsigned short i, j, data_register, crc_register = 0xffff;

   for(i=0;i<num_of_input_bytes;i++)
   {
      data_register = input_bytes[i] << 8;

      for (j=8;j>0;j--)
      {
         if((data_register ^ crc_register) & 0x8000)
		 {
            crc_register = (crc_register << 1) ^ CRCCCITT;
		 }
         else
		 {
            crc_register <<= 1;
		 }
         data_register <<= 1;
      }
   }
   return crc_register;
}

/*============================================================================*\

  Description: Compute CRC value of input buffer using CRC table (fast).
  Returns    : CRC value
  Paremeters : Input buffer, input buffer length

\*============================================================================*/

unsigned short TEX_Sign(char input_bytes[],unsigned short num_of_input_bytes)
{
   unsigned short i,crc_register = 0xffff,table_index;

   for (i=0;i<num_of_input_bytes;i++)
   {
      table_index=(crc_register^input_bytes[i])&0x00ff;
      crc_register=(crc_register>>8)^crc16_table_rev[table_index];
   }

   return crc_register;
}

/*============================================================================*\

  Description: Register handler to oTV events of UIMS class.
  Returns    : void
  Paremeters : Handler function.

\*============================================================================*/

void TEX_Register_handler(int otv_class, void *handler)
{
#ifdef TEX_GENESIS
    MP_HANDLE button_listener;
	MP_LISTENER_DATA  listener_data;

	listener_data.ComponentId = NON_COMPONENT_BASED_MSG;
    listener_data.ClassType = otv_class;
    listener_data.HandlerProc = handler;
    listener_data.pPrivateData = NULL;
    listener_data.Priority = MP_REGULAR_PRIORITY;

	button_listener = MP_Register(&listener_data);
#endif
#if ((defined TEX_REGULAR_EPG) && !(defined IEPG_POPUP_BUILD))
	MD_DATA md_key_data;
    MD_HANDLE md_key_handle;

	md_key_data.ClassType = otv_class;
    md_key_data.HandlerType = MD_REGULAR_HANDLER;
    md_key_data.HandlerProc = (MD_HANDLER_PROC) handler;
    md_key_data.pPrivateData = NULL;

	md_key_handle = MD_Register(&md_key_data);

	assert (md_key_handle != MD_HANDLE_ERROR);
#endif
#ifdef TEX_IENGINE
	register_handler_for_message_class(otv_class,handler);
#endif
}

/*============================================================================*\

  Description: Start a timer with a handler function
  Returns    : void
  Paremeters : Handler function, timer interval (in msec).

\*============================================================================*/

unsigned char TEX_Start_timer(void *timer_handler, unsigned int interval)
{
#ifdef TEX_GENESIS
	TMR_Run(TMR_RUN_ONCE,interval,timer_handler,NULL,TMR_NO_TAG);
	return TEX_SUCCESS;
#endif
#ifdef UNS_REGULAR_EPG
	TIMER_create(TEX_TIMER_ID,interval,FALSE,NULL,timer_handler);
	return TEX_SUCCESS;
#endif
#ifdef TEX_IENGINE
	return setTimeout(((TimerCallback)timer_handler),interval,"tex",this_page);
#endif
	return 0;
} 

/*============================================================================*\

  Description: Stop a timer
  Returns    : void
  Paremeters : Handler function, timer interval (in msec).

\*============================================================================*/

void TEX_Stop_timer(unsigned char id)
{
#ifdef TEX_IENGINE
	clearTimeout(id,"tex");
#endif
}

/*============================================================================*\

  Description: Get name of given code.
  Returns    : Name of given code
  Paremeters : code
               entries - table to search in.
			   num_of_entries - table size.

\*============================================================================*/

char* get_entry_name(int code, map_entry *entries, int num_of_entries)
{
	int i;

	for(i=0;i<num_of_entries;i++)
	{
		if(entries[i].code == code)
		{
			return entries[i].name;
		}
	}

	return "None";
}

/*============================================================================*\

  Description: Get code for given name.
  Returns    : Code for given name
  Paremeters : name
               entries - table to search in.
			   num_of_entries - table size.

\*============================================================================*/

short get_entry_code(char* name, map_entry *entries, int num_of_entries)
{
#ifdef TEX_OCODE

	int i;
	char str[MAX_NAME_SIZE];

	for(i=0;i<num_of_entries;i++)
	{
		O_strcpy(str,entries[i].name);

		if(!O_strcmp(O_strlwr(str),O_strlwr(name)))
		{
			return entries[i].code;
		}
	}

#endif

	return TEX_ERROR;
}

/*============================================================================*\

  Description: Get name of given key.
  Returns    : Name of given key.
  Paremeters : code - key code.

\*============================================================================*/

char* TEX_Get_key_name(int code)
{
	return get_entry_name(code,m_keys,NUM_OF_KEYS);
}

/*============================================================================*\

  Description: Get name of given message type.
  Returns    : Name of given message type.
  Paremeters : code - message type code.

\*============================================================================*/

char* TEX_Get_type_name(int code)
{
	return get_entry_name(code,m_types,NUM_OF_TYPES);
}

/*============================================================================*\

  Description: Get code for given key name.
  Returns    : Code for given key name.
  Paremeters : name - key name.

\*============================================================================*/

short TEX_Get_key_code(char* name)
{
	return get_entry_code(name,m_keys,NUM_OF_KEYS);
}

/*============================================================================*\

  Description: Get code for given message type name.
  Returns    : Code for given message type name.
  Paremeters : name - message type name.

\*============================================================================*/

short TEX_Get_type_code(char* name)
{
	return get_entry_code(name,m_types,NUM_OF_TYPES);
}
