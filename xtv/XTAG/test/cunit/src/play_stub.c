#if 0
#include "pvr_common.h"
/* project include files */
#include "fsm.h"
#include "xinfo.h"
#include "xsetup.h"
#include "ctlg.h"
#include "event.h"
#include "xca.h"
#include "pscca.h"
#include "pvr.h"
#include "expiry.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "play.h"
#include "play_pbag.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#endif
#include "xtvtypes.h"
#include "pscser_common.h"
#include "vodplay.h"
#include "play.h"

PUBFUNC XSTATUS Play_FindByProgram(_in_  XPROGRAM_ID prog_id,
								   _in_  PLAY_HANDLE prev_play_handle,
								   _out_ PLAY_HANDLE * pPlay_handle)
{
	return X_OK;
}


PUBFUNC XSTATUS VODPlay_FindByProgram(_in_  XPROGRAM_ID prog_id,
									  _in_  VOD_PLAY_HANDLE prev_VODPlay_handle,
									  _out_ VOD_PLAY_HANDLE * pVODPlay_handle)
{
	return X_OK;
}