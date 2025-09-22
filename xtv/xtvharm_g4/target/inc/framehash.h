#include "xtvtypes.h"
typedef struct _TC{
	unsigned int min;
	unsigned char sec;
	unsigned char f;
}TC;

typedef struct _HASH_FORMAT {
	unsigned int hash;
	unsigned int ts;
	unsigned int pts;
	TC tc;
	char ft;
	unsigned int tr;
	unsigned int rep;
	unsigned int count;	
	char vtop;
	char tf;
	char *str;
}HASH_FORMAT;


typedef enum _HASHING_MODE {
	HASHING_MODE_NONE = 0,
	HASHING_MODE_HASH_ONLY,  // the only one supported currently
	HASHING_MODE_LOG,
	HASHING_MODE_HASH_NO_REP,  //report hash+count on repeating frames
	HASHING_MODE_FREEZE_ONLY,  //report only frames that repeated
	HASHING_MODE_TIMED,
	HASHING_MODE_FULL //must be last
} HASHING_MODE;

static char * modeNames[HASHING_MODE_FULL+1] = 
	{	"HASHING_MODE_NONE",
		"HASHING_MODE_HASH_ONLY", 
		"HASHING_MODE_LOG",
		"HASHING_MODE_HASH_NO_REP",  
		"HASHING_MODE_FREEZE_ONLY", 
		"HASHING_MODE_TIMED",
		"HASHING_MODE_FULL"
	};

/*initialization / state switch function for hashing process*/
/* per_frame_callback to be set to null unless altered*/
/* buffer_filled_callback of form unsigned int(*buffer_filled_CB)(void *, int) */
/**/
/**/
unsigned int FH_enableFH(HASHING_MODE hashing_type, void *per_frame_callback, void *buffer_filled_callback);
unsigned int FH_getLastHash(void *buffer, unsigned int *length, HASHING_MODE *hashing_type);
PUBFUNC XSTATUS DATA_SIM_SendMsgFromFrameHash(_in_ void *pBuf,_in_ int length);
