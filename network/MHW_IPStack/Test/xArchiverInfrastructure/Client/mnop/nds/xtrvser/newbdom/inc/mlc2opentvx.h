#ifndef __MLC2_OPENTVX_H__
#define __MLC2_OPENTVX_H__

/*-----------------10-11-02 10:23AM-----------------
 * DESCRIPTION: This file ports some of the opentv functions
 *              to types that are easyer to work with
 * --------------------------------------------------*/

#include "opentvx.h"

typedef module_load_info_t o_module_load_info;
typedef module_version_t o_module_version;

typedef u_int32				mlc2_module_flags;
typedef	module_handle_t		mlc2_module_handle;
typedef module_version_t	mlc2_module_version;
typedef module_size_t		mlc2_module_size;

/* temporary... until opentv gives us a real function */
void module_client_remove(struct _client_entry*	);



#endif
