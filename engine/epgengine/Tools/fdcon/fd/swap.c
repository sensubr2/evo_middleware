#define FIELD_SIZES

#ifndef TARGET_BUILD
#define NEED_BASIC_TYPES
#include <stdlib.h>
#endif

#ifdef TARGET_BUILD
#include "mchai.h"
#endif

#include "errs.h"
#include "load.h"

void
swap_u16(u16 *data)
{
	u16 tmp16;

	tmp16 = *data;
	((u8 *)data)[1] = ((u8 *)&tmp16)[0];
	((u8 *)data)[0] = ((u8 *)&tmp16)[1];
}

void
swap_u32(u32 *data)
{
	u32 tmp32;

	tmp32 = *data;
	((u8 *)data)[3] = ((u8 *)&tmp32)[0];
	((u8 *)data)[2] = ((u8 *)&tmp32)[1];
	((u8 *)data)[1] = ((u8 *)&tmp32)[2];
	((u8 *)data)[0] = ((u8 *)&tmp32)[3];
}

void
swap_fields(u8 *fld_lengths, u16 num_flds, u8 *data, u8 size)
{
	u16 i;

	for (i = 0; i < num_flds; i++) {
		if ((size == 4) || (fld_lengths && (fld_lengths[i] == 4))) {
			swap_u32((u32 *)data);
			data += 4;
		} else if ((size == 2) || (fld_lengths && (fld_lengths[i] == 2))) {
			swap_u16((u16 *)data);
			data += 2;
		} else {
			++data;
		} 
	}
} 
/* Assumes that fdbuf supplied has offsets in FDHeader, not pointers */
void
byteswap_fd_buffer(FDHeader *fdbuf, int direction)
{
	FDClass *clsp;
	FDMethod *methp;
	FDMethod *methods;
	FDField *fldp;
	ClassID *tmp_id;
	u8 *tmp_data;
	u16 i,j;
	u16 mi;
	u16 len;
	u32 *const_data;
	u16 num_cnames;
	u16 num_fmnames;
	u16 num_msnames;

	if (direction == TO_MY_ENDIANNESS) {
		/* swap header, then classes, then methods */
		swap_fields(fdheader_flds, sizeof(fdheader_flds), (u8 *)fdbuf, 0);
		clsp = (FDClass *)(((u8 *)fdbuf) + fdbuf->classes.cls_offset);
		len = fdbuf->num_classes;
		for (i = 0; i < len; i++) {
			swap_fields(fdclass_flds, sizeof(fdclass_flds), (u8 *)clsp, 0);
			if (IS_ARRAY(clsp)) {
				swap_fields(0, 1, (u8 *)&(clsp->constants_offset), sizeof(u32));
				swap_fields(0, 2, (u8 *)&(clsp->constants_offset), sizeof(u16));
			}
			clsp++;
		}
		methp = (FDMethod *)(((u8 *)fdbuf) + fdbuf->methods.meth_offset);
		len = fdbuf->num_methods;
		for (i = 0; i < len; i++) {
			swap_fields(fdmethod_flds, sizeof(fdmethod_flds), (u8 *)methp++, 0);
		}
		if (fdbuf->names.names_offset != 0) {
			tmp_data = (u8 *)fdbuf + fdbuf->names.names_offset;
			swap_fields(0, 6, tmp_data, sizeof(i16));
			num_cnames = *(u16 *)tmp_data;
			tmp_data += 4;
			num_fmnames = *(u16 *)tmp_data;
			tmp_data += 4;
			num_msnames = *(u16 *)tmp_data;
			tmp_data += 4;
            for (j=0; j < (u16)(num_cnames + num_fmnames + num_msnames); j++)
            {
                swap_fields(fdtreenode_flds, sizeof(fdtreenode_flds), tmp_data, 0);
                tmp_data+=sizeof(TreeNode);
            }
		}
	}
    {
        /* Old versions of fdcon (2.5 and earlier?) got the endianness wrong in
           fdbuf->num_base_classes, so kludge around this by swapping the bytes
           round if that would result in a smaller value.
           
           This will do the right thing for all values <=0xffff as well as many
           bigger ones.  In practice, it's never going to get that big, so this
           heuristic should be ok. */
        u32 tmp=fdbuf->num_base_classes;
        swap_u32(&tmp);
        if(tmp<fdbuf->num_base_classes){
            fdbuf->num_base_classes=tmp;
        }
    }

	/* swap constants, interfaces, clinits, fields, code, native hash */

	len = fdbuf->num_interfaces;
	tmp_id = (ClassID *)(((u8 *)fdbuf) + fdbuf->interfaces.intf_offset);
	swap_fields(0, len, (u8 *)tmp_id, sizeof(ClassID));
	
	len = fdbuf->num_clinits;
	tmp_id = (ClassID *)(((u8 *)fdbuf) + fdbuf->clinits.clinit_offset);
	swap_fields(0, len, (u8 *)tmp_id, sizeof(ClassID));

	len = fdbuf->num_fields;
	fldp = (FDField *)(((u8 *)fdbuf) + fdbuf->fields.fld_offset);
	for (i = 0; i < len; i++) {
		swap_fields(fdfield_flds, sizeof(fdfield_flds), (u8 *)fldp, 0);
		fldp = (FDField *)((u8 *)fldp + SIZEOF_FDFIELD);
	}

	len = fdbuf->num_native_methods;
	tmp_data = ((u8 *)fdbuf) + fdbuf->native_table.natv_offset;
	swap_fields(0, len, tmp_data, sizeof(u32));

	len = fdbuf->num_classes;
	clsp = (FDClass *)(((u8 *)fdbuf) + fdbuf->classes.cls_offset);
	const_data = (u32 *)(((u8 *)fdbuf) + fdbuf->constants.const_offset);
	methods = (FDMethod *)(((u8 *)fdbuf) + fdbuf->methods.meth_offset);
	for (i = 0; i < len; i++, clsp++) {
		if (clsp->num_methods > 0) {
			methp = methods + clsp->first_method_index;
			for (mi = 0; mi < clsp->num_methods; mi++, methp++) {
				if ((methp->code.code_offset > 0) && 
											(!IS_NATIVE(methp->flags))) {
					tmp_data = (u8 *)(CODE_HEADER(methp));
					swap_fields(0, 1, tmp_data, sizeof(u16));
					if (methp->num_exceptions > 0) {
						tmp_data += 2;
						swap_fields(0, (u16)
							((methp->num_exceptions * sizeof(ExceptionEntry))/
								sizeof(u16)),
								tmp_data, (u8)sizeof(u16));
					}
				}
			}
		}
		if (clsp->num_consts > 0) {
			tmp_data = (u8 *)(const_data + clsp->constants_offset);
			swap_fields(0, clsp->num_consts, tmp_data, sizeof(u32));
		}
	}
    /* Swap the base classes hash table entries - for incremental support */
    swap_fields (0, (u16)fdbuf->num_base_classes, (u8 *)fdbuf + fdbuf->base_classes_table.base_classes_hash_table_offset, sizeof(u32));
	if (direction == TO_OTHER_ENDIANNESS) {
		/* swap methods, classes, header */
		methp = (FDMethod *)(((u8 *)fdbuf) + fdbuf->methods.meth_offset);
		len = fdbuf->num_methods;
		for (i = 0; i < len; i++) {
			swap_fields(fdmethod_flds, sizeof(fdmethod_flds), (u8 *)methp++, 0);
		}
		clsp = (FDClass *)(((u8 *)fdbuf) + fdbuf->classes.cls_offset);
		len = fdbuf->num_classes;
		for (i = 0; i < len; i++, clsp++) {
			int is_array = IS_ARRAY(clsp);
			swap_fields(fdclass_flds, sizeof(fdclass_flds), (u8 *)clsp, 0);
			if (is_array) {
				swap_fields(0, 1, (u8 *)&(clsp->constants_offset), sizeof(u32));
				swap_fields(0, 2, (u8 *)&(clsp->constants_offset), sizeof(u16));
			}
		}
		swap_fields(fdheader_flds, sizeof(fdheader_flds), (u8 *)fdbuf, 0);
	}
}
