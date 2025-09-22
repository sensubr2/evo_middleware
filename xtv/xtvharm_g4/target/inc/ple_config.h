#ifndef _PLE_CONFIG_H_
#define _PLE_CONFIG_H_
#include "xtvtypes.h"
#include "type.h"
#include "plo_api.h"
#ifndef EOF
#define EOF     (-1)
#endif

#define LIVE_FILENAME "LIVE"
#define RB_FILENAME "RB1\\STREAM.STR"
#define RB_FILENAME_SIZE 14

typedef struct _xad_data
{
	XCONNECTION xCon;
	PL_ID pl_id;
	struct _xad_data * next;
}XAD_DATA;
/******************************************************************************/
//PUBFUNC void PLE_HarmFileFunc(char *p_playlist_name, _out_ PL_TYPE *pl_type, int create_new);
PKGFUNC void PLE_TEST_Init(void);
PUBFUNC void PLE_HarmTestFunc(char *test_name); 

PKGFUNC void PLE_TEST_GetGlobalHandle(PL_ID *pHandle);
PKGFUNC void PLE_TEST_Store(XCONNECTION xCon, PL_ID pl_id);
PKGFUNC void PLE_TEST_GetPLID(XCONNECTION xCon, PL_ID *ppl_id);
PKGFUNC void PLE_TEST_GetInitialPlaylist(PL_ID *pHandle, PL_TYPE pl_type, XUCHAR *fileName);
PKGFUNC void PLE_TEST_UpdateRbPlaylistStart(XULONG out_pts, XULONG out_offset);
PKGFUNC void PLE_TEST_UpdateRbPlaylistEnd(XULONG out_pts, XULONG out_offset);
PKGFUNC void PLE_TEST_UpdateRbPbRange(XCONNECTION xcon);
PKGFUNC void PLE_TEST_ConvertPlaylist(PL_ID pl_id, PL_TYPE pl_type, XUCHAR *file_name);
#endif


