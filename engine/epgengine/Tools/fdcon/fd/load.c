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

#define READ_FUNCS 1
#define DEFINE_OPCODE_LENGTH
#ifdef CLASS_LOADING
#define LOAD_CHECKS
#endif

#ifndef TARGET_BUILD
#define NEED_BASIC_TYPES
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif

#ifdef TARGET_BUILD
#include "mchai.h"
#endif

#define FD_MSG1 if (0) FD_MSG
#define FD_MSG2 if (0) FD_MSG
#define FD_MSG3 if (1) FD_MSG
#define FD_MSG4 if (0) FD_MSG


/* JamesW (NDS) modified to ALWAYS have FD_ERR defined */
#define FD_ERR  FD_MSG

#include "errs.h"
#include "load.h"
#include "ops.h"
#include "reheat.h"

#define PTR_TO_OFFSET(o, p) new_fd->o = (u32)(((u8 *)old_fd->p) - ((u8 *)old_fd))
#define OFFSET_TO_PTR(o, p, t) new_fd->p = t(((u8 *)old_fd) + old_fd->o)
unsigned int ClassID2NameHash(u16 classID);
u16 class_is_external(FDGlobals *gp, ClassID ci)
{
    if( (ci == INVALID_ID_U16) && (gp->curr_load_info->first_cls_id == INVALID_ID_U16) )
    {
        return 0;
    }
    else if( (ci != INVALID_ID_U16) && (gp->curr_load_info->first_cls_id == INVALID_ID_U16) )
    {
        return 0;
    }
    else if( (ci == INVALID_ID_U16) && (gp->curr_load_info->first_cls_id != INVALID_ID_U16) )
    {
        return 1;
    }
    else if(ci < gp->curr_load_info->first_cls_id)
    {
        return 1;
    }
    else
    return 0;
}

u16
string_len(const u8 *str)
{
    const u8 *str_start = str;
    while (*str) {
        str++;
    }
    return (u16)(str - str_start);
}

int
string_cmp(const u8 *s1, const u8 *s2)
{
    return strcmp(s1,s2);
}

#ifdef CLASS_LOADING

int
init_tree(NameTree *tree, NameBuffer *buf, u16 size)
{
    tree->buf = buf;
    tree->max_nodes = size;
    tree->used_nodes = 0;
    tree->top_node = INVALID_ID_U16;
    tree->nodes = (TreeNode *)FD_ALLOC(sizeof(TreeNode) * size);
    if (!tree->nodes) {
        return 1;
    }
    return 0;
}

/*
 * Called by loader_start when we are actually going to load class files
 */
int
init_trees( FDGlobals *gp, u16 buf_size, i16 cls_size,
            u16 fld_meth_size, u16 meth_sig_size)
{
    u8 *buffer;

    /* Already have initialized the trees */
    if (gp->buf.data != 0) {
        return 0;
    }

    buffer = (u8 *)FD_ALLOC(buf_size);
    if (!buffer) {
        return 1;
    }
    gp->buf.data = buffer;
    gp->buf.size = buf_size;
    gp->buf.used = 0;
    gp->cls_tree = &(gp->the_cls_tree);
    gp->fld_meth_tree = &(gp->the_fld_meth_tree);
    gp->meth_sig_tree = &(gp->the_meth_sig_tree);

    if (init_tree(gp->cls_tree, &gp->buf, cls_size)) {
        goto tree_err;
    }
    if (init_tree(gp->fld_meth_tree, &gp->buf, fld_meth_size)) {
        goto tree_err;
    }
    if (init_tree(gp->meth_sig_tree, &gp->buf, meth_sig_size)) {
        goto tree_err;
    }

    return 0;
tree_err:
    if (gp->buf.data) {
        FD_FREE(gp->buf.data);
        gp->buf.data = 0;
    }
    if (gp->cls_tree->nodes) {
        FD_FREE(gp->cls_tree->nodes);
        gp->cls_tree->nodes = 0;
    }
    if (gp->fld_meth_tree->nodes) {
        FD_FREE(gp->fld_meth_tree->nodes);
        gp->fld_meth_tree->nodes = 0;
    }
    if (gp->meth_sig_tree->nodes) {
        FD_FREE(gp->meth_sig_tree->nodes);
        gp->meth_sig_tree->nodes = 0;
    }

    return 1;
}

void
copy_mem(void *dest, void *src, u32 bytes)
{
    u8 *d = (u8 *)dest;
    u8 *s = (u8 *)src;

    while (bytes--) {
        *d++ = *s++;
    }
}

/* For now, a simple insertion sort */
void
sort_u32(u32 num_elems, u32 *data)
{
    u32 i;
    u32 d;
    u32 j;

    for (i = 1; i < num_elems; i++) {
        d = data[i];
        j = i;
        while ((j > 0) && (data[j-1] > d)) {
            data[j] = data[j-1];
            --j;
        }
        data[j] = d;
    }
}


/* remove dupicate entries in sorted list */
u32
remove_duplicates(u32 num_elems, u32 *data)
{
    u32 *next_out;
    u32 last_out;
    u32 next_elem;
    u32 num_left;

    if (num_elems <= 1) {
        return num_elems;
    }

    num_left = 1;
    num_elems--;
    last_out = *data++;
    next_out = data;

    while (num_elems--) {
        if ((next_elem = *data++) != last_out) {
            last_out = next_elem;
            *next_out++ = last_out;
            num_left++;
        }
    }
    return num_left;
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
            comp = string_cmp(str, buf + nodes[curr_index].offset);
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
            FD_ERR ("Error: Number of names per tree limit of %d exceeded!\n", MAX_TREE_NODES);
            return INVALID_ID_U16;
        }
        nodes = (TreeNode *)FD_ALLOC(sizeof(TreeNode) * new_size);
        if (!nodes) {
            FD_ERR ("Error: out of memory adding to tree heap!\n");
            return INVALID_ID_U16;
        }
        copy_mem(nodes, tree->nodes, tree->max_nodes * sizeof(TreeNode));
        FD_FREE(tree->nodes);
        tree->nodes = nodes;
        tree->max_nodes = (u16)new_size;
    }
    len = string_len(str) + 1;
    if ((tree->buf->used + len) > tree->buf->size) {
        /* We have run out of room in the shared buffer. Increase size */
        new_size = tree->buf->size + tree->buf->size/2;
        new_buf = (u8 *)FD_ALLOC(new_size);
        if (!new_buf) {
            FD_ERR ("Error: out of memory adding to heap!\n");
            return INVALID_ID_U16;
        }
        copy_mem(new_buf, tree->buf->data, tree->buf->size);
        FD_FREE(tree->buf->data);
        tree->buf->data = new_buf;
        tree->buf->size = new_size;
    }
    nodes = tree->nodes + tree->used_nodes;
    new_buf = tree->buf->data + tree->buf->used;
    copy_mem(new_buf, str, len);
    /* inc fdr support */
    nodes->hash = hash_string(str);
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

u8 *
get_tree_node(NameTree *tree, u16 i)
{
    static u8 string[8][10]; /* 8 buffers of 10 bytes each */
    static int nextString=0; /* cycle through the 8 strings */
    u16 i0=i;
    if (i < INVALID_ID_U16) {
        if(i<tree->num_base_nodes) {
            if(tree->base_nodes[i].offset!=0xffffffff){
                return tree->buf->base_data + tree->base_nodes[i].offset;
            }
        } else {
            i -= tree->num_base_nodes;
            if (i < tree->used_nodes && tree->nodes[i].offset!=0xffffffff) {
                return tree->buf->data + tree->nodes[i].offset;
            }
        }
    }

    /* rather than just returning NULL, and letting printf() print "(null)",
       it's slightly nicer to return the value of i, as a string.  Sometimes
       two different items need to be used at once, e.g.
         printf("%s.%s",get_tree_node(...),get_tree_node(...));
       Therefore we cycle through a few static buffers, and hope nobody hangs
       on to the returned value for too long. */
    if(++nextString == sizeof(string)/sizeof(*string)) nextString=0;
    sprintf((char*)string[nextString],"#%d",i0);
    return string[nextString];
}

u16
add_class_name(FDGlobals *gp, u8 *str)
{
    FDerr err;
    u16 found_index;
    u16 parent_index;
    int compare;

    /* First try to find the element.  If find fails, add the element */
    found_index = find_tree_node(gp->cls_tree, str, &parent_index, &compare);
    if (found_index == INVALID_ID_U16) {
        /* Not found - add new node */
        err = check_class_name(str, 0, 0);
        if (err != ERR_none) {
            return INVALID_ID_U16;
        }
        found_index = add_new_node(gp->cls_tree, str, parent_index, compare);
    }
	if(do_reheat)
	{
		int clsHash = ClassID2NameHash((u16)(found_index+1));
		AddClassNameToReHeat(clsHash, (char*)str);
	}

    return found_index;
}

/* Add PreconClass to global array of class pointers */
/* Return 0 if successful, -1 if we don't have enough memory */
int
add_class_to_list(FDGlobals *gp, PreconClass *clsp)
{
    FDClass **new_clist;
    if (gp->num_classes >= gp->max_classes) {
        new_clist = (FDClass **)FD_ALLOC(
            (gp->max_classes + (gp->max_classes/2)) * sizeof(FDClass *));
        if (!new_clist) {
            return -1;
        }
        FD_MEMCPY(new_clist, gp->classes,
                gp->num_classes * sizeof(FDClass *));
        gp->max_classes += gp->max_classes/2;
        FD_FREE(gp->classes);
        gp->classes = new_clist;
    }
    gp->classes[gp->num_classes] = (FDClass *)clsp;
    gp->num_classes++;
    return 0;
}

#if READ_FUNCS
u8 *
read_u32(u32 *valp, u8 *src)
{
    *valp = ((u32)((u8 *)src)[0] << 24) | ((u32)((u8 *)src)[1] << 16) |
           ((u32)((u8 *)src)[2] << 8) | ((u32)((u8 *)src)[3]);
    return src + sizeof(*valp);
}

u8 *
read_u16(u16 *valp, u8 *src)
{
    *valp = (u16)(((u8 *)src)[0] << 8) | (((u8 *)src)[1]);
    return src + sizeof(*valp);
}
#endif
u32 hash_string(u8 *string)
{
    u32 hash = 0;

    while (*string)
    {
        hash = 131*hash + *string++;
    }
    return hash;
}

u32
hash_array(u8 *name)
{
    return hash_string(name);
}

u32
hash_class(u8 *name)
{
    return hash_string(name);
}


u32
hash_method(u8 *cname, u8 *mname, u8 *sig)
{
    u32 hash = 0;

    while (*cname) {
        hash = 131*hash + *cname++;
    }
    while (*mname) {
        hash = 131*hash + *mname++;
    }
    while (*sig) {
        hash = 131*hash + *sig++;
    }

    return hash;
}

/* JamesW(NDS) Incremental FDR support */
u32
hash_field(u8 *cname, u8 *fname)
{
    u32 hash = 0;

    while (*cname) {
        hash = 131*hash + *cname++;
    }
    while (*fname) {
        hash = 131*hash + *fname++;
    }
    return hash;
}

#define IS_DIGIT_CHAR(c) (((c) >= '0') && ((c) <= '9'))
#define IS_IDENT_CHAR(c) ((((c) >= 'a') && ((c) <= 'z')) || \
                         (((c) >= 'A') && ((c) <= 'Z')) || \
                         ((c) == '$') || ((c) == '_'))

FDerr
check_class_name(u8 *nm, u16 len, u16 *pkg)
{
    u8 *last_slash = 0;
    u8 *nm_start = nm;

    if (len == 0) {
        len = string_len(nm);
    }
    if (!nm) {
        return ERR_load_class_name;
    }
    while ((len > 0) && (*nm != 0)) {
        /* skip utf8 char */
        if (nm[0] & 0x80) {
            if (nm[0] & 0x20) {
                len--; nm++;
            }
            len--; nm++;
        } else {
            if (!(IS_IDENT_CHAR(*nm))) {
                if ((nm_start == nm) || !(IS_DIGIT_CHAR(*nm) || (*nm == '/'))) {
                    FD_ERR ("Check class name failed for %s\n", nm_start);
                    FD_ERR ("Char is %c\n", *nm);
                    return ERR_load_class_name;
                }
            }

            if (*nm == '/') {
                last_slash = nm;
            }
        }
        --len;
        ++nm;
    }
    if (len != 0) {
        FD_ERR ("Check class name failed for %s\n", nm_start);
        return ERR_load_class_name;
    }
    if (pkg != 0) {
        if (last_slash != 0) {
            *pkg = (u16)(last_slash - nm_start);
        } else {
            *pkg = 0;
        }
    }
    return ERR_none;
}

#ifdef LOAD_CHECKS
/*
    Validity of names and sigs:

    class ids:  names must be separated by /'s not .'s
                all parts must be identifiers
                [ can be a leading character (but no more than 255)
    method names: identifier, unless <init> or <clinit>
    field names: identifier

    digit: just 0-9
    ident start: $, A-Z, _, a-z

    field descriptor: field type
    method descriptor: (FieldType*)return
        return can be fieldtype or V
        must only have 255 or less words as args

    field type: B, C, D, F, I, J, S, Z, L<classname w/ /'s>;, [<fieldtype>

 */

FDerr
check_field_name(u8 *nm, u16 len)
{
    u8* nm_start = nm;

    if (len == 0) {
        len = string_len(nm);
    }
    if (!nm) {
        return ERR_load_field_name;
    }

    while ((len > 0) && (*nm != 0)) {
        /* skip utf8 char */
        if (nm[0] & 0x80) {
            if (nm[0] & 0x20) {
                len--; nm++;
            }
            len--; nm++;
        } else if (!IS_IDENT_CHAR(*nm)) {
            if ((nm_start == nm) || !IS_DIGIT_CHAR(*nm)) {
                FD_ERR ("Check field name failed for %s\n", nm_start);
                return ERR_load_field_name;
            }
        }

        --len;
        ++nm;
    }
    if (len != 0) {
        FD_ERR ("Check field name failed for %s\n", nm_start);
        return ERR_load_field_name;
    }

    return ERR_none;
}

FDerr
check_method_name(u8 *nm, u16 len)
{
    u8* nm_start = nm;

    if (len == 0) {
        len = string_len(nm);
    }
    if (!nm) {
        return ERR_load_method_name;
    }

    while ((len > 0) && (*nm != 0)) {
        /* skip utf8 char */
        if (nm[0] & 0x80) {
            if (nm[0] & 0x20) {
                len--; nm++;
            }
            len--; nm++;
        } else if (!IS_IDENT_CHAR(*nm)) {
            if (nm_start == nm) {
                if (nm[0] == '<' && (string_cmp(nm, (u8 *)"<init>") == 0 ||
                    string_cmp(nm, (u8 *)"<clinit>") == 0)) {
                    return ERR_none;
                }
                FD_ERR ("Check field name failed for %s\n", nm_start);
                return ERR_load_method_name;
            } else if (!IS_DIGIT_CHAR(*nm)) {
                FD_ERR ("Check field name failed for %s\n", nm_start);
                return ERR_load_method_name;
            }
        }

        --len;
        ++nm;
    }
    if (len != 0) {
        FD_ERR ("Check field name failed for %s\n", nm_start);
        return ERR_load_method_name;
    }
    return ERR_none;
}

#define DB if (0) FD_MSG

FDerr
check_field_type(u8 *sig, u16 len, u16 *size, int is_return)
{
    u16 i = 0;
    u16 more_size = 0;
    FDerr err;
    u8 *cname;
    u16 lsize;

    if (!size) {
        size = &lsize;
    }
    if (!len) {
        len = string_len(sig);
    }
    DB("check_field_type, sig = %c\n", *sig);
    *size = 1;
    switch (*sig) {
        case SIG_BOOLEAN:
        case SIG_BYTE:
        case SIG_CHAR:
        case SIG_SHORT:
        case SIG_INT:
        case SIG_LONG:
        case SIG_FLOAT:
        case SIG_DOUBLE:
            return ERR_none;
            break;
        case SIG_VOID:
            if (is_return != 0) {
                return ERR_none;
            }
            return ERR_load_field_desc;
            break;
        case SIG_ARRAY:
            i = 1;
            ++sig;
            while ((i < len) && (*sig == SIG_ARRAY)) {
                ++i;
                ++sig;
                ++*size;
                DB("incr size\n");
            }
            DB("after while, size = %d\n", *size);
            if (i == len) {
                return ERR_load_field_desc;
            }
            err = check_field_type(sig, (u16)(len-i), &more_size, is_return);
            DB("back from field_type check in array, more_size = %d\n",
                                                            more_size);
            if (err == ERR_none) {
                *size += more_size;
                DB("check is good, size = %d\n", *size);
                return ERR_none;
            } else {
                return err;
            }
            break;
        case SIG_BEG_CLASS:
            i = 1;
            ++sig;
            cname = sig;
            DB("checking class sig %s\n", cname);
            while ((i < len) && (*sig != SIG_END_CLASS)) {
                ++i;
                ++sig;
                ++*size;
            }
            if ((i == len) && (*sig != SIG_END_CLASS)) {
                return ERR_load_field_desc;
            }
            if (*sig == SIG_END_CLASS) {
                ++*size;
            }
            DB("size = %d\n", *size);
            DB("calling check_class_name with %s, %d\n", cname, i-1);
            err = check_class_name(cname, (u16)(i-1), 0);
            if (err == ERR_none) {
                DB("check_class_name passed\n");
                return ERR_none;
            } else {
                DB("check_class_name failed\n");
                return ERR_load_field_desc;
            }
            break;
        default:
            return ERR_load_field_desc;
            break;
    }
    return ERR_load_field_desc;
}


FDerr
check_method_desc(u8 *sig, u16 len)
{
    u16 i;
    u16 size;
    FDerr err;
    u8 *save_sig = sig;

    if (len == 0) {
        len = string_len(sig);
    }
    DB("checking sig %s\n", sig);
    if (*sig != SIG_BEG_FUNC) {
        DB("sig doesn't start with (\n");
        return ERR_load_method_desc;
    }
    i = 1;
    ++sig;
    DB("before while, i = %d, len = %d\n", i, len);
    while ((i < len) && (*sig != 0)) {
        if (*sig == SIG_END_FUNC) {
            DB("sig = )\n");
            break;
        }
        DB("checking field sig %s\n", sig);
        err = check_field_type(sig, (u16)(len-i), &size, 0);
        if (err != ERR_none) {
            DB("arg field type check failed\n");
            return ERR_load_method_desc;
        }
        sig += size;
        i += size;
    }
    if (i == len) {
        return ERR_load_method_desc;
    }
    ++i;
    ++sig;
    err = check_field_type(sig, (u16)(len-i), &size, 1);
    DB("back from check_field_type\n");
    if (err != ERR_none) {
        DB("check field type of return failed\n");
        return ERR_load_method_desc;
    }
    i += size;
    DB("size of return = %d\n", size);
    if (i != len) {
        DB("i = %d != len = %d\n", i, len);
        return ERR_load_method_desc;
    }
    DB("sig is good: %s\n", save_sig);
    return ERR_none;
}

FDerr
check_class_flags(u16 flags)
{
    if (((flags) & ~(ATT_PUBLIC | ATT_FINAL | ATT_SUPER | ATT_INTERFACE |
                        ATT_ABSTRACT)) != 0) {
        return ERR_load_class_flags;
    }
    if ((flags & ATT_INTERFACE) != 0) {
            /* WARNING: This is a problematic check. */
            /* The javac 1.1 compiler does not set the abstract flag */
#if 0
        if ((flags & ATT_ABSTRACT) == 0) {
            return ERR_load_class_flags;
        }
#endif
        if ((flags & ATT_FINAL) != 0) {
            return ERR_load_class_flags;
        }
    }
    if ((flags & (ATT_ABSTRACT | ATT_FINAL)) == (ATT_ABSTRACT | ATT_FINAL)) {
        return ERR_load_class_flags;
    }
    return ERR_none;
}

int
check_access_flags(u16 flags)
{
    if ((flags & ATT_PUBLIC) != 0) {
        if ((flags & (ATT_PROTECTED | ATT_PRIVATE)) != 0) {
            return 1;
        }
    } else if ((flags & ATT_PROTECTED) != 0) {
        if ((flags & (ATT_PUBLIC | ATT_PRIVATE)) != 0) {
            return 1;
        }
    } else if ((flags & ATT_PRIVATE) != 0) {
        if ((flags & (ATT_PUBLIC | ATT_PROTECTED)) != 0) {
            return 1;
        }
    }
    return 0;
}

FDerr
check_field_flags(u16 cls_flags, u16 flags)
{
    if (((flags) & ~(ATT_PUBLIC | ATT_PRIVATE | ATT_PROTECTED | ATT_STATIC |
                    ATT_FINAL | ATT_VOLATILE | ATT_TRANSIENT)) != 0) {
        return ERR_load_field_flags;
    }

    if (check_access_flags(flags)) {
        return ERR_load_field_flags;
    }

    if ((flags & (ATT_FINAL | ATT_VOLATILE)) == (ATT_FINAL | ATT_VOLATILE)) {
        return ERR_load_field_flags;
    }

    if ((cls_flags & ATT_INTERFACE) != 0) {
        if ((flags & (ATT_PUBLIC | ATT_STATIC | ATT_FINAL)) !=
                    (ATT_PUBLIC | ATT_STATIC | ATT_FINAL)) {
            return ERR_load_field_flags;
        }
    }
    return ERR_none;
}

FDerr
check_method_flags(u16 meth_name, u16 cls_flags, u16 flags)
{
    if ((flags & ~(ATT_PUBLIC | ATT_PRIVATE | ATT_PROTECTED | ATT_STATIC |
                ATT_FINAL | ATT_SYNCHRONIZED | ATT_NATIVE | ATT_ABSTRACT |
                ATT_STRICT)) != 0) {
        return ERR_load_method_flags;
    }

    if (check_access_flags(flags)) {
        return ERR_load_method_flags;
    }

    if (meth_name == METHNAME_INIT) {
        if ((flags & ~(ATT_STRICT | ATT_PUBLIC | ATT_PRIVATE | ATT_PROTECTED))
                != 0) {
            return ERR_load_method_flags;
        }
    }

    if ((flags & ATT_ABSTRACT) != 0) {
        if ((flags & (ATT_FINAL | ATT_NATIVE | ATT_PRIVATE | ATT_STATIC |
                        ATT_STRICT | ATT_SYNCHRONIZED)) != 0) {
            return ERR_load_method_flags;
        }
    }
    if ((cls_flags & ATT_INTERFACE) != 0) {
        if ((flags & (ATT_PUBLIC | ATT_ABSTRACT)) !=
                                    (ATT_PUBLIC | ATT_ABSTRACT)) {
            return ERR_load_method_flags;
        }
    }
    return ERR_none;
}

FDerr
check_utf8(u8 *p)
{
    while (*p != '\0') {
        u8 c = *p;
        if (c < 0x0080) {
            /* A one-byte character */
            p++;
        } else if ((c & 0x00E0) == 0x00C0) {
            /* A two-byte character */
            p++;
            if (((*p) & 0x00C0) != 0x0080) {
                return ERR_load_ct_utf8;
            }
            p++;
        } else if ((c & 0x00F0) == 0x00E0) {
            /* A three-byte character */
            p++;
            if (((*p) & 0x00C0) != 0x0080) {
                return ERR_load_ct_utf8;
            }
            p++;
            if (((*p) & 0x00C0) != 0x0080) {
                return ERR_load_ct_utf8;
            }
            p++;
        } else {
            return ERR_load_ct_utf8;
        }
    }
    return ERR_none;
}

FDerr
check_cp_entry(LoadedClass *lc, u16 i, CPTag expected)
{
    CPTag actual;
    if ((i != 0) && (i < lc->num_cp)) {
        actual = lc->tags[i];
        if ((actual == expected) || (-actual == expected)) {
            return ERR_none;
        } else {
            return ERR_load_dfa_wrong_ct_tag;
        }
    }
    return ERR_load_dfa_invalid_ct_index;
}

FDerr
check_final_methods(FDGlobals *gp, FDHeader *fdbuf)
{
    ClassID len;
    ClassID first_cls;
    u16 i;
    FDClass *clsp;
    FDClass *superp;
    FDMethod *methp;
    FDMethod *smethp;
    u16 mi;
    u16 mlen;
    u16 smi;
    u16 smlen;

    (void) fdbuf;

    first_cls = gp->curr_load_info->first_cls_id;
    len = (ClassID)gp->curr_load_info->total_classes;
    len += first_cls;

    for (i = first_cls; i < len; i++) {
        clsp = gp->classes[i];
        methp = GET_METHOD(gp->fd_buffers[clsp->fd_buffer_id],
                            clsp->first_method_index);
        mlen = (u16) clsp->num_methods;
        for (mi = 0; mi < mlen; mi++, methp++) {
            superp = clsp;
            while (superp->super_name != INVALID_ID_U16) {
                superp = gp->classes[superp->super_name];
                if ((superp->flags & CLS_FLAG_HAS_FINAL_METHS) != 0) {
                    smethp = GET_METHOD(gp->fd_buffers[superp->fd_buffer_id],
                                        superp->first_method_index);
                    smlen = (u16) superp->num_methods;
                    for (smi = 0; smi < smlen; smi++, smethp++) {
                        if (IS_FINAL(smethp->flags)) {
                            if ((smethp->name_hash == methp->name_hash) &&
                                (smethp->sig_hash == methp->sig_hash)) {
                                FD_MSG4("ERR_link_method_final\n");
                                return ERR_link_method_final;
                            }
                        }
                    }
                }
            }
        }
    }
    return ERR_none;
}
#endif /* LOAD_CHECKS */

#if defined(CLASS_LOADING) || defined(CLDC)

/*
 * Return non-zero if ref_cls is a subclass of src_cls
 * Just does subclass check, no interface-implemented checks
 * Going
 */
int
is_subclass(FDGlobals *gp, ClassID src_cls, ClassID ref_cls)
{
    FDClass *ref_clsp;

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
#endif

u8 *
resolve_cp_name(u16 i, LoadedClass *lc, CPTag expected)
{
#ifdef LOAD_CHECKS
    if (check_cp_entry(lc, i, expected) != ERR_none) {
        return 0;
    }
#endif
    if (lc->tags[i] > 0) {
#ifdef LOAD_CHECKS
        if (check_cp_entry(lc, lc->cp[i].index, CONSTANT_Utf8) != ERR_none) {
            return 0;
        }
#endif
        lc->cp[i].str = lc->cp[lc->cp[i].index].str;
        lc->tags[i] = (CPTag)-(lc->tags[i]);
    }
    return lc->cp[i].str;
}

/* The load checks for fieldref, methodref and interfaceref could also */
/* go here (for valid names and descriptors).  Right now the checks are */
/* happening in preconcentrate_bytecodes */
FDerr
resolve_cp(LoadedClass *lc)
{
    u16 i;
    u16 len = lc->num_cp;
    u8 *name_str;
    u8 *type_str;
    u16 name;
    u16 type;
    u32 num_data_consts = 0;
    u32 total_data_size = 0;
    u16 str_len;

    for (i = 1; i < len; i++) {
        switch (lc->tags[i]) {
        case CONSTANT_Class:
            if (resolve_cp_name(i, lc, CONSTANT_Class) == 0) {
                return ERR_load_dfa_wrong_ct_tag;
            }
            break;

        case CONSTANT_Fieldref:
        case CONSTANT_Methodref:
        case CONSTANT_InterfaceMethodref:
            lc->defining_class[i] = lc->cp[i].name_and_type[0];
#ifdef LOAD_CHECKS
            if (check_cp_entry(lc, lc->defining_class[i], CONSTANT_Class) !=
                                                                    ERR_none) {
                return ERR_load_dfa_wrong_ct_tag;
            }
#endif
            if (resolve_cp_name(lc->cp[i].name_and_type[0], lc, CONSTANT_Class)
                                                                        == 0) {
                return ERR_load_dfa_wrong_ct_tag;
            }
#ifdef LOAD_CHECKS
            if (check_cp_entry(lc, lc->cp[i].name_and_type[1],
                                        CONSTANT_NameAndType) != ERR_none) {
                return ERR_load_dfa_wrong_ct_tag;
            }
#endif
            name = lc->cp[lc->cp[i].name_and_type[1]].name_and_type[0];
            type = lc->cp[lc->cp[i].name_and_type[1]].name_and_type[1];
#ifdef LOAD_CHECKS
            if ((check_cp_entry(lc, name, CONSTANT_Utf8) != ERR_none) ||
                    (check_cp_entry(lc, type, CONSTANT_Utf8) != ERR_none)) {
                return ERR_load_dfa_wrong_ct_tag;
            }
#endif
            name_str = lc->cp[name].str;
            type_str = lc->cp[type].str;
            lc->cp[i].str = name_str;
            lc->orig_type[i] = type;
            break;

        case CONSTANT_String:
            name_str = resolve_cp_name(i, lc, CONSTANT_String);
            if (name_str == 0) {
                return ERR_load_dfa_wrong_ct_tag;
            }
            read_u16(&str_len, name_str-sizeof(u16));
            total_data_size += str_len + sizeof(u32) + sizeof(u8) + sizeof(u8);
            num_data_consts++;
            break;

        case CONSTANT_Long:
            total_data_size += sizeof(u32);
            /* fall through to leverage int code */

        case CONSTANT_Integer:
            num_data_consts++;
            total_data_size += sizeof(u32);
            break;

        default:
            break;
        }
    }
    lc->num_data_consts = num_data_consts;
    lc->total_const_len = total_data_size;
    return ERR_none;
}

void
resolve_lc(LoadedClass *lc, FDerr *errp)
{
    int i;
    int len;
    LoadedField *flds;
    LoadedMethod *meths;
    u8 *codep;
    u32 code_len;
    u8 *exceptions;
    u16 num_exceps;

    len = (int)lc->num_fields;
    flds = lc->fields;
    for (i = 0; i < len; i++, flds++) {
        flds->name.str = lc->cp[flds->name.index].str;
        flds->type.str = lc->cp[flds->type.index].str;
#ifdef LOAD_CHECKS
        *errp = check_field_name(flds->name.str, 0);
        if (*errp != ERR_none) {
            return;
        }
#endif
    }

    len = (int)lc->num_methods;
    meths = lc->methods;
    for (i = 0; i < len; i++, meths++) {
        meths->name.str = lc->cp[meths->name.index].str;
        codep = meths->code;
        if (!codep) {
            continue;
        }
        codep = read_u32(&code_len, codep + sizeof(u16) + sizeof(u16));
        exceptions = codep + code_len;
        codep = read_u16(&num_exceps, codep);
    }
}

/*
 * Populate the cp and tags arrays in a LoadedClass.  All unresolved
 * constant pool entries have a negative tag value.  The tag is changed
 * to positive when the entry is resolved.  The byte following utf8 strings
 * is overwritten with a null terminator.  This either wipes out the
 * next tag (which is saved), or the first byte of the class access flags,
 * which is returned.
 */
u8 *
load_constant_pool(u8 *cfile, LoadedClass *lc, u8 *last_byte, FDerr *errp)
{
    register int num_cp = (int)lc->num_cp;
    int i;
    CPTag *tags = lc->tags;
    CPEntry *cp = lc->cp;
    CPTag tag;
    u16 str_len;
    u16 max_str_len = 0;


    cp[0].value = 0;
    tags[0] = CONSTANT_Unknown;
    tag = (CPTag)*cfile++;

    for (i = 1; i < num_cp; i++) {
        tags[i] = tag;
        switch (tag) {
        case CONSTANT_Utf8:
            cfile = read_u16(&str_len, cfile);
            cp[i].str = cfile;
            cfile += str_len;
#ifdef LOAD_CHECKS
            if (cfile >= lc->end_raw_class) {
                *errp = ERR_load_file_size;
                return 0;
            }
#endif
            tag = (CPTag)*cfile;
            *cfile++ = '\0';
            if (str_len > max_str_len) {
                max_str_len = str_len;
            }
#ifdef LOAD_CHECKS
            *errp = check_utf8(cp[i].str);
            if (*errp != ERR_none) {
                return 0;
            }
#endif
            continue;

        case CONSTANT_Class:
        case CONSTANT_String:
            cfile = read_u16(&(cp[i].index), cfile);
            break;

        case CONSTANT_Long:
            cfile = read_u32(&(cp[i].value), cfile);
            ++i;
            tags[i] = CONSTANT_Long_Cont;
            cfile = read_u32(&(cp[i].value), cfile);
            break;

        case CONSTANT_Fieldref:
        case CONSTANT_Methodref:
        case CONSTANT_InterfaceMethodref:
        case CONSTANT_NameAndType:
            cfile = read_u16(&(cp[i].name_and_type[0]), cfile);
            cfile = read_u16(&(cp[i].name_and_type[1]), cfile);
            break;

        case CONSTANT_Integer:
            cfile = read_u32(&(cp[i].value), cfile);
            break;

        default:
            *errp = ERR_load_invalid_ct_tag;
            return 0;
            break;
        }
#ifdef LOAD_CHECKS
        if (cfile >= lc->end_raw_class) {
            *errp = ERR_load_file_size;
            return 0;
        }
#endif
        tag = (CPTag)*cfile++;
    }

    *last_byte = (u8)tag;
    lc->max_str_len = (u16)(max_str_len + 4);

    return cfile;
}

u8 *
load_interfaces(u8 *file_ptr, LoadedClass *lc)
{
    int i;
    int len;

    lc->interfaces =
            (CPEntry *)FD_ALLOC(sizeof(CPEntry) * lc->num_interfaces);
    if (!lc->interfaces) {
        return 0;
    }
    for (i = 0, len = (int)lc->num_interfaces; i < len; i++) {
        file_ptr = read_u16(&(lc->interfaces[i].index), file_ptr);
        lc->interfaces[i].str = resolve_cp_name(lc->interfaces[i].index, lc,
                                    CONSTANT_Class);
#ifdef LOAD_CHECKS
        if (lc->interfaces[i].str == 0) {
            return 0;
        }
#endif
    }
    return file_ptr;
}

u8 *
find_attribute(u8 *file_ptr, LoadedClass *lc, u8 *attr_name, u16 num_attrs,
                u8 **attr, u32 *attrlenp, FDerr *errp)
{
    int i;
    int j;
    int len = (int)num_attrs;
    u16 attr_name_index;
    u32 attr_len;
    u8 *tmp_name;
#ifdef LOAD_CHECKS
    int found = 0;
#endif

    *errp = ERR_none;
    *attr = 0;
    for (i = 0; i < len; i++) {
        file_ptr = read_u16(&attr_name_index, file_ptr);
        file_ptr = read_u32(&attr_len, file_ptr);
#ifdef LOAD_CHECKS
        if (check_cp_entry(lc, attr_name_index, CONSTANT_Utf8) != ERR_none) {
            *errp = ERR_load_dfa_wrong_ct_tag;
            return 0;
        }
        if (((file_ptr + attr_len) > lc->end_raw_class) ||
                                        (attr_len > lc->raw_class_size)) {
            *errp = ERR_load_file_size;
            return 0;
        }
#endif
        tmp_name = lc->cp[attr_name_index].str;
        j = 0;
        while (tmp_name[j] && attr_name[j] && (tmp_name[j] == attr_name[j])) {
            ++j;
        }
        if (!attr_name[j] && !tmp_name[j]) {
            /* found attribute */
            *attr = file_ptr;
            if (attrlenp) {
                *attrlenp = attr_len;
            }
#ifdef LOAD_CHECKS
            if (!found) {
                found = 1;
            } else {
                *errp = ERR_load_duplicate_attribute;
                return 0;
            }
#endif
        }
        file_ptr += attr_len;
    }

    return file_ptr;
}

u8 *
load_fields(u8 *file_ptr, LoadedClass *lc, FDerr *errp)
{
    int i;
    int len;
    LoadedField *flds;
    u16 num_attr;
    u8 *attr;

    flds = (LoadedField *)FD_ALLOC(sizeof(*flds) * lc->num_fields);
    if (!flds) {
        return 0;
    }
    lc->fields = flds;
    for (i = 0, len = (int)lc->num_fields; i < len; i++, flds++) {
        file_ptr = read_u16(&(flds->access_flags), file_ptr);
        file_ptr = read_u16(&(flds->name.index), file_ptr);
        file_ptr = read_u16(&(flds->type.index), file_ptr);
#ifdef LOAD_CHECKS
        if ((check_cp_entry(lc, flds->name.index, CONSTANT_Utf8) != ERR_none)
            || (check_cp_entry(lc, flds->type.index, CONSTANT_Utf8)
                                                            != ERR_none)) {
            *errp = ERR_load_dfa_wrong_ct_tag;
            return 0;
        }
#endif
        file_ptr = read_u16(&num_attr, file_ptr);
        flds->constant_index = 0;
        if ((num_attr < INVALID_ID_U16) && (num_attr != 0)) {
            file_ptr = find_attribute(file_ptr, lc, (u8 *)"ConstantValue",
                                        num_attr, &attr, 0, errp);
            if (*errp != ERR_none) {
#ifdef LOAD_CHECKS
                if (*errp == ERR_load_duplicate_attribute) {
                    *errp = ERR_load_field_constant_a;
                }
#endif
                return 0;
            }
            if (attr) {
                read_u16(&(flds->constant_index), attr);
            }
        }
    }
    return file_ptr;
}

u8 *
load_methods(u8 *file_ptr, LoadedClass *lc, FDerr *errp)
{
    int i;
    int len;
    LoadedMethod *meths;
    u16 num_attr;
    u8 *attr;

    *errp = ERR_none;
    meths = (LoadedMethod *)FD_ALLOC(sizeof(*meths) * lc->num_methods);
    if (!meths) {
        return 0;
    }
    lc->methods = meths;
    for (i = 0, len = (int)lc->num_methods; i < len; i++, meths++) {
        file_ptr = read_u16(&(meths->access_flags), file_ptr);
        file_ptr = read_u16(&(meths->name.index), file_ptr);
        file_ptr = read_u16(&(meths->type_index), file_ptr);
#ifdef LOAD_CHECKS
        if ((check_cp_entry(lc, meths->name.index, CONSTANT_Utf8) != ERR_none)
            || (check_cp_entry(lc, meths->type_index, CONSTANT_Utf8)
                                                            != ERR_none)) {
            *errp = ERR_load_dfa_wrong_ct_tag;
            return 0;
        }
        if (((meths->access_flags & ATT_ABSTRACT) != 0) &&
            ((lc->access_flags & (ATT_ABSTRACT + ATT_INTERFACE)) == 0)) {
            /* Can't have an abstract method if the class isn't abstract */
            *errp = ERR_link_abstract_method;
            return 0;
        }
#endif
        file_ptr = read_u16(&num_attr, file_ptr);
        if ((num_attr < INVALID_ID_U16) && (num_attr != 0)) {
            file_ptr = find_attribute(file_ptr, lc, (u8 *)"Code",
                                        num_attr, &attr, 0, errp);
            if (*errp != ERR_none) {
#ifdef LOAD_CHECKS
                if (*errp == ERR_load_duplicate_attribute) {
                    *errp = ERR_load_method_code;
                }
#endif
                return 0;
            }
            if (attr) {
                meths->code = attr;
#ifdef LOAD_CHECKS
                if (((meths->access_flags) & (ATT_NATIVE | ATT_ABSTRACT))
                                                                    != 0) {
                    *errp = ERR_load_abstract_native_code;
                    return 0;
                }
#endif
            } else {
                meths->code = 0;
            }
        } else {
            meths->code = 0;
        }
    }
    return file_ptr;
}

/* JamesW (NDS) added comment, taken from Suns VM spec (section 4.1)
ClassFile {
        u4 magic;
        u2 minor_version;
        u2 major_version;
        u2 constant_pool_count;
        cp_info constant_pool[constant_pool_count-1];
        u2 access_flags;
        u2 this_class;
        u2 super_class;
        u2 interfaces_count;
        u2 interfaces[interfaces_count];
        u2 fields_count;
        field_info fields[fields_count];
        u2 methods_count;
        method_info methods[methods_count];
        u2 attributes_count;
        attribute_info attributes[attributes_count];
    }
*/

LoadedClass *
load_class_data(u8 *cfile, u32 cfile_len, FDerr *errp)
{
    u8 *file_ptr;
    u32 tmp32;
    u16 tmp16;
    LoadedClass *lc;
    u32 lc_size;
    u8 last_byte;
    u16 num_cp;
	u8* source_file;

    file_ptr = cfile;
    file_ptr = read_u32(&tmp32, file_ptr);
    if (tmp32 != 0xCAFEBABE) {
        *errp = ERR_load_magic;
        return 0;
    }
    file_ptr = read_u16(&tmp16, file_ptr);
    if (tmp16 != 3) {
        *errp = ERR_load_minor_version;
        /* JamesW (NDS) modified to report useful errors */
        FD_MSG3("FDCON error : class file has wrong minor version, got %d, expected 3\n",tmp16);
        return 0;
    }
    file_ptr = read_u16(&tmp16, file_ptr);
    if (tmp16 != 45) {
        *errp = ERR_load_major_version;
        /* JamesW (NDS) modified to report useful errors */
        FD_MSG3("FDCON error : class file has wrong major version, got %d, expected 45\n",tmp16);
        return 0;
    }
    file_ptr = read_u16(&num_cp, file_ptr);

    /* Before we read in the constant pool, the LoadedClass structure
     * must be allocated.  For now, just allocate the LoadedClass and the
     * constant pool arrays.  The interface, field, and methods arrays will
     * be allocated when we get to them in the class file.
     */

    lc_size = sizeof(LoadedClass) +
                (num_cp * sizeof(CPEntry)) +
                (num_cp * (sizeof(u16) + sizeof(u16))) +
                (num_cp * sizeof(CPTag)) +
                (num_cp * sizeof(u16));
    lc = (LoadedClass *)FD_ALLOC(lc_size);
    if (!lc) {
        FD_MSG3("alloc of LoadedClass failed\n");
        return 0;
    }
    lc->cp = (CPEntry *)(lc + 1);
    lc->defining_class = (u16 *)(lc->cp + num_cp);
    lc->orig_type = (u16 *)(lc->defining_class + num_cp);
    lc->tags = (CPTag *)(lc->orig_type + num_cp);
    lc->ref_map = (i16 *) (lc->tags + num_cp);
    lc->num_cp = num_cp;
    lc->raw_class_file = cfile;
    lc->raw_class_size = cfile_len;
    lc->end_raw_class = cfile + cfile_len;
    lc->interfaces = 0;
    lc->fields = 0;
    lc->methods = 0;

    if (num_cp == 0) {
        *errp = ERR_load_constant_pool_count;
        FD_MSG3("no cp entries\n");
        goto err_exit;
    }
    file_ptr = load_constant_pool(file_ptr, lc, &last_byte, errp);
    if (!file_ptr) {
        goto err_exit;
    }

    lc->access_flags = (u16)((last_byte << 8) | *file_ptr++);
#ifdef LOAD_CHECKS
    *errp = check_class_flags(lc->access_flags);
    if (*errp != ERR_none) {
        goto err_exit;
    }
#endif
    file_ptr = read_u16(&(lc->name.index), file_ptr);
    lc->name.str = resolve_cp_name(lc->name.index, lc, CONSTANT_Class);
#ifdef LOAD_CHECKS
    if (lc->name.str == 0) {
        *errp = ERR_load_dfa_wrong_ct_tag;
        goto err_exit;
    }
    *errp = check_class_name(lc->name.str, 0, &(lc->package_index));
    if (*errp != ERR_none) {
        goto err_exit;
    }
#endif
    file_ptr = read_u16(&(lc->super_name.index), file_ptr);
    if (lc->super_name.index != 0) {
        lc->super_name.str = resolve_cp_name(lc->super_name.index, lc,
                                                            CONSTANT_Class);
#ifdef LOAD_CHECKS
        if (lc->super_name.str == 0) {
            *errp = ERR_load_dfa_wrong_ct_tag;
            goto err_exit;
        }
        if (lc->super_name.str[0] == '[') {
            *errp = ERR_load_super_array;
            goto err_exit;
        }
#endif
    } else {
        lc->super_name.value = 0;
    }
    file_ptr = read_u16(&(lc->num_interfaces), file_ptr);

    if ((lc->num_interfaces < INVALID_ID_U16) && (lc->num_interfaces != 0)) {
        file_ptr = load_interfaces(file_ptr, lc);
        if (!file_ptr) {
            goto err_exit;
        }
    } else {
        lc->interfaces = 0;
    }

    file_ptr = read_u16(&(lc->num_fields), file_ptr);
    if ((lc->num_fields < INVALID_ID_U16) && (lc->num_fields != 0)) {
        file_ptr = load_fields(file_ptr, lc, errp);
        if (!file_ptr) {
            goto err_exit;
        }
    } else {
        lc->fields = 0;
    }

    file_ptr = read_u16(&(lc->num_methods), file_ptr);
    if ((lc->num_methods < INVALID_ID_U16) && (lc->num_methods != 0)) {
        file_ptr = load_methods(file_ptr, lc, errp);
        if (!file_ptr) {
            goto err_exit;
        }
    } else {
        lc->methods = 0;
    }

    /* There are no class-level attributes we care about, so stop here */
    /* Unless we are doing load checks, in which case we need to skip */
    /* the attributes, and make sure nothing else is there */

	/* unless you want the reheat file, in which case we need class source filename */
	file_ptr = read_u16(&tmp16, file_ptr);

	if(do_reheat) {
		source_file = NULL;
		if ((tmp16 < INVALID_ID_U16) && (tmp16 != 0)) {
			find_attribute(file_ptr, lc, (u8 *)"SourceFile",
									tmp16, &source_file, &tmp32, errp);
			if (*errp != ERR_none) {
				goto err_exit;
			}
		}
		if (source_file) {			
			lc->source_file_name = (char*)lc->cp[source_file[0] << 8 | source_file[1]].str;
		}else{
			/* Seems classes might not have a SourceFile attrib? */
			FD_MSG3("FDCON Error: ReHeat requested but no source file name found in class:%s\n",lc->name.str);
			*errp = ERR_reheat_requires_source_names;
			goto err_exit;
		}
	}
#ifdef LOAD_CHECKS
    while (tmp16-- > 0) {
        if (file_ptr >= lc->end_raw_class) {
            *errp = ERR_load_file_size;
            goto err_exit;
        }
        file_ptr += sizeof(u16);
        file_ptr = read_u32(&(tmp32), file_ptr);
        file_ptr += tmp32;
    }
	if ((file_ptr - cfile) != (i32)cfile_len) {
        *errp = ERR_load_extra_info;
        FD_MSG3("extra info %d\n", (int)(file_ptr - cfile));
        FD_MSG3("file_ptr = %ld\n", (u32)file_ptr);
        FD_MSG3("cfile = %ld\n", (u32)cfile);
        goto err_exit;
    }
#endif

    *errp = resolve_cp(lc);
    if (*errp != ERR_none) {
        goto err_exit;
    }
    resolve_lc(lc, errp);
    if (*errp != ERR_none) {
        goto err_exit;
    }

    return lc;

err_exit:
    FD_MSG3("in err_exit\n");
    if (lc) {
        if (lc->interfaces) {
            FD_FREE(lc->interfaces);
        }
        if (lc->fields) {
            FD_FREE(lc->fields);
        }
        if (lc->methods) {
            FD_FREE(lc->methods);
        }
        FD_FREE(lc);
    }
    return 0;
}


/*
 * Add a class name or array name to the class heap.  The sig_str argument
 * contains the name of the class to be added.  If the string represents
 * a class name delimited by L; then that name is added to the class name
 * tree.  If the sig represets an array class, then the array an all
 * subcomponents are added to the class name tree, with the highest
 * dimensioned types added last.
 */
NameID
add_object_sig(FDGlobals *gp, u8 *sig_str)
{
    u8 *tmp_str;
    u8 *end;
    NameID nm = INVALID_ID_U16;
    int i;

    if (*sig_str == SIG_BEG_CLASS) {
        tmp_str = sig_str + 1;
        end = tmp_str;
        while (*end != SIG_END_CLASS) {
            ++end;
        }
        *end = 0;
        nm = add_class_name(gp, tmp_str);
        FD_MSG1("add_object_sig added class %s, %d\n", tmp_str, nm);
        *end = SIG_END_CLASS;
    } else if (*sig_str == SIG_ARRAY) {
        nm = find_tree_str(gp->cls_tree, sig_str);
        if (nm != INVALID_ID_U16) {
            return nm;
        }
        i = 1;
        while (sig_str[i] == SIG_ARRAY) {
            ++i;
        }
        for (; i >= 0; i--) {
            switch (sig_str[i]) {
            case SIG_ARRAY:
                nm = add_tree_node(gp->cls_tree, sig_str + i);
				if(do_reheat)
				{
					int clsHash = ClassID2NameHash((u16)(nm+1));
					AddClassNameToReHeat(clsHash, (char*)(sig_str + i));
				}
                FD_MSG1("add_object_sig added class %s, %d\n", sig_str+i, nm);
                if (nm == INVALID_ID_U16) {
                    return nm;
                }
                break;
            case SIG_BEG_CLASS:
                end = sig_str + i + 1;
                while (*end != SIG_END_CLASS) {
                    ++end;
                }
                *end = 0;
                nm = add_class_name(gp, sig_str + i + 1);
                if (nm == INVALID_ID_U16) {
                    return nm;
                }
                FD_MSG1("add_object_sig added class %s, %d\n", sig_str+i+1, nm);
                *end = SIG_END_CLASS;
                break;
            default:
                break;
            }
        }
    } else {
        nm = add_class_name(gp, sig_str);
        FD_MSG1("add_object_sig added class %s, %d\n", sig_str, nm);
    }
    return nm;
}

/*
 * Check to see if the PreconClass buffer contains enough room for sz
 * more bytes.  If so, increase the bytes_used field by sz and return
 * the original pc.  If not, allocate a new, larger buffer for the
 * PreconClass, either 50% larger or sz bytes larger, which ever is larger.
 * Copy the data from the old PreconClass, free it, and return the new one.
 */
PreconClass *
check_size(PreconClass *pc, u32 sz)
{
    u32 new_size;
    PreconClass *new_pc;

	if ((pc->bytes_used + (i32)sz) <= pc->buf_size) {
        pc->bytes_used += (i32)sz;
        return pc;
    }
	new_size = ((i32)sz < (pc->buf_size/2)) ? pc->buf_size/2 : sz;
    new_size += (u32)pc->buf_size;
    new_pc = (PreconClass *)FD_ALLOC((u32)new_size);
    if (!new_pc) {
        FD_ERR ("Loader out of memory (realloc failed)!\n");
        goto cleanup;
    }
    /*
    FD_MSG("Reallocating PreconClass %s from %ld to %d\n",
                get_tree_node(g.cls_tree, pc->name), pc->buf_size, new_size);
    */
    FD_MEMCPY(new_pc, pc, (u32)pc->buf_size);
    new_pc->buf_size = (i32)new_size;
    new_pc->bytes_used += (i32)sz;

cleanup:
    FD_FREE(pc);
    return new_pc;
}

int
preconcentrate_fields(FDGlobals *gp, PreconClass **ppc, FDerr *errp)
{
    u16 i;
    u16 cnt;
    u16 fi;
    PreconClass *pc = *ppc;
    PreconField *pc_fields;
    LoadedField *ld_fields = pc->lc->fields;
    u8 sig;

#ifdef LOAD_CHECKS
    u16 sig_size;
    u8 *sig_str;
#endif

    cnt = pc->num_fields;
    pc->fields_offset = pc->bytes_used;
    *ppc = pc = check_size(pc, cnt * sizeof(PreconField));
    if (!pc) {
        return 0;
    }
    pc_fields = PRECON_FIELDS(pc);
    pc->num_static_obj_fields = 0;
    pc->num_instance_obj_fields = 0;
    pc->first_field_index = (u16)gp->curr_load_info->total_fields;
    fi = 0;
    for (i = 0; i < cnt; i++) {
            /* If a field is constant, then no code should ever reference */
            /* it directly, so we don't need to save it in the FD buffer */
        if (IS_CONSTANT(ld_fields[i]) && gp->curr_load_info->skip_finals) {
            continue;
        }

        pc_fields[fi].flags = ld_fields[i].access_flags;
#ifdef LOAD_CHECKS
        if ((*errp = check_field_flags(pc->flags, pc_fields[fi].flags)) !=
                                                                    ERR_none) {
            return 0;
        }
#endif
        pc_fields[fi].name = add_tree_node(gp->fld_meth_tree,
                                            ld_fields[i].name.str);
#ifdef LOAD_CHECKS
        {
            u16 j;
            for (j = 0; j < fi; j++) {
                if (pc_fields[j].name == pc_fields[fi].name) {
                    *errp = ERR_load_field_name_duplicate;
                    return 0;
                }
            }
        }
#endif
        sig = ld_fields[i].type.str[0];
#ifdef LOAD_CHECKS
        sig_str = ld_fields[i].type.str;
        if ((*errp = check_field_type(sig_str, 0, &sig_size, 0)) != ERR_none) {
            return 0;
        }
        if (string_len(sig_str) != sig_size) {
            *errp = ERR_load_field_desc;
            return 0;
        }
#endif
        pc_fields[fi].sig = (NameID)sig;
        if ((sig == SIG_DOUBLE) || (sig == SIG_LONG)) {
            pc_fields[fi].flags |= ATT_TWO_WORDS;
        } else if ((sig == SIG_BEG_CLASS) || (sig == SIG_ARRAY)) {
            pc_fields[fi].flags |= ATT_IS_OBJ;
            pc_fields[fi].sig = add_object_sig(gp, ld_fields[i].type.str);
            if (IS_STATIC(pc_fields[fi].flags)) {
                pc->num_static_obj_fields++;
            } else {
                pc->num_instance_obj_fields++;
            }
        } else {
            pc_fields[fi].flags |= ATT_ONE_WORD;
        }
            /* To keep purify happy, zero out unused padding field */
        pc_fields[fi].dummy1 = 0;
        ++fi;
    }
    pc->num_fields = fi;
    if (fi == 0) {
        pc->fields_offset = INVALID_OFFSET;
        pc->first_field_index = INVALID_ID_U16;
    }
    gp->curr_load_info->total_fields += fi;
    if (fi > gp->curr_load_info->max_flds_in_class) {
        gp->curr_load_info->max_flds_in_class = fi;
    }

    return 1;
}

u8 *
get_arg_size(u8 *sig_str, int *sizep)
{
    *sizep = 1;
    switch (*sig_str) {

    case SIG_BOOLEAN:
    case SIG_CHAR:
    case SIG_FLOAT:
    case SIG_BYTE:
    case SIG_SHORT:
    case SIG_INT:
        break;

    case SIG_VOID:
        *sizep = 0;
        break;

    case SIG_DOUBLE:
    case SIG_LONG:
        *sizep = 2;
        break;

    case SIG_ARRAY:
        while (*sig_str == SIG_ARRAY) {
            ++sig_str;
        }
        if (*sig_str != SIG_BEG_CLASS) {
            break;
        }
        /* Otherwise, this is an array of classes */
        /* Fall through to parse the class name */
        sig_str++; /* skip SIG_BEG_CLASS */

    case SIG_BEG_CLASS:
        while (*sig_str != SIG_END_CLASS) {
            ++sig_str;
        }
        break;
    default:
        return 0;
    }
    ++sig_str;
    return sig_str;
}

/*
 * This functions does two things: counts the number of arguments to the
 * method and returns it, and adds any class/array types in the method
 * signature (including the return type) to the class name tree.
 * -1 is returned if an error is encountered while parsing the signature.
 */
i32
add_args_in_sig(FDGlobals *gp, u8 *sig_str, int *is_obj, u16 *retval_size)
{
    int size;
    int num_args = 0;
    u8 *next_sig;
    u8 save_char;

    *is_obj = 0;
    while (*sig_str != SIG_BEG_FUNC) {
        ++sig_str;
    }
    ++sig_str;
    while (*sig_str != SIG_END_FUNC) {
        next_sig = get_arg_size(sig_str, &size);
        if (!next_sig) {
            return -1;
        }
        num_args += size;
        if ((*sig_str == SIG_BEG_CLASS) || (*sig_str == SIG_ARRAY)) {
            save_char = *next_sig;
            *next_sig = 0;
            if (add_object_sig(gp, sig_str) == INVALID_ID_U16) {
                return -1;
            }
            *next_sig = save_char;
        }
        sig_str = next_sig;
    }
    ++sig_str; /* skip closing paren */
    if (*sig_str == SIG_VOID) {
        *retval_size = 0;
    } else if((*sig_str == SIG_LONG) || (*sig_str == SIG_DOUBLE)) {
        *retval_size = 2;
    } else {
        *retval_size = 1;
    }
    if ((*sig_str == SIG_BEG_CLASS) || (*sig_str == SIG_ARRAY)) {
        *is_obj = 1;
        if (add_object_sig(gp, sig_str) == INVALID_ID_U16) {
            return -1;
        }
    }
    if ((unsigned int)num_args > MAX_ARGS) {
        return -1;
    }

    return num_args;
}

int
preconcentrate_exceptions(FDGlobals *gp, PreconClass **ppc, u8 **code_ptrp,
                            u16 meth_index, FDerr *errp)
{
    int i;
    int len;
    ExceptionEntry *excepts;
    u16 catch_type;
    u8 *code_ptr = *code_ptrp;
    PreconMethod *m;
    PreconClass *pc;

    pc = *ppc;

    m = PRECON_METHODS(pc) + meth_index;
    len = (int)m->num_exceptions;
    m->exceptions_offset = pc->bytes_used;
    *ppc = pc = check_size(pc, len * sizeof(ExceptionEntry));
    if (!pc) {
        return 0;
    }
    m = PRECON_METHODS(pc) + meth_index;
    gp->curr_load_info->total_bytecode +=
                        (u32)(pc->bytes_used - m->exceptions_offset);

    excepts = (ExceptionEntry *)(((u8 *)pc) + m->exceptions_offset);
        /* Make exceptions_offset relative to start of PreconMethod */
    m->exceptions_offset = (u8 *)excepts - (u8 *)m;
    for (i = 0; i < len; i++) {
        code_ptr = read_u16(&(excepts[i].start_pc), code_ptr);
        code_ptr = read_u16(&(excepts[i].end_pc), code_ptr);
        code_ptr = read_u16(&(excepts[i].handler_pc), code_ptr);
        code_ptr = read_u16(&catch_type, code_ptr);
        if (catch_type != 0) {
#ifdef LOAD_CHECKS
            *errp = check_cp_entry(pc->lc, catch_type, CONSTANT_Class);
            if (*errp != ERR_none) {
                return 0;
            }
#endif
            excepts[i].catch_type = add_class_name(gp,
                                                pc->lc->cp[catch_type].str);
            FD_MSG1("preconcentrate_exceptions added class %s, %d\n",
                    pc->lc->cp[catch_type].str, excepts[i].catch_type);
            if (excepts[i].catch_type == INVALID_ID_U16) {
                return 0;
            }
        } else {
            excepts[i].catch_type = INVALID_ID_U16;
        }
    }

    *code_ptrp = code_ptr;
    return 1;
}

u8*
get_variable_oplen(u8 *code_ptr, u8 *start_ptr, u8 *max)
{
    i32 low;
    i32 high;
    u32 cnt;
    u8 op;

    op = *code_ptr;
    if (op == opc_wide) {
        return ((code_ptr[1] == opc_iinc) ? 6 : 4) + code_ptr;
    }
    /* only other valid variable width opcodes are the switch instructions */
    code_ptr = start_ptr + ROUNDUP4(code_ptr + 1 - start_ptr);
    if (op == opc_tableswitch) {
        (void)read_u32((u32 *) &low, (code_ptr + 4));
        (void)read_u32((u32 *) &high, (code_ptr + 8));

        code_ptr += (4 + (high - low)) * sizeof(u32);

#ifdef LOAD_CHECKS
        if (high < low)
            return max;
#endif
    } else if (op == opc_lookupswitch) {
        (void)read_u32(&cnt, (code_ptr + 4));
        code_ptr += (2 + cnt * 2) * sizeof(u32);
    } else {
        return max;
    }

    return code_ptr;
}

/* Determine if the opcode pointed to by code_ptr refers to a constant
 * pool entry.  If so, return a value indicating what type of constant
 * pool entry is referenced (clas, method, field, or constant data).
 * The constant pool index is returned in cp_index, and the number of bytes
 * used to index into the constant pool is returned in ref_len
 * (1 for ldc, 2 for everything else)
 */

u16
find_cp_reference(LoadedClass *lc, u8 *code_ptr, u16 *cp_index, u16 *ref_len,
                    FDerr *errp)
{
    u16 reflen = 2; /* default */
    u16 ret = 0;
    u16 index;
    CPTag expected_tag = CONSTANT_Unknown;

    *errp = ERR_none;
    switch (*code_ptr) {
        case opc_anewarray:
        case opc_instanceof:
        case opc_checkcast:
        case opc_new:
        case opc_multianewarray:
            expected_tag = CONSTANT_Class;
            ret = CP_CLASS_REFERENCE;
            break;

        case opc_ldc:
            reflen = 1;
                /* FALL THROUGH */
        case opc_ldc_w:
        case opc_ldc2_w:
            if (*code_ptr == opc_ldc2_w) {
                expected_tag = CONSTANT_Long;
            } else {
                expected_tag = CONSTANT_Integer;
            }
            ret = CP_DATA_REFERENCE;
            break;

        case opc_getstatic:
        case opc_putstatic:
        case opc_getfield:
        case opc_putfield:
            expected_tag = CONSTANT_Fieldref;
            ret = CP_FIELD_REFERENCE;
            break;

        case opc_invokevirtual:
        case opc_invokenonvirtual:
        case opc_invokestatic:
        case opc_invokeinterface:
            if (*code_ptr == opc_invokeinterface) {
                expected_tag = CONSTANT_InterfaceMethodref;
            } else {
                expected_tag = CONSTANT_Methodref;
            }
            ret = CP_METHOD_REFERENCE;
            break;
    }

    if (ret != 0) {
        if (reflen == 1) {
            index = code_ptr[1];
        } else {
            (void)read_u16(&index, (code_ptr+1));
        }

        *cp_index = index;
        *ref_len = reflen;
#ifdef LOAD_CHECKS
        if ((index != 0) && (index < lc->num_cp)) {
            if ((lc->tags[index] != expected_tag) &&
                                (lc->tags[index] != -expected_tag)) {
                if ((expected_tag == CONSTANT_Integer) && (
                    ((lc->tags[index] == CONSTANT_String) ||
                        (lc->tags[index] == -CONSTANT_String)))) {
                    return ret;
                }
                *errp = ERR_load_dfa_wrong_ct_tag;
                return 0;
            }
        } else {
            *errp = ERR_load_dfa_invalid_ct_index;
            return 0;
        }
#endif
    }
    return ret;
}

/*
 * Copy the bytecodes for this method from the raw class file to the
 * preconcentrated class file.  Also, scan the bytecodes of the method
 * looking for any instructions which reference the constant pool.
 * Note: For CPRefs that represent FieldRefs, the ref_sig field is used in
 * an unusal way - if the field's type is primitive, than the value of
 * ref_sig is the negative of the character representation of the type
 * (ie. -'I').  If the field's type is a reference (class or array), than
 * ref_sig is the class tree index for that name.
 * TODO: explain anewarray gotcha.
 * TODO: optimize number of calls to check_size
 * Return PreconClass if no error, 0 if error
 */
int
preconcentrate_bytecodes(FDGlobals *gp, PreconClass **ppc, u8 *code_ptr,
                            u16 meth_index, FDerr *errp)
{
    u8 *start_ptr = code_ptr;
    u8 *end_ptr;
    u8 opcode;
    int op_len;
    u16 ref_type;
    u16 cp_index;
    u16 ref_len;
    i16 *ref_map;
    i32 ref_map_index;
    u16 i;
    CPRef *curr_ref;
    CPRef *base_ref;
    CPTag tag;
    u8 *precon_code, *dst_ptr;
    PreconClass *pc = *ppc;
    CPEntry *cp = pc->lc->cp;
    NameID nm;
    u16 ref_count = 0;
    PreconMethod *m;
    PreconClass *new_pc;

#ifdef LOAD_CHECKS
    u16 sig_size;
    u8 *sig_str;
#endif

    pc = *ppc;

        /* Hmm.. could copy as you go.  May not be as efficient */
    m = PRECON_METHODS(pc) + meth_index;
    end_ptr = code_ptr + m->code_len;
    m->code_offset = pc->bytes_used;
    *ppc = pc = check_size(pc, ROUNDUP2(m->code_len));
    if (!pc) {
        FD_MSG4("bcerr 1\n");
        return 0;
    }
        /* In case pc was relocated */
    m = PRECON_METHODS(pc) + meth_index;
    gp->curr_load_info->total_bytecode +=
                                    (u32)(pc->bytes_used - m->code_offset);
                                /* SIZEOF FIX */
    gp->curr_load_info->total_bytecode += SIZEOF_CODEHEADER;

    precon_code = ((u8 *)pc) + m->code_offset;
    dst_ptr = precon_code;
    m->code_offset = precon_code - (u8 *)m;

    for (i = 0; i < m->code_len; i++) {
        *precon_code++ = *code_ptr++;
    }
    code_ptr = start_ptr;
    precon_code = dst_ptr;

    ref_map = pc->lc->ref_map;

    for (i = 0; i < pc->lc->num_cp; i++) {
        ref_map[i] = -1;
    }
    base_ref = (CPRef *)((u8 *)pc + pc->bytes_used);
    m->refs_offset = (u8 *)base_ref - (u8 *)m;

    while (code_ptr < end_ptr) {
        opcode = *code_ptr;

        if (opcode >= MAXOP)
            return 0;

        op_len = opcode_length[opcode];
            /* 1 byte opcodes can't refer to the constant pool */
        if (op_len == 1) {
            ++code_ptr;
            continue;
        }
            /* no variable length opcodes refer to the constant pool either */
        if (op_len == 0) {
            code_ptr =
                get_variable_oplen(code_ptr, start_ptr, (pc->lc->end_raw_class+1));

#ifdef LOAD_CHECKS
            if (code_ptr > pc->lc->end_raw_class) {
                FD_ERR ("Code exceeded class file\n");
                return 0;
            }
#endif
            continue;
        }
        ref_type = find_cp_reference(pc->lc, code_ptr,
                                        &cp_index, &ref_len, errp);
#ifdef LOAD_CHECKS
        if (*errp != ERR_none) {
            return 0;
        }
#endif
        if (ref_type != 0) {
            curr_ref = (CPRef *)((u8 *)pc + pc->bytes_used);
            *ppc = new_pc = check_size(pc, sizeof(*curr_ref));
            if (new_pc == 0) {
                return 0;
            }
            if (new_pc != pc) {
                curr_ref = (CPRef *)((u8 *)new_pc + ((u8 *)curr_ref -
                                                (u8 *)pc));
                base_ref = (CPRef *)((u8 *)new_pc + ((u8 *)base_ref -
                                                (u8 *)pc));
                pc = new_pc;
                m = PRECON_METHODS(pc) + meth_index;
                precon_code = PRECON_METH_CODE (m);
            }

            curr_ref->ref_info = 0;
            /*
            FD_MSG("meth %d found ref #%d = %d at offset %d len = %d\n",
                        m->name, cp_index, ref_count,
                        code_ptr - start_ptr + 1, ref_len);
            */
            ref_map_index = ref_map[cp_index];
                /* If we've already refered to this CP entry, copy all info */
                /* from an existing CPRef entry - the offset will be */
                /* updated later */
            if ((ref_map_index != -1) && (opcode != opc_anewarray)) {
                *curr_ref = base_ref[ref_map_index];
            } else {
                SET_REF_LEN_0(curr_ref);
                if (ref_type == CP_DATA_REFERENCE) {
                    if (ref_len == 1) {
                        SET_REF_LEN_1(curr_ref);
                    }
                    tag = (CPTag)-(pc->lc->tags[cp_index]);
                    if (tag < 0) {
                        tag = (CPTag)-tag;
                    }
                    switch (tag) {
                        case CONSTANT_Integer:
                            SET_REF_KIND(curr_ref, REF_INT);
                            break;
                        case CONSTANT_Float:
                            SET_REF_KIND(curr_ref, REF_FLOAT);
                            break;
                        case CONSTANT_Long:
                            SET_REF_KIND(curr_ref, REF_LONG);
                            break;
                        case CONSTANT_Double:
                            SET_REF_KIND(curr_ref, REF_DOUBLE);
                            break;
                        case CONSTANT_String:
                            SET_REF_KIND(curr_ref, REF_STRING);
                            break;
                        default:
                            FD_ERR ("Invalid constant pool tag %d\n", tag);
                            return 0;
                    }
                    curr_ref->ref_val.cp_index = cp_index;
                    SET_REF_CLASS(curr_ref, pc->name);
                } else if (ref_type == CP_FIELD_REFERENCE) {
                    SET_REF_KIND(curr_ref, REF_FIELD);
                    sig_str = cp[pc->lc->orig_type[cp_index]].str;
#ifdef LOAD_CHECKS
                    *errp = check_field_name(cp[cp_index].str, 0);
                    if (*errp != ERR_none) {
                        FD_ERR ("Invalid field name %s\n", cp[cp_index].str);
                        return 0;
                    }
                    *errp = check_field_type(sig_str, 0, &sig_size, 0);
                    if (*errp != ERR_none) {
                        FD_ERR ("Invalid type (%s) for field %s\n",
                            sig_str, cp[cp_index].str);
                        return 0;
                    }
                    if (string_len(sig_str) != sig_size) {
                        FD_ERR ("Type length mismatch for field %s\n",
                            cp[cp_index].str);
                        *errp = ERR_load_field_desc;
                        return 0;
                    }
#endif
                    curr_ref->ref_val.name = add_tree_node(gp->fld_meth_tree,
                                                        cp[cp_index].str);
                    if (curr_ref->ref_val.name == INVALID_ID_U16) {
                        FD_MSG4("bcerr 5\n");
                        return 0;
                    }
                    if ((sig_str[0] == SIG_ARRAY) ||
                                    (sig_str[0] == SIG_BEG_CLASS)) {
                        curr_ref->ref_sig = add_object_sig(gp, sig_str);
                        if (curr_ref->ref_sig == -1) {
                            return 0;
                        }
                    } else {
                        curr_ref->ref_sig = -((NameID_I16)sig_str[0]);
                    }
                    nm = add_class_name(gp,
                                    cp[pc->lc->defining_class[cp_index]].str);
                    FD_MSG1("preconcentrate_bytecodes added field defining "
                            "class %s, %d\n",
                            cp[pc->lc->defining_class[cp_index]].str, nm);
                    if ((nm == INVALID_ID_U16) || (nm > MAX_CLS_REF)) {
                        FD_MSG4("bcerr 6\n");
                        return 0;
                    }
                    SET_REF_CLASS(curr_ref, (u16)nm);
                } else if (ref_type == CP_METHOD_REFERENCE) {
                    SET_REF_KIND(curr_ref, REF_METHOD);
#ifdef LOAD_CHECKS
                    *errp = check_method_name(cp[cp_index].str, 0);
                    if (*errp != ERR_none) {
                        FD_ERR ("Invalid method name %s\n",
                            cp[cp_index].str);
                        return 0;
                    }
                    *errp = check_method_desc(
                                cp[pc->lc->orig_type[cp_index]].str, 0);
                    if (*errp != ERR_none) {
                        FD_ERR ("Invalid type (%s) for method %s\n",
                            cp[pc->lc->orig_type[cp_index]].str,
                            cp[cp_index].str);
                        return 0;
                    }
#endif
                    curr_ref->ref_val.name = add_tree_node(gp->fld_meth_tree,
                                                        cp[cp_index].str);
                    if (curr_ref->ref_val.name == INVALID_ID_U16) {
                        FD_MSG4("bcerr 7\n");
                        return 0;
                    }
#ifdef LOAD_CHECKS
                    if ((opcode == opc_invokenonvirtual) &&
                                (cp[cp_index].str[0] == '<') &&
                                (curr_ref->ref_val.name != METHNAME_INIT)) {
                        FD_ERR ("Invalid method name %s (expected <init>)\n",
                            cp[cp_index].str);
                        return 0;
                    }
#endif
                    nm = add_class_name(gp,
                                    cp[pc->lc->defining_class[cp_index]].str);
                    FD_MSG1("preconcentrate_bytecodes added method defining "
                            "class %s, %d\n",
                            cp[pc->lc->defining_class[cp_index]].str, nm);
                    if ((nm == INVALID_ID_U16) || (nm > MAX_CLS_REF)) {
                        FD_ERR ("Limits exceeded!\n");
                        return 0;
                    }
                    SET_REF_CLASS(curr_ref, (u16)nm);
                    nm = add_tree_node(gp->meth_sig_tree,
                                        cp[pc->lc->orig_type[cp_index]].str);

                    if (nm == INVALID_ID_U16) {
                        FD_MSG4("bcerr 9\n");
                        return 0;
                    }
                    curr_ref->ref_sig = nm;
                } else { /* CP_CLASS_REFERENCE) */
                    SET_REF_KIND(curr_ref, REF_CLASS);
                    if (opcode == opc_anewarray) {
                        u8 *tmp = PRECON_TMP_STR(pc);
                        u8 *cname = cp[cp_index].str;
                        if (cname[0] == SIG_ARRAY) {
                            *tmp++ = SIG_ARRAY;
                            while (*cname != 0) {
                                *tmp++ = *cname++;
                            }
                            *tmp++ = 0;
                        } else {
                            *tmp++ = SIG_ARRAY;
                            *tmp++ = SIG_BEG_CLASS;
                            while (*cname != 0) {
                                *tmp++ = *cname++;
                            }
                            *tmp++ = SIG_END_CLASS;
                            *tmp++ = 0;
                        }
                        tmp = PRECON_TMP_STR(pc);
                        curr_ref->ref_val.name = add_object_sig(gp, tmp);
                    } else {
                        if (cp[cp_index].str[0] == SIG_ARRAY) {
                            curr_ref->ref_val.name =
                                add_object_sig(gp, cp[cp_index].str);
                        } else {
                            curr_ref->ref_val.name =
                                add_class_name(gp, cp[cp_index].str);
                            FD_MSG1("preconcentrate_bytecodes added class %s "
                                    "%d\n", cp[cp_index].str,
                                    curr_ref->ref_val.name);
                        }
                    }
                    if (curr_ref->ref_val.name == INVALID_ID_U16) {
                        FD_MSG4("bcerr 10\n");
                        return 0;
                    }
                    SET_REF_CLASS(curr_ref, curr_ref->ref_val.name);
                }
                if (opcode != opc_anewarray) {
                    /*
                    ref_map[cp_index] = num_refs++;
                    FD_MSG("ref_map[%d] = %d\n", cp_index, (num_refs-1));
                    */
                    /*
                    ref_map[cp_index] = ref_count;
                    FD_MSG("ref_map[%d] = %d\n", cp_index, ref_count);
                    */
                }
            }

            curr_ref->offset = (u16)(code_ptr - start_ptr + 1);

            /* replace constant pool index with cpref index */
            /* this is needed for the bytecode verifier */
            dst_ptr = precon_code + curr_ref->offset;
            if (ref_len != 1) {
                *dst_ptr++ = (u8) (ref_count >> 8);
                *dst_ptr = (u8) ref_count;
            } else {
                if (ref_count > 254) {
                    /* cp ref index is too wide to fit in */
                    /* flag this using a special code */
                    *dst_ptr = 255;
                } else {
                    *dst_ptr = (u8) ref_count;
                }
            }

            ++ref_count;
        }
        code_ptr += op_len;
    }

    /* FD_FREE(ref_map); */

    if (ref_count > MAX_REF_COUNT) {
        FD_ERR ("Error: too many constant pool references!\n");
        return 0;
    } else {
        m->ref_count = ref_count;
    }
    return 1;
}

/*
 * Preconcentrates stackmap type lists
 */
int
preconcentrate_typelist(FDGlobals *gp, PreconClass *pc,
                            u8 *srcp, u8 *dstp, int count)
{
    u8 *origp, *infop, *cls_name, tag;
    u16 i, tmp_u16, infocnt;
    NameID id;

    origp = srcp;

    /* here is where the extra info for class and new refs is appended */
    /* (with no extra size overhead ) */
    infop = dstp + count;
    infocnt = 0;

    for(i=0; i<count; i++) {
        tag = *srcp++;
        if (tag < ITEM_Object) {
            *dstp++ = tag;
        } else if (*srcp < ITEM_None) {
            if (infocnt >= 64) {
                return -1;
            }

            if (tag == ITEM_Object) {
                srcp = read_u16(&tmp_u16, srcp);

                /* transform cp index into global class id */

#ifdef LOAD_CHECKS
            if (check_cp_entry(pc->lc, tmp_u16, CONSTANT_Class) != ERR_none)
                return -1;
#endif

                cls_name = pc->lc->cp [tmp_u16].str;
                id = (*cls_name == SIG_ARRAY) ?
                    add_object_sig (gp, cls_name) :
                    add_class_name (gp, cls_name);
                if (id == INVALID_ID_U16)
                    return -1;

                *dstp++ = (u8)(128 + infocnt++);
                *infop++ = (u8) (id >> 8);
                *infop++ = (u8) (id);
            } else {
                *dstp++ = (u8)(192 + infocnt++);
                *infop++ = *srcp++;
                *infop++ = *srcp++;
            }
        } else
            /* unacceptable */
            return -1;
    }

    return (int)(srcp - origp);
}

/* preconcentrate the stackmap attribute for a method */
int
preconcentrate_stackmap(FDGlobals *gp, PreconClass **ppc, u8 *attrp,
                            u32 attrlen, u16 meth_index)
{
    u8 *typep;
    SmapEntry *smapp;
    u16 i, tmp_u16;
    u32 reqmem;
    i32 smapp_offset;
    int j;
    PreconMethod *m;
    PreconClass *pc;

    pc = *ppc;
    m = PRECON_METHODS (pc) + meth_index;

    (void)gp;
    attrp = read_u16(&m->num_smaps, attrp);

    /* computes the total size requirement */
    /* knowing the total attribute size helps us compute */
    /* the total variable-length portion */
    reqmem = ROUNDUP4((m->num_smaps * sizeof(SmapEntry)) + attrlen - 2 -
                3 * sizeof(u16));

    smapp_offset = pc->bytes_used;
    *ppc = pc = check_size(pc, reqmem);
    if(!pc) return 0;

    m = PRECON_METHODS(pc) + meth_index;

    smapp = (SmapEntry *)((u8 *)pc + smapp_offset);
    m->smaps_offset = (u8 *)smapp - (u8 *)m;

    typep = (u8 *) (smapp + m->num_smaps);

    for(i=0; i<m->num_smaps; i++, smapp++) {
        attrp = read_u16(&smapp->jpc, attrp);

        attrp = read_u16(&tmp_u16, attrp);
        if (tmp_u16 > 255) {
            return 0;
        }
        smapp->locals = (u8) tmp_u16;

        smapp->locals_offset = (u16)(typep - (u8 *)m);

        j = preconcentrate_typelist(gp, pc, attrp, typep, smapp->locals);
        if(j == -1)
            return 0;
        attrp += j;
        typep += j;

        attrp = read_u16(&tmp_u16, attrp);
        if(tmp_u16 > 255) return 0;
        smapp->ops = (u8) tmp_u16;

        smapp->ops_offset = (u16)(typep - (u8 *)m);
        j = preconcentrate_typelist(gp, pc, attrp, typep, smapp->ops);

        if(j == -1)
            return 0;
        attrp += j;
        typep += j;
    }

    return 1;
}

/*
 * Copy all of the methods of a class to their preconcentrated form.
 * Going into this routine, we don't know how much space will be required,
 * so calling check_size before adding new data to the preconcentrated
 * class is very important.
 * An array of PreconMethods is added first.  All of the data relating
 * to those methods (exception tables, bytecodes, and reference maps) is
 * grouped by method, following the array of preconcentrated methods.
 */
int
preconcentrate_methods(FDGlobals *gp, PreconClass **ppc, FDerr *errp)
{
    u16 i;
    u16 cnt;
    PreconClass *pc = *ppc;
    PreconMethod *pc_methods;
    LoadedMethod *ld_methods = pc->lc->methods;
    u16 tmp_u16;
    u32 tmp_u32;
    u8 *code_ptr;
    i32 num_args;
    u8 *bytecodes;
    u16 retval_size;
    i32 padding;
    int is_obj;

    cnt = pc->num_methods;
    padding = ROUNDUP4(pc->bytes_used) - pc->bytes_used;
    pc->methods_offset = ROUNDUP4(pc->bytes_used);
    *ppc = pc = check_size(pc, (cnt * sizeof(PreconMethod))+padding);
    if (!pc) {
        return 0;
    }
    pc_methods = PRECON_METHODS(pc);
    if (cnt > gp->curr_load_info->max_meths_in_class) {
        gp->curr_load_info->max_meths_in_class = cnt;
    }

    pc->first_method_index = (u16)gp->curr_load_info->total_methods;
    pc->clinit_index = INVALID_INDEX;
    for (i = 0; i < cnt; i++) {
        pc_methods[i].name = add_tree_node(gp->fld_meth_tree,
                                                ld_methods[i].name.str);
#ifdef LOAD_CHECKS
        *errp = check_method_name(ld_methods[i].name.str, 0);
        if (*errp != ERR_none) {
            return 0;
        }
        *errp = check_method_flags(pc_methods[i].name, pc->flags,
                                ld_methods[i].access_flags);
        if (*errp != ERR_none) {
            return 0;
        }
        *errp = check_method_desc(pc->lc->cp[ld_methods[i].type_index].str, 0);
        if (*errp != ERR_none) {
            return 0;
        }
#endif
        if (pc_methods[i].name == INVALID_ID_U16) {
            return 0;
        }
        if (pc_methods[i].name == METHNAME_CLINIT) {
            pc->clinit_index = (i16)i;
            pc->flags |= CLS_FLAG_CLINIT;
            gp->curr_load_info->total_clinits++;
        }
#ifdef LOAD_CHECKS
        if (IS_ABSTRACT(ld_methods[i].access_flags)) {
            pc->flags |= CLS_FLAG_HAS_ABSTRACT_METHS;
        }
        if (IS_FINAL(ld_methods[i].access_flags)) {
            pc->flags |= CLS_FLAG_HAS_FINAL_METHS;
        }
#endif
        pc_methods[i].type = add_tree_node(gp->meth_sig_tree,
                                    pc->lc->cp[ld_methods[i].type_index].str);
        if (pc_methods[i].type == INVALID_ID_U16) {
            return 0;
        }

		if (do_reheat)
		{
			u16 nClassID = (*pc).name + 1;
			unsigned int cls_hash, name_hash, sig_hash;
			cls_hash = ClassID2NameHash(nClassID);
			name_hash = hash_string(ld_methods[i].name.str);
			sig_hash = hash_string(pc->lc->cp[ld_methods[i].type_index].str);

			AddMethodNameToReHeat(cls_hash, name_hash, sig_hash, (char*)ld_methods[i].name.str, (char*)pc->lc->cp[ld_methods[i].type_index].str);
			AddMethodAccessFlagsToReHeat(cls_hash, name_hash, sig_hash, ld_methods[i].access_flags);
		}

#ifdef LOAD_CHECKS
        {
            u16 j;
            for (j = 0; j < i; j++) {
                if ((pc_methods[j].name == pc_methods[i].name) &&
                        (pc_methods[j].type == pc_methods[i].type)) {
                    *errp = ERR_load_method_duplicate;
                    return 0;
                }
            }
        }
#endif

        pc_methods[i].flags = ld_methods[i].access_flags;
        num_args = add_args_in_sig(gp,
                                    pc->lc->cp[ld_methods[i].type_index].str,
                                    &is_obj, &retval_size);
        if (num_args < 0) {
            FD_MSG4("error 1\n");
            return 0; /* error */
        }
        pc_methods[i].num_args = (u8)num_args;
        if (retval_size == 1) {
            pc_methods[i].flags |= ATT_ONE_WORD;
        } else if (retval_size == 2) {
            pc_methods[i].flags |= ATT_TWO_WORDS;
        }
        if (is_obj) {
            pc_methods[i].flags |= ATT_IS_OBJ;
        }
        if (!IS_STATIC(pc_methods[i].flags)) {
            pc_methods[i].num_args++;
        }

        pc_methods[i].smaps_offset = 0;
        pc_methods[i].num_smaps = 0;

        if (ld_methods[i].code != 0) {
            code_ptr = ld_methods[i].code;
            code_ptr = read_u16(&tmp_u16, code_ptr);
            if (tmp_u16 > MAX_STACK) {
                FD_MSG4("error 2\n");
                return 0;
            }
            pc_methods[i].max_stack = (u8)tmp_u16;
            code_ptr = read_u16(&tmp_u16, code_ptr);
            if (tmp_u16 > MAX_LOCALS) {
                FD_MSG4("error 3\n");
                return 0;
            }
            pc_methods[i].num_locals = (u8)tmp_u16;
            code_ptr = read_u32(&tmp_u32, code_ptr);
            if (tmp_u32 > MAX_CODE_LEN) {
                FD_MSG4("error 4\n");
                return 0;
            }
            pc_methods[i].code_len = (u16)tmp_u32;
            bytecodes = code_ptr;
            code_ptr += tmp_u32;

#ifdef LOAD_CHECKS
            if (code_ptr >= pc->lc->end_raw_class) {
                *errp = ERR_load_file_size;
                return 0;
            }
#endif

            code_ptr = read_u16(&tmp_u16, code_ptr);
            if (tmp_u16 > MAX_EXCEP) {
                FD_MSG4("error 5\n");
                return 0;
            }
            pc_methods[i].num_exceptions = (u8)tmp_u16;
            if (pc_methods[i].num_exceptions > 0) {
                if (!preconcentrate_exceptions(gp, ppc, &code_ptr, i, errp)) {
                    FD_MSG4("error 6\n");
                    return 0;
                }
                pc = *ppc;
                pc_methods = PRECON_METHODS(pc);
            } else {
                pc_methods[i].exceptions_offset = INVALID_OFFSET;
            }
            if (pc_methods[i].code_len > 0) {
                if (!preconcentrate_bytecodes(gp, ppc, bytecodes, i, errp)) {
                    FD_MSG4("error 7\n");
                    return 0;
                }
                pc = *ppc;
                pc_methods = PRECON_METHODS(pc);
            } else {
                *errp = ERR_load_method_code_length;
                return 0;
            }

            code_ptr = read_u16(&tmp_u16, code_ptr);
            if (tmp_u16 > 0) {
                u8 *stack_map;
				u8 *line_number_table;
				u8 *local_variable_table;
                 find_attribute(code_ptr, pc->lc, (u8 *)"StackMap",
                                        tmp_u16, &stack_map, &tmp_u32, errp);
                if (*errp != ERR_none) {
                    return 0;
                }
                if (stack_map) {
                    if (!preconcentrate_stackmap(gp, ppc, stack_map,
                            tmp_u32, i)) {
                        FD_MSG4("error 8\n");
                        return 0;
                    }
                    pc = *ppc;
                    pc_methods = PRECON_METHODS(pc);
                }
				find_attribute(code_ptr, pc->lc, (u8 *)"LineNumberTable",
										tmp_u16, &line_number_table, &tmp_u32, errp);
				if (*errp != ERR_none) {
					return 0;
				}
				if (do_reheat && line_number_table) {
					u16 nClassID = (u16)((*pc).name + 1);
					unsigned int cls_hash, name_hash, sig_hash;
					cls_hash = ClassID2NameHash(nClassID);
					name_hash = hash_string(ld_methods[i].name.str);
					sig_hash = hash_string(pc->lc->cp[ld_methods[i].type_index].str);

					AddLineNumbersTableToReHeat(cls_hash, name_hash, sig_hash, (char*)line_number_table);
				}

				code_ptr = find_attribute(code_ptr, pc->lc, (u8 *)"LocalVariableTable",
										tmp_u16, &local_variable_table, &tmp_u32, errp);
				if (*errp != ERR_none) {
					return 0;
				}
				if (do_reheat && local_variable_table) {
					u16 nClassID = (u16)((*pc).name + 1);
					unsigned int cls_hash, name_hash, sig_hash;
					cls_hash = ClassID2NameHash(nClassID);
					name_hash = hash_string(ld_methods[i].name.str);
					sig_hash = hash_string(pc->lc->cp[ld_methods[i].type_index].str);

					AddLocalVariableTableToReHeat(cls_hash, name_hash, sig_hash, (char*)local_variable_table, ppc);
				}
			
            }
        } else {
            pc_methods[i].max_stack = 0;
            pc_methods[i].num_exceptions = 0;
            pc_methods[i].num_locals = 0;
            pc_methods[i].code_len = 0;
            pc_methods[i].ref_count = 0;
            pc_methods[i].exceptions_offset = INVALID_OFFSET;
            pc_methods[i].code_offset = 0;
            pc_methods[i].refs_offset = 0;
            if ((pc_methods[i].flags & ATT_NATIVE) == ATT_NATIVE) {
                gp->curr_load_info->total_native_methods++;
            }
        }
    }

    gp->curr_load_info->total_methods += cnt;
    return 1;
}

/*
 * Copy any numeric or string constants used by the methods of this
 * class from the raw class file to the Preconcentrated class. The format
 * used to store the preconcentrated constants is first 32 or 64 bits
 * for each value.  The value used for strings is the offset from the
 * start of the constant info for this class where the actual string data
 * is located.  At that offset, the 2-byte length of the string comes first,
 * followed by the string data itself.
 */
int
preconcentrate_constants(FDGlobals *gp, PreconClass **ppc)
{
    i16 *const_map;
    u16 i;
    u16 j;
    PreconClass *pc;
    PreconMethod *pm;
    CPRef *meth_refs;
    u16 num_consts;
    u16 num_strings;
    i16 curr_const;
    i16 curr_wide_const;
    i16 prev_const;
    i16 *curr_wide_constp;
    u32 *const_vals;
    u8 *const_strs;
    u8 *str_base;
    u16 cp_index;
    i32 padding;
    int success;
    PreconClass *new_pc;
    u32 bytes_strings = 0;

    success = 0;
    pc = *ppc;

    const_map = (i16 *)FD_ALLOC(pc->lc->num_cp * sizeof(u16));
    if (!const_map) {
        return 0;
    }
    for (i = 0; i < pc->lc->num_cp; i++) {
        const_map[i] = -1;
    }

    num_consts = 0;
    num_strings = 0;
    for (i = 0, pm = PRECON_METHODS(pc); i < pc->num_methods; i++, pm++) {
        for (j = 0, meth_refs = PRECON_METH_REFS(pm); j < pm->ref_count;
                                                            j++, meth_refs++) {
            if ((REF_KIND(meth_refs) < REF_STRING) ||
                                (const_map[meth_refs->ref_val.cp_index] > 0)) {
                continue;
            }
            const_map[meth_refs->ref_val.cp_index] = 1;
            ++num_consts;
            if ((REF_KIND(meth_refs) == REF_LONG) ||
                            (REF_KIND(meth_refs) == REF_DOUBLE)) {
                ++num_consts;
            } else if (REF_KIND(meth_refs) == REF_STRING) {
                ++num_strings;
            }
        }
    }
    for (i = 0; i < pc->lc->num_cp; i++) {
        const_map[i] = -1;
    }
    pc->num_consts = num_consts;
    pc->num_str_consts = num_strings;
    pc->constant_bytes = 0;

    if ((num_consts + num_strings) == 0) {
        pc->constants_offset = INVALID_OFFSET;
        success = 1;
        goto cleanup;
    }
        /* TODO: make sure this is kosher (roundup followed by check) */
    padding = ROUNDUP4(pc->bytes_used) - pc->bytes_used;
    pc->constants_offset = ROUNDUP4(pc->bytes_used);
    *ppc = pc = check_size(pc, (pc->num_consts * sizeof(u32))+padding);
    if (!pc) {
        goto cleanup;
    }

    pc->constant_strings = (u8 *)FD_ALLOC(num_consts * sizeof(u8));
    if (!pc->constant_strings) {
        goto cleanup;
    }

    curr_const = 0;
    if (num_consts > 255) {
        curr_wide_const = 256;
        curr_wide_constp = &curr_wide_const;
        FD_MSG4("lots of constants = %d\n", num_consts);
    } else {
        curr_wide_const = 0;
        curr_wide_constp = &curr_const;
        FD_MSG4("not so many constants = %d\n", num_consts);
    }
    const_vals = PRECON_CONSTANTS(pc);
    str_base = const_strs = (u8 *)(const_vals + pc->num_consts);

    for (i = 0, pm = PRECON_METHODS(pc); i < pc->num_methods; i++, pm++) {
        for (j = 0, meth_refs = PRECON_METH_REFS(pm); j < pm->ref_count;
                                                            j++, meth_refs++) {
            if (REF_KIND(meth_refs) < REF_STRING) {
                continue;
            }
            if (const_map[meth_refs->ref_val.cp_index] != -1) {
                meth_refs->ref_val.cp_index = (u16)
                            const_map[meth_refs->ref_val.cp_index];
            } else {
                if (IS_REF_LEN_1(meth_refs)) {
                    pc->constant_strings[curr_const] = 0;
                    prev_const = curr_const;
                    const_map[meth_refs->ref_val.cp_index] = curr_const;
                    cp_index = meth_refs->ref_val.cp_index;
                    FD_MSG4("assigning constant %d to %d\n", cp_index,
                                                curr_const);
                    meth_refs->ref_val.cp_index = (u16)(curr_const++);
                } else {
                    /* wide ldc instruction */
                    pc->constant_strings[*curr_wide_constp] = 0;
                    prev_const = *curr_wide_constp;
                    const_map[meth_refs->ref_val.cp_index] = *curr_wide_constp;
                    cp_index = meth_refs->ref_val.cp_index;
                    FD_MSG4("assigning wide constant %d to %d\n", cp_index,
                                                *curr_wide_constp);
                    meth_refs->ref_val.cp_index = (u16)((*curr_wide_constp)++);
                    if (*curr_wide_constp >= num_consts) {
                        curr_wide_constp = &curr_const;
                        FD_MSG4("ran out of wide constants\n");
                    }
                }

                if ((meth_refs->ref_val.cp_index > 255) &&
                                            (IS_REF_LEN_1(meth_refs))) {
                    FD_MSG("Constant index does not fit in a byte for ldc");
                    goto cleanup;
                }
                if (REF_KIND(meth_refs) == REF_STRING) {
                    u8 *str = pc->lc->cp[cp_index].str;
                    u16 str_len = string_len(str);
                    *ppc = new_pc = check_size(pc, str_len + 2);
                    if (!new_pc) {
                        goto cleanup;
                    }
                    if (new_pc != pc) {
                        const_vals = (u32 *)((u8 *)(new_pc) +
                                            ((u8 *)const_vals - (u8 *)pc));
                        const_strs = (u8 *)(new_pc) +
                                            ((u8 *)const_strs - (u8 *)pc);
                        pc = new_pc;
                        pm = PRECON_METHODS(pc);
                        pm += i;
                        meth_refs = PRECON_METH_REFS(pm);
                        meth_refs += j;
                    }
                    const_vals[prev_const] =
                                (u32)((const_strs + 2) -
                                (u8 *)&(const_vals[prev_const]));
                    *const_strs++ = (u8)(str_len >> 8);
                    *const_strs++ = (u8)(str_len & 0xFF);
                    copy_mem(const_strs, str, str_len);
                    const_strs += str_len;
                    bytes_strings += str_len + 2;
                    pc->constant_strings[prev_const] = 1;
                    FD_MSG4("constant %d is a string\n", prev_const);
                } else {
                    const_vals[prev_const] = pc->lc->cp[cp_index].value;
                    if ((REF_KIND(meth_refs) == REF_LONG) ||
                                (REF_KIND(meth_refs) == REF_DOUBLE)) {
                        const_vals[prev_const+1] =
                                            pc->lc->cp[cp_index+1].value;
                        if (IS_REF_LEN_1(meth_refs)) {
                            pc->constant_strings[curr_const] = 0;
                            FD_MSG4("assigning 2nd half constant %d to %d\n",
                                        cp_index+1, curr_const);
                            ++curr_const;
                        } else {
                            pc->constant_strings[*curr_wide_constp] = 0;
                            FD_MSG4("assigning 2nd wide half constant "
                                "%d to %d\n", cp_index+1, *curr_wide_constp);
                            ++(*curr_wide_constp);
                            if (*curr_wide_constp >= num_consts) {
                                curr_wide_constp = &curr_const;
                            }
                        }
                    }
                }
            }
        }
    }
    padding = ROUNDUP4(pc->bytes_used) - pc->bytes_used;
    if (padding != 0) {
        *ppc = new_pc = check_size(pc, (u32)padding);
        if (!new_pc) {
            goto cleanup;
        }
        if (new_pc != pc)
        {
            const_strs = (u8 *)(new_pc) + ((u8 *)const_strs - (u8 *)pc);
            pc = new_pc;
        }
        while (padding--) {
            *const_strs++ = 0;
        }
    }

    pc->constant_bytes = (u16)(pc->bytes_used - pc->constants_offset);
    gp->curr_load_info->total_constants +=
                    (u32)(pc->bytes_used - pc->constants_offset);
    pc->num_bytes_strings = bytes_strings;
    gp->curr_load_info->total_num_constants += num_consts;

    success = 1;

cleanup:
    FD_FREE(const_map);
    return success;
}

PreconClass *
preconcentrate_array(FDGlobals *gp, int cls, u8 *cname)
{
    PreconClass *pc;
    PreconArray *pa;
    u8 *s;
    u8 *c;

    pc = (PreconClass *)FD_ALLOC(sizeof(*pc));
    if (!pc) {
        return 0;
    }
    FD_MEMSET(pc, 0, sizeof(*pc));
    pa = (PreconArray *)pc;
    pa->name = (NameID)cls;
    pa->super_name = CLSID_OBJECT;
    pa->flags |= CLS_FLAG_ARRAY;
    pa->depth = 1;
    if (cname[1] == SIG_ARRAY) {
        pa->elem_type = find_tree_str(gp->cls_tree, cname+1);
        s = cname + 1;
        while (*s == SIG_ARRAY) {
            ++s;
            pa->depth++;
        }
        if (*s == SIG_BEG_CLASS) {
            c = s+1;
            while (*s != SIG_END_CLASS) {
                ++s;
            }
            *s = 0;
            pa->base_type = find_tree_str(gp->cls_tree, c);
            *s = SIG_END_CLASS;
        } else {
            pa->base_type = find_tree_str(gp->cls_tree, s-1);
            pa->flags |= CLS_FLAG_PRIM_ARRAY;
        }
    } else if (cname[1] == SIG_BEG_CLASS) {
        s = cname + 2;
        while (*s != SIG_END_CLASS) {
            ++s;
        }
        *s = 0;
        pa->base_type = find_tree_str(gp->cls_tree, cname+2);
        *s = SIG_END_CLASS;
        pa->elem_type = pa->base_type;
    } else {
        pa->flags |= CLS_FLAG_PRIM_ARRAY;
        pa->base_type = find_tree_str(gp->cls_tree, cname);
        pa->elem_type = pa->base_type;
    }

    if((gp->cls_tree->num_base_nodes + gp->curr_load_info->total_classes + 1) >= MAX_CLS_REF)
    {
        FD_ERR ("Limits exceeded for number of classes!\n");
        FD_ERR ("Total number of classes supported [%d]\n", MAX_CLS_REF);
        return 0;
    }

    ++gp->curr_load_info->total_classes;
    return pc;
}

/*
 * Copy data from the raw class file and the LoadedClass into the
 * PreconClass structure.  Also, add additional classes to be loaded
 * to the class name tree.
 */
PreconClass *
preconcentrate_class(FDGlobals *gp, int cls, u8 *cfile, u32 cfile_len,
                        u8 *cls_name, FDerr *errp)
{
    PreconClass *pc;
    u32 buf_size;
    NameID *interfaces;
    i32 i;
    LoadedClass *lc;
    int success = 0;
	u32 clsHash = 0;

    lc = load_class_data(cfile, cfile_len, errp);
    if (!lc) {
        FD_MSG3("load_class_data failed\n");
        return 0;
    }
    gp->curr_load_info->num_bytes_classfiles += cfile_len;

    buf_size = lc->raw_class_size;
    if (buf_size < sizeof(*pc)) {
        buf_size = sizeof(*pc) + 100;
    }
    pc = (PreconClass *)FD_ALLOC(buf_size);
    if (!pc) {
        FD_MSG4("Error preconcentrating class %s\n", lc->name.str);
        *errp = ERR_precon_alloc;
        goto cleanup_lc;
    }
    FD_MEMSET(pc, 0, sizeof(*pc));
    pc->lc = lc;
    pc->buf_size = (i32)buf_size;
    pc->bytes_used = sizeof(*pc);
    lc->max_str_len = ROUNDUP2(lc->max_str_len);
    pc->tmp_str_offset = pc->bytes_used;
    pc = check_size(pc, lc->max_str_len);
    pc->circ_status = 0;

    lc->ref_map = (i16 *)FD_ALLOC(pc->lc->num_cp * sizeof(i16));
    if(!lc->ref_map) {
        *errp = ERR_ref_map_alloc;
        goto cleanup;
    }

    pc->name = (NameID)cls;
    if (string_cmp(lc->name.str, cls_name) != 0) {
        *errp = ERR_mismatch_class_name;
        goto cleanup;
    }

#ifdef LOAD_CHECKS
    if (pc->name == CLSID_OBJECT) {
        if (lc->super_name.str != 0) {
            *errp = ERR_load_super_object;
            goto cleanup;
        }
        if ((lc->access_flags & ATT_INTERFACE) != 0) {
            *errp = ERR_load_interface;
            goto cleanup;
        }
    }
    if (lc->package_index != 0) {
        u8 *cls_name;
        u8 *pkg_name;

        /* This class is in a package, add the package name to the */
        /* fld_meth tree */
        cls_name = get_tree_node(gp->cls_tree, pc->name);
        FD_MSG2("full class name = %s\n", cls_name);
        pkg_name = (u8 *)FD_ALLOC(lc->package_index+1);
        if (!pkg_name) {
            *errp = ERR_pkg_name_alloc;
            goto cleanup;
        }
        copy_mem(pkg_name, cls_name, lc->package_index);
        pkg_name[lc->package_index] = 0;
        if (*pkg_name == SIG_ARRAY) {
            while (*pkg_name == SIG_ARRAY) {
                ++pkg_name;
            }
            ++pkg_name; /* to skip L */
        }
        FD_MSG2("package = %s\n", pkg_name);
        pc->package = add_tree_node(gp->fld_meth_tree, pkg_name);
        FD_FREE(pkg_name);
        if (pc->package == INVALID_ID_U16) {
            *errp = ERR_invalid_pkg;
            goto cleanup;
        }
    } else {
        pc->package = INVALID_ID_U16;
    }
#endif
    if (lc->super_name.str != 0) {
        pc->super_name = add_class_name(gp, lc->super_name.str);
        if (pc->super_name == INVALID_ID_U16) {
            *errp = ERR_invalid_super;
            goto cleanup;
        }
        pc->super_hash = hash_class(lc->super_name.str);
        FD_MSG1("preconcentrate_class added super class %s %d\n",
            lc->super_name.str, pc->super_name);
    } else {
        pc->super_name = INVALID_ID_U16;
    }
    pc->access_flags = lc->access_flags;

    if (lc->num_interfaces > MAX_INTERFACES) {
        *errp = ERR_max_interfaces;
        goto cleanup;
    }
    pc->num_interfaces = (u8)lc->num_interfaces;
    if (pc->num_interfaces > 0) {
        pc->interfaces_offset = pc->bytes_used;
        pc = check_size(pc, pc->num_interfaces * sizeof(NameID));
        if (!pc) {
            *errp = ERR_precon_intf_alloc;
            goto cleanup;
        }
        interfaces = PRECON_INTERFACES(pc);
        for (i = 0; i < pc->num_interfaces; i++) {
            interfaces[i] = add_class_name(gp, lc->interfaces[i].str);
            FD_MSG1("preconcentrate_class added interface class %s %d\n",
                lc->interfaces[i].str, interfaces[i]);
            if (interfaces[i] == INVALID_ID_U16) {
                *errp = ERR_load_class_name;
                goto cleanup;
            }
        }
        gp->curr_load_info->total_interfaces += pc->num_interfaces;
#ifdef LOAD_CHECKS
        pc->flags |= CLS_FLAG_HAS_INTERFACES;
#endif
    } else {
        pc->interfaces_offset = INVALID_OFFSET;
    }

    pc->num_fields = lc->num_fields;
    if ((pc->num_fields < INVALID_ID_U16) && (pc->num_fields != 0)) {
        if (!preconcentrate_fields(gp, &pc, errp)) {
            goto cleanup;
        }
    } else {
        pc->first_field_index = INVALID_ID_U16;
        pc->fields_offset = INVALID_OFFSET;
    }

    pc->num_methods = lc->num_methods;
    if ((pc->num_methods < INVALID_ID_U16) && (pc->num_methods != 0)) {
        if (!preconcentrate_methods(gp, &pc, errp)) {
            goto cleanup;
        }
    } else {
        pc->first_method_index = INVALID_ID_U16;
        pc->methods_offset = INVALID_OFFSET;
        pc->clinit_index = INVALID_INDEX;
    }
    if (!preconcentrate_constants(gp, &pc)) {
        *errp = ERR_precon_constants;
        goto cleanup;
    }

    success = 1;
	clsHash = ClassID2NameHash((u16)((*pc).name + 1));
	if(do_reheat) AddSourceFileNameToReHeat(clsHash, lc->source_file_name);
	if(do_reheat) AddClassAccessFlagsToReHeat(clsHash, lc->access_flags);
    /*
    FD_MSG("Used %ld of %ld in PreconClass\n", pc->bytes_used, pc->buf_size);
    */

cleanup:

    if (lc->interfaces) {
        FD_FREE(lc->interfaces);
    }
    if (lc->fields) {
        FD_FREE(lc->fields);
    }
    if (lc->methods) {
        FD_FREE(lc->methods);
    }
    if (lc->ref_map) {
        FD_FREE(lc->ref_map);
    }

cleanup_lc:
    FD_FREE(lc);

    if((gp->cls_tree->num_base_nodes + gp->curr_load_info->total_classes + 1) >= MAX_CLS_REF)
    {
        FD_ERR ("Limits exceeded for number of classes!\n");
        FD_ERR ("Total number of classes supported [%d]\n", MAX_CLS_REF);
        return 0;
    }

    if (success) {
        pc->lc = 0;
        gp->curr_load_info->total_classes++;
        return pc;
    } else {
        if (pc) FD_FREE (pc);
        return 0;
    }
}

PreconClass *
preconcentrate_missing_class(FDGlobals *gp, u8 *cls_name, int cls, FDerr *errp)
{
    PreconClass *pc;

    pc = (PreconClass *)FD_ALLOC(sizeof(*pc));
    if (!pc) {
        return 0;
    }
    pc->name = cls;
    pc->super_name = FD_errTHROWABLE;
    pc->access_flags = 0;
    pc->flags = CLS_FLAG_MISSING_CLASS;
    pc->num_interfaces = 0;
    pc->num_fields = 0;
    pc->num_methods = 0;
    pc->num_consts = 0;
    pc->num_str_consts = 0;
    pc->instance_size = 0;
    pc->depth = 0;
    pc->num_instance_obj_fields = 0;
    pc->num_static_obj_fields = 0;
    pc->instance_flds_offset = 0;
    pc->static_flds_offset = 0;
    pc->first_field_index = 0;
    pc->first_method_index = 0;
    pc->first_interface_index = 0;
    pc->constant_bytes = 0;
    pc->interfaces_offset = 0;
    pc->fields_offset = 0;
    pc->methods_offset = 0;
    pc->constants_offset = 0;
    pc->tmp_str_offset = 0;
    pc->buf_size = 0;
    pc->bytes_used = 0;
    pc->num_bytes_strings = 0;
    pc->lc = 0;
    pc->clinit_index = 0;
    pc->circ_status = 0;
    pc->intfc_idx = 0;
    pc->package = 0;
    gp->curr_load_info->total_classes++;
    return pc;
}

/* Code to handle incremental loading */

/*
 * Go through all classes currently being loaded.  Determine what fields
 * and methods that are referred to are actually located in classes that
 * are not in the current FD buffer.  These are considered external fields
 * and methods.  Allocate arrays big enough to hold pointers to all
 * external fields and methods, and then fill in those arrays with pointers
 * to the structures in their own FD buffers.  Sort and make those arrays
 * unique.
 */
FDerr
count_external_refs(FDGlobals *gp)
{
    ClassID ci;
    u16 mi;
    u16 ri;
    i16 len;
    PreconClass *pc;
    PreconMethod *pm;
    CPRef *meth_refs;
    u32 num_external_flds = 0;
    u32 num_external_meths = 0;
    ExternalRef *external_meths = 0;
    ExternalRef *external_flds = 0;

    len = (i16)gp->curr_load_info->total_classes +
                                        gp->curr_load_info->first_cls_id;
    for (ci = gp->curr_load_info->first_cls_id; ci < len; ci++) {
        pc = (PreconClass *)gp->classes[ci];
        for (mi = 0, pm = PRECON_METHODS(pc); mi < pc->num_methods;
                                                                ++mi, ++pm) {
            for (ri = 0, meth_refs = PRECON_METH_REFS(pm); ri < pm->ref_count;
                                                        ++ri, ++meth_refs) {
                if (CLASS_IS_EXTERNAL(gp, REF_CLS(meth_refs))) {
                    if (REF_KIND(meth_refs) == REF_FIELD) {
                        ++num_external_flds;
                        CLR_REF_KIND(meth_refs);
                        SET_REF_KIND(meth_refs, REF_EXTERNAL_FIELD);
                    } else if (REF_KIND(meth_refs) == REF_METHOD) {
                        ++num_external_meths;
                        CLR_REF_KIND(meth_refs);
                        SET_REF_KIND(meth_refs, REF_EXTERNAL_METHOD);
                    }
                }
            }
        }
    }
    FD_MSG1("# external meths = %d, # external fields = %d\n",
                                        num_external_meths, num_external_flds);
    if (num_external_flds > 0) {
        external_flds = (ExternalRef *)FD_ALLOC(
                                num_external_flds * sizeof(ExternalRef));
        if (!external_flds) {
            return ERR_ext_fld_alloc;
        }
    }
    if (num_external_meths > 0) {
        external_meths = (ExternalRef *)FD_ALLOC(
                                num_external_meths * sizeof(ExternalRef));
        if (!external_meths) {
            return ERR_ext_meth_alloc;
        }
    }
    num_external_flds = 0;
    num_external_meths = 0;
    for (ci = gp->curr_load_info->first_cls_id; ci < len; ci++) {
        pc = (PreconClass *)gp->classes[ci];
        for (mi = 0, pm = PRECON_METHODS(pc); mi < pc->num_methods;
                                                                ++mi, ++pm) {
            for (ri = 0, meth_refs = PRECON_METH_REFS(pm); ri < pm->ref_count;
                                                        ++ri, ++meth_refs) {
                if (CLASS_IS_EXTERNAL(gp, REF_CLS(meth_refs))) {
                    if (REF_KIND(meth_refs) == REF_EXTERNAL_FIELD) {
                        external_flds[num_external_flds].index =
                            find_external_field(gp, meth_refs, pc,
                            &(external_flds[num_external_flds].fd_buffer_id));
                        if (external_flds[num_external_flds].index !=
                                                            INVALID_ID_U16) {
                            ++num_external_flds;
                        } else {
#if defined(DEBUG) || !defined(TARGET_BUILD)
                            FD_MSG("Warning: Failed to find referred "
                                "external field %s.%s\n",
                                get_tree_node(gp->cls_tree,
                                    (NameID)REF_CLS(meth_refs)),
                                get_tree_node(gp->fld_meth_tree,
                                    (NameID)meth_refs->ref_val.name));
#endif
                        }
                    } else if (REF_KIND(meth_refs) == REF_EXTERNAL_METHOD) {
                        external_meths[num_external_meths].index =
                            find_external_method(gp, meth_refs, pc,
                            &(external_meths[num_external_meths].fd_buffer_id));
                        if (external_meths[num_external_meths].index !=
                                                            INVALID_ID_U16) {
                            ++num_external_meths;
                        } else {
#if defined(DEBUG) || !defined(TARGET_BUILD)
                            FD_MSG("Warning: Failed to find referred "
                                "external method %s.%s%s\n",
                                get_tree_node(gp->cls_tree,
                                    (NameID)REF_CLS(meth_refs)),
                                get_tree_node(gp->fld_meth_tree,
                                    (NameID)meth_refs->ref_val.name),
                                get_tree_node(gp->meth_sig_tree,
                                    meth_refs->ref_sig));
#endif
                        }
                    }
                }
            }
        }
    }
    /* Now that we have an array of pointers to all external fields */
    /* and methods, sort them and then remove all duplicates */
    if (num_external_flds > 0) {
        sort_u32(num_external_flds, (u32 *)external_flds);
        num_external_flds = (u16)(remove_duplicates(num_external_flds,
                                                (u32 *)external_flds));
    }
    if (num_external_meths > 0) {
        sort_u32(num_external_meths, (u32 *)external_meths);
        num_external_meths = (u16)(remove_duplicates(num_external_meths,
                                                (u32 *)external_meths));
    }
    gp->curr_load_info->external_meths = external_meths;
    gp->curr_load_info->external_flds = external_flds;
    gp->curr_load_info->num_external_meths = (u16)num_external_meths;
    gp->curr_load_info->num_external_flds = (u16)num_external_flds;

    return ERR_none;
}

/* Recursive routine used by order_classes */
ClassID
calculate_class_order(FDGlobals *gp, ClassID *order, ClassID cls, u16 delta,
                      ClassID *map, FDClass **clist)
{
    ClassID super = (ClassID)clist[cls+delta]->super_name;
    ClassID cnt;

    if ((super == INVALID_ID_U16) || CLASS_IS_EXTERNAL(gp, super) ||
                                                        map[super-delta]) {
        cnt = 0;
    } else {
        cnt = calculate_class_order(gp, order, (ClassID)(super-delta),
                                    delta, map, clist);
    }
    order[cnt] = (ClassID)(cls + delta);
    map[cls] = 1;
    return cnt + 1;
}

/*
 * Order the fields in each class so the object/array fields come before
 * scalar fields.  Also, compute total size of all static fields,
 * compute total instance size for each class, and compute offsets for
 * all instance and static fields.
 * Also, propogate down the CLS_FLAG_CLINIT flag to subclasses.
 * Return 0 if everything is OK, -1 if not.
 */
int
order_fields(FDGlobals *gp, ClassID *cls_order)
{
    PreconField *new_flist;
    int oi;
    int di;
    int cls;
	i32 len;
    int i;
    PreconClass *pc;
    PreconClass *psuper;
    PreconField *flds;
    int fld_sz;
    u32 total_static;
    u16 instance_size;

    new_flist = 0;
    if ((gp->curr_load_info->max_flds_in_class < INVALID_ID_U16) && (gp->curr_load_info->max_flds_in_class != 0)) {
        new_flist = (PreconField *)
                    FD_ALLOC(gp->curr_load_info->max_flds_in_class
                                    * sizeof(PreconField));
        if (!new_flist) {
            return -1;
        }
    }

    total_static = 0;
    len = gp->curr_load_info->total_classes;
    for (cls = 0; cls < len; cls++) {
        pc = (PreconClass *)gp->classes[cls_order[cls]];

        if (pc->super_name != INVALID_ID_U16) {
            pc->instance_flds_offset =
                                gp->classes[pc->super_name]->instance_size;
            psuper = (PreconClass *)gp->classes[pc->super_name];
            if (!HAS_CLINIT(pc) &&
                    (HAS_CLINIT(psuper) || NEEDS_CLINIT(psuper))) {
                pc->flags |= CLS_FLAG_NEEDS_CLINIT;
            }
            if (HAS_CLINIT(pc)) {
                FD_MSG2("Class %s has a clinit\n", get_tree_node(gp->cls_tree,
                            pc->name));
            }
            if (NEEDS_CLINIT(pc)) {
                FD_MSG2("Class %s has a super clinit\n",
                                get_tree_node(gp->cls_tree, pc->name));
            }
        } else {
            pc->instance_flds_offset = 0;
        }
        pc->instance_size = (u8)pc->instance_flds_offset;
        instance_size = pc->instance_flds_offset;
        pc->static_flds_offset = (u16)total_static;


        if (pc->num_fields == 0) {
            continue;
        }
        flds = PRECON_FIELDS(pc);
        oi = 0;
        di = pc->num_instance_obj_fields + pc->num_static_obj_fields;
        for (i = 0; i < pc->num_fields; i++) {
            if (IS_OBJECT(flds[i].flags)) {
                new_flist[oi++] = flds[i];
            } else {
                new_flist[di++] = flds[i];
            }
        }
        for (i = 0; i < pc->num_fields; i++) {
            flds[i] = new_flist[i];
            fld_sz = IS_TWO_WORDS(flds[i].flags) ? 2 : 1;
            if (IS_STATIC(flds[i].flags)) {
                if (total_static >= MAX_STATIC_SIZE) {
                    /* error */
                    return -1;
                }
                flds[i].offset = (u16)total_static;
                total_static += fld_sz;
            } else {
                flds[i].offset = (u8)instance_size;
                instance_size += (u16)fld_sz;
                if (instance_size >= MAX_INSTANCE_SIZE) {
                    fprintf(stderr, "Error: %s class has exceeded the number of fields per class limitation of 255\n", (char *)get_tree_node(gp->cls_tree, (*cls_order)));     /*CQ#30039 and CQ#99041*/
                    return -1;
                }
			}


			if (do_reheat)
			{
				u16 nClassID = (u16)((*pc).name + 1);
				u16 nFieldID = pc->first_field_index+i;
				char* name = (char*)get_tree_node(gp->fld_meth_tree, flds[i].name);
				char* sig = (char*)get_tree_node(gp->cls_tree, flds[i].sig);
				u32	clsHash = ClassID2NameHash(nClassID);

				AddFieldNameToReHeat(clsHash, nFieldID, name, sig);
				AddFieldAccessFlagsToReHeat(clsHash, nFieldID, flds[i].flags);
            }
        }
        pc->instance_size = (u8)instance_size;
    }
    gp->curr_load_info->total_static_size = (u16)total_static;

    if (new_flist) FD_FREE(new_flist);
    return 0;
}

/*
 * Put classes in superclass->subclass order.  After this is done, use
 * this order to update the field offsets of all classes.
 * Return 0 if everything was 0K, -1 otherwise.
 */
int
order_classes(FDGlobals *gp)
{
    ClassID i;
	i32 len;
    FDClass **clist = gp->classes;
    ClassID *order;
    ClassID *map;
    ClassID oi;
    u16 delta = gp->curr_load_info->first_cls_id;

    if(delta != INVALID_ID_U16)
    {

		len = gp->curr_load_info->total_classes;
		order = (ClassID *)FD_ALLOC(len * sizeof(ClassID));
		map = (ClassID *)FD_ALLOC(len * sizeof(ClassID));
		if (!order || !map) {
			if (order) { FD_FREE(order); }
			if (map) { FD_FREE(map); }
			return -1;
		}
		oi = 0;
		i = 0;
		FD_MEMSET(map, 0, len * sizeof(ClassID));
		for (; i < len; i++) {
			if (clist[i+delta]->name == INVALID_ID_U16) {
				/* Class has been pruned */
				continue;
			}
			if (IS_ARRAY(clist[i+delta])) {
				map[i] = 1;
				order[oi++] = i + delta;
			} else if (map[i] == 0) {
				oi += calculate_class_order(gp, order + oi, i, delta, map, clist);
			}
		}
		FD_FREE(map);
		if (order_fields(gp, order) != 0) {
			FD_FREE(order);
			return -1;
		} else {
			FD_FREE(order);
			return 0;
		}
	}
	else
	{
		return -1;
	}
}

void
calculate_superclasses(u16 num_classes, PreconClass **clsp, ClassID first_cls,
                        ClassID *supers)
{
    ClassID i;

    for (i = first_cls; i < first_cls+num_classes; i++, supers++) {
        *supers = IS_ARRAY(clsp[i]) ? 0 : (clsp[i])->super_name;
    }
}

/*
 * Helper routine for order_clinits which actually does the recursion work.
 */
i16
order_clinit_helper(FDGlobals *gp, ClassID cls, i16 num_classes,
                    ClassID first_cls, ClassID *order, ClassID *supers)
{
    PreconMethod *clinit;
    CPRef *refs;
    u16 num_refs;
    i16 i;
    int ref_map_is_inited;
    ClassID ref_class;
    i16 num_clinit_refs;
    u16 *ref_map = 0;
    u16 *save_ref_map = 0;
    i16 new_num;
    PreconClass **clist = (PreconClass **)gp->classes;


        /* Recursion end check */
    if (clist[first_cls+cls]->clinit_index == INVALID_INDEX) {
        return 0;
    }

    if (IS_ARRAY(clist[first_cls+cls])) {
        return 0;
    }

    clinit = PRECON_METHODS(clist[first_cls+cls]) +
                                clist[first_cls+cls]->clinit_index;
    refs = PRECON_METH_REFS(clinit);
    num_refs = clinit->ref_count;
    ref_map_is_inited = 0;
    num_clinit_refs = 0;

    clist[first_cls+cls]->clinit_index = INVALID_INDEX;

    for (i = 0; i < num_refs; i++, refs++) {
        if (REF_KIND(refs) < REF_STRING) {
            ref_class = (ClassID)REF_CLS(refs);
            if ((ref_class != CLSID_OBJECT) && (ref_class != cls) &&
                                        !(CLASS_IS_EXTERNAL(gp, ref_class))) {
                if (!ref_map_is_inited) {
                    ref_map = (u16 *)FD_ALLOC(num_classes * sizeof(u16));
                    if (!ref_map) {
                        return -1;
                    }
                    save_ref_map = ref_map;
                    FD_MEMSET(ref_map, 0, num_classes * sizeof(u16));
                    ref_map_is_inited = 1;
                }
                if (ref_map[ref_class-first_cls] == 0) {
                    if ((ref_class-first_cls) > num_classes) {
                        FD_MSG4("Error!\n");
                        return -1;
                    }
                    ref_map[ref_class-first_cls] = 1;
                    while ( ((ref_class = supers[ref_class-first_cls])!= 0) &&
							(ref_class != INVALID_ID_U16) &&
                            (!CLASS_IS_EXTERNAL(gp, ref_class)) &&
                            (ref_map[ref_class-first_cls] == 0)) {
                        ref_map[ref_class-first_cls] = 1;
                    }
                }
            }
        }
    }

    if (ref_map_is_inited) {
        for (i = 0; i < num_classes; i++, ref_map++) {
            if (*ref_map) {
                if (clist[first_cls+i]->clinit_index != INVALID_INDEX) {
                    new_num =
                        order_clinit_helper(gp, i, num_classes, first_cls,
                                            order + num_clinit_refs, supers);
                    if (new_num < 0) {
                        return -1;
                    }
                    num_clinit_refs += new_num;
                }
            }
        }
        FD_FREE(save_ref_map);
    }

    order[num_clinit_refs] = cls;
    return num_clinit_refs + 1;
}

/*
 * Currently, MicroChai calls all class static initializers at VM startup.
 * This routine determines the order that they will be called.  We want
 * super class and super interfaces clinits to be called before their
 * subclasses.
 */
int
order_clinits(FDGlobals *gp, FDHeader *fd_buffer)
{
    ClassID *supers;
    ClassID *order;
    u16 num_order;
    i16 i;
    PreconClass *pc;
    i16 new_num;
    ClassID len;
    ClassID first_cls;

    len = (ClassID)gp->curr_load_info->total_classes;
    first_cls = gp->curr_load_info->first_cls_id;
    supers = (ClassID *)FD_ALLOC(len * sizeof(u16));
    order = fd_buffer->clinits.clinitp;
    num_order = 0;

    if (!supers) {
        return -1;
    }
    calculate_superclasses(len, (PreconClass **)gp->classes,
                            first_cls, supers);

        /* The recursive routine ignores object, so check it's clinit here */
    i = 0;
    if (first_cls == 0) {
        if (((PreconClass *)gp->classes[0])->clinit_index != INVALID_INDEX) {
            order[0] = 0;
            ++num_order;
        }
        i = 1;
    }
    for (; i < len; i++) {
        pc = (PreconClass *)(gp->classes[first_cls+i]);
        if (pc->name == INVALID_ID_U16) {
            continue;
        }
        if (pc->clinit_index != INVALID_INDEX) {
            new_num = order_clinit_helper(gp, i, len, first_cls,
                                            order + num_order, supers);
            if (new_num < 0) {
                return -1;
            }
            num_order += (u16)new_num;
        }
    }

    FD_FREE(supers);
    return 0;
}

/*
 * Called by count_external_refs to locate a method in a different
 * FD buffer that is referenced by a FD buffer being created.
 */
NameID
find_external_method(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
                    u16 *ret_buffer_id)
{
    FDClass *src_cls = gp->classes[REF_CLS(ref)];
    FDClass *initial_cls = src_cls;
    FDMethod *methp;
    NameID nm;
    NameID sig;
    u16 i;
    u8 *name, *sig_n;
    u32 name_hash, sig_hash;

    (void)ref_cls;
    nm = ref->ref_val.name;
    sig = ref->ref_sig;

    name = get_tree_node(gp->fld_meth_tree, nm);
    sig_n = get_tree_node(gp->meth_sig_tree, sig);

    name_hash = hash_string(name);
    sig_hash = hash_string(sig_n);
    while (1) {
        *ret_buffer_id = src_cls->fd_buffer_id;
        methp = GET_METHOD(gp->fd_buffers[src_cls->fd_buffer_id],
                                                src_cls->first_method_index);
        for (i = 0; i < src_cls->num_methods; i++, methp++) {
            if ((methp->name_hash == name_hash) && (methp->sig_hash == sig_hash)) {
                if (src_cls != initial_cls) {
                    CLR_REF_CLASS(ref);
                    SET_REF_CLASS(ref, src_cls->name);
                }
                return (i + src_cls->first_method_index);
            }
        }
        if (src_cls->super_name != INVALID_ID_U16) {
            src_cls = gp->classes[src_cls->super_name];
        } else {
            return INVALID_ID_U16;
        }
    }
    return INVALID_ID_U16;
}

/*
 * Called by count_external_refs to locate a field in a different
 * FD buffer that is referenced by a FD buffer being created.
 */
NameID
find_external_field(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
                    u16 *ret_buffer_id)
{
    FDClass *src_cls = gp->classes[REF_CLS(ref)];
    FDClass *initial_cls = src_cls;
    FDField *fldp;
    NameID nm;
    u16 i;

    (void)ref_cls;
    nm = ref->ref_val.name;

    while (1) {
        *ret_buffer_id = src_cls->fd_buffer_id;
        fldp = GET_FIELD(gp->fd_buffers[src_cls->fd_buffer_id],
                                                src_cls->first_field_index);
        for (i = 0; i < src_cls->num_fields; i++) {
            if (fldp->name == nm) {
                if (src_cls != initial_cls) {
                    CLR_REF_CLASS(ref);
                    SET_REF_CLASS(ref, src_cls->name);
                }
                return (i + src_cls->first_field_index);
            }
            fldp = (FDField *)((u8 *)fldp + SIZEOF_FDFIELD);
        }
        if (src_cls->super_name != INVALID_ID_U16) {
            src_cls = gp->classes[src_cls->super_name];
        } else {
            return INVALID_ID_U16;
        }
    }
    return INVALID_ID_U16;
}

#ifdef LOAD_CHECKS
i16
find_referred_class(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls)
{
    PreconClass *src_cls = (PreconClass *)gp->classes[REF_CLS(ref)];
    NameID package;

    if (IS_MISSING(src_cls)) {
        return INVALID_INDEX;
    }

    if (IS_PRIM_ARRAY(src_cls)) {
        return (i16)REF_CLS(ref);
    }
    if (IS_ARRAY(src_cls)) {
        if (CLASS_IS_EXTERNAL(gp, REF_CLS(ref))) {
            src_cls =
                (PreconClass *)gp->classes[((FDArray *)src_cls)->base_type];
        } else {
            src_cls =
                (PreconClass *)gp->classes[((PreconArray *)src_cls)->base_type];
        }
    }
    if (IS_PUBLIC(src_cls->access_flags)) {
        return (i16)REF_CLS(ref);
    }
    if (CLASS_IS_EXTERNAL(gp, REF_CLS(ref))) {
        package = ((FDClass *)src_cls)->package;
    } else {
        package = src_cls->package;
    }
    if (ref_cls->package != package) {
        return INVALID_INDEX;
    }
    return (i16)REF_CLS(ref);
}
#endif

/*
 * Called by reset_cp_references to locate a field referred to by
 * another class.  The field is part of the current FD buffer, and is
 * not concentrated yet.
 */
u16
find_referred_field(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
                        ClassID ref_clsid, PreconMethod *pm, u8 inst)
{
    PreconClass *src_cls = (PreconClass *)gp->classes[REF_CLS(ref)];
    PreconField *pf;
    NameID nm;
    NameID_I16 sig;
    int i;
    int is_prim = 0;

    (void)inst;
    (void)ref_cls;
    (void)ref_clsid;
    nm = ref->ref_val.name;
    sig = ref->ref_sig;
    if (sig < 0) {
        sig = -sig;
        is_prim = 1;
    }
    while (1) {
        pf = PRECON_FIELDS(src_cls);
        for (i = 0; i < src_cls->num_fields; i++, pf++) {
            if ((pf->name == nm) && (pf->sig == sig)) {
                if (is_prim && IS_OBJECT(pf->flags)) {
                    continue;
                }
#ifdef LOAD_CHECKS
                if (check_member_access(gp, (ClassID) REF_CLS(ref),
                                            src_cls->package,
                                            ref_clsid, ref_cls->package,
                                            pf->flags, inst) != ERR_none) {
                    FD_ERR ("Found field %s.%s but failed access check\n",
                        get_tree_node(gp->cls_tree, src_cls->name),
                        get_tree_node(gp->fld_meth_tree, nm));
                    return INVALID_ID_U16;
                }
                if (IS_FINAL(pf->flags)) {
                    if (inst == opc_putfield) {
                        if ((pm->name != METHNAME_INIT) ||
                                (REF_CLS(ref) != ref_clsid)) {
                            return INVALID_ID_U16;
                        }
                    } else if (inst == opc_putstatic) {
                        if ((pm->name != METHNAME_CLINIT) ||
                                (REF_CLS(ref) != ref_clsid)) {
                            return INVALID_ID_U16;
                        }
                    }
                }
#endif
                return (u16)(src_cls->first_field_index + i);
            }
        }
        if (src_cls->super_name != INVALID_ID_U16 &&
            !CLASS_IS_EXTERNAL (gp, src_cls->super_name)) {
            src_cls = (PreconClass *)gp->classes[src_cls->super_name];
        } else {
            FD_ERR ("Didn't find field %s.%s\n",
                get_tree_node(gp->cls_tree, src_cls->name),
                get_tree_node(gp->fld_meth_tree, nm));
            return INVALID_ID_U16;
        }
    }
    return INVALID_ID_U16;
}

/*
 * Called by reset_cp_references to locate a field referred to by
 * another class.  The field is part of the current FD buffer, and is
 * not concentrated yet.
 */
u16
find_referred_method(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
                    ClassID ref_clsid, u8 inst)
{
    PreconClass *src_cls = (PreconClass *)gp->classes[REF_CLS(ref)];
    PreconMethod *pm;
    NameID nm;
    NameID sig;
    u16 i;

    (void)inst;
    (void)ref_cls;
    (void)ref_clsid;
    nm = ref->ref_val.name;
    sig = ref->ref_sig;
    while (1) {
        pm = PRECON_METHODS(src_cls);
        for (i = 0; i < src_cls->num_methods; i++, pm++) {
            if ((pm->name == nm) && (pm->type == sig)) {
#ifdef LOAD_CHECKS
                if (check_member_access(gp, (ClassID) REF_CLS(ref),
                                            src_cls->package,
                                            ref_clsid, ref_cls->package,
                                            pm->flags, inst) != ERR_none) {
                    return INVALID_ID_U16;
                }
#endif
                return (u16)(src_cls->first_method_index + i);
            }
        }
        if (src_cls->super_name != INVALID_ID_U16 &&
            !CLASS_IS_EXTERNAL (gp, src_cls->super_name)) {
            src_cls = (PreconClass *)gp->classes[src_cls->super_name];
        } else {
            return INVALID_ID_U16;
        }
    }
    return INVALID_ID_U16;
}

/*
 * Search through the external_meths array for this FD buffer, looking for
 * a method which matches the one described by the CPRef argument.
 */
u16
find_external_referred_method(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
                                ClassID ref_clsid, u8 inst)
{
    FDClass *clsp;
    FDHeader *fdbuf;
    u16 i;
    u16 len;
    FDMethod *methp;
    NameID nm;
    NameID sig;

    u8 *meth_name, *sig_name;
    u32 name_hash, sig_hash;

    (void)inst;
    (void)ref_cls;
    (void)ref_clsid;
    clsp = gp->classes[REF_CLS(ref)];
    fdbuf = gp->fd_buffers[clsp->fd_buffer_id];
    len = gp->curr_load_info->num_external_meths;
    nm = ref->ref_val.name;
    sig = ref->ref_sig;
    
    meth_name = get_tree_node(gp->fld_meth_tree, nm);
    sig_name = get_tree_node(gp->meth_sig_tree, sig);

    name_hash = hash_string(meth_name);
    sig_hash = hash_string(sig_name);

    for (i = 0; i < len; i++) {
        if (gp->curr_load_info->external_meths[i].fd_buffer_id ==
                                                        clsp->fd_buffer_id) {
            methp = GET_METHOD(fdbuf,
                                gp->curr_load_info->external_meths[i].index);
            if ((methp->owner_cls == REF_CLS(ref)) &&
				(methp->name_hash == name_hash) && (methp->sig_hash == sig_hash)) {
#ifdef LOAD_CHECKS
                if (check_member_access(gp, (ClassID) REF_CLS(ref),
                                            clsp->package,
                                            ref_clsid, ref_cls->package,
                                            methp->flags, inst) != ERR_none) {
                    return INVALID_ID_U16;
                }
#endif
                return i;
            }
        }
    }
    return INVALID_ID_U16;
}

/*
 * Search through the external_flds array for this FD buffer, looking for
 * a field which matches the one described by the CPRef argument.
 */
u16
find_external_referred_field(FDGlobals *gp, CPRef *ref, PreconClass *ref_cls,
                                ClassID ref_clsid, u8 inst)
{
    FDClass *clsp;
    FDHeader *fdbuf;
    u16 i;
    u16 len;
    FDField *fldp;
    NameID nm;
    NameID_I16 sig;
    int is_prim = 0;

    (void)inst;
    (void)ref_cls;
    (void)ref_clsid;
    clsp = gp->classes[REF_CLS(ref)];
    fdbuf = gp->fd_buffers[clsp->fd_buffer_id];
    len = gp->curr_load_info->num_external_flds;
    nm = ref->ref_val.name;
    sig = ref->ref_sig;
    if (sig < 0) {
        sig = -sig;
        is_prim = 1;
    }
    for (i = 0; i < len; i++) {
        if (gp->curr_load_info->external_flds[i].fd_buffer_id ==
                                                        clsp->fd_buffer_id) {
            fldp = GET_FIELD(fdbuf, gp->curr_load_info->external_flds[i].index);
            if ((fldp->owner_cls == REF_CLS(ref)) && (fldp->name == nm) &&
                                                    (fldp->sig == sig)) {
                if (is_prim && IS_OBJECT(fldp->flags)) {
                    continue;
                }
#ifdef LOAD_CHECKS
                if (check_member_access(gp, (ClassID) REF_CLS(ref),
                                            clsp->package,
                                            ref_clsid, ref_cls->package,
                                            fldp->flags, inst) != ERR_none) {
                    return INVALID_ID_U16;
                }
                    /* Should never be able to modify a final field */
                    /* in another class */
                if (IS_FINAL(fldp->flags) && ((inst == opc_putfield) ||
                                                (inst == opc_putstatic))) {
                    return INVALID_ID_U16;
                }
#endif
                return i;
            }
        }
    }
    return INVALID_ID_U16;
}

/*
 * Go through all CPRefs for all methods, changing the constant pool offset
 * in the bytecode to the ID of the field, method, or class being
 * referenced.
 * If we haven't done so during verification, at this point we should
 * check permissions, technically.
 */
int
reset_cp_references(FDGlobals *gp)
{
    i16 i;
    int m;
    int r;
    i16 len;
    PreconClass *pc;
    PreconMethod *pm;
    CPRef *meth_refs;
    u16 new_id = INVALID_ID_U16;
    u8 *code;

    i = (i16)gp->curr_load_info->first_cls_id;
    len = (i16)(i + gp->curr_load_info->total_classes);

    for (; i < len; i++) {
        pc = (PreconClass *)gp->classes[i];
        if (IS_ARRAY(pc)) {
            continue;
        }
        FD_MSG2("Resetting cp refs for class %d/%s\n", i,
                get_tree_node(gp->cls_tree, i));
        for (m = 0, pm = PRECON_METHODS(pc); m < pc->num_methods; m++,
                                                                    ++pm) {
            if (pm->ref_count == 0) {
                continue;
            }
            if (pm->name == INVALID_ID_U16) {
                continue;
            }
            FD_MSG2(" reset meth %s.%s\n", get_tree_node(gp->fld_meth_tree,
                                            pm->name),
                get_tree_node(gp->meth_sig_tree, pm->type));

            code = PRECON_METH_CODE(pm);
            for (r = 0, meth_refs = PRECON_METH_REFS(pm); r < pm->ref_count;
                                                        r++, meth_refs++) {
                FD_MSG2("   ref #%d, kind = %xd, cls = %s, "
                                "val = %s, sig = %s\n",
                                r,
                                REF_KIND(meth_refs),
                                get_tree_node(gp->cls_tree,
                                        (i16)REF_CLS(meth_refs)),
                                get_tree_node(gp->fld_meth_tree,
                                        meth_refs->ref_val.name),
                                get_tree_node(gp->meth_sig_tree,
                                            meth_refs->ref_sig));
                if (REF_KIND(meth_refs) >= REF_STRING) {
                    if (REF_KIND(meth_refs) == REF_STRING) {
                        code[meth_refs->offset-1] += (opc_ldc_String - opc_ldc);
                    }
                    if (IS_REF_LEN_1(meth_refs)) {
                        if (meth_refs->ref_val.cp_index > 255) {
                            FD_MSG("BAD! About to overflow ldc constant %d\n",
                                meth_refs->ref_val.cp_index);
                        }
                        code[meth_refs->offset] =
                                (u8)meth_refs->ref_val.cp_index;
                        FD_MSG2("     1:updating meth %d ref = %d offset = %d "
                                "val = %d\n",
                                        pm->name, r, meth_refs->offset,
                                        meth_refs->ref_val.cp_index);
                        continue;
                    } else {
                        /* TODO: new_id really should be u16 */
                        new_id = (i16)meth_refs->ref_val.cp_index;
                    }
                } else if (REF_KIND(meth_refs) == REF_CLASS) {
#ifdef LOAD_CHECKS
                    new_id = find_referred_class(gp, meth_refs, pc);
#else
                    new_id = REF_CLS(meth_refs);
#endif
                } else if (REF_KIND(meth_refs) == REF_FIELD) {
                    new_id = find_referred_field(
                        gp, meth_refs, pc, i, pm, code[meth_refs->offset-1]);
                } else if (REF_KIND(meth_refs) == REF_METHOD) {
                    new_id = find_referred_method(
                        gp, meth_refs, pc, i, code[meth_refs->offset-1]);
                } else if (REF_KIND(meth_refs) == REF_EXTERNAL_METHOD) {
                    new_id = find_external_referred_method(
                        gp, meth_refs, pc, i, code[meth_refs->offset-1]);
                    new_id += (u16)gp->curr_load_info->total_methods;
                } else if (REF_KIND(meth_refs) == REF_EXTERNAL_FIELD) {
                    new_id = find_external_referred_field(
                        gp, meth_refs, pc, i, code[meth_refs->offset-1]);
                    new_id += (u16)gp->curr_load_info->total_fields;
                }
                FD_MSG2("   updating meth %d ref = %d offset = %d val = %d\n",
                                pm->name, r, meth_refs->offset, new_id);
                if (new_id == INVALID_INDEX) {
#if defined(DEBUG) || !defined(TARGET_BUILD)
                    u32 kind = REF_KIND(meth_refs);
                    FD_MSG("Warning: Failed to find referred ");
                    if ((kind == REF_EXTERNAL_METHOD) ||
                                        (kind == REF_EXTERNAL_FIELD)) {
                        FD_MSG("external ");
                    }
                    if ((kind == REF_FIELD) || (kind == REF_EXTERNAL_FIELD)) {
                        FD_MSG("field %s.%s\n",
                            get_tree_node(gp->cls_tree,
                                (NameID) REF_CLS(meth_refs)),
                            get_tree_node(gp->fld_meth_tree,
                                (NameID) meth_refs->ref_val.name));

                    } else if ((kind == REF_METHOD) ||
                                    (kind == REF_EXTERNAL_METHOD)) {
                        FD_MSG("method %s.%s%s\n",
                            get_tree_node(gp->cls_tree,
                                (NameID) REF_CLS(meth_refs)),
                            get_tree_node(gp->fld_meth_tree,
                                meth_refs->ref_val.name),
                            get_tree_node(gp->meth_sig_tree,
                                meth_refs->ref_sig));

                    } else if (kind == REF_CLASS) {
                        FD_MSG("class %s\n", get_tree_node(gp->cls_tree,
                                    (NameID)REF_CLS(meth_refs)));
                    }
                    FD_MSG("Referred to by %s.%s%s\n",
                            get_tree_node(gp->cls_tree, i),
                            get_tree_node(gp->fld_meth_tree, pm->name),
                            get_tree_node(gp->meth_sig_tree, pm->type));
#endif
                    /* Instead of failing at this point, just save the -1 */
                    /* in the bytecode stream, and check for it at runtime */
                }
                code[meth_refs->offset] = (u8)(new_id >> 8);
                code[meth_refs->offset+1] = (u8)new_id;
            }
        }
    }
    return 0;
}

void
make_native_inits(FDGlobals *gp, FDLoadInfo *info, ClassID cls)
{
    PreconClass *pc;
    PreconMethod *pm;
    int i;

    pc = (PreconClass *)gp->classes[cls];
    pm = PRECON_METHODS(pc);
    for (i = 0; i < pc->num_methods; i++, pm++) {
        if (pm->name == METHNAME_INIT) {
            pm->flags |= ATT_NATIVE;
            pm->code_len = 0;
            pm->code_offset = 0;
            info->total_native_methods++;
            break;
        }
    }
}

int
initialize_fd_header(FDHeader *fd_buf, FDLoadInfo *info, u32 buffer_size)
{
    if ((sizeof(FDHeader) % 4) != 0) {
        FD_MSG4("sizeof FDHeader must be mulitple of 4!\n");
        return -1;
    }
    if ((sizeof(FDClass) % 4) != 0) {
        FD_MSG4("sizeof FDClass must be mulitple of 4!\n");
        return -1;
    }
    if ((sizeof(FDMethod) % 4) != 0) {
        FD_MSG4("sizeof FDMethod must be mulitple of 4!\n");
        return -1;
    }
    if ((sizeof(FDField) % 2) != 0) {
        FD_MSG4("sizeof FDField must be mulitple of 2!\n");
        return -1;
    }
    fd_buf->magic = FD_MAGIC;
    fd_buf->major_version = FD_MAJOR_VERSION;
    fd_buf->minor_version = FD_MINOR_VERSION;
    fd_buf->fd_size = buffer_size;
    fd_buf->fd_header_size = sizeof(*fd_buf);
    fd_buf->byte_order = 0; /* done in save_fd_file */
    fd_buf->flags = 0; /* set later as necessary */
    fd_buf->crc = 0;
    fd_buf->base_crc = 0;
    fd_buf->vm_version = getVMVersion();
    fd_buf->main_class_hash = 0;
    fd_buf->static_field_size = info->total_static_size;
    fd_buf->num_bytes_classfiles = info->num_bytes_classfiles;
    fd_buf->classes.clsp = (FDClass *)(fd_buf + 1);
    fd_buf->interfaces.intfp = (ClassID *)
                                (fd_buf->classes.clsp + ROUNDUP4(info->total_classes));
    fd_buf->clinits.clinitp = (ClassID *)
                        (fd_buf->interfaces.intfp + ROUNDUP4(info->total_interfaces));
    fd_buf->fields.fldp = (FDField *)
                        (fd_buf->clinits.clinitp + ROUNDUP4(info->total_clinits));
                    /* SIZEOF_FIX */
    fd_buf->methods.methp = (FDMethod *)
            ((u8 *)(fd_buf->fields.fldp) +
            ROUNDUP4((info->total_fields + info->num_external_flds) * SIZEOF_FDFIELD));
    fd_buf->methods.meth_offset = ROUNDUP4(fd_buf->methods.meth_offset);
    fd_buf->constants.constp = (u32 *)(((u8 *)fd_buf->methods.methp) +
                        (ROUNDUP4(info->total_methods + info->num_external_meths) *
                                                        sizeof(FDMethod)) +
                        ROUNDUP4(info->total_bytecode));
    fd_buf->constants.const_offset = ROUNDUP4(fd_buf->constants.const_offset);
    fd_buf->native_table.natvhashp =
        (u32 *)(((u8 *)fd_buf->constants.constp) + ROUNDUP4(info->total_constants));

    /* inc fdr support */
    fd_buf->base_classes_table.base_classes_hash_table_p =
        (u32 *)(((u8 *)fd_buf->native_table.natvhashp) + ROUNDUP4(info->total_native_methods)*sizeof(u32));

    /* TODO: Range check all values from info before copying into FDHeader */
    fd_buf->num_classes = (u16)info->total_classes;
    fd_buf->num_fields = (u16)info->total_fields + info->num_external_flds;
    fd_buf->num_methods = (u16)(info->total_methods + info->num_external_meths);
    fd_buf->num_interfaces = (u16)info->total_interfaces;
    fd_buf->num_clinits = (u16)info->total_clinits;
    fd_buf->num_native_methods = (u16)info->total_native_methods;
    fd_buf->num_constants = info->total_num_constants;


    /* Clear out all runtime fields */
    fd_buf->static_buffer = 0;
    fd_buf->static_bitmap = 0;
    fd_buf->ldc_cache = 0;
    fd_buf->num_base_classes = 0;   /* inc fdr support */
    return 0;
}

typedef struct _CLASS_NAME_ {
    u8 *name;
} CLASS_NAME;

#define PRIMITIVE_CLSID_VOID                (0xFFFF)
#define PRIMITIVE_CLSID_BYTE                (0xFFFE)
#define PRIMITIVE_CLSID_CHARACTER           (0xFFFD)
#define PRIMITIVE_CLSID_SHORT               (0xFFFC)
#define PRIMITIVE_CLSID_BOOLEAN             (0xFFFB)
#define PRIMITIVE_CLSID_INTEGER             (0xFFFA)
#define PRIMITIVE_CLSID_LONG                (0xFFF9)

static size_t ConvertShortToString(u16 val, u8 *buffer, int base) {
    size_t ret = 0;
    int len = 0;
    u32 temp   = 0;

    if (base == 10) { /* Only decimal is supported */
        ret = len = 5; /*MAX_DECIMAL_DIGIT_IN_SHORT;*/
        buffer[len--] = '\0';
        while (len >=0) {
            if (val) {
                buffer[len--] = (u8)((val % 10) + '0');
                val /= 10; 
            } else {
                buffer[len--] = '0';
            }
        }
    } else {
        ret = 0;
    }

    return ret;
}

static void CreateParameter2ClassIDMap(CLASS_NAME *class_names, i16 *sz, u8 *sig)
{
    int           char_at = 0;
    int           temp_index = 0;
    i16           no_of_param = -1;    
    int           str_idex = 0;
    u8            *temp_name = NULL;
    u8            continue_loop = 1;
    u8            is_array = 0;
    u16           dim = 0;

    while ( continue_loop && (sig[char_at] != '\0') )
    {
        switch(sig[char_at])
        {
        case '[':
            char_at++;
            is_array = 1;
            dim++;
            break;
        case ')':
            continue_loop = 0;
            break;
        case 'S':
            char_at++; //short
            no_of_param++;
            if (is_array) {
                u32 t_idx = 0;
                temp_name = (u8*)malloc(dim+2);
                for(t_idx = 0; t_idx<dim; t_idx++)temp_name[t_idx] = '[';
                temp_name[t_idx++] = 'B';
                temp_name[t_idx] = '\0';
                dim = is_array = 0;
            } else {
                temp_name = (u8*)malloc(6);
                ConvertShortToString(PRIMITIVE_CLSID_SHORT, temp_name, 10);
            }
            break;
        case 'J':
            char_at++; //long
            no_of_param++;
            if (is_array) {
                u32 t_idx = 0;
                temp_name = (u8*)malloc(dim+2);
                for(t_idx = 0; t_idx<dim; t_idx++)temp_name[t_idx] = '[';
                temp_name[t_idx++] = 'B';
                temp_name[t_idx] = '\0';
                dim = is_array = 0;
            } else {
                temp_name = (u8*)malloc(6);
                ConvertShortToString(PRIMITIVE_CLSID_LONG, temp_name, 10);
            }
            break;
        case 'B':
            char_at++; //byte
            no_of_param++;
            if (is_array) {
                u32 t_idx = 0;
                temp_name = (u8*)malloc(dim+2);
                for(t_idx = 0; t_idx<dim; t_idx++)temp_name[t_idx] = '[';
                temp_name[t_idx++] = 'B';
                temp_name[t_idx] = '\0';
                dim = is_array = 0;
            } else {
                temp_name = (u8*)malloc(6);
                ConvertShortToString(PRIMITIVE_CLSID_BYTE, temp_name, 10);
            }
            break;
        case 'I':
            char_at++; // int
            no_of_param++;
            if (is_array) {
                u32 t_idx = 0;
                temp_name = (u8*)malloc(dim+2);
                for(t_idx = 0; t_idx<dim; t_idx++)temp_name[t_idx] = '[';
                temp_name[t_idx++] = 'I';
                temp_name[t_idx] = '\0';
                dim = is_array = 0;
            } else {
                temp_name = (u8*)malloc(6);
                ConvertShortToString(PRIMITIVE_CLSID_INTEGER, temp_name, 10);
            }
            break;
        case 'L':
            no_of_param++;            

            if (is_array) {
                temp_index = char_at;
                while ( (sig[++char_at] != ';') && (sig[char_at] != '\0') );
                temp_name = (u8*)malloc((char_at-temp_index)+dim+2);
                //[[Ljava/lang/Integer;
                str_idex = 0;
                while(str_idex<dim) {
                    temp_name[str_idex++] = '[';
                }
                while ( temp_index < char_at ){
                    temp_name[str_idex++] = sig[temp_index++];
                }
                temp_name[str_idex++] = ';';
                temp_name[str_idex] = '\0';

                dim = is_array = 0;
            } else {
                temp_index = (char_at+1);
                while ( (sig[++char_at] != ';') && (sig[char_at] != '\0') );

                temp_name = (u8*)malloc((char_at-temp_index)+1);

                str_idex = 0;
                while ( temp_index < char_at ){
                    temp_name[str_idex++] = sig[temp_index++];
                }
                temp_name[str_idex] = '\0'; 
            }
            break;
        case 'Z':
            no_of_param++;
            char_at++; // boolean
            if (is_array) {
                u32 t_idx = 0;
                temp_name = (u8*)malloc(dim+2);
                for(t_idx = 0; t_idx<dim; t_idx++)temp_name[t_idx] = '[';
                temp_name[t_idx++] = 'Z';
                temp_name[t_idx] = '\0';
                dim = is_array = 0;
            } else {
                temp_name = (u8*)malloc(6);
                ConvertShortToString(PRIMITIVE_CLSID_BOOLEAN, temp_name, 10);
            }
            break;
        case 'C':
            no_of_param++;
            char_at++; // char
            if (is_array) {
                u32 t_idx = 0;
                temp_name = (u8*)malloc(dim+2);
                for(t_idx = 0; t_idx<dim; t_idx++)temp_name[t_idx] = '[';
                temp_name[t_idx++] = 'C';
                temp_name[t_idx] = '\0';
                dim = is_array = 0;
            } else {
                temp_name = (u8*)malloc(6);
                ConvertShortToString(PRIMITIVE_CLSID_CHARACTER, temp_name, 10);
            }
            break;
        case 'V':
            char_at++; // void
            break;
        default:
            char_at++;
        }
        if ((NULL != temp_name) && (no_of_param < *sz)) {
            int t = sizeof(u8)*strlen((const char*)temp_name);
        
            class_names[no_of_param].name = (u8*)malloc(t+1);
            if (NULL != class_names[no_of_param].name)
            {
                strcpy((char*)&(class_names[no_of_param].name[0]), (const char*)temp_name);
            }
            free(temp_name);
            temp_name = NULL;
        }
    }
    *sz = (no_of_param+1);
}

u8* ClassIDsToString(FDGlobals *gp, CLASS_NAME *class_names, i16 sz) {
    u8 *str = NULL;
    u8 str3[(32*5)+1];
    i16 lp_idx = 0;
    u16 found_index = INVALID_ID_U16;
    u16 parent_index = INVALID_ID_U16;
    int compare = 0;
    int cur_idx = 0;

    if (sz > 0) {
        for (lp_idx = 0; lp_idx<sz; lp_idx++) {
            /* First try to find the element.  If find fails, add the element */
            found_index = find_tree_node(gp->cls_tree, class_names[lp_idx].name, &parent_index, &compare);
            if (found_index == INVALID_ID_U16) {
                found_index = atoi((const char*)class_names[lp_idx].name);
                found_index = (0 != found_index) ? found_index : INVALID_ID_U16;
            }
            if (found_index != INVALID_ID_U16) {
				cur_idx += ConvertShortToString ((u16)found_index, &(str3[cur_idx]), 10);
            }
        }
        str = (u8*)malloc(strlen((const char*)str3)+1);
        strcpy((char*)str, (const char*)str3);
    } else {
        str = (u8*)malloc(1);
        str[0] = '\0';
    }

    return str;
}

#define CHECK_EQUAL(a,b) (a == gp->fd_buffers[fd_buf_count]->methods.methp[meth_count].b)

FDerr
concentrate_methods(FDGlobals *gp, FDMethod *dest_meths,
                    PreconMethod *src_meths,
                    FDClass *clsp, u8 **dest_bytecodes, ClassID owner,
                    u32 *natv_hash, i32 *natv_hash_idx,
                    FDLoadInfo *info, u8 enable_reflection)
{
    CLASS_NAME class_name[32];
    u16 i;
    CodeHeader *code_head;
    u8 *bytecodes = *dest_bytecodes;
    u32 hash;
    u32 class_hash, name_hash, sig_hash;
	i32 hi;
    u16 num_meths = clsp->num_methods;
    u16 new_meths = 0;
    u8 *cls,*name,*sig;
    u16 fd_buf_count,meth_count;
    
    u32 pseudo_sig_hash = 0;

    for (i = 0; i < num_meths; i++, src_meths++) {
        if (src_meths->name == INVALID_ID_U16) {
            continue;
        }
        ++new_meths;
        dest_meths->meth_prop.name_id.name = src_meths->name;
        dest_meths->meth_prop.name_id.sig = src_meths->type;
        dest_meths->flags = src_meths->flags;
        dest_meths->owner_cls = owner;

        /* inc fdr support */
        cls = get_tree_node(gp->cls_tree, clsp->name);
        name = get_tree_node(gp->fld_meth_tree, src_meths->name);
        sig = get_tree_node(gp->meth_sig_tree, src_meths->type);
        dest_meths->fd_buffer_id = info->fd_buffer_id;

        dest_meths->num_exceptions = src_meths->num_exceptions;
        dest_meths->num_args = src_meths->num_args;
        dest_meths->num_locals = src_meths->num_locals;
        dest_meths->max_stack = src_meths->max_stack;

        /* incremental FDR support - generate hash code and check for uniqueness. */
        class_hash = hash_class(cls);
        name_hash = hash_string(name);
        sig_hash = hash_string(sig);
        
        /* Calculate sig taking only parameter list from signature */
        if (1 == enable_reflection)
        {
            i16 sz = sizeof(class_name)/sizeof(CLASS_NAME);
            u8 *str_cls_ids = NULL;

            CreateParameter2ClassIDMap(&(class_name[0]), &sz, sig);
            
            str_cls_ids = ClassIDsToString (gp, &(class_name[0]), sz);
            
            pseudo_sig_hash = hash_string (str_cls_ids);
            
            if (NULL != str_cls_ids) {
                free(str_cls_ids);
            }
        }
        
        for (fd_buf_count = 0; fd_buf_count < gp->next_buffer_id; fd_buf_count++)
        {
            for (meth_count = 0; meth_count < gp->fd_buffers[fd_buf_count]->num_methods; meth_count++)
            {
				if (CHECK_EQUAL(class_hash,owner_cls_hash) &&
					CHECK_EQUAL(name_hash,name_hash) &&
					CHECK_EQUAL(sig_hash,sig_hash))
                {
                    return ERR_duplicate_meth_hash;
                } else if ((1 == enable_reflection) && 
					(pseudo_sig_hash != 0) && 
					CHECK_EQUAL(pseudo_sig_hash,meth_prop.pseudo_sig) && 
					CHECK_EQUAL(class_hash,owner_cls_hash) &&
					CHECK_EQUAL(name_hash,name_hash))
                {
                    return ERR_duplicate_meth_hash;
                }
            }
        }
        dest_meths->owner_cls_hash = class_hash;
        dest_meths->name_hash = name_hash;
        dest_meths->sig_hash = sig_hash;
		if (1 == enable_reflection)
		{
			dest_meths->meth_prop.pseudo_sig = pseudo_sig_hash;
		}
        if (src_meths->code_len > 0)
        {
            dest_meths->code.code_offset = bytecodes - (u8 *)dest_meths;
            code_head = (CodeHeader *)(bytecodes);
            code_head->code_len = src_meths->code_len;
                /* SIZEOF FIX */
            bytecodes += SIZEOF_CODEHEADER;
            /* Copy exceptions, if any */
            if (src_meths->num_exceptions > 0) {
                FD_MEMCPY(bytecodes, PRECON_METH_EXCEPS(src_meths),
                    src_meths->num_exceptions * sizeof(ExceptionEntry));
                bytecodes +=
                    src_meths->num_exceptions * sizeof(ExceptionEntry);
            }
            /* Copy code.  Add 1 byte padding if necessary */
            FD_MEMCPY(bytecodes, PRECON_METH_CODE(src_meths),
                        src_meths->code_len);
            bytecodes += src_meths->code_len;
            if ((src_meths->code_len % 2) != 0) {
                *bytecodes++ = 0;
            }
        }
        else if (IS_NATIVE(dest_meths->flags)) {
            hash = hash_method(cls,name,sig);
            for (hi = 0; hi < *natv_hash_idx; hi++) {
                if (natv_hash[hi] == hash) {
                    return ERR_duplicate_meth_hash;
                }
            }
            natv_hash[*natv_hash_idx] = hash;
            dest_meths->code.native_index = *natv_hash_idx +
                                                    gp->num_native_meths;
            (*natv_hash_idx)++;
        } else {
            dest_meths->code.code_offset = 0;
        }
        ++dest_meths;
    }
    clsp->num_methods = new_meths;
    *dest_bytecodes = bytecodes;
    return ERR_none;
}

FDerr
concentrate_classes(FDGlobals *gp, FDLoadInfo *info, FDHeader *fdbuf, u8 enable_reflection)
{
    FDClass *fdc;
    PreconClass *pc;
    ClassID i;
	i32 len;
    ClassID ci;
    int fi;
    i16 curr_interface;
    u32 curr_constant;
    u32 curr_strings;
    u16 curr_field;
    u16 curr_method;
    u8 *curr_bytecodep;
    u32 *natv_hash;
    i32 natv_hash_idx;
    FDArray *fda;
    u16 total_methods;
    FDerr err;
    FDField *fldp;
    PreconField *pf;
    u8 *string_constants;
    u8 *cls,*name;
    u32 hash;
    u16 fd_buf_count, field_count;
    static u32 class_count=0;

    i = info->first_cls_id;
    len = i + info->total_classes;
    fdc = fdbuf->classes.clsp;
    ci = i;
    curr_interface = 0;
    curr_constant = 0;
    curr_strings = 0;
    string_constants = (u8 *)fdbuf->constants.constp +
                            (info->total_num_constants * sizeof(u32));
    curr_field = 0;
    curr_method = 0;
    curr_bytecodep = (u8 *)(fdbuf->methods.methp + info->total_methods +
                                                info->num_external_meths);
    natv_hash = fdbuf->native_table.natvhashp;
    natv_hash_idx = 0;
    total_methods = 0;

    if (info->fd_buffer_id != 0)
    {
        /* building an incremental FDR - build up the base classes lookup table in the FD buffer */
        for (i=0; i < info->first_cls_id; i++)
        {
            cls = get_tree_node(gp->cls_tree, i);
            hash = hash_class(cls);
            fdbuf->base_classes_table.base_classes_hash_table_p[i] = hash;
        }
        fdbuf->num_base_classes = i;
    }

    for (; i < len; i++) {
        pc = (PreconClass *)gp->classes[i];
        if (pc->name == INVALID_ID_U16) {
            FD_FREE(pc);
            continue;
        }
            /* Structure copy all common fields */
        *((CommonClass *)fdc) = *((CommonClass *)pc);
        fdc->fd_buffer_id = info->fd_buffer_id;
        fdc->package = pc->package;
        fdc->super_hash = pc->super_hash;
        if (fdc->num_interfaces > 0) {
            NameID *intfs = PRECON_INTERFACES(pc);
#ifdef LOAD_CHECKS
            ClassID ii;
            for (ii = 0; ii < fdc->num_interfaces; ii++) {
                if (!IS_INTERFACE(gp->classes[intfs[ii]])) {
                    return ERR_link_interface;
                }
            }
#endif
            FD_MEMCPY(  fdbuf->interfaces.intfp + curr_interface,
                        intfs, pc->num_interfaces * sizeof(ClassID));
            fdc->first_interface_index = curr_interface;
            curr_interface += fdc->num_interfaces;
        } else {
            fdc->first_interface_index = INVALID_INDEX;
        }

        if ((fdc->num_fields < INVALID_ID_U16) && (fdc->num_fields != 0)) {
            fldp = (FDField *)((u8 *)fdbuf->fields.fldp +
                                        (curr_field * SIZEOF_FDFIELD));
            pf = PRECON_FIELDS(pc);
            for (fi = 0; fi < fdc->num_fields; fi++) {
                FD_MEMCPY(fldp, (pf + fi), SIZEOF_FDFIELD);
                fldp->owner_cls = ci;
                /* incremental FDR support - generate hash code and check for uniqueness */
                cls = get_tree_node(gp->cls_tree, fdc->name);
                name = get_tree_node(gp->fld_meth_tree, fldp->name);
                hash = hash_field(cls,name);
                fldp->hash = hash;
                fldp->owner_cls_hash = hash_class(cls);
		  /*setting padding to 0*/
		  fldp->padding = 0;
                for (fd_buf_count = 0; fd_buf_count < gp->next_buffer_id; fd_buf_count++)
                {
                    for (field_count = 0; field_count < gp->fd_buffers[fd_buf_count]->num_fields; field_count++)
                    {
                        if (hash == gp->fd_buffers[fd_buf_count]->fields.fldp[field_count].hash)
                        {
                            return ERR_duplicate_field_hash;
                        }
                    }
                }
                ++curr_field;
                fldp = (FDField *)((u8 *)fldp + SIZEOF_FDFIELD);
            }
        }

        if ((fdc->num_methods < INVALID_ID_U16) && (fdc->num_methods != 0)) {
            err = concentrate_methods(gp, fdbuf->methods.methp + curr_method,
                                PRECON_METHODS(pc),
                                fdc,
                                &curr_bytecodep,
                                ci, natv_hash, &natv_hash_idx,
                                info, enable_reflection);
            if (err != ERR_none) {
                return err;
            }
            curr_method += (u16)fdc->num_methods;
            fdc->first_method_index = total_methods;
            total_methods += (u16)fdc->num_methods;
            /*fdc->first_method_index += info->num_external_meths;*/
        }

        if (pc->constant_bytes > 0) {
            fdc->constants_offset = curr_constant;
            if (pc->num_bytes_strings > 0) {
                int m;
                int o;
                FD_MEMCPY(fdbuf->constants.constp + curr_constant,
                        PRECON_CONSTANTS(pc),
                        (pc->num_consts * sizeof(u32)));
                FD_MEMCPY(string_constants + curr_strings,
                        PRECON_CONSTANTS(pc) + pc->num_consts,
                        pc->num_bytes_strings);
                o = (info->total_num_constants -
                            (curr_constant + pc->num_consts)) * sizeof(u32);
                for (m = 0; m < pc->num_consts; m++) {
                    if (pc->constant_strings[m]) {
                        fdbuf->constants.constp[curr_constant+m] +=
                            o + curr_strings;
                    }
                }
                curr_strings += pc->num_bytes_strings;
                curr_constant += pc->num_consts;
            } else {
                FD_MEMCPY(fdbuf->constants.constp + curr_constant,
                        PRECON_CONSTANTS(pc),
                        pc->constant_bytes);
                curr_constant += pc->constant_bytes / 4;
            }
            FD_FREE(pc->constant_strings);
        } else {
            fdc->constants_offset = INVALID_OFFSET;
        }
        if (IS_ARRAY(fdc)) {
            fda = (FDArray *)fdc;
            fda->depth = ((PreconArray *)pc)->depth;
            fda->elem_type = ((PreconArray *)pc)->elem_type;
            fda->base_type = ((PreconArray *)pc)->base_type;
            fda->hash_id = hash_array(get_tree_node(gp->cls_tree, fda->name));
        } else {
            fdc->hash_id = hash_class(get_tree_node(gp->cls_tree, fdc->name));
        }

        FD_FREE(pc);
        gp->classes[ci] = fdc;
        ++ci;
        ++fdc;
    }
    return ERR_none;
}

/* Copies of the FDMethod and FDField structures from other FD buffers
 * for external fields and methods are copied to the end of the lists of
 * fields and methods in the current buffer.
 */
void concentrate_external_refs(FDGlobals *gp, FDLoadInfo *info, FDHeader *fdbuf)
{
    u16 i;
    u16 len;
    u16 start;
    FDField *fldp;
    FDField *dest_fldp;
    FDMethod *methp;
    FDMethod *dest_methp;

    len = info->num_external_flds;
    start = (u16)info->total_fields;
    for (i = 0; i < len; i++) {
        fldp = GET_FIELD(gp->fd_buffers[info->external_flds[i].fd_buffer_id],
                            info->external_flds[i].index);
        dest_fldp = GET_FIELD(fdbuf, i+start);
        /* SIZEOF FIX */
        FD_MEMCPY(dest_fldp, fldp, SIZEOF_FDFIELD);
        dest_fldp->flags |= ATT_IS_EXTERNAL;
    }

    len = info->num_external_meths;
    start = (u16)info->total_methods;
    for (i = 0; i < len; i++) {
        methp = GET_METHOD(gp->fd_buffers[info->external_meths[i].fd_buffer_id],
                           info->external_meths[i].index);
        dest_methp = GET_METHOD(fdbuf, i+start);
        *dest_methp = *methp;
        dest_methp->flags |= ATT_IS_EXTERNAL;
    }
}

/*
 * - order classes by superclass -> subclass
 * - find any external fields or methods, if this is not the first FD buffer
 * - make some inititalizers native
 * - replace constant pools refs with Class, Method, and Field IDs
 * - allocate space for final FD buffer
 * - copy data into final FD buffer
 *
 */
int
concentrate_fd_buffer(FDGlobals *gp, char *main_class, u8 enable_reflection)
{
    FDHeader *fd_buffer;
    u32 buffer_size;
    FDLoadInfo *info;
    FDerr err;

    info = gp->curr_load_info;
    info->load_state = LOAD_IN_CONCEN;
    if (order_classes(gp) != 0) {
        return -1;
    }
    if (reset_cp_references(gp) != 0) {
        return -1;
    }
    if (gp->curr_load_info->fd_buffer_id == 0) {
        make_native_inits(gp, info, CLSID_OBJECT);
            /* TODO: re-enable native string constructors */
        /*make_native_inits(gp, info, CLSID_STRING);*/
    }

    /* Allocate the final FD buffer */
    buffer_size =   sizeof(FDHeader) +
                    (ROUNDUP4(info->total_classes) * sizeof(FDClass)) +
                    (ROUNDUP4(info->total_interfaces) * sizeof(ClassID)) +
                    (ROUNDUP4(info->total_clinits) * sizeof(ClassID)) +
                    (ROUNDUP4(info->total_fields + info->num_external_flds) * SIZEOF_FDFIELD) +
                    (ROUNDUP4(info->total_methods + info->num_external_meths) * sizeof(FDMethod)) +
                    (ROUNDUP4(info->total_bytecode)) +
                    (ROUNDUP4(info->total_constants)) +
                    (ROUNDUP4(info->total_native_methods) * sizeof(u32));
    if (gp->fd_buffers != NULL)
    {
        /* building an incremental FDR - add on the size of the base class lookup table */
        buffer_size += gp->fd_buffers[0]->num_classes * sizeof(u32);
    }
    else
    {
        /* building the base FDR, so don't build the base class lookup table! */
    }
    buffer_size += 4;
    fd_buffer = (FDHeader *)FD_ALLOC(buffer_size);
    if (!fd_buffer) {
        return -1;
    }
    info->curr_fdbuf = fd_buffer;
    info->curr_fdbuf_size = buffer_size;

    FD_MEMSET(fd_buffer, 0xEF, buffer_size);
    if (initialize_fd_header(fd_buffer, info, buffer_size) != 0) {
        FD_MSG("error initializing FD Buffer\n");
        return -1;
    }

    if (order_clinits(gp, fd_buffer) != 0) {
        FD_MSG("error ordering <clinit> methods into FD Buffer\n");
        return -1;
    }

    FD_MSG1("Allocated %ld bytes for FD buffer\n", buffer_size);
    if ((err = concentrate_classes(gp, info, fd_buffer, enable_reflection)) != 0) {
        FD_MSG("failed to concentrate classes %d\n", err);
        return -1;
    }
    
    if (( (info->num_external_flds + info->num_external_meths) < INVALID_ID_U16) && ( (info->num_external_flds + info->num_external_meths) != 0)){
        concentrate_external_refs(gp, info, fd_buffer);
    }

    if (main_class != 0) {
        fd_buffer->main_class =
                        (ClassID)find_tree_str(gp->cls_tree, (u8 *)main_class);
        fd_buffer->main_class_hash = hash_class((u8*)main_class);
    } else {
        fd_buffer->main_class = INVALID_ID_U16;
    }

    if (add_fdbuf_to_list(gp, fd_buffer) != ERR_none) {
        return -1;
    }

#ifdef LOAD_CHECKS
    if (check_final_methods(gp, fd_buffer) != ERR_none) {
        return -1;
    }
#endif

    gp->num_native_meths += fd_buffer->num_native_methods;
    info->load_state = LOAD_CONCEN_DONE;
    return 0;
}

/*
 * loader_start is called just before a new FD buffer is to be created
 * due to class file loading.  When class loading has finished, loader_end
 * should be called.
 */
FDerr
loader_start(FDGlobals *gp)
{
    if (init_trees(gp, BUF_SIZE, CLS_SIZE, FLD_METH_SIZE, METH_SIG_SIZE)) {
        return ERR_init_trees;
    }

    if ((gp->cls_tree->num_base_nodes + gp->cls_tree->used_nodes) !=
                    gp->num_classes) {
        return ERR_disallow_loading;
    }

    gp->curr_load_info = (FDLoadInfo *)FD_ALLOC(sizeof(FDLoadInfo));
    if (!gp->curr_load_info) {
        return ERR_load_info_alloc;
    }
    gp->curr_load_info->total_classes = 0;
    gp->curr_load_info->total_interfaces = 0;
    gp->curr_load_info->total_clinits = 0;
    gp->curr_load_info->total_fields = 0;
    gp->curr_load_info->total_methods = 0;
    gp->curr_load_info->total_bytecode = 0;
    gp->curr_load_info->total_constants = 0;
    gp->curr_load_info->total_num_constants = 0;
    gp->curr_load_info->max_meths_in_class = 0;
    gp->curr_load_info->max_flds_in_class = 0;
    gp->curr_load_info->total_static_size = 0;
    gp->curr_load_info->fd_buffer_id = gp->next_buffer_id;
    gp->curr_load_info->num_bytes_classfiles = 0;
    gp->curr_load_info->first_cls_id = (ClassID)gp->num_classes;
    gp->curr_load_info->total_native_methods = 0;
    gp->curr_load_info->curr_fdbuf = 0;
    gp->curr_load_info->curr_fdbuf_size = 0;
    gp->curr_load_info->total_native_methods = 0;
    gp->curr_load_info->external_meths = 0;
    gp->curr_load_info->external_flds = 0;
    gp->curr_load_info->num_external_flds = 0;
    gp->curr_load_info->num_external_meths = 0;
    gp->curr_load_info->load_state = LOAD_BEGIN;
    gp->curr_load_info->save_top = gp->cls_tree->top_node;
    gp->curr_load_info->save_used = gp->cls_tree->buf->used;
    gp->curr_load_info->save_num_used = gp->cls_tree->used_nodes;
    gp->curr_load_info->skip_finals = 0;

    if (!gp->classes) {
        gp->classes = (FDClass **)FD_ALLOC(CLS_SIZE * sizeof(FDClass *));
        if (!gp->classes) {
            return ERR_classes_alloc;
        }
        gp->max_classes = CLS_SIZE;
    }

    return ERR_none;
}

/*
 * Called instead of loader_end if we fail to create a valid FD buffer
 * during loading.  Restores the state of the class tree and global
 * classes array, and does everything loader_end does (if necessary).
 */
void
loader_fail(FDGlobals *gp)
{
    i16 i;
    i16 rn;
    i16 n;
    FDClass *clsp;

    if (gp->curr_load_info) {
        gp->cls_tree->top_node = gp->curr_load_info->save_top;
        gp->cls_tree->buf->used = gp->curr_load_info->save_used;
            /* Go through the name tree backwards, removing class */
            /* names, plus any references to those names */
        while (gp->cls_tree->used_nodes != gp->curr_load_info->save_num_used) {
            --(gp->cls_tree->used_nodes);
            rn = gp->cls_tree->used_nodes;
            i = rn - 1;
            while (i >= 0) {
                if (gp->cls_tree->nodes[i].left == rn) {
                    gp->cls_tree->nodes[i].left = INVALID_ID_U16;
                    break;
                } else if (gp->cls_tree->nodes[i].right == rn) {
                    gp->cls_tree->nodes[i].right = INVALID_ID_U16;
                    break;
                }
                --i;
            }
        }

        gp->cls_tree->used_nodes = gp->curr_load_info->save_num_used;

        if (gp->curr_load_info->external_meths != 0) {
            FD_FREE(gp->curr_load_info->external_meths);
        }
        if (gp->curr_load_info->external_flds != 0) {
            FD_FREE(gp->curr_load_info->external_flds);
        }

        for (n = gp->curr_load_info->first_cls_id;
            n < gp->curr_load_info->first_cls_id +
							(i32)gp->curr_load_info->total_classes; n++) {
            clsp = gp->classes[n];
            if (gp->curr_load_info->load_state == LOAD_IN_PRECON) {
                if (clsp != 0) {
                    FD_FREE(clsp);
                }
            } else if (gp->curr_load_info->load_state == LOAD_IN_CONCEN) {
                if (clsp != 0) {
                    if (gp->curr_load_info->curr_fdbuf != 0) {
                        if (((u8 *)clsp <
                                    (u8 *)gp->curr_load_info->curr_fdbuf) &&
                            ((u8 *)clsp >=
                                ((u8 *)gp->curr_load_info->curr_fdbuf +
                                    gp->curr_load_info->curr_fdbuf_size))) {
                            FD_FREE(clsp);
                        }
                    } else {
                        FD_FREE(clsp);
                    }
                }
            }
        }
		for (n = 0; n < (i32)gp->curr_load_info->total_classes; n++) {
            gp->classes[gp->num_classes-1] = 0;
            --gp->num_classes;
        }
        if (gp->curr_load_info->curr_fdbuf != 0) {
            FD_FREE(gp->curr_load_info->curr_fdbuf);
            gp->curr_load_info->curr_fdbuf = 0;
        }

        FD_FREE(gp->curr_load_info);
        gp->curr_load_info = 0;
    }
}

FDerr
loader_end(FDGlobals *gp)
{
    if (gp->curr_load_info) {
        if (gp->curr_load_info->external_meths != 0) {
            FD_FREE(gp->curr_load_info->external_meths);
        }
        if (gp->curr_load_info->external_flds != 0) {
            FD_FREE(gp->curr_load_info->external_flds);
        }
        if (gp->curr_load_info) {
            FD_FREE(gp->curr_load_info);
            gp->curr_load_info = 0;
        }
    }
    return ERR_none;
}

#endif

/* loader_init is always called to initialize the FDGlobals structure.
 * actual class loading may or may not take place.  This routine allocates
 * no memory.
 */
void
loader_init(FDGlobals *gp)
{
    gp->classes = 0;
    gp->num_classes = 0;
    gp->next_buffer_id = 0;
    gp->num_native_meths = 0;
    gp->fd_buffers = 0;

#ifdef CLASS_LOADING
    gp->buf.data = 0;
    gp->buf.base_data = 0;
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
    gp->cls_tree->nodes = 0;
    gp->fld_meth_tree->nodes = 0;
    gp->meth_sig_tree->nodes = 0;
    gp->curr_load_info = 0;
#endif
}

/* Need to handle that FD Buffer 0 may be in ROM, and shouldn't be freed */
void
loader_cleanup(FDGlobals *gp)
{
    u16 i;
    FDHeader *fdbuf;

#ifdef CLASS_LOADING
    if (gp->buf.data) {
        FD_FREE(gp->buf.data);
    }
    if (gp->cls_tree && gp->cls_tree->nodes) {
        FD_FREE(gp->cls_tree->nodes);
    }
    if (gp->fld_meth_tree && gp->fld_meth_tree->nodes) {
        FD_FREE(gp->fld_meth_tree->nodes);
    }
    if (gp->meth_sig_tree && gp->meth_sig_tree->nodes) {
        FD_FREE(gp->meth_sig_tree->nodes);
    }
#endif
    for (i = 0; i < gp->next_buffer_id; i++) {
        fdbuf = gp->fd_buffers[i];
        if (fdbuf->static_buffer != 0) {
            FD_FREE(fdbuf->static_buffer);
        }
        if (fdbuf->static_bitmap != 0) {
            FD_FREE(fdbuf->static_bitmap);
        }
        if (fdbuf->ldc_cache != 0) {
            FD_FREE(fdbuf->ldc_cache);
        }
        if ((fdbuf->flags & HEADER_HEAP_ALLOC) == 0) {
            FD_FREE(fdbuf);
        }
    }
    if (gp->fd_buffers) {
        FD_FREE(gp->fd_buffers);
    }
    if (gp->classes) {
#ifdef CLASS_LOADING
        if (gp->curr_load_info &&
                    (gp->curr_load_info->load_state == LOAD_IN_PRECON)) {
            for (i = (u16)gp->curr_load_info->first_cls_id;
                    i < gp->curr_load_info->first_cls_id +
                        gp->curr_load_info->total_classes; i++) {
                if (gp->classes[i]) {
                    FD_FREE(gp->classes[i]);
                }
            }
        }
#endif
        FD_FREE(gp->classes);
    }
#ifdef CLASS_LOADING
    if (gp->curr_load_info) {
        if (gp->curr_load_info->external_meths != 0) {
            FD_FREE(gp->curr_load_info->external_meths);
        }
        if (gp->curr_load_info->external_flds != 0) {
            FD_FREE(gp->curr_load_info->external_flds);
        }
        FD_FREE(gp->curr_load_info);
    }
#endif
}

void
convert_fdbuf_to_pointers(FDHeader *old_fd, FDHeader *new_fd)
{
    if (old_fd != new_fd) {
        *new_fd = *old_fd;
    }
    OFFSET_TO_PTR(classes.cls_offset, classes.clsp, (FDClass *));
    OFFSET_TO_PTR(interfaces.intf_offset, interfaces.intfp, (ClassID *));
    OFFSET_TO_PTR(clinits.clinit_offset, clinits.clinitp, (ClassID *));
    OFFSET_TO_PTR(fields.fld_offset, fields.fldp, (FDField *));
    OFFSET_TO_PTR(methods.meth_offset, methods.methp, (FDMethod *));
    OFFSET_TO_PTR(constants.const_offset, constants.constp, (u32 *));
    OFFSET_TO_PTR(native_table.natv_offset, native_table.natvhashp, (u32 *));
    /* inc fdr support */
    OFFSET_TO_PTR(base_classes_table.base_classes_hash_table_offset, base_classes_table.base_classes_hash_table_p, (u32 *));
    if (new_fd->names.names_offset != 0) {
        OFFSET_TO_PTR(names.names_offset, names.namesp, (i16 *));
    } else {
        new_fd->names.namesp = 0;
    }
    new_fd->static_buffer = 0;
    new_fd->static_bitmap = 0;
    new_fd->ldc_cache = 0;
}

#if !defined(TARGET_BUILD) || defined(MIDP)
/*
 * This routine is only used when creating FD files on disk, which is
 * only done by the fdcon tool, never by the VM.
 */
void
convert_fdbuf_to_offsets(FDHeader *old_fd, FDHeader *new_fd)
{
    if (old_fd != new_fd) {
        *new_fd = *old_fd;
    }
    PTR_TO_OFFSET(classes.cls_offset, classes.clsp);
    PTR_TO_OFFSET(interfaces.intf_offset, interfaces.intfp);
    PTR_TO_OFFSET(clinits.clinit_offset, clinits.clinitp);
    PTR_TO_OFFSET(fields.fld_offset, fields.fldp);
    PTR_TO_OFFSET(methods.meth_offset, methods.methp);
    PTR_TO_OFFSET(constants.const_offset, constants.constp);
    PTR_TO_OFFSET(native_table.natv_offset, native_table.natvhashp);
    /* inc fdr support */
    PTR_TO_OFFSET(base_classes_table.base_classes_hash_table_offset, base_classes_table.base_classes_hash_table_p);
    /* names_offset hasn't been assigned yet, so ignore it here */
}
#endif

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
    i16 i;
    FDClass *clsp;

    if (!base_fd) {
        return ERR_no_base_fd;
    }

#ifdef CLASS_LOADING
    if (base_fd->names.namesp != 0) {
        i16 *name_vals;
        TreeNode *name_data;

        name_vals = base_fd->names.namesp;

        gp->cls_tree->num_base_nodes = *name_vals++;
        gp->cls_tree->top_base_node = *name_vals++;
        gp->fld_meth_tree->num_base_nodes = *name_vals++;
        gp->fld_meth_tree->top_base_node = *name_vals++;
        gp->meth_sig_tree->num_base_nodes = *name_vals++;
        gp->meth_sig_tree->top_base_node = *name_vals++;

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
#endif

    gp->classes = (FDClass **)
        FD_ALLOC((base_fd->num_classes + extra_classes) * sizeof(FDClass *));
    if (!gp->classes) {
        return ERR_classes_alloc;
    }
    gp->num_classes = base_fd->num_classes;
    gp->max_classes = base_fd->num_classes + extra_classes;
    clsp = base_fd->classes.clsp;
    for (i = 0; i < base_fd->num_classes; i++, clsp++) {
        gp->classes[i] = clsp;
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

    list = (FDHeader **)FD_ALLOC(sizeof(FDHeader *) * (gp->next_buffer_id+1));
    if (!list) {
        return ERR_fd_buffers_alloc;
    }
    if (gp->next_buffer_id > 0) {
        FD_MEMCPY(list, gp->fd_buffers,
                    (gp->next_buffer_id)*sizeof(FDHeader *));
    }
    list[gp->next_buffer_id] = fdbuf;
    if (gp->fd_buffers) {
        FD_FREE(gp->fd_buffers);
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
    FDClass **clstab;
    u16 i;
    u16 len;

    len = fdbuf->num_classes + gp->num_classes;
    if ((gp->num_classes + fdbuf->num_classes) > gp->max_classes) {
        /* expand */
        clstab = (FDClass **)FD_ALLOC(sizeof(FDClass *) * len);
        if (!clstab) {
            return ERR_class_list_alloc;
        }
        gp->max_classes = len;
        if (gp->num_classes > 0) {
            FD_MEMCPY(clstab, gp->classes, gp->num_classes * sizeof(FDClass *));
        }
        if (gp->classes) {
            FD_FREE(gp->classes);
        }
        gp->classes = clstab;
    }
    clsp = fdbuf->classes.clsp;
    for (i = gp->num_classes; i < len; i++, clsp++) {
        gp->classes[i] = clsp;
    }
    gp->num_classes += fdbuf->num_classes;

    return ERR_none;
}


#if !defined(TARGET_BUILD) || (defined(DEBUG) && defined(CLASS_LOADING)) || defined(MIDP)

FDerr
load_incremental_names(FDGlobals *gp, FDHeader *fdbuf)
{
    u16 *name_vals;

    if (fdbuf->names.namesp != 0) {
        name_vals = (u16 *)fdbuf->names.namesp;

        gp->cls_tree->used_nodes = *name_vals++;
        gp->cls_tree->top_node = *name_vals++;
        gp->cls_tree->max_nodes = gp->cls_tree->used_nodes;
        gp->fld_meth_tree->used_nodes = *name_vals++;
        gp->fld_meth_tree->top_node = *name_vals++;
        gp->fld_meth_tree->max_nodes =
                                gp->fld_meth_tree->used_nodes;
        gp->meth_sig_tree->used_nodes = *name_vals++;
        gp->meth_sig_tree->top_node = *name_vals++;
        gp->meth_sig_tree->max_nodes =
                                gp->meth_sig_tree->used_nodes;
        gp->cls_tree->nodes = (TreeNode *)FD_ALLOC(
                sizeof(TreeNode) * gp->cls_tree->max_nodes);
        if (!gp->cls_tree->nodes) {
            return ERR_incr_names_alloc;
        }
        gp->fld_meth_tree->nodes = (TreeNode *)FD_ALLOC(
                sizeof(TreeNode) * gp->fld_meth_tree->max_nodes);
        if (!gp->fld_meth_tree->nodes) {
            return ERR_incr_names_alloc;
        }
        gp->meth_sig_tree->nodes = (TreeNode *)FD_ALLOC(
                sizeof(TreeNode) * gp->meth_sig_tree->max_nodes);
        if (!gp->meth_sig_tree->nodes) {
            return ERR_incr_names_alloc;
        }
        FD_MEMCPY(gp->cls_tree->nodes, name_vals,
                    gp->cls_tree->max_nodes * sizeof(TreeNode));
        name_vals = (u16 *)(
                (TreeNode *)name_vals + gp->cls_tree->max_nodes);
        FD_MEMCPY(gp->fld_meth_tree->nodes, name_vals,
                    gp->fld_meth_tree->max_nodes * sizeof(TreeNode));
        name_vals = (u16 *)((TreeNode *)name_vals +
                                gp->fld_meth_tree->max_nodes);
        FD_MEMCPY(gp->meth_sig_tree->nodes, name_vals,
                    gp->meth_sig_tree->max_nodes * sizeof(TreeNode));
        name_vals = (u16 *)((TreeNode *)name_vals +
                            gp->meth_sig_tree->max_nodes);
        gp->buf.size = ((
                ((u8 *)fdbuf->classes.clsp + fdbuf->fd_size) -
                                    (u8 *)name_vals))-(u16)sizeof(FDHeader);
        gp->buf.data = (u8 *)FD_ALLOC(gp->buf.size);
        if (!gp->buf.data) {
            gp->buf.size = 0;
            return ERR_incr_names_alloc;
        }
        FD_MEMCPY(gp->buf.data, name_vals, gp->buf.size);
        gp->buf.used = gp->buf.size;
    }
    return ERR_none;
}
#endif


