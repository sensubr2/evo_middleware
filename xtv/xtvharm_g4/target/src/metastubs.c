
#include "meta_def.h"
#include "meta_rpl.h"

#define	_GROUP_ID_           XDEBUG_G_HARM
#define	_FILE_NAME_          "metastubs.c"

META_STATUS MetaRecordPlayInit	(void)
{return (META_STATUS)0;}

META_STATUS MetaRegPlayPmtNotify	(META_FN_PMT_NOTIFY			fnPmtNotify)
{

#ifdef WIN32 
    DUMMY_USE(((void*)(fnPmtNotify == 0)));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaRegPlayRangeNotify	(META_FN_RANGE_NOTIFY		fnRangeNotify)
{

#ifdef WIN32 
    DUMMY_USE(((void*)(fnRangeNotify == 0)));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaRegPlayCutNotify	(META_FN_CUT_NOTIFY			fnCutNotify)
{

#ifdef WIN32 
    DUMMY_USE(((void*)(fnCutNotify == 0)));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaRegRecordErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{

#ifdef WIN32 
    DUMMY_USE(((void*)(fnErrorNotify==0))); 
#endif
	return (META_STATUS)0;
}

META_STATUS MetaRegPlayErrorNotify	(META_FN_ERROR_NOTIFY		fnErrorNotify)
{

#ifdef WIN32 
    DUMMY_USE(((void*)(fnErrorNotify==0)));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaStartRecord	(META_FILE_DIR			directoryHandle,
							 XCONNECTION			connectionHandle,
							 META_PACKET_NUM		appendOffset,
							 META_TIME				cycleTime,
							 META_CONTEXT		   *pContextHandle)
{

#ifdef WIN32 
    DUMMY_USE(((void*)directoryHandle,
			  connectionHandle,
			  appendOffset,
			  cycleTime,
			  pContextHandle));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaStartPlayback	(META_FILE_DIR			directoryHandle,
								 XCONNECTION			connectionHandle,
								 META_CONTEXT		   *pContextHandle)
{
#ifdef WIN32 
    DUMMY_USE(((void*)directoryHandle,
			   connectionHandle,
			   pContextHandle));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaSavePmtData	(META_CONTEXT			contextHandle,
							 const void			   *pPmtData,
							 int					dataLength,
							 META_PACKET_NUM		startPacketNumber)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
			   pPmtData,
			   dataLength,
			   startPacketNumber.DontUseIt[0]));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaSetPlaybackPacketNumber	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		packetNumber)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
			   packetNumber.DontUseIt[0]));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaConvertTime	(META_CONTEXT			contextHandle,
							 int					timeOrigin,
							 META_TIME				timeOffset,
							 META_TIME			   *pNewTime,
							 META_PACKET_NUM	   *pPacketNumber)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
			   timeOrigin,
			   timeOffset,
			   pNewTime,
			   pPacketNumber));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaSetPlaybackTime	(META_CONTEXT			contextHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
	            timeOrigin,
	            timeOffset,
	            pNewTime,
	            pPacketNumber));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaRequestPlaybackRange	(META_CONTEXT			contextHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
                rangeStart,
                rangeLength.DontUseIt[0]));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaGetPlaybackPosition	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pCurrentPacketNumber,
									 META_TIME			   *pCurrentTime)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
			   pCurrentPacketNumber,
               pCurrentTime));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaReportPlaybackSpeed	(META_CONTEXT			contextHandle,
									 int					playbackSpeed)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
	           playbackSpeed));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaRecordCutByPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 META_TIME			   *pTime)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,
			   packetNumber,
			   pTime));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaStopRecord	(META_CONTEXT			contextHandle)
{
#ifdef WIN32     
    DUMMY_USE(((void*)contextHandle)); 
#endif
	return (META_STATUS)0;
}

META_STATUS MetaStopPlayback	(META_CONTEXT			contextHandle)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaContextStat	(META_CONTEXT		contextHandle,
							 int				fullStat)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle,fullStat));
#endif
	return (META_STATUS)0;
}


#ifdef META_BUILD_IFRAME_DSS
/*--------------------------------------I Frames Stubs---------------------------*/
META_STATUS MetaSetPlaybackIFrameTime	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_PACKET_TIME	   *pPacketTime)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle, timeOrigin, timeOffset, pPacketTime));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaSetPlaybackTimeByType	(META_CONTEXT			contextHandle,
										 int					timeOrigin,
										 META_TIME				timeOffset,
										 META_ENTRY_TYPE		type,
										 META_ENTRY			   *pEntry)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle, timeOrigin, timeOffset, type, pEntry));
#endif
	return (META_STATUS)0;
}


META_STATUS MetaGetNextIFrames		(META_CONTEXT			contextHandle,
									 unsigned int			requestedIFrameCount,
									 META_PACKET_TIME	   *pIFrameArray,
									 unsigned int		   *pReturnedIFrameCount)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle, requestedIFrameCount, pIFrameArray, pReturnedIFrameCount));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaGetNextEntriesByType	(META_CONTEXT			contextHandle,
										 unsigned int			requestedEntryCount,
										 META_ENTRY_TYPE		type,
										 META_CONDITION         condition,
										 int                    timeOrigin,
										 META_TIME              timeOffset,
										 META_ENTRY			   *pEntryArray,
										 unsigned int		   *pReturnedEntryCount)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle, requestedEntryCount, type, condition, timeOrigin, timeOffset, pEntryArray, pReturnedEntryCount));
#endif
	return (META_STATUS)0;
}

META_STATUS MetaGetPreviousIFrames	(META_CONTEXT			contextHandle,
									 unsigned int			requestedIFrameCount,
									 META_PACKET_TIME	   *pIFrameArray,
									 unsigned int		   *pReturnedIFrameCount)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle, requestedIFrameCount, pIFrameArray, pReturnedIFrameCount));
#endif
	return (META_STATUS)0;
}


META_STATUS MetaGetPreviousEntriesByType	(META_CONTEXT			contextHandle,
											 unsigned int			requestedEntryCount,
											 META_ENTRY_TYPE		type,
											 META_CONDITION         condition,
										     int                    timeOrigin,
										     META_TIME              timeOffset,
											 META_ENTRY			   *pEntryArray,
											 unsigned int		   *pReturnedEntryCount)
{
#ifdef WIN32 
    DUMMY_USE(((void*)contextHandle, requestedEntryCount, type, condition, timeOrigin, timeOffset, pEntryArray, pReturnedEntryCount));
#endif
	return (META_STATUS)0;
}

#endif /* META_BUILD_IFRAME_DSS */
/*--------------------------------------End of I Frames Stubs---------------------------*/






