#include "pvp_common.h"
//#include "pvp_gen.h"
#include "pvr_panel.h"
#if (defined XTVSER_FEATURE_PDL) || (defined XTVSER_FEATURE_BDL)
#include "pvr_meta_utils.h"
#endif
#include "pvr_common.h"

XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name) {
	return X_OK;
}

XSTATUS PANEL_GetFileSize (_in_  XUCHAR* file_name,
						   _out_ XULONG *pSize) {
	*pSize = 0;
	return X_OK;	
}

