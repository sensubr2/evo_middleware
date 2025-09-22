/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2001
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			ScanStream.c
	Authors:	Aharon Rozenhaus, original PC code.		
				Semion Zak, extention and porting to XTV 

  Description:  Stream scan, check synchronization byte and continuity counter

  Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: scan188.c $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:57p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:25p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 2/07/02    Time: 5:44p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * Make Multi happy with (void)
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 12/25/01   Time: 7:23p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/12/01   Time: 3:11p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 11/28/01   Time: 2:37p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 4  *****************
 * User: Dsalis       Date: 11/06/01   Time: 9:26a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Util
 * Added #include "xtvfs.h" to declare XDBG_Printf and also added
 * #include "xtvhd.h" to declare use of XhddLowRead.
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 7/24/01    Time: 10:36a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Util
 * Mass production
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 6/11/01    Time: 3:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Util
 * Works with 8.02
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 5/29/01    Time: 9:40a
 * Created in $/XTV/XTV_0_5/Experiment/XTVFS/Util
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 5/25/01    Time: 10:07a
 * Created in $/XTV/XTV_0_5/Modules/XTVFS/Util
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 5/23/01    Time: 6:43p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Util
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 5/16/01    Time: 11:22a
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Util
 * Calculate offset
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 5/08/01    Time: 3:17p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Util
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 5/07/01    Time: 4:08p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Util
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 5/07/01    Time: 11:23a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Util
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 5/03/01    Time: 11:15a
 * Created in $/XTV/XTV_0_5/Modules/XTVFS/Util
 * Remake/port of Aharon's program for Stream continuity check
****************************************************************************/
#ifndef MASS_PRODUCTION

#include "XTVFSAPI.h"
#include "xtvfs.h"
#include "XtvHD.h"

#define MAX_PID_COUNT		20
#define MAX_BLOCK_SIZE		188
#define BUFFER_SIZE			128 /*(21 * 128)		 * MAX_BLOCK_SIZE */
#define BUFFER_BYTE_SIZE	(MAX_BLOCK_SIZE * BUFFER_SIZE)
#define CLUSTER_SIZE		(32 * 1024) 
#define HOLE_TRESHOLD		(CLUSTER_SIZE - MAX_BLOCK_SIZE) 
#define MAX_LOW_IO_SEC		256
#define MAX_LOW_IO_BUF		MAX_LOW_IO_SEC * 512

#define CHECK( name ) if(XTVFS_SUCCEED != stat) {XDBG_Printf(" \n--- %s failed !!!", #name); return 0;}

void vote(unsigned char* buf, int* pvote188, int* pvote204)
{
	int i;
	*pvote188 = 0;
	*pvote204 = 0;
	for (i = 0; i < 5; i++){
		*pvote188 += (buf[i*188] == 0x47);
		*pvote204 += (buf[i*204] == 0x47);
	}

}

static xtvfsFile		handle;
static unsigned char	buf[BUFFER_BYTE_SIZE];
static XI64				xoffset, xnumbytes;
static 	XTVFSSTATUS		stat;

unsigned long Read(void)
{
	LBA	lbaR;
	unsigned long numbytes;
	long high;
	unsigned char* pbuf = buf;
    XI64SetLong(&xnumbytes, 0, BUFFER_BYTE_SIZE);    
	stat = XTVFS_GetContiguousAllocatedBlocks (handle, &xoffset, &xnumbytes, &lbaR, 0);
	CHECK(XTVFS_GetContiguousAllocatedBlocks); 

	XI64GetLong(&xnumbytes, &high, &numbytes);
	if(numbytes){
		XUSHORT count = (XUSHORT)(numbytes >> 9);
		while(count > MAX_LOW_IO_SEC){
			stat = XHddLowRead(0, lbaR, pbuf,  256);
			CHECK(XHddLowRead); 
			pbuf += MAX_LOW_IO_BUF;
			count -= MAX_LOW_IO_SEC;
		}
		stat = XHddLowRead(0, lbaR, pbuf,  count);
//		CHECK(XHddLowRead); 
		if(XTVFS_SUCCEED != stat) {
			XDBG_Printf(" \n--- XHddLowRead failed lbaR = %u, count = %d stat = 0x%x!!!", lbaR, count, stat); 
			return 0;
		}
	}
	XI64Add(&xoffset, &xnumbytes, &xoffset);
	return numbytes;
}

unsigned short Scan188(char* name)
{
	int				pids[MAX_PID_COUNT];
	int				count[MAX_PID_COUNT];
	int				pack_count[MAX_PID_COUNT];
	int				errors[MAX_PID_COUNT]; 

	int				i, j, n,  nPids = 0, Len = 0;
	int				vote188 = 0, vote204 = 0, block_size, max188 = -1, max204 = -1, offset188 = 0, offset204, offset;
	int				sync_stat = 1, sync_errors = 0;
	unsigned long	sync_lost_pos = 0, pos, pos1, buffer_size;

	for(i = 0; i <  MAX_PID_COUNT; i++)
		count[i] = -1;

	XDBG_On(1);
	stat = XFS_Open(name, XFS_MODE_READ | XFS_MODE_VFS, 0, &handle);
	if(stat){
		XDBG_Printf("\n ScanStream: failed to open file %s", name);
		return (unsigned short)-1;
	}
	/* calculate packet size */
	buffer_size = Read();
	for(i = 0; i < 188; i++){
		vote(&buf[i], &vote188, &vote204);
		if(vote188 > max188){
			max188 = vote188;
			offset188 = i;
		}
		if(vote204 > max204){
			max204 = vote204;
			offset204 = i;
		}
	}
	if(max188 < max204){
		XDBG_Printf("\n : Scan188: file %s: Packet size = 204 is not supported", name);
		return 0;
	} else {
		block_size	=  188;
		offset		= offset188;
	}
	XDBG_Printf ("\n File %s:  block size is %d, offset = %d ", name, block_size, offset);
	if(offset){
		XDBG_Printf("\n : Scan188: Only offset 0 is supported", name);
		return 0;
	}

	/* main scan loop */
	while(buffer_size){
        for (pos = 0;  pos < buffer_size; pos += block_size){
            int CurPid, CurCounter;
            
            if (buf[pos] == 0x47){
               if (sync_stat != 0){
				   pos1 = Len + pos;
                  XDBG_Printf ("\n ScanStream: Sync restore at % 9u = 0x%x", pos1, pos1);
				  if(pos1 - sync_lost_pos > HOLE_TRESHOLD)
	                  XDBG_Printf ("\n ScanStream: !!! Possible HOLE of size % 9u = 0x%x !!!\n", pos - sync_lost_pos, pos - sync_lost_pos);
                  sync_stat = 0;
               }
               CurPid = (buf[pos + 1] & 0x1F) * 256 + buf[pos + 2];
			   if(0x1FFF == CurPid)
				   break;
               CurCounter = buf[pos + 3] & 0x0F;
               for (j = 0; j < nPids; j++){
                  if (pids[j] == CurPid)
					  break;
			   }
			   if( j >= nPids){
				   /* new pid */
				   if(nPids >= MAX_PID_COUNT){
					  XDBG_Printf ("\n ScanStream: MAX_PID_COUNT = %d exceeded, pid %d ignored", MAX_PID_COUNT, CurPid);
					  continue;
				   }
				   pids[nPids++] = CurPid;
			   }
			   /* Pid founded */
               pack_count[j]++;
               if (count[j] != -1){		/* there was  previous packet with CurPid */
                    count[j] = (count[j] + 1) & 0xF;
                    if (count[j] != CurCounter){
                       errors[j]++;
                       XDBG_Printf("\n PID = 0x%04x  Error on pos % 8d = 0x%x, packet dump: \n", pids[j], Len + pos, Len + pos);
					   for(n = 0; n < 25; n++)
	                       XDBG_Printf("%x ", buf[pos + n]);
                    }
               }
			   count[j] = CurCounter;
            }
            else
            {
               if (sync_stat == 0)
               {
				   sync_lost_pos = Len + pos;
                   XDBG_Printf("\n Sync Lost at    % 9u = 0x%x\n", sync_lost_pos, sync_lost_pos);
				   for(n = 0; n < 25; n++)
	                   XDBG_Printf("%x ", buf[pos + n]);
				   pos1 = sync_lost_pos % CLUSTER_SIZE;
				   if(pos1 < MAX_BLOCK_SIZE) 
 	                  XDBG_Printf ("\n ScanStream: !!! Possible HOLE on offset % 9u of cluster start !!!\n", pos);
                  sync_stat = 1;
                   sync_errors++;
               }
            }
         }		
		Len += buffer_size;
		buffer_size = Read();
	}
	XDBG_Printf ("\n ScanStream: file_size = %u   pids: %d :", Len, nPids);
    for (j = 0; j < nPids; j++)
      XDBG_Printf(" 0x%x", pids[j]);
	return 0;
}

unsigned short ScanStream(char* name)
{
	return Scan188(name);
}
#endif /* MASS_PRODUCTION */
