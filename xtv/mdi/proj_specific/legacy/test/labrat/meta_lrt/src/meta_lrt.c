#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "porting.h"
#include "optv_lrt.h"
#include "meta_def.h"
#include "meta_lrt.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "xtvtypes.h"

#define XTV_STANDARD		/* required by (some versions of) xtvfsapi.h */

#include "xtvfsapi.h"

#ifndef META_NON_DEBUG
#define FILE_NAME			"legacy_lrt.c"
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif
	
/******************** MODULE-LEVEL DATA **************************************/

/* Global parameters use at record time */
static XULONG  packetNumber	    = 0;
static XULONG  offsetmsec		= 0;

/* Global parameters use at record time */
static XULONG packetNumberPlayTime = 0;


/******************** GLOBAL FUNCTIONS ***************************************/

/*===========================================================================*/

/*===========================================================================*/
void MetaLrtPacketNumberPlusOffsetForPECM   (META_PACKET_NUM  hopPacket,
											 XULONG           lastPacket,
											 XULONG           lastTime,											 
											 XULONG           *updatedLastPacket,
											 XULONG           *updatedTime,
											 NDS_BYTE   	 *pPacketNumber)
{
	META_PACKET_NUM		packNum;
	XLONG				high;
	XULONG              timeToAdd;

	high=0;
	
	
/* Update the packetNumber (add the hopPacket value)*/
  //XI64SetLong(&packNum,0,packetNumber);
	XI64SetLong(&packNum,0,lastPacket);
	XI64Add(&packNum, &packNum, &hopPacket);
	XI64GetLong(&packNum, &high, &packetNumber);
	XI64GetLong(&packNum, &high, updatedLastPacket);


	/* updating the packet, assuming 5 mbs is the rate  so the number of packet per second is 3324  */
	/*We should update the global time  */
	timeToAdd=hopPacket.DontUseIt[0] * 0.3;
	offsetmsec=offsetmsec+timeToAdd;
	*updatedTime=lastTime+timeToAdd;


	META_PRINT_3(moduleDebug,
				 "MetaLrtPacketNumberPlusOffsetForPECM packetNumber=%u hopPacket=%u pPacketNumber=%u ",
				 packetNumber,
				 hopPacket,
				 packNum);
/*Convert packet Number (int format) to MSB format and return it in char buffer*/
	MetaUtlIntToMsb(&packNum, pPacketNumber, sizeof(META_PACKET_NUM));


}

/*===========================================================================*/
void MetaLrtConvertIntToMSB	(META_PACKET_NUM  packetNumberToConvert,
							 NDS_BYTE   	 *pPacketNumber)
{
	/*Convert packet Number (int format) to MSB format and return it in char buffer*/
	MetaUtlIntToMsb(&packetNumberToConvert, pPacketNumber, sizeof(META_PACKET_NUM));

}				

/*===========================================================================*/
void MetaLrtResetIterator ()
{
	/* Reset packet number and time */
	packetNumber	     = 0;
	offsetmsec			 = 0;
	packetNumberPlayTime = 0;
}

/*===========================================================================*/
META_STATUS MetaLrtCallMetaSetPlaybackPacketNumber(
											META_CONTEXT		contextHandle,
											META_PACKET_NUM     hopPacket,
										    XULONG              stopLimitPkt,
											META_PACKET_NUM     pktNumer,											
											int					direction,
											int					stopItPkt,
											META_PACKET_NUM		*pUpdatedPkt)
{
	int				i;
	int				status;
	META_HEX64		hex64Buffer;
	META_HEX64		hex64Buffer2;
	META_PACKET_NUM stopLimitPktNum;
	XLONG           high;
	high=0;

	XI64SetLong(&stopLimitPktNum,high,stopLimitPkt);
	if(direction==1)
	{
		if(!XI64GE(&stopLimitPktNum,&pktNumer))
		{
			META_PRINT_3(
						moduleDebug,
						"MetaLrtCallMetaSetPlayBackPacketNumbet con=%#x pktNum=%s is bigger then stopPkt=%s ",
						contextHandle,
						MetaUtlXi64ToHex(pktNumer, hex64Buffer),
						MetaUtlXi64ToHex(stopLimitPktNum, hex64Buffer2));
						return META_FAILURE;
		}
	}
	else
	{
		if(!XI64GE(&pktNumer,&stopLimitPktNum))
		{
			META_PRINT_3(
						moduleDebug,
						"MetaLrtCallMetaSetPlayBackPacketNumbet con=%#x stopPkt=%s is bigger then pktNum=%s ",
						contextHandle,
						MetaUtlXi64ToHex(stopLimitPktNum, hex64Buffer),
						MetaUtlXi64ToHex(pktNumer, hex64Buffer2));
						return META_FAILURE;
		}

	}

	
	XI64Set(pUpdatedPkt, &pktNumer);

	/*for ( i=0; i<iterationNum; i++ )*/
	
	if(direction==1)
	{
			
		while(XI64GE(&stopLimitPktNum,pUpdatedPkt))
		{			
			if(XI64Equal(&stopLimitPktNum,pUpdatedPkt))
			{
				status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
				if(status!= META_SUCCESS)
				{
					return status;
				}
				break;
			}			
			XI64Add(pUpdatedPkt, pUpdatedPkt, &hopPacket);
			if(stopItPkt && (XI64GE(pUpdatedPkt,&stopLimitPktNum)))
			{
				XI64Set(pUpdatedPkt, &stopLimitPktNum);
				status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
				if(status!= META_SUCCESS)
				{
					return status;
				}
				break;
			}
			status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
			if(status!= META_SUCCESS)
			{
				return status;
			}
			
		}
		

	}
	else
	{
		
		while(XI64GE(pUpdatedPkt,&stopLimitPktNum))
		{
			/*if(XI64Equal(&stopLimitPktNum,pUpdatedPkt))
			{
				status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
				if(status!= META_SUCCESS)
				{
					return status;
				}
				break;
			}*/
			XI64Sub(pUpdatedPkt, pUpdatedPkt, &hopPacket);
			if(XI64Negative(pUpdatedPkt))
			{

				XI64SetLong(pUpdatedPkt,0,0);
				status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
				if(status!= META_SUCCESS)
				{
					return status;
				}
				break;				
			}
			if(stopItPkt && (XI64GE(&stopLimitPktNum,pUpdatedPkt)))
			{
				XI64Set(pUpdatedPkt, &stopLimitPktNum);
				status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
				if(status!= META_SUCCESS)
				{
					return status;
				}
				break;
			}
			
			status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
			if(status!= META_SUCCESS)
			{
				return status;
			}
			
		}
	}		
		
	/*status=MetaSetPlaybackPacketNumber(contextHandle,*pUpdatedPkt);
	if(status!= META_SUCCESS)
	{
		return status;
	}*/
		/* one ms sleep */
//		NDS_OS_Time_Delay(10);
	return META_SUCCESS;
}
