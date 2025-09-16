#ifndef _PPC_SC_H_
#define _PPC_SC_H_
#include "xtvtypes.h"
#include "import_listener.h"

/*****************************************************************/

/* Package Functions */
PKGFUNC XSTATUS PpcSC_CreateImportListenerSession(
					_in_ XPROGRAM_ID prog_id,
					_in_ IMPORT_LISTENER_USER_DATA user_data,
					_out_ IMPORT_LISTENER_HANDLE *pHandle);

PKGFUNC XSTATUS PpcSC_DestroyImportListenerSession(IMPORT_LISTENER_HANDLE handle);


#endif
