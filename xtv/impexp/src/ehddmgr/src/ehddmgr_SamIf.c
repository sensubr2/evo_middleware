/* system include files */
#include "xdebug_ng.h"
#include "x37_common.h"
#include "xdebug_ng.h"
#include "xdebug_api.h" /* XDEBUG definitions */
#include "sam.h"
#include "xtvtypes.h"
#include "string.h"
#include "stdio.h"
#include "xi64api.h"
/* project include files */
#include "ehddmgr_task.h"
#include "ehddmgr_int.h"


#define MODE_WRITE		(SAM_MODE_RDWR | SAM_MODE_CREATE | SAM_MODE_TRUNCATE)
#define MODE_READ		(SAM_MODE_READ )
#define ADIRENT 		( 0x10 )

#define eHDDMGR_NOTIFY(X,Y) {\
							if ( txCallbackFn != XNULL )\
							{\
								XDEBUG_HIGH_REPORT_2(0u,"CBFN X=%d::Y=%d",X,Y);\
								txCallbackFn(X,txCallbackdata,Y);\
							}\
						}	

#define EHDDMGR_SAMIF_WRITETOFILE(WRITEHANDLE,BUFFERPTR,BYTESTOWRITE) {\
								XLONG  bytes_written = 0;\
								stat = SAM_Write(eHDDMGR_SAMIF_CLIENTID, WRITEHANDLE,BUFFERPTR, BYTESTOWRITE, &bytes_written);\
								if ( stat != XSTATUS_OK ) XDEBUG_LOW_REPORT_1(0U,"Write Failed With stat = %d",stat);\
							}

#define EHDDMGR_SAMIF_READFROMFILE(READHANDLE,BUFFERPTR,BYTESTOREAD) {\
								XLONG  bytes_read = 0;\
								stat = SAM_Read(eHDDMGR_SAMIF_CLIENTID, READHANDLE,BUFFERPTR, BYTESTOREAD, &bytes_read);\
								if ( stat != XSTATUS_OK ) XDEBUG_LOW_REPORT_1(0U,"Read Failed With stat = %d",stat);\
							}

static eHDDMGR_FILE_TX_CB	txCallbackFn = (eHDDMGR_FILE_TX_CB)XNULL;

static XULONG				txCallbackdata = (XULONG)-1;	
static XBOOL 				bNeedtoStopTx = XFALSE;
static xtvfsStatusObject  	eHDDMGRFsStat;

static XCHAR transferBuffer[eHDDMGR_MAX_TX_CHUNK_SIZE+eHDDMGR_BUFFER_ALIGNMENT];

XDEBUG_DEFINE_FILE("eHDDMGR_SAMIf.c", IMPEXP_eHDDMGR);


PUBFUNC XSTATUS eHDDMGR_SAMIF_TerminateTransfer ( XBOOL bNeedToTerminate )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_TerminateTransfer);
	
	bNeedtoStopTx = bNeedToTerminate;

	return XSTATUS_OK;
}

PUBFUNC void eHDDMGR_SAMIF_RegisterNotifyFn ( eHDDMGR_FILE_TX_CB txCbFunc, XUSHORT txCbData )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_RegisterNotifyFn);

	txCallbackFn = txCbFunc;
	txCallbackdata = txCbData;
	XDEBUG_HIGH_REPORT_2(0u,"txCallbackFn=0x%x::txCallbackdata=0x%x",txCallbackFn,txCallbackdata);
}

/* This API is same as strrchr and is added since strrchr isn't part of the POSIX subset */
PRVFUNC XCHAR* eHDDMGR_SAMIF_StrrChr(const XCHAR* string, XCHAR identifier)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_StrrChr)

	XLONG len,pos;

	len = strlen((const char*)string);

	for ( pos = len-1; pos>=0; pos-- )
	{
		if ( string[pos] == identifier)
		{
			return ((XCHAR * ) &string[pos]);
		}
	}

	return XNULL;
}

PRVFUNC XBOOL eHDDMGR_SAMIF_IsDataFile(XCHAR * BPath)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_IsDataFile)
	XCHAR extn,*separator;
	XBOOL retVal = XFALSE;
	
	separator = eHDDMGR_SAMIF_StrrChr ( BPath, '.' );
	XJMP_GO(separator != XNULL);

	extn = *(separator+1);	
	if( (extn == 'x') || (extn == 'X') )
	{
		XDEBUG_HIGH_REPORT_0(0u, "Is a data file");
		retVal = XTRUE;
	}
	else if( (extn == 's') || (extn == 'S') )
	{
		XDEBUG_HIGH_REPORT_0(0u, "Is a stream file");
		retVal =  XFALSE;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_EAPIEXIT_1(0u, "eHDDMGR_SAMIF_IsDataFile retVal = %d", retVal);
	return retVal;	
}

PUBFUNC XSTATUS eHDDMGR_SAMIF_TransferFile ( XCHAR * srcPath, XCHAR * destPath )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_TransferFile)
	XSTATUS stat = XSTATUS_ERROR;
	XI64 file_size,pFileSize;;
	XLONG dummy;
	XULONG bytes_remaining,bytesToRead;
	XLONG read_handle,write_handle,newMode;
	XCHAR * readBuffer = XNULL;
	XBOOL isData;
	XI64 minOff,newOff;

	XDEBUG_EAPIENTER_2(0u, "eHDDMGR_SAMIF_transfer - START. srcpath = %s::destpath=%s",srcPath,destPath);
	
	bytesToRead = eHDDMGR_MAX_TX_CHUNK_SIZE;

	/* Determine if its a data file or a stream file */
	isData = eHDDMGR_SAMIF_IsDataFile(srcPath);
	newMode = MODE_READ | ( isData ? SAM_MODE_DFS : SAM_MODE_VFS );
	XDEBUG_HIGH_REPORT_1(0u,"newMode = %d", newMode);

	stat = SAM_Open(eHDDMGR_SAMIF_CLIENTID, srcPath, newMode, &pFileSize, &read_handle); 
	XERR_OK_GO(stat);

	stat = SAM_GetSize(eHDDMGR_SAMIF_CLIENTID,  read_handle, &file_size);
	XDEBUG_LOW_REPORT_1(0u, "source file_size = %d", file_size);
	XERR_OK_GO(stat);

	XI64GetLong(&file_size, &dummy, &bytes_remaining);
	XDEBUG_HIGH_REPORT_1(0u, "dummy = %d", dummy);
	XDEBUG_HIGH_REPORT_1(0u, "bytes_remaining = %d", bytes_remaining);

	/* 
	 * For copying a chopped & saved file to the external disk, a new seek should be 
	 * called in order to seek to the chopped offset and starting to write there 
	 * without allocation. To achieve this, getMinOffset & the seek API 
	 * calls are MUST. 
	 */

	stat = SAM_GetMinOffset ( eHDDMGR_SAMIF_CLIENTID, read_handle, &minOff );
	XERR_OK_GO(stat);
	
	XDEBUG_HIGH_REPORT_1(0u, "source folderPath = %s", srcPath);
	XDEBUG_LOW_REPORT_2(0u, "Source File open status = %d source read_handle = %d", stat, read_handle);
	
	XERR_CHECK_RAISE_S((transferBuffer != XNULL),stat,XSTATUS_ERROR);
		
	/* Determine if its a data file or a stream file */
	isData = eHDDMGR_SAMIF_IsDataFile(destPath);
	if ( isData )
	{
		newMode = MODE_WRITE | SAM_MODE_DFS;
		readBuffer = transferBuffer;
	}
	else if(!isData)
	{	
		/* align the buffer for stream file*/
		newMode = MODE_WRITE | SAM_MODE_VFS;	
		readBuffer = ( transferBuffer + eHDDMGR_BUFFER_ALIGNMENT) - \
									((unsigned long)transferBuffer%eHDDMGR_BUFFER_ALIGNMENT);
	}
	XDEBUG_HIGH_REPORT_1(0u,"newMode = %d", newMode);
	
	stat = SAM_Open(eHDDMGR_SAMIF_CLIENTID, destPath, newMode, &pFileSize, &write_handle);
	XERR_OK_GO(stat);

	stat = SAM_Seek(
					eHDDMGR_SAMIF_CLIENTID, 
					write_handle, 
					&minOff, 
					SAM_SEEK_MODE_SET_AFTER_END_NO_ALLOC, 
					&newOff );
	if ( stat != XSTATUS_OK )
	{
		XDEBUG_LOW_REPORT_1(0U,"Seek Failed With stat = %d",stat);
	}	
	XERR_OK_GO(stat);
	eHDDMGR_NOTIFY(E_eHDDMGR_FILE_TX_STARTED,0);	
	XDEBUG_HIGH_REPORT_1(0u, "Dest folderPath = %s", destPath);
	XDEBUG_HIGH_REPORT_2(0u, "Dest File open status = %d Dest write_handle = %d", stat, write_handle);

	XDEBUG_LOW_REPORT_2(0u, "Starting transfer of file %s Time = %u", srcPath, __TIME__);
	while ( bytes_remaining  && ( bNeedtoStopTx == XFALSE ))
	{
		if ( bytes_remaining <= bytesToRead )
		{
			bytesToRead = bytes_remaining;
			XDEBUG_HIGH_REPORT_0(0u, "bytes_remaining <= bytesToRead");
		}
		XDEBUG_HIGH_REPORT_0(0u, "Transfer of file in progress..." ); 
		XDEBUG_HIGH_REPORT_1(0u, "File Size in bytes yet to be transfered = %u\n",bytes_remaining);
		EHDDMGR_SAMIF_READFROMFILE(read_handle, readBuffer, bytesToRead);	
		XDEBUG_HIGH_REPORT_1(0u, "source file read status = %d", stat);
		XERR_OK_GO(stat);

		EHDDMGR_SAMIF_WRITETOFILE(write_handle, readBuffer, bytesToRead);
		XDEBUG_HIGH_REPORT_1(0u, "Dest file write status = %d", stat);
		XERR_OK_GO(stat);
		/*
		 *@@@@ALARMMMMMM.........Progress Notification Avoided to Speed up Transfer.
		 *Enable below line to send transfer progress if required
		 */
#if 0		
		eHDDMGR_NOTIFY(E_eHDDMGR_FILE_TX_PROGRESS,bytesToRead);	
#endif
		bytes_remaining -= bytesToRead;
	}
	
	if((stat == XSTATUS_OK) && ( 0 == bytes_remaining))
	{
		XDEBUG_LOW_REPORT_2(0u, "Transfer of file %s complete Time = %u", srcPath, __TIME__);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "Transfer of file %s incomplete", srcPath);
	}
	
	

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(0u, "Transfer status of %s is %d", srcPath, stat );
	stat |= SAM_Close(eHDDMGR_SAMIF_CLIENTID, read_handle);
	XDEBUG_HIGH_REPORT_2(0u, "Source File close status = %d source read_handle = %d", stat, read_handle);
	stat |= SAM_Close(eHDDMGR_SAMIF_CLIENTID, write_handle);
	XDEBUG_HIGH_REPORT_2(0u, "Dest File close status = %d source read_handle = %d", stat, write_handle);

	if ( stat == XSTATUS_OK )
	{
		eHDDMGR_NOTIFY(
				( bNeedtoStopTx ? E_eHDDMGR_FILE_TX_ABRUPTED: E_eHDDMGR_FILE_TX_COMPLETED),
				bytesToRead);
	}
	else
	{
		eHDDMGR_NOTIFY(E_eHDDMGR_FILE_TX_ERROR,bytesToRead);
	}
	stat |= (bytes_remaining ? XSTATUS_ERROR : XSTATUS_OK);
	/*Reset the value*/
	bNeedtoStopTx = XFALSE;	
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_transfer - END", stat);
	return stat;
}

PUBFUNC	XSTATUS	eHDDMGR_SAMIF_CreateDir ( XCHAR* destPath )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_CreateDir)
	XSTATUS stat = XSTATUS_ERROR;

	stat = SAM_MkDir(eHDDMGR_SAMIF_CLIENTID, destPath);
	
	XDEBUG_APIEXIT_1(0u, "SAM_MkDir return status = %d", stat);
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_SAMIF_GetDirSize ( XCHAR *srcPath, XI64* dirSize )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_GetDirSize)
	XSTATUS stat = XSTATUS_ERROR;	

	XERR_CHECK_RAISE_S(((dirSize != XNULL)||(srcPath != XNULL)),stat,XSTATUS_ERROR);

	stat = SAM_GetDirSize ( eHDDMGR_SAMIF_CLIENTID,srcPath,dirSize);

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_GetDirSize Status = %d", stat);
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_SAMIF_RetrieveFirstFileName ( XCHAR *dirPath, XCHAR *fileName )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_RetrieveFirstFileName)
	XSTATUS stat = XSTATUS_ERROR;	
	XCHAR 	searchPath[eHDDMGR_MAX_PATH_SIZE] = { 0 };

	XERR_CHECK_RAISE_S(((dirPath != XNULL)|| (fileName != XNULL)),stat,XSTATUS_ERROR);

	sprintf ( (char*)searchPath,"%s%s", dirPath, "\\*.*");
	stat = SAM_GFirst(eHDDMGR_SAMIF_CLIENTID,&eHDDMGRFsStat,searchPath );

	strcpy ( (char*)fileName, eHDDMGRFsStat.filename );
		
	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_RetrieveFirstFileName Status = %d", stat);
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_SAMIF_RetrieveNextFileName ( XCHAR *dirPath, XCHAR *fileName )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_RetrieveNextFileName)
	XSTATUS stat = XSTATUS_ERROR;	

	XERR_CHECK_RAISE_S((dirPath != XNULL) || (fileName != XNULL ),stat,XSTATUS_ERROR);

	stat = SAM_GNext(eHDDMGR_SAMIF_CLIENTID,&eHDDMGRFsStat);

	if ( stat != XSTATUS_OK )
	{
		*fileName = '\0';
	}
	else
	{
		strcpy ( (char*)fileName, eHDDMGRFsStat.filename );
	}
	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_RetrieveNextFileName Status = %d", stat);
	return stat;
}

PUBFUNC XSTATUS eHDDMGR_SAMIF_RetrieveDone ( void )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_RetrieveDone)
	XSTATUS stat = XSTATUS_ERROR;	

	stat = SAM_GDone(eHDDMGR_SAMIF_CLIENTID,&eHDDMGRFsStat);

	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_RetrieveDone Status = %d", stat);
	return stat;	
}

PUBFUNC XSTATUS eHDDMGR_SAMIF_RemoveDir ( XCHAR *dirPath )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_RemoveDir)
	XSTATUS stat = XSTATUS_OK;	

	XERR_CHECK_RAISE_S((dirPath != XNULL),stat,XSTATUS_ERROR);

	stat = SAM_RmDir(eHDDMGR_SAMIF_CLIENTID,dirPath);

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_RemoveDir Status = %d", stat);
	return stat;	
}




#if 0
PRVFUNC XSTATUS eHDDMGR_SAMIF_CompareFile(XCHAR * APath, XCHAR * BPath)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_SAMIF_CompareFile)
	XSTATUS stat = XSTATUS_ERROR;
	XI64 file_size;
	XLONG dummy1;
	XI64 file_size2;
	XLONG dummy2;
	XULONG bytes_remaining;
	XULONG fsize1;
	XULONG fsize2;
	XBOOL isData;

	XDEBUG_EAPIENTER_0(0u, "eHDDMGR_SAMIF_compare - START");	

	bytesToRead = eHDDMGR_MAX_TX_CHUNK_SIZE;
	memset(cmpBuffer, 0, eHDDMGR_MAX_TX_CHUNK_SIZE );
	memset(readBuffer, 0, eHDDMGR_MAX_TX_CHUNK_SIZE );

	isData = eHDDMGR_SAMIF_IsDataFile(APath);
	if(isData)
	{
		stat = SAM_Open(eHDDMGR_SAMIF_CLIENTID, APath, MODE_READ | SAM_MODE_DFS, 0, &read_handle); 
	}
	else if(!isData)
	{	
		/* align the buffer for stream file*/
		readBuffer = (readBuffer+eHDDMGR_BUFFER_ALIGNMENT) - ((unsigned long)readBuffer%eHDDMGR_BUFFER_ALIGNMENT);
		stat = SAM_Open(eHDDMGR_SAMIF_CLIENTID, APath, MODE_READ | SAM_MODE_VFS, 0, &read_handle); 
	}	
	
	XDEBUG_LOW_REPORT_2(0u, "Source File open status = %d source read_handle = %d", stat, read_handle);
	XERR_OK_GO(stat);
	
	stat = SAM_GetSize(eHDDMGR_SAMIF_CLIENTID,  read_handle, &file_size);
	XI64GetLong(&file_size, &dummy1, &fsize1);
	XDEBUG_LOW_REPORT_1(0u, "source file_size = %d", fsize1);
	XERR_OK_GO(stat);

	isData = eHDDMGR_SAMIF_IsDataFile(BPath);
	if(isData)
	{
		stat = SAM_Open(eHDDMGR_SAMIF_CLIENTID, BPath, MODE_READ | SAM_MODE_DFS, 0, &read_handle2);
	}
	else if(!isData)
	{	
		/* align the buffer for stream file*/
		cmpBuffer = (cmpBuffer+eHDDMGR_BUFFER_ALIGNMENT) - ((unsigned long)cmpBuffer%eHDDMGR_BUFFER_ALIGNMENT);
		stat = SAM_Open(eHDDMGR_SAMIF_CLIENTID, BPath, MODE_READ | SAM_MODE_VFS, 0, &read_handle2);
	}		
	
	XDEBUG_LOW_REPORT_2(0u, "Dest File open status = %d Dest read_handle = %d", stat, read_handle2);
	XERR_OK_GO(stat);
	
	stat = SAM_GetSize(eHDDMGR_SAMIF_CLIENTID,  read_handle2, &file_size2);
	XI64GetLong(&file_size, &dummy2, &fsize2);
	XDEBUG_LOW_REPORT_1(0u, "Dest file_size = %d", fsize2);
	XERR_OK_GO(stat);
	
	XDEBUG_LOW_REPORT_2(0u, "source file_size = %d dest file_size = %d", fsize1, fsize2);
	if(fsize1 != fsize2){
		stat = XSTATUS_ERROR;
		XDEBUG_LOW_REPORT_2(0u, "Difference in file sizes. source file_size = %d dest file_size = %d", fsize1, fsize2);
		XERR_OK_GO(stat);
	}

	bytes_remaining = fsize1;

	while (bytes_remaining)
	{
		if(bytes_remaining <= bytesToRead)
		{
			bytesToRead = bytes_remaining;
		}
		stat = read(read_handle, cmpBuffer, bytesToRead);	
		XDEBUG_LOW_REPORT_1(0u, "source file read status = %d", stat);
		stat = read(read_handle2, readBuffer, bytesToRead);
		XDEBUG_LOW_REPORT_1(0u, "dest file read status = %d", stat);
		bytes_remaining -= bytesToRead;
		if(memcmp(cmpBuffer, readBuffer, bytesToRead) != 0)
		{
			stat = XSTATUS_ERROR;
			XDEBUG_LOW_REPORT_0(0u, "Difference in file contents");
			XDEBUG_LOW_REPORT_0(0u, "Printing source file contents");
			//CTM_Dump(cmpBuffer, bytesToRead);
			XDEBUG_LOW_REPORT_0(0u, "Printing dest file contents");
			//CTM_Dump(readBuffer, bytesToRead);
			XERR_OK_GO(stat);
		}
		else if(memcmp(cmpBuffer, readBuffer, bytesToRead) == 0){
			XDEBUG_LOW_REPORT_0(0u, "Two files are the same");
		}
		return stat;
	}
	stat = SAM_Close(eHDDMGR_SAMIF_CLIENTID, read_handle);
	XDEBUG_LOW_REPORT_2(0u, "Source File close status = %d source read_handle = %d", stat, read_handle);
	XERR_OK_GO(stat);
	stat = SAM_Close(eHDDMGR_SAMIF_CLIENTID, read_handle2);
	XDEBUG_LOW_REPORT_2(0u, "Dest. File close status = %d dest. read_handle = %d", stat, read_handle2);

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "eHDDMGR_SAMIF_CompareFile - END", stat);
	return stat;
}

#endif

