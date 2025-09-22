#include <string.h>
//#include <ctype.h> 		/* for isspace */
#include "xdebug_ng.h"
//#include "so_api.h"
#include "plo_api.h"
#include "playlist_engine.h"
//#include "xdebug_ng.h"
#include "ple_config.h"
#include "xtvlite.h"
XDEBUG_DEFINE_FILE(__FILE__,HARM)
//#include "so_api.h" //TODO include this file somewere
/*TBD - should be under define for testing only*/
//#define MAX_FILE_LINE (256)
 /* string to pass the playlist in the file locator */
//#define PLAYLIST_HANDLE_STR "playlist_handle"

//XDEBUG_DEFINE_FILE(__FILE__,HARM)
#ifndef DSS_PLATFORM
#define COREDriverDebug printf
#endif

#define MAX_XCON_PL_PAIR 2

extern XULONG total_ms; //dsm_dummy.c
PL_ID pl_handles[MAX_XCON_PL_PAIR];
SO_HANDLE so_handles[MAX_XCON_PL_PAIR];
int running_index = -1;

XAD_DATA xads[MAX_XCON_PL_PAIR];

PKGFUNC void PLE_TEST_Init(void)
{
	int i;
	for (i=0; i<MAX_XCON_PL_PAIR; ++i)
	{pl_handles[i] = ILLEGAL_PL_ID; so_handles[i] = ILLEGAL_SO_HANDLE;}
}
/******************************************************************************/
PKGFUNC void PLE_TEST_Store(XCONNECTION xCon, PL_ID pl_id)
{
	XDEBUG_DEFINE_FUNC(PLE_TEST_Store)
	int i = 0;	
	XDEBUG_ASSERT(xCon);
	while (i<MAX_XCON_PL_PAIR)
	{
		if (xads[i].xCon==xCon)
		{
			xads[i].pl_id = pl_id;
			XDEBUG_HIGH_REPORT_2(0u, "Reset handle to %d on xCon %d", pl_id, xCon);
			break;
		}
		if ((XCONNECTION)0==xads[i].xCon)
		{
			xads[i].xCon = xCon;
			xads[i].pl_id = pl_id;
			XDEBUG_HIGH_REPORT_2(0u, "Set handle to %d on xCon %d", pl_id, xCon);
			break;
		}
		++i;
	}
	if (ILLEGAL_PL_ID==pl_id)
	{
		xads[i].xCon = (XCONNECTION)0;
		XDEBUG_HIGH_REPORT_1(0u, "Delete xCon-PL pair on xCon %d", xCon);
	}
	
}

PKGFUNC XBOOL PLE_TEST_IsRB(PL_ID pl_id)
{
	SO_HANDLE so_handle;
	XUSHORT so_type;
	XSTATUS status;
	if (pl_id==ILLEGAL_PL_ID)
	{
		return XFALSE;
	}
	status = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
	XDEBUG_ASSERT(XSTATUS_OK==status);
	status = SO_GetType(so_handle, &so_type);
	XDEBUG_ASSERT(XSTATUS_OK==status);
	return (so_type & SO_RECORD);
}

PKGFUNC void PLE_TEST_GetPLID(XCONNECTION xCon, PL_ID *ppl_id)
{
	XDEBUG_DEFINE_FUNC(PLE_TEST_GetPLID)
	int i = 0;
	XDEBUG_ASSERT(xCon);
	while (i<MAX_XCON_PL_PAIR){
		if (xads[i].xCon==xCon)
		{
			*ppl_id = xads[i].pl_id;
			XDEBUG_ASSERT(*ppl_id!=ILLEGAL_PL_ID);
			break;
		}
		++i;
	}

	if (i==MAX_XCON_PL_PAIR)
	{
		XDEBUG_ERROR_1(0u, "No pl_id found in storage for xcon %d", xCon);
		*ppl_id = ILLEGAL_PL_ID;
	}
	XDEBUG_HIGH_REPORT_2(0u, "Returning pl_id %d for xCon %d", *ppl_id, xCon);
}

PUBFUNC void PLE_HarmTestFunc(char *test_name) {
		COREDriverDebug("PLE_HarmTestFunc(): \"%s\" test not supported",		test_name);
		return;
}

void PLE_TEST_GetGlobalHandle(PL_ID *pHandle)
{
	XDEBUG_DEFINE_FUNC(PLE_TEST_GetGlobalHandle)
	if (running_index<0)
		*pHandle = ILLEGAL_PL_ID;
	else
		*pHandle = pl_handles[running_index];
	XDEBUG_HIGH_REPORT_1(0u, "PLE_TEST_GetGlobalHandle return %d", *pHandle);
}

void PLE_TEST_SetGlobalHandle(PL_ID handle)
{
	XDEBUG_DEFINE_FUNC(PLE_TEST_SetGlobalHandle)
	/*clean up if set to illegal*/
	
	if (handle==ILLEGAL_PL_ID )
	{
		XDEBUG_ASSERT(running_index>=0);
		if (pl_handles[running_index]!=ILLEGAL_PL_ID)
		{
			PLO_DeletePlaylist(pl_handles[running_index]);
		}
		pl_handles[running_index] = handle;
		--running_index;
	}
	else {
		pl_handles[++running_index] = handle;
	}
	//pGlobalCurrentHandle = (handle==ILLEGAL_PL_ID)?NULL:&GlobalRunHandle;
	XDEBUG_HIGH_REPORT_1(0u, "PLE_TEST_SetGlobalHandle to %d", handle);
}


PKGFUNC void PLE_TEST_GetInitialPlaylist(PL_ID *ppl_id, PL_TYPE pl_type, XUCHAR *fileName)
{
	XDEBUG_DEFINE_FUNC(PLE_TEST_GetInitialPlaylist)
	SO_ENTRY item;
	SO_ENTRY_ID id;
	SO_TYPE_LOCATOR so_locator;
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
	PL_ID pl_id = ILLEGAL_PL_ID;
	PL_TYPE ex_pl_type;
	XSTATUS status;
	if (running_index>=0)
	{
		*ppl_id = pl_handles[running_index];
		if (PLE_TEST_IsRB(*ppl_id)) // going to play
		//who will update the pl type??? xltask on  play open message
		{
			return;
		}//else
		if (strncmp(fileName, RB_FILENAME, 2)==0) //just opened a record! 
		{
			XDEBUG_ASSERT_ZERO("Should not get here");
			return;
		}		//else
		status = PLO_GetPlaylistType(*ppl_id, &ex_pl_type);
		XDEBUG_ASSERT(status==XSTATUS_OK);
		XDEBUG_ASSERT(ex_pl_type==pl_type);
		//*ppl_id = pl_id;		
		XDEBUG_HIGH_REPORT_1(0u, "return handle %d", *ppl_id);
		return;
	}
	++running_index;
	DsmUtils_ResetChannel(&so_locator.dsm_channel);
	switch (pl_type) { // TODO mix up :)
		case E_PL_LIVE:
			so_locator.so_type = SO_LIVE;
			strncpy((char*)so_locator.dsm_file.file_name, RB_FILENAME, SO_MAX_FILE_NAME);
			SO_Create(&so_locator, &so_handles[running_index]); //todo status
			item.item_type = E_SO_ITEM_TYPE_LIVE;
			strncpy(item.p_filename, RB_FILENAME, SO_MAX_FILE_NAME);
			item.in_pts.high = PTS_NOT_INITIALIZED_HIGH; //instead of 0;
			item.in_pts.low = PTS_NOT_INITIALIZED_LOW; //was 0;
			item.out_pts.high = PTS_NOT_INITIALIZED_HIGH;
			item.out_pts.low = PTS_NOT_INITIALIZED_LOW;
			item.in_time_offset = 0;
			item.out_time_offset = ILLEGAL_END_TIME;
			item.adUCRID = ILLEGAL_AD_ID;
			item.duration = ILLEGAL_DURATION;
			SO_AddEntry(so_handles[running_index], &item, &id); //// !!!!!!
			break;
		case E_PL_PLAY:
			so_locator.so_type = SO_PLAY;
			strncpy((char*)so_locator.dsm_file.file_name, fileName, SO_MAX_FILE_NAME);
			SO_Create(&so_locator, &so_handles[running_index]);
			
			item.item_type = E_SO_ITEM_TYPE_PLAYBACK;
			strcpy(item.p_filename, fileName);
			item.in_pts.high = 0;
			item.in_pts.low = 0;
			item.out_pts.high = PTS_NOT_INITIALIZED_HIGH;
			item.out_pts.low = PTS_NOT_INITIALIZED_LOW;
			item.in_time_offset = 0;
			item.out_time_offset = SO_UNLIMITED_FILE_SIZE;
			item.adUCRID = ILLEGAL_AD_ID;
			SO_AddEntry(so_handles[running_index], &item, &id);
			break;
		default:
			COREDriverDebug("PLE_TEST_GetInitialPlaylist: playlist type %d not supported!", pl_type);
			return;
	}
	PLO_CreatePlaylist(so_handles[running_index], pl_type, &pl_handles[running_index]);
	XDEBUG_HIGH_REPORT_2(0u, "playlist %d created [%d]", pl_handles[running_index], running_index);
	*ppl_id = pl_handles[running_index];
}
/*===========================================================================*/

#if 0
PKGFUNC void PLE_TEST_GetInitialRbPlaylist(XUCHAR *fileName)
{
	/*char plfname[50];
	int sep = (XUCHAR*)strchr(fileName, '\\') - fileName;*/
	SO_ENTRY item;
	SO_ENTRY_ID id;
	SO_TYPE_LOCATOR so_locator;
	so_locator.so_type = SO_RECORD;
	//todo assert gSoHandle
	//gSoRbHandle = gSoHandle;
	storeLiveHandle = GlobalRunHandle;
	DsmUtils_ResetChannel(&so_locator.dsm_channel);
	strcpy((char*)so_locator.dsm_file.file_name, fileName);
	SO_Create(&so_locator, &gSoRbHandle);  // WATCHOUT!!!!!
	
	PLO_CreatePlaylist(gSoRbHandle, E_PL_PLAY, &GlobalRBHandle);	

	item.item_type = E_SO_ITEM_TYPE_PLAYBACK;
	strcpy(item.p_filename, fileName);
	
	item.out_pts.high = PTS_NOT_INITIALIZED_HIGH;
	item.out_pts.low = PTS_NOT_INITIALIZED_LOW;
	item.in_pts.high = PTS_NOT_INITIALIZED_HIGH;
	item.in_pts.low = PTS_NOT_INITIALIZED_LOW;
	item.in_time_offset = 0;
	item.out_time_offset = SO_UNLIMITED_FILE_SIZE;
	item.adUCRID = ILLEGAL_AD_ID;
	item.duration = ILLEGAL_DURATION;
	SO_AddEntry(gSoRbHandle, &item, &id);
}
#endif
PKGFUNC void PLE_TEST_UpdateRbPlaylistStart(XULONG out_pts, XULONG out_offset)
{
	PL_ID pl_id = ILLEGAL_PL_ID;
	SO_HANDLE so_handle;
	SO_ENTRY *pEnt;
	SO_ENTRY ent;
	SO_PTS so_pts;
	XULONG out_offset_tmp;
	so_pts.high = 0;
	so_pts.low = out_pts;
	out_offset_tmp = 0; //, in_offset_tmp = 0;
	COREDriverDebug("PLE_TEST_UpdateRbPlaylistStart on handle %u set out_pts = 0x%08x, offset = %u", 
									pl_id, out_pts, out_offset);
	PLE_TEST_GetGlobalHandle(&pl_id);
	XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
	XDEBUG_ASSERT(PLE_TEST_IsRB(pl_id));
	PLO_GetSoHandleFromPlId(pl_id, &so_handle);
	pEnt = PLO_GetFirstEntry(pl_id);
	XDEBUG_ASSERT(pEnt);
	out_offset_tmp = pEnt->out_time_offset;
	//pEnt->out_time_offset = out_offset; 
	//pEnt->accumulative_time_offset = out_offset;
	
	ent = *pEnt;
	if (PTS_NOT_INITIALIZED_LOW != out_pts) {
	SO_UpdateEntryPTS(so_handle, ent.entry_id, &ent.in_pts, &so_pts, E_UPDATE_OUT);
	}
	SO_UpdateEntryTime(so_handle, ent.entry_id, ent.in_time_offset, out_offset);
	//
	
	
	ent = 	*PLO_GetLastEntry(pl_id);
	//in_offset_tmp = pEnt->in_time_offset;

	COREDriverDebug("PLE_TEST_UpdateRbPlaylistStart will also set last item in_offset to = %u", 
									120648 + out_offset);
	SO_UpdateEntryTime(so_handle, ent.entry_id, 120648 + out_offset, SO_UNLIMITED_FILE_SIZE);
	//pEnt->out_time_offset = (pEnt->in_time_offset - out_offset_tmp) + in_offset_tmp; // prepare to play from end
	PLE_PlaylistUpdate(pl_id);
}

PKGFUNC void PLE_TEST_UpdateRbPlaylistEnd(XULONG out_pts, XULONG out_offset)
{
	PL_ID pl_id = ILLEGAL_PL_ID;
	SO_HANDLE so_handle;
	SO_ENTRY * pent;
	//XULONG out_offset_tmp = 0;
	COREDriverDebug("PLE_TEST_UpdateRbPlaylistEnd on handle %u set out_pts = 0x%08x, offset = %u", 
									pl_id, out_pts, out_offset);
	PLE_TEST_GetGlobalHandle(&pl_id);
	XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
	XDEBUG_ASSERT(PLE_TEST_IsRB(pl_id));									
	PLO_GetSoHandleFromPlId(pl_id,&so_handle);
	XDEBUG_ASSERT(so_handle!=ILLEGAL_SO_HANDLE);
	pent = 	PLO_GetLastEntry(pl_id);
	XDEBUG_ASSERT(pent);
	SO_UpdateEntryPTS(so_handle, pent->entry_id, &pent->in_pts, &out_pts, E_UPDATE_OUT);
	SO_UpdateEntryTime(so_handle, pent->entry_id, pent->in_time_offset, out_offset); //update tail?
	PLE_PlaylistUpdate(pl_id);
}

PKGFUNC void PLE_TEST_UpdateRbPbRange(XCONNECTION xcon)
{
	COREDriverDebug("Calling PLE_SetPlayRange with 0, %u", total_ms);
	PLE_SetPlayRange(xcon, 0, total_ms);
}

PKGFUNC void PLE_TEST_ConvertPlaylist(PL_ID pl_id, PL_TYPE pl_type, XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(PLE_TEST_ConvertPlaylist)
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
	SO_ENTRY *pent = NULL;
	XUSHORT so_type;
	XSTATUS xstatus = XSTATUS_OK;
	SO_ITEM_TYPE item_type = E_SO_ITEM_TYPE_INVALID;
	XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);

	XDEBUG_HIGH_REPORT_3(0u, "Asked to convert playlist %d to type %s, filename %s",
														pl_id, (pl_type==E_PL_PLAY)?"E_PL_PLAY":"E_PL_LIVE", file_name);
	PLO_SetPlaylistType(pl_id, pl_type);	
	PLO_GetSoHandleFromPlId(pl_id,&so_handle);
	XDEBUG_ASSERT(so_handle!=ILLEGAL_SO_HANDLE);
	xstatus = SO_GetType(so_handle, &so_type);
	XDEBUG_ASSERT(so_type&SO_RECORD); // check the record bit
	so_type &= ~SO_RECORD; // off the record bit
	xstatus = SO_UpdateSOType(so_handle, so_type, XFALSE); // unset current 
	so_type = (pl_type==E_PL_PLAY)?SO_PLAY:SO_LIVE;
	item_type = (so_type==SO_PLAY)?(E_SO_ITEM_TYPE_PLAYBACK):(E_SO_ITEM_TYPE_LIVE);
	xstatus = SO_UpdateSOType(so_handle, so_type, XTRUE); // set the [pposite] needed
	pent = PLO_GetFirstEntry(pl_id);
	XDEBUG_ASSERT(pent);
	while (pent) 
	{//seek and destroy
		 if (pent->adUCRID == ILLEGAL_AD_ID)
		{//yes we can
			XDEBUG_ASSERT(item_type!=pent->item_type);
			pent->item_type = item_type;
			
			XDEBUG_HIGH_REPORT_3(0u, "Modifying entry filename on item %d: %s to %s",
				pent->entry_id, pent->p_filename, file_name);
			strncpy(pent->p_filename, file_name, TARGET_MAX_FILE_NAME);
		}
			pent = PLO_GetNextEntry(pl_id, pent->entry_id);
	}
}
