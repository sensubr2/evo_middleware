/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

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

#define DEFINE_OPCODE_LENGTH

#include "mchai.h"

#define FD_MSG_DEBUG(params)

#define FD_ERR(params)

#include "type.h"
#include "apitype.h"
#include "errs.h"
#include "load.h"
#include "ops.h"

#include "vm_defs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>	/* for sscanf() */
#include <ctype.h>	/* for isalpha() */
#include "applog.h"
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_MCHAI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define OFFSET_TO_PTR(o, p, t) new_fd->p = t(((u8 *)old_fd) + old_fd->o)
#define ISDIGIT(c) ((c) >= '0' && (c) <= '9')
u16 gFdrMinorVersion=0;

/* define a map of class ID to array index in gp->classes for each of the two FDR's (base & incremental)  */
u32 *gClassLookupTable[MAX_ALLOWED_FDR_LOADING];

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
extern FDR_LOADED_CACHE_INFO f_fdr_cache_info;
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

extern char * GetMHCoreEPGEngVersion(void);

#if defined (NAME_TREES)

u8 *
get_tree_node(NameTree *tree, u16 i)
{
    u32         offset;
    TreeNode24  *p_tree_node_24;

    if (i < INVALID_ID_U16) {
        if ((tree->num_base_nodes != 0) && (tree->num_base_nodes != INVALID_ID_U16)) {
            if (i < tree->num_base_nodes)
            {
                if (gFdrMinorVersion <= 4)
                {
                    /* Backwards compatability. The offset field in <= 2.4 version FDR files is
                       a 16 bit value. Cast through a TreeNode24 struct to get correct field
                       from structure. */
                    p_tree_node_24 = (TreeNode24 *)&tree->base_nodes[i];
                    offset = (u32)p_tree_node_24->offset;
                }
                else
                {
                    offset = tree->base_nodes[i].offset;
                }
                return tree->buf->base_data + offset;
            } else {
                i -= tree->num_base_nodes;
            }
        }
        if (i < tree->used_nodes) {
            if (gFdrMinorVersion <= 4)
            {
                /* Backwards compatability. The offset field in <= 2.4 version FDR files is
                   a 16 bit value. Cast through a TreeNode24 struct to get correct field
                   from structure. */
                p_tree_node_24 = (TreeNode24 *)&tree->nodes[i];
                offset = (u32)p_tree_node_24->offset;
            }
            else
            {
                offset = tree->nodes[i].offset;
            }
            return tree->buf->data + offset;
        }
#ifdef FEATURE_DYNAMIC_CLASS_LOADING
        else
        {
            TreeNode    *p_new_tree_node    = NULL;
            i32         fdr_index           = 0;
            /* DCL: Search in the new incremental fdr */
            i = i - tree->used_nodes;

            for(fdr_index = 0;fdr_index < MAX_NUM_ALLOWED_DYN_FDRS; fdr_index++)
            {
                if(i < tree->dyn_fdr_used_nodes[fdr_index])
                {
                    p_new_tree_node = tree->dyn_fdr_nodes[fdr_index];
                    /* For new FDR */
                    offset = p_new_tree_node[i].offset;
                    return tree->buf->dyn_fdr_data[fdr_index] + offset;
                }
                else
                {
                    i = i - MAX_NUM_CLASSES_IN_DYN_FDR;
                }
            } /* End for loop */
        }
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */
    }

    return (u8*)"x";
}

u8 *
get_tree_node_by_hash(NameTree *tree, u32 hash)
{
    u16         i;
    u32         offset;
    TreeNode24  *p_tree_node_24;

    for (i=0; i < tree->num_base_nodes; i++)
    {
        if (tree->base_nodes[i].hash == hash)
        {
            if (gFdrMinorVersion <= 4)
            {
                /* Backwards compatability. The offset field in <= 2.4 version FDR files is
                   a 16 bit value. Cast through a TreeNode24 struct to get correct field
                   from structure. */
                p_tree_node_24 = (TreeNode24 *)&tree->base_nodes[i];
                offset = (u32)p_tree_node_24->offset;
            }
            else
            {
                offset = tree->base_nodes[i].offset;
            }
            return tree->buf->base_data + offset;
        }
    }
    for (i=0; i < tree->used_nodes; i++)
    {
        if (tree->nodes[i].hash == hash)
        {
            if (gFdrMinorVersion <= 4)
            {
                /* Backwards compatability. The offset field in <= 2.4 version FDR files is
                   a 16 bit value. Cast through a TreeNode24 struct to get correct field
                   from structure. */
                p_tree_node_24 = (TreeNode24 *)&tree->nodes[i];
                offset = (u32)p_tree_node_24->offset;
            }
            else
            {
                offset = tree->nodes[i].offset;
            }
            return tree->buf->data + offset;
        }
    }

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    {
        TreeNode    *p_new_tree_node    = NULL;
        i32         fdr_index           = 0;
        /* DCL: Search in the new incremental fdr's */
        for(fdr_index = 0;fdr_index < MAX_NUM_ALLOWED_DYN_FDRS;fdr_index++)
        {
            if(tree->dyn_fdr_used_nodes[fdr_index] > 0)
            {
                p_new_tree_node = tree->dyn_fdr_nodes[fdr_index];
                for (i = 0; i < tree->dyn_fdr_used_nodes[fdr_index]; i++)
                {
                    if (p_new_tree_node[i].hash == hash)
                    {
                        offset = p_new_tree_node[i].offset;
                        return tree->buf->dyn_fdr_data[fdr_index] + offset;
                    }
                }
            }
        } /* End for loop */
    }
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

    return (u8*)"x";
}

#endif /* #if defined (NAME_TREES) */

/*
 * Return non-zero if ref_cls is a subclass of src_cls
 * Just does subclass check, no interface-implemented checks
 * Going
 */
int
is_subclass(FDGlobals *gp, ClassID src_cls, ClassID ref_cls)
{
    Class *ref_clsp;

    if (src_cls == ref_cls) {
        return 0;
    }
    ref_clsp = gp->classes[ref_cls];
    ref_cls = ref_clsp->super_name;

    while (ref_cls != INVALID_ID_U16) {
        if (ref_cls == src_cls) {
            return 1;
        }
        ref_clsp = gp->classes[ref_cls];
        ref_cls = ref_clsp->super_name;
    }
    return 0;
}

/*
 * Check whether the member (field or method) is accessible from the
 * calling class. src_cls/src_pkg refer to the class being referred to,
 * and ref_cls/ref_pkg to the class doing the referring.
 */
FDerr
check_member_access(FDGlobals *gp, ClassID src_cls, NameID src_pkg,
                    ClassID ref_cls, NameID ref_pkg, u16 flags, u8 instr)
{
    if (IS_PUBLIC(flags)) {
        /* Anyone can access this member */
        if (IS_PUBLIC(gp->classes[src_cls]->access_flags) ||
            (src_pkg == ref_pkg)) {
            return ERR_none;
        } else {
            return ERR_link_package_access;
        }
    } else if (IS_PROTECTED(flags)) {
        if (src_pkg == ref_pkg) {
            return ERR_none;
        }
        if (is_subclass(gp, src_cls, ref_cls)) {
            return ERR_none;
        } else {
            return ERR_link_protected_access;
        }
    } else if (IS_PRIVATE(flags)) {
        if (src_cls != ref_cls) {
            return ERR_link_private_access;
        }
    } else {
        /* Default, or package-level access */
        if (src_pkg != ref_pkg) {
            return ERR_link_package_access;
        }
    }
    if ((instr == opc_getstatic) || (instr == opc_putstatic) ||
            (instr == opc_invokestatic)) {
        if (!IS_STATIC(flags)) {
            return ERR_link_ref_not_static;
        }
    } else {
        if (IS_STATIC(flags)) {
            return ERR_link_ref_not_static;
        }
    }
    return ERR_none;
}


/* loader_init is always called to initialize the FDGlobals structure.
 * actual class loading may or may not take place.  This routine allocates
 * no memory.
 */
void
loader_init(FDGlobals *gp)
{
    gp->classes = NULL;
    gp->num_classes = 0;
    gp->next_buffer_id = 0;
    gp->num_native_meths = 0;
    gp->fd_buffers = NULL;
#ifdef USE_CLASS_HASHTABLE
    PDmemset((char*)&gp->hashtable, -1, sizeof(gp->hashtable)); /* -1 is used as end-of-list marker */
#endif /*USE_CLASS_HASHTABLE*/

#if defined (NAME_TREES)
    gp->buf.data = NULL;
    gp->buf.base_data = NULL;
    gp->cls_tree = &(gp->the_cls_tree);
    gp->fld_meth_tree = &(gp->the_fld_meth_tree);
    gp->meth_sig_tree = &(gp->the_meth_sig_tree);
    gp->cls_tree->base_nodes = 0;
    gp->fld_meth_tree->base_nodes = 0;
    gp->meth_sig_tree->base_nodes = 0;
    gp->cls_tree->num_base_nodes = 0;
    gp->fld_meth_tree->num_base_nodes = 0;
    gp->meth_sig_tree->num_base_nodes = 0;
    gp->cls_tree->used_nodes = 0;
    gp->fld_meth_tree->used_nodes = 0;
    gp->meth_sig_tree->used_nodes = 0;
    gp->cls_tree->nodes = NULL;
    gp->fld_meth_tree->nodes = NULL;
    gp->meth_sig_tree->nodes = NULL;
#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    {
        i32     i   = 0;;
        /* DCL: Init for new inc fdr names tree data */
        for(i = 0;i < MAX_NUM_ALLOWED_DYN_FDRS;i++)
        {
            gp->buf.dyn_fdr_data[i] = NULL;
            gp->cls_tree->dyn_fdr_used_nodes[i] = 0;
            gp->fld_meth_tree->dyn_fdr_used_nodes[i] = 0;
            gp->meth_sig_tree->dyn_fdr_used_nodes[i] = 0;
            gp->cls_tree->dyn_fdr_nodes[i]= NULL;
            gp->fld_meth_tree->dyn_fdr_nodes[i]= NULL;
            gp->meth_sig_tree->dyn_fdr_nodes[i]= NULL;
        }
    }
#endif /* FEATURE_DYNAMIC_CLASS_LOADING */

#endif /* NAME_TREES */
}

/* Need to handle that FD Buffer 0 may be in ROM, and shouldn't be freed */
void
loader_cleanup(FDGlobals *gp)
{
    FDHeader    *fdbuf      = NULL;
    u16         i           = 0;
    u16         num_fdrs    = gp->next_buffer_id;

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
    if(f_fdr_cache_info.mem_allocated == MC_TRUE)
    {
        num_fdrs = MAX_ALLOWED_FDR_LOADING;
    }
#endif

    for (i = 0; i < num_fdrs; i++)
    {
        fdbuf = gp->fd_buffers[i];
        if (fdbuf != NULL)
        {
            if (fdbuf->static_buffer != NULL) {
                PDfree(fdbuf->static_buffer);
            }
            if (fdbuf->static_bitmap != NULL) {
                PDfree(fdbuf->static_bitmap);
            }
            if (fdbuf->ldc_cache != NULL) {
                PDfree(fdbuf->ldc_cache);
            }
            PDfree(fdbuf);
        }

        if(gClassLookupTable[i] != NULL)
        {
            PDfree(gClassLookupTable[i]);
            gClassLookupTable[i] = NULL;
        }
    } /* end for loop */

    if (gp->fd_buffers != NULL) {
        PDfree(gp->fd_buffers);
    }
    if (gp->classes != NULL) {
        PDfree(gp->classes);
    }
#ifdef USE_CLASS_HASHTABLE
    if (gp->hash_next != NULL) {
        PDfree(gp->hash_next);
    }
#endif /*USE_CLASS_HASHTABLE*/

}

void
convert_fdbuf_to_pointers(FDHeader_FDR_File_Data *old_fd, FDHeader *new_fd)
{
    if (old_fd != new_fd) {
        new_fd->magic = old_fd->magic;
        new_fd->major_version = old_fd->major_version;
        new_fd->minor_version = old_fd->minor_version;
        new_fd->fd_size = old_fd->fd_size;
        new_fd->fd_header_size = old_fd->fd_header_size;
        new_fd->byte_order = old_fd->byte_order;
        new_fd->flags = old_fd->flags;
        new_fd->crc = old_fd->crc;
        new_fd->base_crc = old_fd->base_crc;
        new_fd->vm_version = old_fd->vm_version;
        new_fd->main_class_hash = old_fd->main_class_hash;
        new_fd->num_classes = old_fd->num_classes;
        new_fd->num_fields = old_fd->num_fields;
        new_fd->num_methods = old_fd->num_methods;
        new_fd->num_interfaces = old_fd->num_interfaces;
        new_fd->num_clinits = old_fd->num_clinits;
        new_fd->num_native_methods = old_fd->num_native_methods;
        new_fd->num_bytes_classfiles = old_fd->num_bytes_classfiles;
        new_fd->static_field_size = old_fd->static_field_size;
        new_fd->main_class = old_fd->main_class;

        new_fd->classes.cls_offset = old_fd->classes.cls_offset;
        new_fd->interfaces.intf_offset = old_fd->interfaces.intf_offset;
        new_fd->clinits.clinit_offset = old_fd->clinits.clinit_offset;
        new_fd->fields.fld_offset = old_fd->fields.fld_offset;
        new_fd->methods.meth_offset = old_fd->methods.meth_offset;
        new_fd->constants.const_offset = old_fd->constants.const_offset;
        new_fd->native_table.natv_offset = old_fd->native_table.natv_offset;
        new_fd->names.names_offset = old_fd->names.names_offset;

        new_fd->num_constants = old_fd->num_constants;
        /*No need to copy static_buffer, static_bitmap, ldc_cache.*/

        if (gFdrMinorVersion >= 4)
        {
            new_fd->base_classes_table.base_classes_hash_table_offset = old_fd->base_classes_table.base_classes_hash_table_offset;

            new_fd->num_base_classes = old_fd->num_base_classes;
        }
        else
        {
            new_fd->base_classes_table.base_classes_hash_table_offset = 0;

            new_fd->num_base_classes = 0;
        }
    }
    OFFSET_TO_PTR(classes.cls_offset, classes.clsp, (FDClass *));
    OFFSET_TO_PTR(interfaces.intf_offset, interfaces.intfp, (ClassID *));
    OFFSET_TO_PTR(clinits.clinit_offset, clinits.clinitp, (ClassID *));
    OFFSET_TO_PTR(fields.fld_offset, fields.fldp, (FDField *));
    OFFSET_TO_PTR(methods.meth_offset, methods.methp, (FDMethod *));
    OFFSET_TO_PTR(constants.const_offset, constants.constp, (u32 *));
    OFFSET_TO_PTR(native_table.natv_offset, native_table.natvhashp, (u32 *));
    if (gFdrMinorVersion >= 4)
    {
        /* jcw added for incremental FDR support (FDR format >= 2.4) */
        OFFSET_TO_PTR(base_classes_table.base_classes_hash_table_offset, base_classes_table.base_classes_hash_table_p, (u32 *));
    }
    if (new_fd->names.names_offset != 0) {
        OFFSET_TO_PTR(names.names_offset, names.namesp, (u16 *));
    } else {
        new_fd->names.namesp = 0;
    }
    new_fd->static_buffer = NULL;
    new_fd->static_bitmap = NULL;
    new_fd->ldc_cache = NULL;
}

/* JamesW (NDS) inc FDR support - this code appeares to be missing from the original HP code drops!
Update the (non base) elements of the name trees with the name info from the incremental FDR
inc_fd : Pointer to the loaded (byte swapped) incremental FDR
*/

FDerr
update_name_trees_from_incremental(FDGlobals *gp, FDHeader *inc_fd)
{
#if defined (NAME_TREES)
    if (inc_fd->names.namesp != 0) {
        u16 *name_vals;
        TreeNode *name_data;

        name_vals = inc_fd->names.namesp;

        gp->cls_tree->used_nodes = *name_vals++;
        /* skip top_base_node as not used in incremental FDR's */
        name_vals++;
        gp->fld_meth_tree->used_nodes = *name_vals++;
        /* skip top_base_node as not used in incremental FDR's */
        name_vals++;
        gp->meth_sig_tree->used_nodes = *name_vals++;
        /* skip top_base_node as not used in incremental FDR's */
        name_vals++;

        name_data = (TreeNode *)name_vals;
        gp->cls_tree->buf = &gp->buf;
        gp->cls_tree->nodes = name_data;
        name_data += gp->cls_tree->used_nodes;
        gp->fld_meth_tree->buf = &gp->buf;
        gp->fld_meth_tree->nodes = name_data;
        name_data += gp->fld_meth_tree->used_nodes;
        gp->meth_sig_tree->buf = &gp->buf;
        gp->meth_sig_tree->nodes = name_data;
        name_data += gp->meth_sig_tree->used_nodes;
        gp->buf.data = (u8 *)name_data;
    }
#endif
    return ERR_none;
}

/* Used to initialize the name trees when a base FD file (either in ROM
 * or RAM) is being used.  Additional loading may or may not take place
 * after this call occurs.  If additional loading is required, init_loader
 * will be called to set up the runtime-built name trees.
 * The base_fd info is assumed to be in native byte order.
 * extra_classes is a trick to allocate room for classes in an incremental
 * FD file that may be loaded subsequently.  Might as well allocate the
 * space all at once if possible.  extra_classes can be 0.
 */
FDerr
init_base_classes(FDGlobals *gp, FDHeader *base_fd, u16 extra_classes)
{
    u16 i;
    FDClass *clsp;

    if (!base_fd) {
        return ERR_no_base_fd;
    }

#if defined (NAME_TREES)
    if (base_fd->names.namesp != 0) {
        u16 *name_vals;
        TreeNode *name_data;

        name_vals = base_fd->names.namesp;

        gp->cls_tree->num_base_nodes = *name_vals++;
        gp->cls_tree->top_base_node = *name_vals++;
        gp->fld_meth_tree->num_base_nodes = *name_vals++;
        gp->fld_meth_tree->top_base_node = *name_vals++;
        gp->meth_sig_tree->num_base_nodes = *name_vals++;
        gp->meth_sig_tree->top_base_node = *name_vals++;

        if (gFdrMinorVersion <= 3)
        {
            /* 2.3 TreeNode struct is smaller than 2.4 */
            name_data = (TreeNode *)name_vals;
            gp->cls_tree->buf = &gp->buf;
            gp->cls_tree->base_nodes = name_data;
            name_data = (TreeNode *)((u8 *)name_data + (SIZEOF_2_3_TREENODE*gp->cls_tree->num_base_nodes));
            gp->fld_meth_tree->buf = &gp->buf;
            gp->fld_meth_tree->base_nodes = name_data;
            name_data = (TreeNode *)((u8 *)name_data + (SIZEOF_2_3_TREENODE*gp->fld_meth_tree->num_base_nodes));
            gp->meth_sig_tree->buf = &gp->buf;
            gp->meth_sig_tree->base_nodes = name_data;
            name_data = (TreeNode *)((u8 *)name_data + (SIZEOF_2_3_TREENODE*gp->meth_sig_tree->num_base_nodes));
            gp->buf.base_data = (u8 *)name_data;
        }
        else
        {
            name_data = (TreeNode *)name_vals;
            gp->cls_tree->buf = &gp->buf;
            gp->cls_tree->base_nodes = name_data;
            name_data += gp->cls_tree->num_base_nodes;
            gp->fld_meth_tree->buf = &gp->buf;
            gp->fld_meth_tree->base_nodes = name_data;
            name_data += gp->fld_meth_tree->num_base_nodes;
            gp->meth_sig_tree->buf = &gp->buf;
            gp->meth_sig_tree->base_nodes = name_data;
            name_data += gp->meth_sig_tree->num_base_nodes;
            gp->buf.base_data = (u8 *)name_data;
        }
    }
#endif

    gp->classes = (Class **)
        PDalloc((u32)((u32)( (u32)base_fd->num_classes + (u32)extra_classes) * (u32)sizeof(Class *)));
    if (gp->classes == NULL) {
        return ERR_classes_alloc;
    }
#ifdef USE_CLASS_HASHTABLE
    gp->hash_next = (int*) PDalloc((base_fd->num_classes + extra_classes) * sizeof(int));
    if(gp->hash_next == NULL) {
        PDfree(gp->classes);
        gp->classes = NULL;
        return ERR_classes_alloc;
    }
#endif /*USE_CLASS_HASHTABLE*/
    gp->num_classes = base_fd->num_classes;
    gp->max_classes = base_fd->num_classes + extra_classes;
    clsp = base_fd->classes.clsp;
    for (i = 0; i < base_fd->num_classes; i++) {
        gp->classes[i] = (Class *)clsp;
        if (gFdrMinorVersion <= 3)
        {
            clsp = (FDClass *)((u8 *)clsp + SIZEOF_2_3_FDCLASS);
        }
        else
        {
            clsp++;
        }
    }
    if (add_fdbuf_to_list(gp, base_fd) != ERR_none) {
        return ERR_classes_alloc;
    }
    return ERR_none;
}

FDerr
add_fdbuf_to_list(FDGlobals *gp, FDHeader *fdbuf)
{
    FDHeader **list;

    list = (FDHeader **)PDalloc((u32)( (u32)( sizeof(FDHeader *)) *(u32)( ((u32)gp->next_buffer_id+1))  ));
    if (!list) {
        return ERR_fd_buffers_alloc;
    }
    if (gp->next_buffer_id > 0) {
        memcpy(list, gp->fd_buffers,
                    (gp->next_buffer_id)*sizeof(FDHeader *));
    }
    list[gp->next_buffer_id] = fdbuf;
    if (gp->fd_buffers != NULL) {
        PDfree(gp->fd_buffers);
    }
    gp->fd_buffers = list;
    gp->next_buffer_id++;
    return ERR_none;
}

/*
 * Given a FD buffer containing new classes, add pointers to each FDClass
 * in the buffer to the global list of classes, "classes", maintained
 * in the FDGlobals structure.  Expand the global array if there is not
 * enough room to add the new classes.
 */
FDerr
add_classes_to_list(FDGlobals *gp, FDHeader *fdbuf)
{
    FDClass *clsp;
    Class **clstab;
#ifdef USE_CLASS_HASHTABLE
    int *hash_next;
#endif /*USE_CLASS_HASHTABLE*/
    u16 i;
    u16 len;

    len = fdbuf->num_classes + gp->num_classes;
    if ((gp->num_classes + fdbuf->num_classes) > gp->max_classes) {
        /* expand */
        clstab = (Class **)PDalloc((u32)(sizeof(Class *) *(u32) len));
        if (!clstab) {
            return ERR_class_list_alloc;
        }
#ifdef USE_CLASS_HASHTABLE
        hash_next = (int*)PDalloc(sizeof(int) * len);
        if(!hash_next) {
            PDfree(clstab);
            return ERR_class_list_alloc;
        }
#endif /*USE_CLASS_HASHTABLE*/
        gp->max_classes = len;
        if (gp->num_classes > 0) {
            memcpy(clstab, gp->classes, gp->num_classes * sizeof(Class *));
#ifdef USE_CLASS_HASHTABLE
        memcpy(hash_next, gp->hash_next, gp->num_classes * sizeof(int));
        PDmemset((char*)(hash_next+gp->num_classes), -1, (len-gp->num_classes) * sizeof(int));
#endif /*USE_CLASS_HASHTABLE*/
        }
        if (gp->classes != NULL) {
            PDfree(gp->classes);
        }
#ifdef USE_CLASS_HASHTABLE
        if (gp->hash_next != NULL) {
            PDfree(gp->hash_next);
        }
        gp->hash_next = hash_next;
#endif /*USE_CLASS_HASHTABLE*/
        gp->classes = clstab;
    }
    clsp = CLASSES(fdbuf);
    for (i = gp->num_classes; i < len; i++) {
        gp->classes[i] = (Class *)clsp;
        if (gFdrMinorVersion <= 3)
        {
            clsp = (FDClass *)((u8 *)clsp + SIZEOF_2_3_FDCLASS);
        }
        else
        {
            clsp++;
        }
    }
    gp->num_classes += fdbuf->num_classes;

    return ERR_none;
}

#ifdef USE_CLASS_HASHTABLE
/* Create a hash table mapping a class's hash_id to an index in gp->classes[].  Each Class has
   a hash_next value containing the next index in a singly-linked list of classes that hash
   into the same bucket.  -1 is used as the end marker in this list; this is initialised in
   loader_init(). */
static void hashCreate(FDGlobals *gp)
{
    int i;
    for(i=0; i<gp->num_classes; ++i){
        if(gp->classes[i] != NULL)
        {
            const u32 h = CLASS_HASH(gp->classes[i]->hash_id);
            gp->hash_next[i] = gp->hashtable[h];
            gp->hashtable[h] = i;
        }
    }
}

/* Look up a hash_id in the linked list created by hashCreate() above, and return the appropriate
   index into gp->classes[].  If it's not found, then instead return -1. */
static int hashFind(FDGlobals *gp,u32 hash_id)
{
    const u32 h = CLASS_HASH(hash_id);
    int i = gp->hashtable[h];
    while(i != -1){
        if(gp->classes[i]->hash_id == hash_id){
            break;
        }
        i = gp->hash_next[i];
    }
    return i;
}
#endif /*USE_CLASS_HASHTABLE*/



static i32 skipNumerals(char *str)
{
	i32 i = 0;
	for(i = 0; str[i] != '\0'; i++)
	{
		if(! ISDIGIT(str[i]))
		{
			break;
		}
	}
	return i;
}
/*For a version string of the form maj.mid.min_minimum or maj.mid.min*/
static u32 getVersionNumber_old(char *versionString)
{
	u32 ret = 0;
	i32 idx = 0;
	unsigned int major_ver, mid_ver,min_ver, minimum_ver = 0;
	char*tempStr = versionString;

	if((idx = skipNumerals(tempStr)) != 0)
	{
		tempStr = tempStr + idx;
		if( tempStr[0] == '.' && ((idx = skipNumerals(tempStr + 1))) != 0)
		{
			tempStr = tempStr + idx + 1;
			if(tempStr[0] == '.' && ((idx = skipNumerals(tempStr + 1))) != 0)
			{
				tempStr = tempStr + idx + 1;
				if(tempStr[0] == '\0' || tempStr[0] == ' ') /*No minimum version*//*Currently the version is appended with Date also*/
				{
					sscanf((char *)versionString, "%u.%u.%u", &major_ver, &mid_ver, &min_ver);
					ret = (0 << 24) | (min_ver << 16 )| (mid_ver << 8) | (major_ver); /*For readability .expect the compiler to optimize this*/
					EPGE_DBG(("major = %u mid = %u minor = %u ret = %x \n", major_ver, mid_ver, min_ver, ret ));
				}
				else if(tempStr[0] == '_' && ((idx = skipNumerals(tempStr + 1))) != 0)
				{
					sscanf((char *)versionString, "%u.%u.%u_%u", &major_ver, &mid_ver, &min_ver, &minimum_ver);
					ret = (minimum_ver << 24 )| (min_ver << 16 )| (mid_ver << 8) | (major_ver);
					EPGE_DBG(("major = %u mid = %u minor = %u  mini = %x Ret = %x \n", major_ver, mid_ver, min_ver , minimum_ver, ret));
				}
			}
		}
	}
	return ret;
}

/*For a version string of the form CI.XXXX*/

static u32 getVersionNumber_new(char *versionString)
{
	u32 ret = 0;

	if( !strncmp(versionString, "CI.", 3))
	{
		ret = (u32)atoi(versionString + 3); /*expects a +ve number always*/
	}
	return ret;
}

static BOOLEAN compare_vmversion(char *field_epgever_str, u32 fdr_epgeversion)
{
	u32 epgeversion = 0;
	if(field_epgever_str != NULL)
	{
		if((epgeversion = getVersionNumber_new(field_epgever_str)) == 0)
	{
			epgeversion = getVersionNumber_old(field_epgever_str);
		}
	}
	return(epgeversion == fdr_epgeversion);
}
/* Construct the class lookup tables for incremental FDR's.
   These tables are used whenever a class ID is read from the code stream -
   (opc_new for instance). They are used to resolve class ID's that are stored in
   an incremental FDR to the current base FDR. The incremental FDR could have been
   built against a different version of the base FDR */
FDerr
build_inc_fdr_class_lookup_tables(FDGlobals *gp, FDHeader *fdbuf,u16 fdbuff_id)
{
    u32     i,j;
    FDerr   ret         = ERR_none;
    u32     num_classes = 0;
    u32     start_index = 0;
 	char *vmversion_str = GetMHCoreEPGEngVersion();

    num_classes = fdbuf->num_base_classes + fdbuf->num_classes;/* To accomodate more number of classes in inc look up if inc was built against bigger base */
    start_index = (fdbuff_id == LOOKUP_TABLE_INC) ? (gp->fd_buffers[0]->num_classes) : (CLASS_START_OFFSET(gp,fdbuff_id));

    gClassLookupTable[fdbuff_id] = PDalloc((u32)(num_classes * sizeof(u32)));
    if (gClassLookupTable[fdbuff_id] != NULL)
    {
        if(fdbuf->num_base_classes > gp->fd_buffers[0]->num_classes)
        {
            /* Not enough room for all the classes -- perhaps because the incremental FDR
               was compiled against a bigger base FDR.  Give up now, rather than wasting
               time looking until we find a sample item that's not there.

               (Ignoring both this error and the other error return below, and increasing
               the size of gClassLookupTable[LOOKUP_TABLE_INC][] should allow such FDR
               files to work, provided they don't actually call the missing classes.
               No error checking would be done, though.  Either GET_CLASSID would need
               to do some validation, or else the java code should be disassembled and
               validated separately.  Left as an exercise.) */
            FD_MSG(("Application was built against bigger FDR"));
        }

            /* no need of remapping inc classes to base classes if inc fdr was built against same vm version */
            if(compare_vmversion(vmversion_str, fdbuf->vm_version) && (gp->num_classes == (fdbuf->num_base_classes + fdbuf->num_classes)))
            {
                FD_MSG(("incremental fdr was built against same engine version :: no need of remapping inc classes to base classes"));
                for (i=0; i < fdbuf->num_base_classes; i++)
                {
                    gClassLookupTable[fdbuff_id][i] = i;
                }
        }
        else
        {
            /* build up the class lookup table to resolve class indexes from inc to base */
            for (i=0; i < fdbuf->num_base_classes; i++)
            {
                for (j=0; j < gp->fd_buffers[0]->num_classes; j++)
                {
                    if (fdbuf->base_classes_table.base_classes_hash_table_p[i] == gp->fd_buffers[0]->classes.clsp[j].hash_id)
                    {
                        gClassLookupTable[fdbuff_id][i] = j;
                        break;
                    }
                }
                if (j== gp->fd_buffers[0]->num_classes)
                {
                    FD_MSG(("Failed to find class in base FDR => missing class Hash = 0x%x", fdbuf->base_classes_table.base_classes_hash_table_p[i]));
                        gClassLookupTable[fdbuff_id][i] = INVALID_ID_U16;
                    }
                }
            }

            if(ret == ERR_none)
            {
                /* Build up the class lookup table to resolve class indexes from inc to inc */
                for (i = 0; i < fdbuf->num_classes; i++)
                {
                    gClassLookupTable[fdbuff_id][fdbuf->num_base_classes + i] = (u32)( start_index + i);
            }
        }
    }
    else
    {
        ret = ERR_class_lookup_alloc;
    }

#ifdef USE_CLASS_HASHTABLE
    if(ret == ERR_none)
    {
        hashCreate(gp); /* create lookup hashtable, mapping from hash_id to gp->classes[] index */
    }
#endif /*USE_CLASS_HASHTABLE*/

    return ret;
}

/* Build class look up table for base fdr */
FDerr
build_base_fdr_class_lookup_table(FDGlobals *gp)
{
    u32     i   = 0;
    FDerr   ret = ERR_none;

    gClassLookupTable[LOOKUP_TABLE_BASE] = PDalloc((u32)(gp->max_classes * sizeof(u32)));
    if (gClassLookupTable[LOOKUP_TABLE_BASE] != NULL)
    {
        /* build up the class lookup table to resolve class indexes from base to base */
        for (i = 0; i < gp->max_classes; i++)
        {
            gClassLookupTable[LOOKUP_TABLE_BASE][i] = i;
        }
    }
    else
    {
        ret = ERR_class_lookup_alloc;
    }

    return ret;
}

#ifdef USE_CLASS_HASHTABLE
/* Update the super_name field of all FD Class structures stored in the incremental FD buffer supplied. The super_name
   could refer to a class in the base FD buffer, in which case this needs to be updated to the correct index of the
   super class. */
FDerr
update_class_super_name(FDGlobals *gp, FDHeader *fdbuf)
{
    FDClass *clsp;
    FDerr   ret = ERR_none;
    u16     cls_count;

    clsp = CLASSES(fdbuf);
    for (cls_count=0; cls_count < fdbuf->num_classes; cls_count++)
    {
        int i = hashFind(gp, clsp->super_hash);
        if(i != -1){
            if (clsp->super_name != i)
            {
                FD_MSG_DEBUG(("\nclsp->super_name %d modified to %d",clsp->super_name,i));
                clsp->super_name = i;
            }
        }else if(clsp->super_name!=0){
            /* clsp->super_name of 0 means java/lang/Object */
            FD_MSG(("Failed to find class whilst updating class super name"));
            ret = ERR_missing_class;
            break;
        }
        clsp++;
    }
    return ret;
}

/* Update the owner_cls field of all FD Method structures stored in the incremental FD buffer supplied. The owner_cls
   could refer to a class in the base FD buffer, in which case this needs to be updated to the correct index of the
   class. */
FDerr
update_method_owner_class(FDGlobals *gp, FDHeader *fdbuf)
{
    FDMethod *methp;
    FDerr   ret = ERR_none;
    u16     meth_count;

    methp = METHODS(fdbuf);
    for (meth_count=0; meth_count < fdbuf->num_methods; meth_count++)
    {
        int i = hashFind(gp, methp->owner_cls_hash);
        if(i != -1){
            if (methp->owner_cls != i)
            {
                FD_MSG_DEBUG(("\nmethp->owner_cls %d modified to %d",methp->owner_cls, i));
                methp->owner_cls = i;
            }
        }else{
            FD_MSG(("Failed to find class whilst updating method owner class"));
            ret = ERR_missing_class;
            break;
        }
        methp++;
    }
    return ret;
}

/* Update the owner_cls field of all FD Field structures stored in the incremental FD buffer supplied. The owner_cls
   could refer to a class in the base FD buffer, in which case this needs to be updated to the correct index of the
   class. */
FDerr
update_field_owner_class(FDGlobals *gp, FDHeader *fdbuf)
{
    FDField *fieldp;
    FDerr   ret = ERR_none;
    u16     field_count;

    fieldp = FIELDS(fdbuf);
    for (field_count=0; field_count < fdbuf->num_fields; field_count++)
    {
        int i = hashFind(gp, fieldp->owner_cls_hash);
        if(i != -1){
            if (fieldp->owner_cls != i)
            {
                FD_MSG_DEBUG(("\nfieldp->owner_cls %d modified to %d",fieldp->owner_cls, i));
                fieldp->owner_cls = i;
            }
        }else{
            FD_MSG(("Failed to find class whilst updating field owner"));
            ret = ERR_missing_class;
            break;
        }
        fieldp++;
    }
    return ret;
}

#else /*USE_CLASS_HASHTABLE*/

/* Update the super_name field of all FD Class structures stored in the incremental FD buffer supplied. The super_name
   could refer to a class in the base FD buffer, in which case this needs to be updated to the correct index of the
   super class. */
FDerr
update_class_super_name(FDGlobals *gp, FDHeader *fdbuf)
{
    FDClass *clsp;
    u16     i;
    FDerr   ret = ERR_none;
    u16     cls_count;

    clsp = CLASSES(fdbuf);
    for (cls_count=0; cls_count < fdbuf->num_classes; cls_count++)
    {
        for (i=0; i < gp->num_classes; i++)
        {
            if (gp->classes[i] != NULL && clsp->super_hash == gp->classes[i]->hash_id)
            {
                if (clsp->super_name != i)
                {
                    FD_MSG_DEBUG(("\nclsp->super_name %d modified to %d",clsp->super_name,i));
                    clsp->super_name = i;
                }
                break;
            }
        }
        /* clsp->super_name of 0 means java/lang/Object */
        if ((i==gp->num_classes) && (clsp->super_name!=0))
        {
            FD_MSG(("Failed to find class whilst updating class super name"));
            ret = ERR_missing_class;
            break;
        }
        clsp++;
    }
    return ret;
}

/* Update the owner_cls field of all FD Method structures stored in the incremental FD buffer supplied. The owner_cls
   could refer to a class in the base FD buffer, in which case this needs to be updated to the correct index of the
   class. */
FDerr
update_method_owner_class(FDGlobals *gp, FDHeader *fdbuf)
{
    FDMethod *methp;
    u16     i;
    FDerr   ret = ERR_none;
    u16     meth_count;

    methp = METHODS(fdbuf);
    for (meth_count=0; meth_count < fdbuf->num_methods; meth_count++)
    {
        for (i=0; i < gp->num_classes; i++)
        {
            if (gp->classes[i] != NULL && gp->classes[i]->hash_id == methp->owner_cls_hash)
            {
                if (methp->owner_cls != i)
                {
                    FD_MSG_DEBUG(("\nmethp->owner_cls %d modified to %d",methp->owner_cls, i));
                    methp->owner_cls = i;
                }
                break;
            }
        }
        if (i==gp->num_classes)
        {
            FD_MSG(("Failed to find class whilst updating method owner class"));
            ret = ERR_missing_class;
            break;
        }
        methp++;
    }
    return ret;
}

/* Update the owner_cls field of all FD Field structures stored in the incremental FD buffer supplied. The owner_cls
   could refer to a class in the base FD buffer, in which case this needs to be updated to the correct index of the
   class. */
FDerr
update_field_owner_class(FDGlobals *gp, FDHeader *fdbuf)
{
    FDField *fieldp;
    u16     i;
    FDerr   ret = ERR_none;
    u16     field_count;

    fieldp = FIELDS(fdbuf);
    for (field_count=0; field_count < fdbuf->num_fields; field_count++)
    {
        for (i=0; i < gp->num_classes; i++)
        {
            if (gp->classes[i] != NULL && gp->classes[i]->hash_id == fieldp->owner_cls_hash)
            {
                if (fieldp->owner_cls != i)
                {
                    FD_MSG_DEBUG(("\nfieldp->owner_cls %d modified to %d",fieldp->owner_cls, i));
                    fieldp->owner_cls = i;
                }
                break;
            }
        }
        if (i==gp->num_classes)
        {
            FD_MSG(("Failed to find class whilst updating field owner"));
            ret = ERR_missing_class;
            break;
        }
        fieldp++;
    }
    return ret;
}

#endif /*USE_CLASS_HASHTABLE*/

/* Update the name field of all FD Method structures stored in the incremental FD buffer supplied. The name
   could be the index of a FD MEthod in the base FD buffer, in which case this needs to be updated to the
   correct name of the FD Method. Note that the name field is only used to extract the real name from the name
   trees (except for the standard names such as METHNAME_CLINIT) */
FDerr
update_method_name(FDGlobals *gp, FDHeader *fdbuf)
{
    FDMethod    *methp;
    Class     *clsp;
    FDMethod    *src_meth;
    u16         i,j;
    FDerr       ret = ERR_none;

    methp = METHODS(fdbuf);
    for (i=0; i < fdbuf->num_methods; i++)
    {
        clsp = gp->classes[methp->owner_cls];
        src_meth = get_method(gp->fd_buffers[clsp->fd_buffer_id], clsp->first_method_index);
        for (j = 0; j < clsp->num_methods; j++, src_meth++)
        {
            if ((src_meth->name_hash == methp->name_hash) &&
                (src_meth->sig_hash == methp->sig_hash))
            {
                if (methp->meth_prop.name_id.name != src_meth->meth_prop.name_id.name)
                {
                    FD_MSG_DEBUG(("\nmethp->name %d modified to %d",methp->name, src_meth->name));
                    methp->meth_prop.name_id.name = src_meth->meth_prop.name_id.name;
                }
                break;
            }
        }
        if (j==clsp->num_methods)
        {
            FD_MSG(("Failed to find class whilst updating method name"));
            ret = ERR_missing_class;
            break;
        }
        methp++;
    }
    return ret;
}

/* Modify the offset of any fields referenced in the base FDR from this incremental FDR. The
   incremental FDR may not have been built against the current base FDR */
FDerr
update_external_field_offsets(FDGlobals *gp, FDHeader *fdbuf)
{
    FDField *fieldp;
    FDHeader *base_fd;
    FDField *src_field;
    u16 baseFieldCount;
    u16 incrementalFieldCount;
    FDerr   ret = ERR_none;

    base_fd = gp->fd_buffers[0];
    /* Count through every field in the supplied incremental FD buffer */
    for (incrementalFieldCount=0; incrementalFieldCount < fdbuf->num_fields; incrementalFieldCount++)
    {
        fieldp = get_field(fdbuf,incrementalFieldCount);
        if ((fieldp->flags & ATT_IS_EXTERNAL) == ATT_IS_EXTERNAL)
        {
            /* If the FD field is marked as external then find its matching definition in the base FD buffer
               and update the offset field from the base FD field definition. */
            src_field = FIELDS(base_fd);
            for (baseFieldCount = 0; baseFieldCount < base_fd->num_fields; baseFieldCount++, src_field++)
            {
                if (fieldp->hash == src_field->hash)
                {
                    FD_MSG_DEBUG(("\nfieldp->offset %d modified to %d",fieldp->offset, src_field->offset));
                    fieldp->offset = src_field->offset;
                    break;
                }
            }
            if (baseFieldCount==base_fd->num_fields)
            {
                FD_MSG(("Failed to find class whilst updating field offset"));
                ret = ERR_missing_class;
                break;
            }
        }
    }
    return ret;
}

/* Modify the offset of any methods referenced in the base FDR from this incremental FDR. The
   incremental FDR may not have been built against the current base FDR */
FDerr
update_external_code_offsets(FDGlobals *gp, FDHeader *fdbuf)
{
    FDMethod    *methp;
    Class     *clsp;
    FDHeader    *base_fd;
    FDMethod    *src_meth;
    u16         i;
    FDerr   ret = ERR_none;

    base_fd = gp->fd_buffers[0];
    /*
     * External methods are stored at the end of the list of methods, so start
     * at the end of the list and work backwards.
     */
    methp = METHODS(fdbuf) + (fdbuf->num_methods - 1);
    while ((methp->flags & ATT_IS_EXTERNAL) == ATT_IS_EXTERNAL)
    {
        if (!(IS_NATIVE(methp->flags)) && (methp->code.code_offset != 0))
        {
            clsp = gp->classes[methp->owner_cls];
            src_meth = get_method(base_fd, clsp->first_method_index);
            for (i = 0; i < clsp->num_methods; i++, src_meth++)
            {
                if ((src_meth->name_hash == methp->name_hash) &&
                    (src_meth->sig_hash == methp->sig_hash))
                {
                    /*Note that the (u32) casts on the next line are
                      important.  The 5512 compiler has issues with
                      doing overflowing pointer subtraction (as
                      described in CQ67118 and CQ67121); if (u8*) were
                      used, then the new code_offset would always get
                      the magic number 0x80000041, causing mysterious
                      behaviour later. */
#ifdef ENABLE_LP64_SUPPORT
                    methp->code.code_offset = (i32)(((uintptr_t)src_meth + (u32)src_meth->code.code_offset) - (uintptr_t)methp);
#else
                    methp->code.code_offset = (i32)(((u32)src_meth + (u32)src_meth->code.code_offset) - (u32)methp);
#endif
                    methp->num_args = src_meth->num_args;
                    methp->num_exceptions = src_meth->num_exceptions;
                    methp->num_locals = src_meth->num_locals;
                    methp->max_stack = src_meth->max_stack;
                    methp->flags = src_meth->flags | ATT_IS_EXTERNAL;
                    break;
                }
            }
            if (i==clsp->num_methods)
            {
                FD_MSG(("Failed to find implementation of external method whilst updating code offsets\n"));
				ret = ERR_missing_external_method;
                break;
            }
        }
        --methp;
    }
	return ret;
}

FDMethod *get_method(FDHeader *header, int i)
{
    if (gFdrMinorVersion <= 3)
    {
        /* FDMethod is smaller for version <= 2.3 FDR files */
        return (FDMethod *)((u8 *)header->methods.methp + (i*SIZEOF_2_3_FDMETHOD));
    }
    else
    {
        return (header->methods.methp + i);
    }
}

FDField *get_field(FDHeader *header, int i)
{
    if (gFdrMinorVersion <= 3)
    {
        /* FDField is smaller for version <= 2.3 FDR files */
        return ((FDField *)((u8 *)(FDBUF(header)->fields.fldp) + ((i) * SIZEOF_2_3_FDFIELD)));
    }
    else
    {
        return (header->fields.fldp + i);
    }
}

/* Modify the index of each native method reference within the incremental FDR so
   that it is valid for use with the base FDR native method mapping table (which
   maps a base FDR native method index to the corresponding VM native method index) */
FDerr
update_native_method_index(FDGlobals *gp, FDHeader *fdbuf)
{
    FDMethod    *methp;
    Class       *clsp;
    FDHeader    *base_fd;
    FDMethod    *src_meth;
    u16         i;
    u16         j;
	FDerr       ret = ERR_none;

    base_fd = gp->fd_buffers[0];
    methp = METHODS(fdbuf);

    /* Search the incremental FDR for all references to native methods */
    for (i = 0; i < fdbuf->num_methods; i++)
    {
        if (IS_NATIVE(methp->flags))
        {
            clsp = gp->classes[methp->owner_cls];
            src_meth = get_method(base_fd, clsp->first_method_index);

            /* Search the base FDR for the corresponding native method */
            for (j = 0; j < clsp->num_methods; j++, src_meth++)
            {
                if ((src_meth->name_hash == methp->name_hash) &&
                    (src_meth->sig_hash == methp->sig_hash))
                {
                    /* Update the native method index in the incremental FDR with
                       the native method index in the base FDR as we know it is
                       valid with the base FDR native method mapping table */
                    methp->code.native_index = src_meth->code.native_index;
                    break;
                }
            }
            if (j==clsp->num_methods)
            {
                FD_MSG(("Failed to find native method whilst updating references\n"));
				ret = ERR_missing_native_method;
                break;
            }
        }
        ++methp;
    }
	return ret;
}

#ifdef JAVA_PROFILE
/* NOTE use of malloc and free in these routines - this is OK as JAVA_PROFILE is only defined
   on Win32. Don't use APIMalloc & friends to make sure the CORE heap is as similar as possible
   on a Win32 and STB build */
int
init_tree(NameTree *tree, NameBuffer *buf, u16 size)
{
    tree->buf = buf;
    tree->max_nodes = size;
    tree->used_nodes = 0;
    tree->top_node = INVALID_ID_U16;
    tree->nodes = (TreeNode *)malloc(sizeof(TreeNode) * size);
    if (!tree->nodes) {
        return 1;
    }
    return 0;
}

u16
add_new_node(NameTree *tree, u8 *str, u16 parent_index, int compare)
{
    TreeNode *nodes;
    u8 *new_buf;
    u32 new_size;
    u32 len;

    if (tree->used_nodes >= tree->max_nodes) {
        /* need to allocate more nodes for this tree */
        new_size = tree->max_nodes + tree->max_nodes/2;
        if (new_size > MAX_TREE_NODES) {
            FD_ERR(("Error: name heap limit exceeded!\n"));
            return INVALID_ID_U16;
        }
        nodes = (TreeNode *)malloc(sizeof(TreeNode) * new_size);
        if (!nodes) {
            FD_ERR(("Error: out of memory adding to heap!\n"));
            return INVALID_ID_U16;
        }
        memcpy(nodes, tree->nodes, tree->max_nodes * sizeof(TreeNode));
        free(tree->nodes);
        tree->nodes = nodes;
        tree->max_nodes = (u16)new_size;
    }
    len = strlen(str) + 1;
    if ((tree->buf->used + len) > tree->buf->size) {
        /* We have run out of room in the shared buffer. Increase size */
        new_size = tree->buf->size + tree->buf->size/2;
        if (new_size > MAX_BUFFER_SIZE) {
            FD_ERR(("Error: name heap limit exceeded!\n"));
            return INVALID_ID_U16;
        }
        new_buf = (u8 *)malloc(new_size);
        if (!new_buf) {
            FD_ERR(("Error: out of memory adding to heap!\n"));
            return INVALID_ID_U16;
        }
        memcpy(new_buf, tree->buf->data, tree->buf->size);
        free(tree->buf->data);
        tree->buf->data = new_buf;
        tree->buf->size = new_size;
    }
    nodes = tree->nodes + tree->used_nodes;
    new_buf = tree->buf->data + tree->buf->used;
    memcpy(new_buf, str, len);
    /* JamesW, CQ20243 : no change to the access of nodes->offset here as its built on the fly and
       not read frm the FDR */
    nodes->offset = tree->buf->used;
    nodes->left = INVALID_ID_U16;
    nodes->right = INVALID_ID_U16;
    if (parent_index == INVALID_ID_U16) {
        tree->top_node = 0;
    } else {
        nodes = tree->nodes + parent_index;
        if (compare < 0) {
            nodes->left = tree->used_nodes;
        } else {
            nodes->right = tree->used_nodes;
        }
    }
    tree->buf->used += len;
    tree->used_nodes++;
    return (tree->used_nodes - 1) + tree->num_base_nodes;
}

u16
find_tree_node(NameTree *tree, u8 *str, u16 *parent_index, int *compare)
{
    u8 *buf;
    TreeNode *nodes;
    TreeNode *base_nodes = tree->base_nodes;
    u16 curr_index;
    u16 prev_index;
    int comp;
    int try_count = 1;

    while (try_count) {
        if (base_nodes != 0) {
            nodes = tree->base_nodes;
            buf = tree->buf->base_data;
            curr_index = tree->top_base_node;
            base_nodes = 0;
            try_count = 2;
        } else {
            buf = tree->buf->data;
            nodes = tree->nodes;
            curr_index = tree->top_node;
            if (!nodes) {
                return INVALID_ID_U16;
            }
        }
        prev_index = INVALID_ID_U16;
        comp = 0;
        while (curr_index != INVALID_ID_U16) {
            /* JamesW, CQ20243 : no change to the access of nodes->offset here as its built on the fly and
               not read frm the FDR */
            comp = strcmp(str, buf + nodes[curr_index].offset);
            if (comp == 0) {
                if (try_count == 1) {
                    return curr_index + tree->num_base_nodes;
                } else {
                    return curr_index;
                }
            }
            prev_index = curr_index;
            curr_index = (comp < 0) ? nodes[curr_index].left :
                                        nodes[curr_index].right;
        }
        if (parent_index) {
            *parent_index = prev_index;
            *compare = comp;
        }
        --try_count;
    }
    return INVALID_ID_U16;
}

u16
add_tree_node(NameTree *tree, u8 *str)
{
    u16 found_index;
    u16 parent_index;
    int compare;

    /* First try to find the element.  If find fails, add the element */
    found_index = find_tree_node(tree, str, &parent_index, &compare);
    if (found_index == INVALID_ID_U16) {
        /* Not found - add new node */
        found_index = add_new_node(tree, str, parent_index, compare);
    }
    return found_index;
}

#endif /* JAVA_PROFILE */

/* not used - maybe useful code though in the future?? */
#if 0
FDerr fixupExternalFieldIndexes(FDGlobals *gp, FDHeader *fdbuf)
{
    FDMethod    *methp;
    u16         methCount, codeCount;
    u8          *jpc;
    CodeHeader  *ch;
    jboolean    ins_wide = MC_FALSE;

    methp = METHODS(fdbuf);
    for (methCount=0; methCount < fdbuf->num_methods; methCount++, methp++)
    {
        jpc = BYTECODES(methp, CODE_HEADER(methp));
        ch = CODE_HEADER(methp);
        for (codeCount=0; codeCount < ch->code_len; codeCount++)
        {
            switch (jpc[codeCount])
            {
                case opc_newarray:
                case opc_sipush:
                case opc_bipush:
                case opc_aload:
                case opc_iload:
                case opc_istore:
                case opc_astore:
                case opc_ldc:
                case opc_ldc_String:
                case opc_lload:
                case opc_lstore:
                    /* these opcodes take 1 byte parameter in code stream */
                    if(ins_wide) {
                        codeCount += 2;
                        ins_wide = MC_FALSE;
                    }
                    else
                    {
                        codeCount++;
                    }
                    break;
                case opc_getfield:
                case opc_putfield:
                case opc_ifeq:
                case opc_ifne:
                case opc_iflt:
                case opc_ifgt:
                case opc_ifle:
                case opc_ifge:
                case opc_if_icmple:
                case opc_if_icmpgt:
                case opc_if_icmpge:
                case opc_if_icmplt:
                case opc_if_icmpne:
                case opc_if_acmpne:
                case opc_if_icmpeq:
                case opc_if_acmpeq:
                case opc_goto_w:
                case opc_goto:
                case opc_anewarray:
                case opc_invokevirtual:
                case opc_invokenonvirtual:
                case opc_invokestatic:
                case opc_ldc_w:
                case opc_ldc_w_String:
                case opc_ldc2_w:
                case opc_checkcast:
                case opc_instanceof:
                case opc_new:
                    /* two bytes in code stream for params */
                    codeCount += 2;
                    if (*jpc == opc_goto_w)
                    {
                        /* 32 bit offset */
                        codeCount += 2;
                    }
                    break;
                case opc_iinc:
                    /* iinc index,const */
                    codeCount += 2;
                    if (ins_wide)
                    {
                        codeCount++;
                        ins_wide = MC_FALSE;
                    }
                    break;
                case opc_multianewarray:
                    /* index1,index2,dimensions */
                    codeCount += 3;
                    break;
                case opc_invokeinterface:
                    /* index1,index2,count,0 */
                    codeCount += 4;
                    break;
                case opc_wide:
                    ins_wide = MC_TRUE;
                    break;
                case opc_getstatic:
                case opc_putstatic:
                    /* two bytes in code stream for field index */
                    codeCount += 2;
                    break;
                default:
                    /* simple instruction with no parameters */
                    break;
            }   /* switch (*jpc) */
        }
    }
    return ERR_none;
}
#endif

#ifdef FEATURE_DYNAMIC_CLASS_LOADING
/* Adds the given fdr to the list(gp->fd_buffers) */
FDerr
    add_dynamic_fdbuf_to_list(FDGlobals *gp, FDHeader *fdbuf,u16 *fdr_index)
    {
        MCError     vmerr   = MCErrGrp_vmerr;
        FDHeader    **list  = NULL;
        u16         i       = 0;

        /* Check if memory is pre allocated or not */
        if(f_fdr_cache_info.mem_allocated == MC_FALSE)
        {
            /* Pre allocate the memory for the max possible number of dynamic FDR's allowed to
                load */
            list = (FDHeader **)PDalloc( (u32)(sizeof(FDHeader *) * MAX_ALLOWED_FDR_LOADING) );
            if (!list && gp->next_buffer_id < MAX_DEFAULT_FDR_LOADING)
            {
                return ERR_fd_buffers_alloc;
            }

            if (gp->next_buffer_id > 0 && gp->fd_buffers != NULL)
            {
                /* Copy the default fdr's references */
                memcpy(list, gp->fd_buffers, (gp->next_buffer_id) * sizeof(FDHeader *));
                /* Set the new allocated memory with NULL reference */
                PDmemset((FDHeader *)(list + gp->next_buffer_id), 0,  MAX_NUM_ALLOWED_DYN_FDRS * sizeof(FDHeader *));
                /* Free the fd buffers list */
                PDfree(gp->fd_buffers);
            }

            list[gp->next_buffer_id] = fdbuf;
            *fdr_index = gp->next_buffer_id;
            gp->fd_buffers = list;
            gp->next_buffer_id++;
            vmerr = ERR_none;
        }
        else
        {
            /* Find the empty slot and fill */
            for(i = MAX_DEFAULT_FDR_LOADING;i < MAX_ALLOWED_FDR_LOADING;i++)
            {
                if(gp->fd_buffers[i] == NULL)
                {
                    gp->fd_buffers[i] = fdbuf;
                    *fdr_index = i;
                    vmerr = ERR_none;
                    break;
                }
            }
            gp->next_buffer_id++;
        }

        return vmerr;
    }

/* Adds the classes of dynamic loaded fdr to list(gp->classes) */
FDerr
    add_dynamic_fdr_classes_to_list(FDGlobals *gp, FDHeader *fdbuf,u16 fdr_index)
    {
        FDClass     *clsp;
        Class       **clstab;
    #ifdef USE_CLASS_HASHTABLE
        int         *hash_next;
    #endif /*USE_CLASS_HASHTABLE*/
        u16         i;
        u16         len;
        u16         start_index;

        if(f_fdr_cache_info.mem_allocated == MC_FALSE)
        {
            /* Pre allocate the memory for the max possible number of classes */
            len = (MAX_NUM_CLASSES_IN_DYN_FDR * MAX_NUM_ALLOWED_DYN_FDRS) + gp->num_classes;
            clstab = (Class **)PDalloc((u32)(sizeof(Class *) *(u32) len));
            if (!clstab)
            {
                return ERR_class_list_alloc;
            }

        #ifdef USE_CLASS_HASHTABLE
            /* Allocate the memory for hash table with number of classes */
            hash_next = (int*)PDalloc(sizeof(int) * len);
            if(!hash_next) {
                PDfree(clstab);
                return ERR_class_list_alloc;
            }
        #endif /*USE_CLASS_HASHTABLE*/

            gp->max_classes = len;

            if (gp->num_classes > 0)
            {
                memcpy(clstab, gp->classes, gp->num_classes * sizeof(Class *));
                PDmemset((Class **)(clstab + gp->num_classes), 0, (len - gp->num_classes)* sizeof(Class *));
        #ifdef USE_CLASS_HASHTABLE
                /* Reset the Hash Table  & hash collision array with -1(end-of-list marker ) */
                PDmemset((char*)&gp->hashtable, -1, sizeof(gp->hashtable));
                PDmemset((char*)(hash_next), -1, len * sizeof(int));
        #endif /*USE_CLASS_HASHTABLE*/
            }

            if (gp->classes != NULL)
            {
                PDfree(gp->classes);
            }
            gp->classes = clstab;
            gp->num_classes = len;

        #ifdef USE_CLASS_HASHTABLE
            if (gp->hash_next != NULL)
            {
                PDfree(gp->hash_next);
            }
            gp->hash_next = hash_next;
        #endif /*USE_CLASS_HASHTABLE*/

        } /* End if(f_fdr_cache_info.mem_allocated == MC_FALSE) */

        start_index = CLASS_START_OFFSET(gp,fdr_index);

        clsp = CLASSES(fdbuf);
        for (i = start_index; i < start_index + fdbuf->num_classes; i++)
        {
            gp->classes[i] = (Class *)clsp;
            clsp++;
        }

        return ERR_none;
    }

/* Updates the fdr buffer id in the FDR passed with fdr_index */
void
    update_dynamic_fdr_index(FDGlobals *gp,FDHeader *fdbuf,u16 fdr_index)
    {
        u16         i       = 0;
        FDClass     *clsp   = NULL;
        FDMethod    *methp  = NULL;

        /* The fd_buffer_id for each class & method in the new FDR is
            updated with given fdr index */
        clsp = CLASSES(fdbuf);
        for (i = 0; i < fdbuf->num_classes; i++)
        {
            clsp->fd_buffer_id = fdr_index;
            clsp++;
        }

        methp = METHODS(fdbuf);
        for (i = 0; i < fdbuf->num_methods; i++)
        {
            /* An incremental FDR contains the methods of new classes and
                base class methods reffered in the new classes */
            if(methp->fd_buffer_id != BASE_FDR_BUFFER_INDEX)
            {
                /* Update the fd_buffer_id only for the methods belonging to the inc FDR */
                methp->fd_buffer_id = fdr_index;
            }
            methp++;
        }

    }

/* DCL: Update the names tree information for dynamic loaded fdr */
FDerr
    update_dynamic_fdr_name_trees_information(FDGlobals *gp, FDHeader *inc_fd,u16 fdr_index)
    {
#if defined (NAME_TREES)
        fdr_index = fdr_index - MAX_DEFAULT_FDR_LOADING;

        if (inc_fd->names.namesp != 0) {
            u16 *name_vals;
            TreeNode *name_data;

            name_vals = inc_fd->names.namesp;

            gp->cls_tree->dyn_fdr_used_nodes[fdr_index] = *name_vals++;
            name_vals++;
            gp->fld_meth_tree->dyn_fdr_used_nodes[fdr_index] = *name_vals++;
            name_vals++;
            gp->meth_sig_tree->dyn_fdr_used_nodes[fdr_index] = *name_vals++;
            name_vals++;

            name_data = (TreeNode *)name_vals;

            gp->cls_tree->dyn_fdr_nodes[fdr_index] = name_data;
            name_data += gp->cls_tree->dyn_fdr_used_nodes[fdr_index];

            gp->fld_meth_tree->dyn_fdr_nodes[fdr_index] = name_data;
            name_data += gp->fld_meth_tree->dyn_fdr_used_nodes[fdr_index];

            gp->meth_sig_tree->dyn_fdr_nodes[fdr_index] = name_data;
            name_data += gp->meth_sig_tree->dyn_fdr_used_nodes[fdr_index];

            gp->buf.dyn_fdr_data[fdr_index] = (u8 *)name_data;
        }
#endif
        return ERR_none;
    }

/* Update the class name for each new class in FDR as FDCon gives
    name based on the base class number only */
FDerr
    update_class_name(FDGlobals *gp, FDHeader *fdbuf,u16 fdr_index)
    {
        FDClass *clsp;
        FDerr   ret = ERR_none;
        u16     cls_count,i;

        clsp = CLASSES(fdbuf);
        i = CLASS_START_OFFSET(gp,fdr_index);
        for (cls_count=0; cls_count < fdbuf->num_classes; cls_count++)
        {
            clsp->name = i++;
            clsp++;
        }
        return ret;
    }

#ifdef USE_CLASS_HASHTABLE
/* Get the number of replacement classes */
void
    validate_new_classes(FDGlobals *gp, FDHeader *fdbuf,u16 *count)
    {
        u16         replacement_class_count = 0;
        FDClass     *temp_clsp;
        i16         cls_count, i;

        temp_clsp = CLASSES(fdbuf);
        /* For each class in the new fdr, match with the existing classes */
        for (cls_count = 0; cls_count < fdbuf->num_classes; cls_count++)
        {
            i = hashFind(gp, temp_clsp->hash_id);
            if(i != -1)
            {
                if(!IS_ARRAY(temp_clsp))
                {
                    replacement_class_count++;
                }
            }

            temp_clsp++;
        }
        *count = replacement_class_count;
    }
#else
/* Get the number of replacement classes */
void
    validate_new_classes(FDGlobals *gp, FDHeader *fdbuf,u16 *count)
    {
        u16         replacement_class_count = 0;
        FDClass     *temp_clsp;
        u16         cls_count, j;

        temp_clsp = CLASSES(fdbuf);

        /* For each class in the new fdr, match with the existing classes
        of the base + incremental fdr */
        for (cls_count = 0; cls_count < fdbuf->num_classes; cls_count++)
        {
            for(j = 0; j < gp->num_classes;j++)
            {
                if(gp->classes[j] != NULL && gp->classes[j]->hash_id == temp_clsp->hash_id)
                {
                    if(!IS_ARRAY(temp_clsp))
                    {
                        replacement_class_count++;
                    }
                }
            }
            temp_clsp++;
        }
        *count = replacement_class_count;

        return;
    }
#endif  /* USE_CLASS_HASHTABLE */

/* Remove the fdr from the list(gp->fd_buffers) for the given fdr index */
FDerr
    remove_dynamic_fdbuff_from_list(FDGlobals *gp, u16 fdr_index)
    {
        gp->fd_buffers[fdr_index] = NULL;
        gp->next_buffer_id--;

        return ERR_none;
    }

/* Remove the classes from list(gp->classes) for the given fdr */
FDerr
    remove_dynamic_fdr_classes_from_list(FDGlobals* gp, FDHeader* fd_buffer,u16 fdr_index)
    {
        int class_start_index = CLASS_START_OFFSET(gp,fdr_index);

        /* Reset the class references with NULL */
        PDmemset((Class **)(gp->classes + class_start_index), 0, fd_buffer->num_classes * sizeof(Class *) );

    #ifdef USE_CLASS_HASHTABLE
        /* Reset the Hash Table new & hash collision array with -1(end-of-list marker ) */
        PDmemset((char*)&gp->hashtable, -1, sizeof(gp->hashtable));
        PDmemset((char*)(gp->hash_next), -1, (gp->num_classes) * sizeof(int));

        /* create lookup hashtable, mapping from hash_id to gp->classes[] index */
        hashCreate(gp);
    #endif /*USE_CLASS_HASHTABLE*/

        return ERR_none;
    }

/* Removes the class lookup table entry(gClassLookupTable[]) for the given fdr index */
FDerr
    remove_dynamic_fdr_class_lookup_table(FDGlobals *gp, u16 fdr_index)
    {
        FDerr   ret = ERR_none;

        /* free class lookup table memory */
        if(gClassLookupTable[fdr_index] != NULL)
        {
            PDfree( gClassLookupTable[fdr_index]);
        }

        gClassLookupTable[fdr_index] = NULL;

        return ret;
    }

/* DCL: Remove the unloaded fdr names tree data information */
FDerr
    remove_dynamic_fdr_names_tree_information(FDGlobals *gp, u16 fdr_index)
    {
#if defined (NAME_TREES)
        fdr_index = fdr_index - MAX_DEFAULT_FDR_LOADING;

        gp->buf.dyn_fdr_data[fdr_index]                     = NULL;
        gp->cls_tree->dyn_fdr_used_nodes[fdr_index]         = 0;
        gp->fld_meth_tree->dyn_fdr_used_nodes[fdr_index]    = 0;
        gp->meth_sig_tree->dyn_fdr_used_nodes[fdr_index]    = 0;
        gp->cls_tree->dyn_fdr_nodes[fdr_index]              = NULL;
        gp->fld_meth_tree->dyn_fdr_nodes[fdr_index]         = NULL;
        gp->meth_sig_tree->dyn_fdr_nodes[fdr_index]         = NULL;
#endif
        return ERR_none;
    }

#endif /* FEATURE_DYNAMIC_CLASS_LOADING */
