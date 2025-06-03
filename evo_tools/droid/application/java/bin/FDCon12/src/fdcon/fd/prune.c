/*
   (c) Copyright 1999-2001  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

#define NEED_BASIC_TYPES

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../zlib/unzip.h"

#include "errs.h"
#include "load.h"
#include "fdcon.h"
#include "prune.h"

//#define PRMSG printf
#define PRMSG if (0) printf

FDerr
create_subclass_tree(fdcon_globals *gp)
{
	u16 len;
	u16 *num_subs;
	u16 i;
	u16 j;
	u16 k;
	u16 ki;
	u16 base;
	FDClass **classes;
	FDClass *clsp;
	PreconClass *curr_clsp;
	int is_interface;
	NameID *intfs;
	u16 **kids_ptrs;
	u16 *kids;
	u32 total_kids = 0;

	classes = gp->fdg.classes;
	len = gp->fdg.curr_load_info->total_classes;
	base = gp->fdg.curr_load_info->first_cls_id;
	num_subs = (u16 *)malloc(len * sizeof(u16));
	if (!num_subs) {
		return ERR_prune_alloc;
	}
	for (i = 0; i < len; i++) {
		clsp = classes[i+base];
		if (IS_INTERFACE(clsp)) {
			is_interface = 1;
		} else {
			is_interface = 0;
		}
		num_subs[i] = 0;
		for (j = 0; j < len; j++) {
			if (!is_interface) {
				if (classes[j+base]->super_name == clsp->name) {
					num_subs[i]++;
				}
			} else {
				curr_clsp = (PreconClass *)classes[j+base];
				if (curr_clsp->num_interfaces > 0) {
					intfs = PRECON_INTERFACES(curr_clsp);
					for (k = 0; k < curr_clsp->num_interfaces; k++, intfs++) {
						if (*intfs == clsp->name) {
							num_subs[i]++;
						}
					}
				}
			}
		}
		total_kids += (num_subs[i] + 1);
	}
	kids_ptrs = (u16 **)malloc((sizeof(u16) * total_kids) +
									(sizeof(u16 *) * len));
	if (!kids_ptrs) {
		return ERR_prune_alloc;
	}
	kids = (u16 *)(kids_ptrs + len);
	for (i = 0; i < len; i++) {
		if (num_subs[i] > 0) {
			kids_ptrs[i] = kids;
			kids += (num_subs[i] + 1);
			ki = 0;
			clsp = classes[i+base];
			if (IS_INTERFACE(clsp)) {
				is_interface = 1;
			} else {
				is_interface = 0;
			}
			for (j = 0; j < len; j++) {
				if (!is_interface) {
					if (classes[j+base]->super_name == clsp->name) {
						kids_ptrs[i][ki++] = j;
					}
				} else {
					curr_clsp = (PreconClass *)classes[j+base];
					if (curr_clsp->num_interfaces > 0) {
						intfs = PRECON_INTERFACES(curr_clsp);
						for (k = 0; k < curr_clsp->num_interfaces; 
															k++, intfs++) {
							if (*intfs == clsp->name) {
								kids_ptrs[i][ki++] = j;
							}
						}
					}
				}
			}
				/* null terminate the list */
			kids_ptrs[i][ki++] = 0;
		} else {
			kids_ptrs[i] = 0;
		}
	}
	for (i = 0; i < len; i++) {
		PRMSG("class %d %s has %d kids\n", i, 
			get_tree_node(gp->fdg.cls_tree, i), num_subs[i]);
		for (j = 0; j < num_subs[i]; j++) {
			PRMSG("%d ", kids_ptrs[i][j]);
		}
		PRMSG("\n");
	}
	free(num_subs);
	gp->kids_ptrs = kids_ptrs;
	
	return ERR_none;
}
