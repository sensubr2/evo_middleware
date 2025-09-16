#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "optv_lrt.h"
#include "meta_def.h"
#include "legacy_lrt.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "xtvtypes.h"

#define XTV_STANDARD		/* required by (some versions of) xtvfsapi.h */

#include "xtvfsapi.h"

#ifndef META_NON_DEBUG
#define FILE_NAME			"legacy_lrt.c"
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif


static	char c		= '\0'	;
static	int  num	;
static	int  clear	=0		;
static	int  scramble	=1000		;
static	char result[12]		;

static  convert(int num, char b[12]);

/*===========================================================================*/
META_STATUS MetaStartRecord_Lrt	(int/*char**/					number,
								 XCONNECTION		    connectionHandle,
								 META_PACKET_NUM		appendOffset,
								 META_TIME				cycleTime,
							     META_CONTEXT		   *pContextHandle)


{
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif

	/* Convert the directory handle to number (int type)*/
	//num		= number;
	//if (number==1)
	//{
	//	/* if not append increment the directory */
	//	if(XI64Equal0(&appendOffset) == XTRUE)
	//	{
	//		clear++;
	//	}
	//	memset(result,0,12);
	//	convert(clear,result);	
	//}
	//else
	//{	
	//	/* if not append increment the directory */
	//	if(XI64Equal0(&appendOffset) == XTRUE)
	//	{
	//		scramble++;
	//	}
	//	memset(result,0,12);
	//	convert(scramble,result);	
	//}
		
	memset(result,0,12);
	convert(number,result);	

	META_PRINT_4(moduleDebug,
				 "MetaStartRecord_Lrt num=%u xcon=%u pkt=%s result=%s",
				 number,
				 connectionHandle,
				 MetaUtlXi64ToHex(appendOffset, hex64Buffer),
				 result);

	/* Creates a subdirectory unless it is append*/
	if(XI64Equal0(&appendOffset) == XTRUE)
	{
		XTVFS_MkDir(&result);
	}
    /*   XTVFS_MkDir(directory);*/
	/* Call the Function with the new directory handle */
    return MetaStartRecord(&result            /* directory*/ ,
	   					    connectionHandle,
						    appendOffset,
						    cycleTime,
						    pContextHandle);
	   
}


/*===========================================================================*/
META_STATUS MetaSavePmtData_Lrt	(META_CONTEXT			contextHandle,
								 const char			    *pPmtData,
								 int					dataLength,
							     META_PACKET_NUM		startPacketNumber)

{
	META_HEX64					hex64Buffer;
	META_PRINT_4(moduleDebug,
				 "MetaSavePmtData_Lrt contextHandle=%u pPmtData=%s dataLength=%u startPacketNumber=%s",
				 contextHandle,
				 pPmtData,
				 dataLength,
				 MetaUtlXi64ToHex(startPacketNumber, hex64Buffer));
	/* Labrat does not support (void *) type so we add a cast */
	return MetaSavePmtData(				contextHandle,
						  (const void *)pPmtData,
										dataLength,
										startPacketNumber);
}

/*===========================================================================*/
META_STATUS MetaStartPlayback_Lrt	(int					number,
									 XCONNECTION			connectionHandle,
									 META_CONTEXT		   *pContextHandle)


{
	/* Convert the directory handle to number (int type)*/
	num		= number;
	memset(result,0,12);
    convert(num,result);	
    printf("res=%s c=%d", result, c);

	/* Creates a subdirectory */
	XTVFS_MkDir(&result);
	
	/* Call the Function with the new directory handle */
   return MetaStartPlayback(&result,
	   					     connectionHandle,
							 pContextHandle);
	   
}
/*===========================================================================*/
/* OM*/
/*
META_STATUS MetaStartPlayback_Lrt	(const char			*directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle)
{

    return MetaStartPlayback(directoryHandle,
	   					  connectionHandle,
						  pContextHandle);
	   
}
*/

/*===========================================================================*/
//Modification for the buffer 
META_STATUS MetaRegPlayPmtNotify_Lrt(META_FN_PMT_NOTIFY_LRT		  fnPmtNotify)

{
	return MetaRegPlayPmtNotify	((META_FN_PMT_NOTIFY)fnPmtNotify);
}


/*===========================================================================*/
META_STATUS MetaSrvGetDuration_Lrt	(int					directory_lrt,
									 META_TIME			   *pDuration)
{

	/* Convert the directory handle to number (int type)*/
	num		= directory_lrt;
	memset(result,0,12);
    convert(num,result);	

	/* Call the Function with the new directory handle */
    return MetaSrvGetDuration(&result,pDuration);

}

/*===========================================================================*/
META_STATUS MetaSrvConvertFileOffset_Lrt(int        	  directory_lrt,
										 META_TIME		  timeOffset,
										 int			  fromStart,
										 META_PACKET_NUM *pPacketOffset)

{

	/* Convert the directory handle to number (int type)*/
	num		= directory_lrt;
	memset(result,0,12);
    convert(num,result);	

	/* Call the Function with the new directory handle */
    return MetaSrvConvertFileOffset(&result,timeOffset,fromStart,pPacketOffset);

}

/*===========================================================================*/
static convert(int num, char b[12])
{

	int			i		;
	int			count	;
	char		a[12]	;
	char	   _a[12]	;

	memset(a,0,12);

	/* Add before the directory /NDS/ */
	ForwardSlashify(a,_a);

	i		= 11;
	count	= 0 ;
 
	while (num != 0)
	{
		_a[i] = '0'+ (num % 10);
		num /= 10;
		count++;
		i--;
	}
 
	memcpy(b, _a + 12 - count, count);
	
	b[count]='\0';
	
}
