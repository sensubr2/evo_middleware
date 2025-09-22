#include "xtvtypes.h"
#include "xdebug_ng.h"

#define	_GROUP_ID_      XDEBUG_G_HARM
#define	_FILE_NAME_     "dtvstubs.c"

int CORESetUSBHostController(int device_no, int hc_type, 
	XULONG *reg_address_p)
{
	return 0;
}  

static XUCHAR group_id = 0xFF;
static XBOOL IsRegisterCalled = XFALSE;

/*===========================================================================*/
static XSTATUS COREDriverDebugInit()
{
	XSTATUS stat = XSTATUS_OK;

#ifdef USE_XDEBUG_LOG

	XTVServicesMWDebugInit();
	stat = XDEBUG_RegisterComp("COR", &group_id, XTRUE, XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD), XNULL, XDEBUG_UNIT_TEST_NONE);

	if(stat != XSTATUS_OK)
	{
		/* TO BE DONE */
	}

#endif

	return stat;
}

/*===========================================================================*/
void COREDriverDebug(const char *format, ...)
{

#ifdef USE_XDEBUG_LOG

	va_list		argsList;

	if(IsRegisterCalled == XFALSE)
	{
		IsRegisterCalled = XTRUE;
		COREDriverDebugInit();
	}

    va_start(argsList, format);
	XDEBUG_FullVPrintf(group_id, "", "DRIVER", 0, XDEBUG_LEVEL_ALL_OLD, format, argsList);
    va_end (argsList);

#endif
}

void COREDriverDebugPrintPayload ( unsigned char *payload, int length ) {
	
	int i = 0;
	char output_buffer[52]; /* buffer for printouts */ ///???? check size ???
	int buffer_count = 0; /* count on allocated buffer length */

    COREDriverDebug ("COREDriverDebugPrintPayload length=%d. payload: \n",length);
	memset (output_buffer, 0, sizeof (output_buffer));
   
   	/* put payload into buffer and flush it in one piece to avoid debug library prefixes */
    for (i=0;i<(length);i++) {
        sprintf (output_buffer + buffer_count, "%02x_", payload[i]);
		buffer_count += 3;
		/* if buffer overruns - flush it */
		if (buffer_count >= (sizeof (output_buffer) - 4)) {
			COREDriverDebug ("%s\n", output_buffer);
			memset (output_buffer, 0, sizeof (output_buffer));
			buffer_count = 0;
		}
	}
	COREDriverDebug ("%s\n", output_buffer);

    return;
}


/* HASH functions */
unsigned int RSHash(unsigned char* str, unsigned int len)
{
	unsigned int b    = 378551;
	unsigned int a    = 63689;
	unsigned int hash = 0;
	unsigned int i    = 0;

	for(i = 0; i < len; str++, i++)
	{
		hash = hash * a + (*str);
		a    = a * b;
	}

	return hash;
}

unsigned int ELFHash(unsigned char* str, unsigned int len)
{
	unsigned int hash = 0;
	unsigned int x    = 0;
	unsigned int i    = 0;

	for(i = 0; i < len; str++, i++)
	{
		hash = (hash << 4) + (*str);
		if((x = hash & 0xF0000000L) != 0)
		{
			hash ^= (x >> 24);
		}
		hash &= ~x;
	}

	return hash;
}
