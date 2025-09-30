#ifndef XPACKER_H
#define XPACKER_H



/*------------------------------------------------------------*/
typedef struct	{
	XprogramId		program_id;	 
	XLONG			start_time_milli;		
	XLONG			start_time_time;
	Xduration		duration;
	E_PROGRAM_PRIORITY priority;
	long			maxBitrate;			/*may not need*/
	long			maxAverageBitrate;	/*may not need*/
	TREC_FLAGS		flags;
} TREC_EXTRA_PARAMS;		

/*------------------------------------------------------------*/
XUCHAR* Xpacker_TREC_Pack(
	XUSHORT			index,
	XprogramId		program_id,	 
	Xtime			start_time,	
	Xduration		duration,
	E_PROGRAM_PRIORITY priority,
	long			maxBitrate,
	long			maxAverageBitrate,
	TREC_FLAGS		flags
	);
/*------------------------------------------------------------*/
void Xpacker_TREC_UnPack(
	XUCHAR*			p_mem,	
	XprogramId		*program_id,	 
	Xtime			*start_time,	
	Xduration		*duration,
	E_PROGRAM_PRIORITY *priority,
	long			*maxBitrate,
	long			*maxAverageBitrate,
	TREC_FLAGS		*flags
);
/*------------------------------------------------------------*/


#endif
