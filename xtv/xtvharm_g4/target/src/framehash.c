#include "framehash.h"
#include "xdebug_ng.h"
#include "xhdebug.h"
//#include "vid_disp.h"
#include "stvid.h"
#define FRAMES_TO_STORE 100
#define MAX_FRAME_SIZE_BYTES (sizeof(HASH_FORMAT))
#define BUFFER_SIZE (MAX_FRAME_SIZE_BYTES*FRAMES_TO_STORE)
#define DOUBLE_BUFFER_SIZE (BUFFER_SIZE*2)
#ifndef NULL
#define NULL (void *)0
#endif
XDEBUG_DEFINE_FILE(__FILE__,HARM)
unsigned int frame_report(STVID_PictureParams_t *p_pic_param, BOOL vsync_top, void* pointer);
unsigned int (*frame_report_CB)(STVID_PictureParams_t*, BOOL, void*);
unsigned int (*buffer_filled_CB)(void *, int) = 0;
static unsigned int prevHash = 0, sernum = 0, repcount = 0, repflag = 0, fff = 0;
static HASHING_MODE gCurrent_mode = 0;
static unsigned char double_buffer[DOUBLE_BUFFER_SIZE];
static unsigned char *pBuffer = (unsigned char *)&double_buffer[0];
static unsigned char *pStart = (unsigned char *)&double_buffer[0];
extern unsigned int xhdebug_hash_frames; // xhdebug.c declared and set
/*stubs*/
//TODO move it somewhere; came from Israel F

PUBFUNC XSTATUS DATA_SIM_SendMsgFromFrameHash(_in_ void *pBuf,_in_ int length)
{
	XDEBUG_DEFINE_FUNC(FH)
	unsigned char *p = (unsigned char *)pBuf;
	int len;
	XDEBUG_HIGH_REPORT_2(0u, "Received buffer pointer %08x of length %03d\n", (unsigned int)pBuf, length);
	if (xhdebug_hash_frames==HASHING_MODE_LOG || xhdebug_hash_frames==HASHING_MODE_HASH_NO_REP)
	{
		while ( p - (unsigned char *)pBuf < length) {
			len = strlen(p)+1;
			XDEBUG_HIGH_REPORT_1(0u, "%s", p); //STAMMMMMM!!!
			p += len;
		}
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
unsigned int FH_enableFH(HASHING_MODE hashing_mode, void *per_frame_callback, void *buffer_filled_callback)
{
	// the drivers use "frame_report_CB" as extern function pointer and call it on each frame if not null
	//TODO defence pointer change from non-null to non-null?
	//TODO assert parameters like not _LOG mode with NULL buffer callback
	gCurrent_mode = hashing_mode;
	pBuffer = pStart = (unsigned char *)&double_buffer[0]; // reset on any change
	sernum = 0;
	repcount = 0;
	repflag = 0;
	fff = 0;
	prevHash = 0;
	if (hashing_mode == HASHING_MODE_NONE)
	{
		buffer_filled_CB = 0;
		frame_report_CB = 0;
		
		return 0;
	}
	if (buffer_filled_callback)
	{
		buffer_filled_CB = (unsigned int(*)(void *, int))buffer_filled_callback;
	}
	//allow hash function to be altered; if not given, use the "built-in" one below
	if (!per_frame_callback)
	{
		frame_report_CB = &frame_report;
	}
	else
	{
		frame_report_CB = (unsigned int(*)(STVID_PictureParams_t*, BOOL, void*))per_frame_callback;
	}
	return 0;
}

void mymsb(unsigned int host, char *msb)
{
	msb[0] = host>>24;
	msb[1] = (host & 0xFF0000)>>16;
	msb[2] = (host & 0xFF00)>>8;
	msb[3] = host & 0xFF;
}


unsigned int FH_getLastHash(void *buffer, unsigned int *length, HASHING_MODE *hashing_mode)
{//TODO by mode
	char msb[sizeof(unsigned int)];
	if (!prevHash||(gCurrent_mode==HASHING_MODE_NONE))
	{
		return 1; //no hashing yet?
	}
	mymsb(prevHash, (char *)&msb);
	*length = sizeof(msb);
	memcpy(buffer, &msb, *length);
	return 0;
}

/*remember we got called here TWICE per frame*/

unsigned int frame_report(STVID_PictureParams_t *p_pic_param, BOOL vsync_top, void* pointer)
{
	static unsigned int lastPTS = 0, prevPTS = 0,  
	freezes_only = 0, max_frame_size = MAX_FRAME_SIZE_BYTES;
	static float ratio = 1.5; //TODO find a way to compute it once and get updated! 720/480
	static char report[90] = "", msb[sizeof(unsigned int)] ; 
	/*ilya: TODO decide whether we need the chroma hash*/
	unsigned int hash = 0, hash_nl = 0, offset = 0, i, written = 0;
	void *p;
	STVID_PictureParams_t PictureParams;// = *p_pic_param;
	HASH_FORMAT h;
	//todo assert HASHING_MODE_NONE
	if (!p_pic_param)
	{		
		for (i = 0; i<720; ++i) //currently only throu Y data! try to keep diagonal 
		{
			offset = i * 480 + i * ratio; //next line + shift to keep diag: 0,1,3,4,6.. for 1.5 ratio
			p = (char *)pointer + offset; // compiler juggernaut workaround: offset as int
			hash = *(U32 *)p + (hash << 6) + (hash << 16) - hash; // read int from void pointer
			mymsb(hash, (char *)&msb);
		}
		if (prevHash == hash)
		{ //exactly same data, don't waste print, just count to report later
			++repcount;		
			repflag = 1;
			
		}
		else {
			repflag = 0;
		}
	}
	else
	{
		PictureParams = *p_pic_param;
		if ( (!fff) && ((!lastPTS) || (lastPTS==PictureParams.PTS.PTS)) ) //skip first/frozen first workaround
		{
			lastPTS = PictureParams.PTS.PTS;
			return 0;
		}
		if (!fff) {		
			fff = 1; 
		}

		lastPTS = PictureParams.PTS.PTS; 		
		for (i = 0; i<PictureParams.Height; ++i) //currently only throu Y data! try to keep diagonal 
		{
			offset = i * PictureParams.Width + i * ratio; //next line + shift to keep diag: 0,1,3,4,6.. for 1.5 ratio
			p = (char *)PictureParams.Data + offset; // compiler juggernaut workaround: offset as int
			hash = *(U32 *)p + (hash << 6) + (hash << 16) - hash; // read int from void pointer
			mymsb(hash, (char *)&msb);
		}
		if ((prevPTS == lastPTS) && (prevHash == hash))
		{ //exactly same data, don't waste print, just count to report later
			++repcount;		
			repflag = 1;
			if (gCurrent_mode==HASHING_MODE_HASH_NO_REP || gCurrent_mode==HASHING_MODE_FULL)
			{
				return 0;
			}
		}
		else {
			repflag = 0;
			
			//repcount = 0;
		}
	}

	switch (gCurrent_mode) {
	case HASHING_MODE_NONE:
		//TODO assert 
		return 1;
		break;
	case HASHING_MODE_HASH_ONLY:
		written = sizeof(msb);
		memcpy(pBuffer, &msb, written);
		pBuffer += written;
		break;
	case HASHING_MODE_HASH_NO_REP:  //report hash+count on repeating frames
		if (!repflag)
		{					
			{
				sprintf(report,
				"HASHREP[ %08x %010d %010d ]\n",
				hash,					repcount, ++sernum);
				//if (!freezes_only)
				{
					//strcat(report, "\n");
					/*XHARMDBG((report));*/
					written = strlen(report)+1; // should be constant, calc
					memcpy(pBuffer, &report, written); // we need the trail
					pBuffer += written;
				}
				repcount = 0;
			}

		}

		break;
		return 1;
		break;
	case HASHING_MODE_FREEZE_ONLY:  //report only frames that repeated
		return 1;
		break;
	case HASHING_MODE_TIMED:
		return 1;
		break;
	case HASHING_MODE_LOG:			
		if (!repflag)
		{					
			{
				sprintf(report,
				"HASHREP[ %08x %1x %03d:%02d:%02d %1x %1x %02x %08x %1x %1x %010d %010d ]\n",
				lastPTS, PictureParams.PTS.Interpolated, 
				PictureParams.TimeCode.Minutes, PictureParams.TimeCode.Seconds, 
				PictureParams.TimeCode.Frames,  PictureParams.TimeCode.Interpolated,
				PictureParams.MPEGFrame, PictureParams.pTemporalReference, hash,
				PictureParams.TopFieldFirst, 
				vsync_top, repcount, ++sernum);
				//if (!freezes_only)
				{
					//strcat(report, "\n");
					/*XHARMDBG((report));*/
					written = strlen(report)+1; // should be constant, calc
					memcpy(pBuffer, &report, written); // we need the trail
					pBuffer += written;
				}
				repcount = 0;
			}

		}

		break;
	case HASHING_MODE_FULL:
		memcpy(&h.hash, &msb, sizeof(msb));
		h.pts = lastPTS;
		h.tc.min = PictureParams.TimeCode.Minutes; 
		h.tc.sec = PictureParams.TimeCode.Seconds;
		h.tc.f = PictureParams.TimeCode.Frames;
		h.ft = PictureParams.MPEGFrame;
		h.tr = PictureParams.pTemporalReference;
		h.rep = repcount;
		h.count = sernum;
		written = sizeof(h);
		memcpy(pBuffer, &h, written);
		pBuffer += written;
		repcount = 0;
		break;
	}		
	if (pBuffer+written-pStart > BUFFER_SIZE)
	{
		//call back
		(*buffer_filled_CB)(pStart, pBuffer-pStart);
		pStart += ((unsigned char*)&double_buffer==pStart)?BUFFER_SIZE:-BUFFER_SIZE;
		pBuffer = pStart;
	}
	
	prevPTS = lastPTS;
	prevHash = hash; 

	return 0;
}



/*typedef enum _HASHING_MODE {
	HASHING_MODE_NONE = 0,
	HASHING_MODE_HASH_ONLY,  // the only one supported currently
	HASHING_MODE_LOG,
	HASHING_MODE_HASH_NO_REP,  //report hash+count on repeating frames
	HASHING_MODE_FREEZE_ONLY,  //report only frames that repeated
	HASHING_MODE_TIMED,
	HASHING_MODE_FULL
} HASHING_MODE;*/
char *getHashingModeName(HASHING_MODE hm)
{
	static char modeName[50];
	sprintf(&modeName, "%s", modeNames[hm]);
	return &modeName;
}

