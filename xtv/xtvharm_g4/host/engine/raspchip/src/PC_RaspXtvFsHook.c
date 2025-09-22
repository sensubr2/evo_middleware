/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  Hook for the XtvFs for PC RASP simulator.
  Not each xtvfs api is implemented some stubbed.
  The implementation is not straight forward but hooked to the pc simulator file names convention.
  To keep the rasp test files un-touched

  Created by Shlomi Waksman Dec 2003
  ===========================================================================
  VSS file:    $Workfile: PC_RaspXtvFsHook.c $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:42p $    $Modtime: 2/08/05 11:21a $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xtvtypes.h"
#include "XTVFSAPI.h"
#include "porting.h"
#include "XHDebug.h"
#include "PC_RaspXtvFsHook.h"
#include "PCDESTest.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME			"$Workfile: PC_RaspXtvFsHook.c $"
#define FILE_VERSION		"$Revision: 1 $"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
static const char *HelloString		= "@(#)  "FILE_NAME" "FILE_VERSION;


/*****************************************************************************\
  \Global Variables
\*****************************************************************************/

static char			streamFilenameForRaspPcsim[300];
static char			f2pFilenameForRaspPcsim[300];
static char			eventsFilenameForRaspPcsim[300];
static char			payloadsFilenameForRaspPcsim[300];
static char			ECMpayloadsFilenameForRaspPcsim[300];
static char			logFilenameForRaspPcsim[300];

FILE *stream_handle;
FILE *f2p_handle;
FILE *events_handle;
FILE *log_file_handle;
FILE *payloads_handle;
FILE *ECMpayloads_handle;

static int is_events_file_open=0;//to call fwrite from RaspTest.c and from translator_to_high.c.
static int is_payloads_file_open=0;//to call fwrite from RaspTest.c and from translator_to_high.c.
static int is_ECMpayloads_file_open=0;//to call fwrite from RaspTest.c and from translator_to_high.c.

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/
/* -----------------------12/17/03-------------------
 * PC_RaspXtvFsHook.h API's
 * --------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PC_RaspXtvFsHook_setFileNames(char *MPEGFilePath, char *F2PFilePath, char *EventsFilePath, char *PayloadsFilePath, char *ECMPayloadsFilePath)
/*!<
  \Description: 
  \Parameters: 
      \- MPEGFilePath : 
      \- F2PFilePath : 
      \- EventsFilePath : 
      \- PayloadsFilePath : 
	  \- ECMPayloadsFilePath:
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	strcpy(streamFilenameForRaspPcsim, MPEGFilePath);
	strcpy(f2pFilenameForRaspPcsim, F2PFilePath);
	strcpy(eventsFilenameForRaspPcsim, EventsFilePath);
	strcpy(payloadsFilenameForRaspPcsim, PayloadsFilePath);
	strcpy(ECMpayloadsFilenameForRaspPcsim, ECMPayloadsFilePath);
	strcpy(logFilenameForRaspPcsim,streamFilenameForRaspPcsim);
	strcat(logFilenameForRaspPcsim,".logfile");
}


/*-----------------12/17/03----------------
 * Files related API's (hooked)
 * --------------------------------------------------*/

XTVFSSTATUS XFS_Open(						/* Open file */
				char*			filename,	/* in, The name of the recorded file to open */
				xtvfsMode		mode,		/* in, mode of the file to open */
				XI64*			pfilesize,	/* for future use */
				xtvfsFile*		handle		/* out, file handle of the opened file */
				)
{
	switch(toupper(filename[0]))
	{
	case 'A'://elu file. comes from RaspTest.c
		if(strstr(filename,"elufile"))
		{
			if(!is_events_file_open)//to call fwrite from RaspTest.c and from translator_to_high.c.
			{
				if((events_handle = fopen(eventsFilenameForRaspPcsim,"wb")) == NULL)
					return XTVFS_ERROR;
				is_events_file_open = 1;//to call fwrite from RaspTest.c and from translator_to_high.c.
			}
			*handle = 1;
		}
		else if(strstr(filename,"plufile"))
		{
			if(!is_payloads_file_open)//to call fwrite from RaspTest.c and from translator_to_high.c.
			{
				if((payloads_handle = fopen(payloadsFilenameForRaspPcsim,"wb")) == NULL)
					return XTVFS_ERROR;
				is_payloads_file_open = 1;//to call fwrite from RaspTest.c and from translator_to_high.c.
			}
			*handle = 5;
		}

		else if(strstr(filename,"clufile"))
		{
			if(!is_ECMpayloads_file_open)//to call fwrite from RaspTest.c and from translator_to_high.c.
			{
				if((ECMpayloads_handle = fopen(ECMpayloadsFilenameForRaspPcsim,"wb")) == NULL)
					return XTVFS_ERROR;
				is_ECMpayloads_file_open = 1;//to call fwrite from RaspTest.c and from translator_to_high.c.
			}
			*handle = 6;
		}

		else
		{
			if((log_file_handle = fopen(logFilenameForRaspPcsim,"wt")) == NULL)
				return XTVFS_ERROR;
			*handle = 4;
		}
		break;
	case 'S'://stream file, comes from Record.c
		if((stream_handle = fopen(streamFilenameForRaspPcsim,"rb")) == NULL)
			return XTVFS_ERROR;
		*handle = 2;
		break;
	case 'F'://f2p file, comes from Record.c, calls des.dll APIs.
		if((f2p_handle = OpenStreamFile(f2pFilenameForRaspPcsim,"wb")) == NULL)
			return XTVFS_ERROR;
		*handle = 3;
		break;
	default:
		return XTVFS_ERROR;
	}
	return XTVFS_SUCCEED;
}

int         XTVFS_Write(					/* Writes a designated number of bytes to file. Returns actual number of written bytes */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* in, data to be written into the file */
				int			numBytes,		/* in, number of bytes to be written into the file */
				XTVFS_Trans trans_handle	/* for future use. Set it to -1 */
				)
{
	FILE *tmpFileHandle;
	size_t size;

	switch(handle)
	{
	case 1://elu file. comes from RaspTest.c
		tmpFileHandle = events_handle;
		break;
	case 2://stream file, comes from Record.c
		tmpFileHandle = stream_handle;
		break;
	case 3://f2p file, comes from Record.c
		tmpFileHandle = f2p_handle;
		break;
	case 4://log file. comes from RaspTest.c
		tmpFileHandle = log_file_handle;
		break;
	case 5://plu file. comes from RaspTest.c
		tmpFileHandle = payloads_handle;
		break;
	case 6://ECM plu file. comes from RaspTest.c
		tmpFileHandle = ECMpayloads_handle;
		break;

	default:
		return -1;
		break;
	}
	if(tmpFileHandle == f2p_handle)
		size = WriteStreamFile(buffer,numBytes, tmpFileHandle);
	else
		size = fwrite(buffer, 1, numBytes, tmpFileHandle);
	return (int)size;
}

int         XTVFS_Read(						/* Reads a designated number of bytes from a file. Returns actual number of readen bytes */
				xtvfsFile	handle,			/* in, The file handle */
				char*		buffer,			/* out, array that obtains the data from the file */
				int			numbytes		/* in, total number of bytes to read */
				)
{
	FILE *tmpFileHandle;
	size_t size;
	int stat;

	switch(handle)
	{
	case 1://elu file. comes from RaspTest.c
		tmpFileHandle = events_handle;
		break;
	case 2://stream file, comes from Record.c
		tmpFileHandle = stream_handle;
		break;
	case 3://f2p file, comes from Record.c
		tmpFileHandle = f2p_handle;
		break;
	case 4://log file. comes from RaspTest.c
		tmpFileHandle = log_file_handle;
		break;
	case 5://plu file. comes from RaspTest.c
		tmpFileHandle = payloads_handle;
		break;
	case 6://ECMplu file. comes from RaspTest.c
		tmpFileHandle = ECMpayloads_handle;
		break;
	default:
		return -1;
		break;
	}
	if(tmpFileHandle == f2p_handle)
		size = ReadStreamFile(buffer,numbytes, tmpFileHandle);
	else
		size = fread(buffer, 1, numbytes, stream_handle/*tmpFileHandle*/);
	if((int)size != numbytes)
	{
		stat = ferror(stream_handle);
		if(!stat)
			stat = feof(stream_handle);
	}
	return (int)size;
}

XTVFSSTATUS XTVFS_Close(					/* close the file */
				xtvfsFile	handle			/* in, The file handle */
				)
{
	FILE *tmpFileHandle;
	int status;

	switch(handle)
	{
	case 1://elu file. comes from RaspTest.c
		tmpFileHandle = events_handle;
		is_events_file_open = 0; //to call fwrite from RaspTest.c and from translator_to_high.c.
		break;
	case 2://stream file, comes from Record.c
		tmpFileHandle = stream_handle;
		break;
	case 3://f2p file, comes from Record.c
		tmpFileHandle = f2p_handle;
		break;
	case 4://log file. comes from RaspTest.c
		tmpFileHandle = log_file_handle;
		break;
	case 5://plu file. comes from RaspTest.c
		tmpFileHandle = payloads_handle;
		is_payloads_file_open = 0; //to call fwrite from RaspTest.c and from translator_to_high.c.
		break;
	case 6://ECM plu file. comes from RaspTest.c
		tmpFileHandle = ECMpayloads_handle;
		is_ECMpayloads_file_open = 0; //to call fwrite from RaspTest.c and from translator_to_high.c.
		break;
	default:
		return -1;
		break;
	}
	if(tmpFileHandle == f2p_handle)
		status = CloseStreamFile(tmpFileHandle);
	else
		status = fclose(tmpFileHandle);
	return XTVFS_SUCCEED;
}

XTVFSSTATUS XTVFS_Seek(
			xtvfsFile handle, 
			int       offset,
			int       origin, 
			int       newOffset)
{
	FILE *tmpFileHandle;
	int  status;
	
	switch(handle)
	{
	case 1://elu file. comes from RaspTest.c
		tmpFileHandle = events_handle;
		is_events_file_open = 0; //to call fwrite from RaspTest.c and from translator_to_high.c.
		break;
	case 2://stream file, comes from Record.c
		tmpFileHandle = stream_handle;
		break;
	case 3://f2p file, comes from Record.c
		tmpFileHandle = f2p_handle;
		break;
	case 4://log file. comes from RaspTest.c
		tmpFileHandle = log_file_handle;
		break;
	case 5://plu file. comes from RaspTest.c
		tmpFileHandle = payloads_handle;
		is_payloads_file_open = 0; //to call fwrite from RaspTest.c and from translator_to_high.c.
		break;
	case 6://ECM plu file. comes from RaspTest.c
		tmpFileHandle = ECMpayloads_handle;
		is_ECMpayloads_file_open = 0; //to call fwrite from RaspTest.c and from translator_to_high.c.
		break;
	default:
		return -1;
		break;
	}
	status = fseek(tmpFileHandle, offset, origin);

	return XTVFS_SUCCEED;
}



/*-----------------12/17/03----------------
 * Directory related API's
 * --------------------------------------------------*/
XTVFSSTATUS XTVFS_MkDir(							/* Creates a subdirectory */
				char*		path					/* in, The path for the new directory */
				)
{return XTVFS_SUCCEED;}


/*-----------------12/17/03----------------
 * XtvTypes API's stubs
 * --------------------------------------------------*/
void	XI64Set(XI64* ptarget, XI64* porigin){return;} 
XBOOL	XI64Equal(XI64* ptarget, XI64* porigin){return XFALSE;}
XBOOL	XI64GE(XI64* ptarget, XI64* porigin){return XFALSE;}
XBOOL	XI64Equal0(XI64* ptarget){return XFALSE;}
XBOOL	XI64Negative(XI64* ptarget){return XFALSE;}
void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low){return;}
void	XI64GetLong(XI64* ptarget, XLONG* phigh, XULONG* plow){return;}
void	XI64Add(XI64* presult, XI64* porigin, XI64* poffset){return;}
void	XI64Sub(XI64* presult, XI64* porigin, XI64* poffset){return;}
void	XI64Div(XI64* presult, XI64* porigin, XI64* poffset){return;}
void	XI64Mul(XI64* presult, XI64* porigin, XI64* poffset){return;}
void	XI64ShiftL(XI64* presult, XI64* porigin, int numBits){return;}
void	XI64ShiftR(XI64* presult, XI64* porigin, int numBits){return;}
char*	XI64ToChar(XI64* ptarget){return NULL;}	


/*===========================================================================*/
void HookPrintVer(void)
{
 	XH_Print(0, DBG_MOD_GEN, DBG_NORM, "%s", HelloString);
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/


/* $History: PC_RaspXtvFsHook.c $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:42p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/raspchip/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Shrosenb     Date: 11/15/04   Time: 3:37p
 * Created in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspChip/Src
 * for revised rasp chip
 * 
 * *****************  Version 1  *****************
 * User: Eziman       Date: 9/27/04    Time: 9:57p
 * Created in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspDSSChip Eran test/Src
 * 
 * *****************  Version 4  *****************
 * User: Shrosenb     Date: 6/16/04    Time: 11:47a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspDSSChip/Src
 * 
 * *****************  Version 3  *****************
 * User: Shrosenb     Date: 5/09/04    Time: 6:51p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspDSSChip/Src
 * support for GetTSPayload at RASP chip
 * 
 * *****************  Version 2  *****************
 * User: Shrosenb     Date: 5/09/04    Time: 6:17p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspDSSChip/Src
 * support for GetTSPayload
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 12/28/03   Time: 7:36p
 * Created in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/DssRaspSimulator/Src
 * 
*/



