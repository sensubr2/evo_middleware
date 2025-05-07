/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: IP router functions 
 * Filename: trroute.c
 * Author: Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:40  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/*
 * Include
 */

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* Intramodule includes */
#include "trsocket.h" 
#ifdef TM_RT_OUTPUT
#include <stdio.h>
#endif /* TM_RT_OUTPUT */
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * From trsocket.h for backward compatibility.
 * Unsigned long and signed long literal specifiers.  These can be redefined
 * in trsystem.h
 */
#ifndef TM_UL
#define TM_UL(x) x##UL
#endif /* TM_UL */

#ifndef TM_L
#define TM_L(x) x##L
#endif /* TM_L */

/*
 * Local Macros constant definitions
 */

/* Supress unreferenced macro error for PC-LINT */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_RTN_LOW_BIT)
LINT_UNREF_MACRO(TM_RT_BITS_PER_BYTE)
LINT_UNREF_MACRO(tm_rtn_bit_not_set)
LINT_UNREF_MACRO(tm_rtn_is_not_zero)
LINT_UNREF_MACRO(tm_rt_rte_to_leaf)
LINT_UNREF_MACRO(tm_rt_len_mask_check)
#endif/* TM_LINT */

/* Should only be defined if we want to enforce that all masks be
 * contiguous
 */
#define TM_ALL_MASKS_CONTIGUOUS
/*
 * If TM_OPTIMIZE_SPEED is defined a 33*4 bytes array is used when
 * TM_ALL_MASKS_CONTIGUOUS is also configured
 */

#ifdef TM_ALL_MASKS_CONTIGUOUS
/*
 * TRY_BIT_OFFSET should only be set if
 * 1) all masks are known to be contiguous
 * 2) There are a lot of entries in the routing table
 */
/*#define TM_TRY_BIT_OFFSET */
#endif /* TM_ALL_MASKS_CONTIGUOUS */

#ifdef TM_LITTLE_ENDIAN
#define TM_RTN_SHIFT_CHAR
#endif

#ifdef TM_ALL_MASK_CONTIGUOUS
#ifdef TM_RTN_SHIFT_CHAR
#ifndef TM_OPTIMIZE_SPEED
#define TM_RT_ERROR_PARAM
#endif
#endif
#endif

/* Null node */
#define TM_RADIX_NULL_PTR (ttRtRadixNodePtr)0

#define TM_RT_BITS_PER_BYTE       8

/*
 * Given a leaf, corresponding routing entry
 */
#define tm_rt_leaf_to_rte(leafPtr) ((ttRteEntryPtr)leafPtr)


/* Patricia Tree flags */
/* Node (not leaf) in Patricia tree */
#define TM_RTN_NODE         (tt16Bit)0x01
/* Root leaf/node in Patricia tree */
#define TM_RTN_ROOT         (tt16Bit)0x02
/* Node or leaf is in the tree */
#define TM_RTN_IN           (tt16Bit)0x04
 /* Mask field is not all ones */
#define TM_RTN_NETWORK      (tt16Bit)0x08
/* Leaf is part of a network list */
#define TM_RTN_LIST_NETWORK (tt16Bit)0x10

/* rtnNSBitMask macros */
#ifdef TM_RTN_SHIFT_CHAR
#define TM_RTN_HIGH_BIT      0x80
#define TM_RTN_LOW_BIT       0x01
#else /* !TM_RTN_SHIFT_CHAR */
#define TM_RTN_HIGH_BIT      (ttIpAddress)TM_UL(0x80000000)
#define TM_RTN_LOW_BIT       (ttIpAddress)TM_UL(0x00000001)
#endif /* TM_RTN_SHIFT_CHAR */

/*
 * Path MTU plateau values as defined in RFC 1191
 */
/* TM_PMTU_MAX defined in trmacro.h */
/*#define TM_PMTU_MAX              (tt16Bit)65535 */
#define TM_PMTU_SECOND_PLATEAU   (tt16Bit)32000
#define TM_PMTU_16MB_TKN_RING    (tt16Bit)17914
#define TM_PMTU_802_4            (tt16Bit)8166
#define TM_PMTU_FDDI             (tt16Bit)4352
#define TM_PMTU_802_5            (tt16Bit)2002
#define TM_PMTU_802_3            (tt16Bit)1492
#define TM_PMTU_SLIP             (tt16Bit)1006
#define TM_PMTU_ARCNET           (tt16Bit)508
#define TM_PMTU_LOW_DELAY        (tt16Bit)296
#define TM_PMTU_NULL             (tt16Bit)0

/* Minimum Path MTU that we will accept */
#ifndef TM_PMTU_MINIMUM
#define TM_PMTU_MINIMUM          TM_PMTU_LOW_DELAY
#endif /* TM_PMTU_MINIMUM */

/* Try next lower Path MTU estimate */
#define TM_PMTU_LOWER            (tt8Bit)0
/* Try next higher Path MTU estimate */
#define TM_PMTU_HIGHER           (tt8Bit)1

/*
 * Number of entries in the RFC 1192 MTU plateau table.
 * From TM_PMTU_MAX to TM_PMTU_LOW_DELAY, not including TM_PMTU_NUL
 */
#define TM_PMTU_ENTRIES          10

/*
 * static functions declarations
 */

/*
 * Reset all routing caches pointing to either an indirect route (if
 * flag is TM_RTE_INDIRECT), or an lan ARP/Mcast/Bcast mapping
 * entries (if flag is TM_RTE_CLONED).
 */
static void tfRtResetCaches(tt16Bit flag);

/*
 * Delete an ARP entry pointed to by rtePtr.
 */
static void tfRtArpDelByRte(ttRteEntryPtr rtePtr);

/*
 * ARP entry timer
 */
static void tfRtArpTimer(ttVoidPtr voidPtr);

/*
 * RIP and indirect routes timer
 */
static void tfRtTimer(ttVoidPtr voidPtr);

/*
 * Routing Entry processing function
 * Remove any obsolete indirect entry (pointing to a non up local entry)
 * Also remove any multicast entry which have same device/multihome index
 * as voidPtr (local routing entry pointer)
 */
static int tfRtRemObs(ttRteEntryPtr rtePtr, ttVoidPtr voidPtr);

/*
 * Routing Entry processing function
 * Age any RIP/REDIRECT entry and remove it when expired
 */
static int tfRtAgeEntry(ttRteEntryPtr rtePtr, ttVoidPtr voidPtr);

/*
 * Routing Entry processing function
 * Age any ARP entry and remove it when expired
 */
static int tfRtArpAgeEntry(ttRteEntryPtr rtePtr, ttVoidPtr voidPtr);

/*
 * returns with no error if the routing entry is an ARP entry corresponding
 * to address (as specifiend in ARP mapping command) contained in
 * arpMapping structure.
 */
static int tfRtArpMapping(ttRteEntryPtr rtePtr, ttVoidPtr arpMappingPtr);

/*
 * If rtePtr is an ARP entry not being resolved and not being referenced
 * by another pointer, check whether its TTL is less than the current
 * least used ARP entry if any (stored in leastUsedRtePtrPtr). It if is
 * less, or there was none stored in leastUsedRtePtrPtr, store it in
 * leastUsedRtePtrPtr.
 */
static int tfRtArpGetLeastUsed( ttRteEntryPtr rtePtr,
                                ttVoidPtr leastUsedRtePtrPtr );

#ifdef TM_RT_OUTPUT
/*
 * Routing Entry processing function
 * Print a routing entry
 */
static int tfRtPrintEntry(ttRteEntryPtr rtePtr, ttVoidPtr voidPtr);

/* Print a leaf node */
static void tfRtPrintLeaf(ttCharPtr msg, ttRtRadixNodePtr leafPtr);

#ifdef TM_RT_INT_OUTPUT
/* Print an internal node */
static void tfRtPrintNode(ttCharPtr msg, ttRtRadixNodePtr nodePtr);
#endif /* TM_RT_INT_OUTPUT */

#endif /* TM_RT_OUTPUT */

/*
 * Find an entry in the routing table for the destination IP address
 * This function is called by tfRtFindNClone() after exclusive access to
 * the routing table has been obtained.
 */
static ttRteEntryPtr tfRtFind(ttIpAddress destIpAddr);

/* Get router entry for the Destination IP address
 * If REJECT flag is set, return null pointer.
 * If we got a LAN network entry (TM_RTN_CLONE set), clone a ARP router entry.
 */
static ttRteEntryPtr tfRtFindNClone(ttIpAddress destIpAddr);
/*
 * tfRtFindIpAddrIpNet and tfRtRemoveEntry are called by tfDelRoute()
 * and also by tfRtAddEntry() to try and find a
 * route entry and, if found, to remove it.
 */
/*
 * Find the router table entry corresponding to IpAddress and NetMask
 * Routing table must be locked prior to calling tfRtFindIpAddrIpNet()
 */
static ttRteEntryPtr tfRtFindIpAddrIpNet( ttIpAddress IpAddress,
                                          ttIpAddress NetMask );
/*
 * Try and remove the routing table entry pointed to by rtEntryPtr from
 * the routing table.
 */
static void tfRtRemoveEntry(ttRteEntryPtr rtePtr);

/*
 *  Called by tfRtLockAdd() to insert a new entry in the routing table
 *  Also called by tfRtGet() when we need to clone an entry for ARP.
 */
static int  tfRtAddEntry(
    ttRtRadixNodePtr        nodePtr, /* Node to start the search at */
    ttRteEntryPtr           rtePtr, /* Newly allocated routing entry */
    ttDeviceEntryPtr        devPtr, /* device for the route */
    ttIpAddress             ipAddress, /* Destination Ip address */
    ttIpAddress             netMask, /* destination network address */
/* Gateway for non local routes, interface IP address for local routes. */
    ttRteHostGwayUnionPtr   hostGwayUnionPtr,
/* multihome index for local routes */
    tt8Bit                  mhomeIndex,
    int                     hops, /* metrics for non local routes */
    tt32Bit                 ttl, /* Time to live for this entry */
/* flag to indicate creator local/static/redirect/RIP */
    tt16Bit                 flags );

/*
 * Clone a routing entry. Return 0 on success.
 */
static ttRteEntryPtr tfRtClone( ttRteEntryPtr rtePtrPtr,
                                ttIpAddress destIpAddr );

/*
 * copy oldNode to newNode, reset old node's in flag
 */
static void tfRtCopyNode( ttRtRadixNodePtr oldNodePtr,
                          ttRtRadixNodePtr newNodePtr );

static void tfRtInsertNet( ttRtRadixNodePtr     nodePtr,
                           ttRtRadixNodePtr     leafPtr,
                           int                  maskLen );

#ifdef TM_RTN_SHIFT_CHAR
static tt16Bit tfRtBitOffset(  ttIpAddress key
                              ,ttIpAddress ipaddr
                              ,ttIpAddressPtr bitMaskPtr
#ifdef TM_RT_ERROR_PARAM
                              ,int         checkCont
                              ,ttIntPtr    errp
#endif /* TM_RT_ERROR_PARAM */
                             );
#endif /* TM_RTN_SHIFT_CHAR */

#ifdef TM_PMTU_DISC

static tt16Bit
tfRtPickNextPlateauMtu(tt16Bit currentMtu, tt8Bit flag);

static int tfRtAddPathMtuEntry( ttRteEntryPtr rtePtr,
                                ttIpAddress   destIpAddress,
                                tt32Bit       timeout,
                                tt16Bit       flags,
                                tt16Bit       nextMtu );
#endif /* TM_PMTU_DISC */

#ifdef TM_RT_ERROR_PARAM
const tt8Bit tlRt8ContiguousBits[] = { 0x00, 0x80, 0xC0, 0xE0, 0xF0, 0xF8,
                                       0xFC, 0xFE, 0xFF };
#endif /* TM_RT_ERROR_PARAM */


#ifdef TM_ALL_MASKS_CONTIGUOUS
#ifdef TM_OPTIMIZE_SPEED
const ttIpAddress tlRt32ContiguousBits[] = {
/*  0  */       TM_UL(0)
/*  1  */     , tm_const_htonl(TM_UL(0x80000000)) 
/*  2  */     , tm_const_htonl(TM_UL(0xC0000000))
/*  3  */     , tm_const_htonl(TM_UL(0xE0000000))
/*  4  */     , tm_const_htonl(TM_UL(0xF0000000))
/*  5  */     , tm_const_htonl(TM_UL(0xF8000000))
/*  6  */     , tm_const_htonl(TM_UL(0xFC000000))
/*  7  */     , tm_const_htonl(TM_UL(0xFE000000)) 
/*  8  */     , tm_const_htonl(TM_UL(0xFF000000))
/*  9  */     , tm_const_htonl(TM_UL(0xFF800000)) 
/* 10  */     , tm_const_htonl(TM_UL(0xFFC00000))
/* 11  */     , tm_const_htonl(TM_UL(0xFFE00000))
/* 12  */     , tm_const_htonl(TM_UL(0xFFF00000))
/* 13  */     , tm_const_htonl(TM_UL(0xFFF80000))
/* 14  */     , tm_const_htonl(TM_UL(0xFFFC0000))
/* 15  */     , tm_const_htonl(TM_UL(0xFFFE0000))
/* 16  */     , tm_const_htonl(TM_UL(0xFFFF0000))
/* 17  */     , tm_const_htonl(TM_UL(0xFFFF8000)) 
/* 18  */     , tm_const_htonl(TM_UL(0xFFFFC000))
/* 19  */     , tm_const_htonl(TM_UL(0xFFFFE000))
/* 20  */     , tm_const_htonl(TM_UL(0xFFFFF000))
/* 21  */     , tm_const_htonl(TM_UL(0xFFFFF800))
/* 22  */     , tm_const_htonl(TM_UL(0xFFFFFC00))
/* 23  */     , tm_const_htonl(TM_UL(0xFFFFFE00))
/* 24  */     , tm_const_htonl(TM_UL(0xFFFFFF00))
/* 25  */     , tm_const_htonl(TM_UL(0xFFFFFF80))
/* 26  */     , tm_const_htonl(TM_UL(0xFFFFFFC0))
/* 27  */     , tm_const_htonl(TM_UL(0xFFFFFFE0))
/* 28  */     , tm_const_htonl(TM_UL(0xFFFFFFF0))
/* 29  */     , tm_const_htonl(TM_UL(0xFFFFFFF8))
/* 30  */     , tm_const_htonl(TM_UL(0xFFFFFFFC))
/* 31  */     , tm_const_htonl(TM_UL(0xFFFFFFFE))
              , tm_const_htonl(TM_UL(0xFFFFFFFF))
};
#endif /* TM_OPTIMIZE_SPEED */
#endif /* TM_ALL_MASKS_CONTIGUOUS */

#ifdef TM_PMTU_DISC
/*
 * RFC1191 MTU plateau table
 */
static const tt16Bit tlMtuPlateauValues[TM_PMTU_ENTRIES + 1] =
{
    TM_PMTU_MAX,         TM_PMTU_SECOND_PLATEAU, TM_PMTU_16MB_TKN_RING,
    TM_PMTU_802_4,       TM_PMTU_FDDI,           TM_PMTU_802_5,
    TM_PMTU_802_3,       TM_PMTU_SLIP,           TM_PMTU_ARCNET,
    TM_PMTU_LOW_DELAY,   TM_PMTU_NULL
};
#endif /* TM_PMTU_DISC */

/*
 * NOTE about locking multiple resources and deadlocks: Care must be taken
 * when locking more than one resource, that if a task obtains the lock to at
 * least 2 different resources, it always happens in the same order to avoid
 * deadlock. For example, if TASK1 locks res1, TASK2 locks res2, TASK1
 * tries and locks res2 and Pend, TASK2 tries and locks res1 and Pend, we get
 * into a deadlock. Both TASK1 and TASK2 will pend forever waiting for the
 * other task to release the resource it locked.
 * This is easily avoided by not locking one of the 2 resources while
 * the other one is locked, or if we must obtain the lock to 2 or more
 * resources that the order in which it happens is always the same. In our
 * case we never lock the tree after having obtained the lock to the recycle
 * queue. Note that we do sometimes lock the recycle queue after we obtained
 * the lock for the tree, but this will not result in a deadlock since we
 * never obtain the lock to the tree after having obtained the lock to the
 * recycle queue.
 */


/*
 * Local macros function definitions
 */
#ifndef TM_RTN_SHIFT_CHAR
 /* bitmask of bit to be tested */
#define tm_rtn_bit_mask(bitnumber)        (TM_RTN_HIGH_BIT >> bitnumber)
#endif /* TM_RTN_SHIFT_CHAR */

#define tm_rtn_bit_set(bitMask, key)    \
                                   (tm_ip_and(bitMask, key) != TM_IP_ZERO)
#define tm_rtn_bit_not_set(bitMask, key) \
                                   (tm_ip_and(bitMask, key) == TM_IP_ZERO)
#define tm_rtn_is_not_zero(bitMask)       ((bitMask) != TM_IP_ZERO)

/*
 * Left child of an internal node
 */
#define tm_rt_left_child(nodePtr)  nodePtr->rtnNSLeftPtr

/*
 * Right child of an internal node
 */
#define tm_rt_right_child(nodePtr) nodePtr->rtnNSRightPtr

/*
 * Parent of a leaf/node
 */
#define tm_rt_parent(nodePtr)      nodePtr->rtnParentPtr

/*
 * Previous leaf in a chain of duplicated leaves
 */
#define tm_rt_prev_dup(leafPtr)    tm_rt_parent(leafPtr)

/*
 * Next leaf in a chain of duplicated leaves
 */
#define tm_rt_next_dup(leafPtr)    leafPtr->rtnLSDupKeyPtr

/*
 * Previous entry in a chain of network entries (for network checks)
 */
#define tm_rt_prev_net(leafPtr)   leafPtr->rtnLSPrevPtr

/*
 * Next entry in a chain of network entries (for network checks)
 */
#define tm_rt_next_net(nodePtr)   nodePtr->rtnNextPtr

/*
 * Number of matching bits so far down in the tree
 */
#define tm_rt_matching_bits(nodePtr) nodePtr->rtnBitOffset

/*
 * Mask length of a leaf entry
 */
#define tm_rt_mask_len(leafPtr) tm_rt_matching_bits(leafPtr)

/*
 * Given a routing entry, corresponding leaf node
 */
#define tm_rt_rte_to_leaf(rtePtr) (&(rtePtr->rteLeafNode))

/*
 * Given a routing entry, corresponding internal node
 */
#define tm_rt_rte_to_int_node(rtePtr) (&(rtePtr->rteInternalNode))

/*
 * Given a leaf, internal node from the corresponding routing entry
 */
#define tm_rt_leaf_to_int_node(leafPtr) \
    tm_rt_rte_to_int_node(tm_rt_leaf_to_rte(leafPtr))


/*
 * For a given key, find out the child (left or right) of a node (nodePtr)
 *
 * nodePtr, key value args 
 */
#define tm_rt_get_child(nodePtr, key) \
    ((tm_rtn_bit_set(nodePtr->rtnNSBitMask, key)) ? \
            tm_rt_right_child(nodePtr) : tm_rt_left_child(nodePtr))

/*
 * given a child and a parent, find the other child of the parent
 *
 * parentPtr value arg, childPtr value arg
 */
#define tm_rt_get_other_child(parentPtr, childPtr) \
    ( (tm_rt_left_child(parentPtr) == childPtr) ? \
        tm_rt_right_child(parentPtr) : \
        tm_rt_left_child(parentPtr) )


/*
 * Given a key, search down the tree starting at nodePtr until we reach a
 * leaf.
 *
 * nodePtr var arg, key value arg
 */
#define tm_rt_tree_search(nodePtr, key) \
{ \
    while (tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_NODE)) \
    { \
        nodePtr = tm_rt_get_child(nodePtr, key); \
    } \
}

/*
 * fetch the left most leaf of the tree
 */
#define tm_rt_tree_leftmost_leaf(nodePtr) \
{ \
    while (tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_NODE)) \
    { \
        nodePtr = tm_rt_left_child(nodePtr); \
    } \
}

#ifdef TM_ERROR_CHECKING
/*
 * Check whether we reached a non valid leaf (null)
 *
 * nodePtr value arg.
 */
#define tm_rt_check_null_leaf(nodePtr) \
{ \
    if (nodePtr == TM_RADIX_NULL_PTR) \
    { \
        tfKernelError("tm_rt_tree_search", \
                      "Null leaf in the tree"); \
        tm_call_unlock(&tm_context(tvRtTreeLock)); \
        tm_thread_stop; \
    } \
}
#endif /* TM_ERROR_CHECKING */

/*
 * Get next leaf to check:
 * While we are a right child and not a root, we go up the tree.
 * Now we are either a left child or root; we take the leftmost leaf of the
 * parent's right child.
 * (note that the root's parent is the parent itself).
*/
#define  tm_rt_tree_next_leaf(nextPtr) \
{ \
    while (   (tm_rt_right_child(tm_rt_parent(nextPtr)) == nextPtr) \
           && tm_16bit_bits_not_set(nextPtr->rtnFlags, TM_RTN_ROOT) ) \
    { \
        nextPtr = tm_rt_parent(nextPtr); \
    } \
    nextPtr = tm_rt_right_child(tm_rt_parent(nextPtr)); \
    tm_rt_tree_leftmost_leaf(nextPtr); \
}

/*
 * Given a child's key, set the left or right child of its parent (parentPtr)
 * to its child node (childPtr).
 *
 * parentPtr, childPtr, key value args.
 */
#define tm_rt_set_child_key(parentPtr, childPtr, key) \
{ \
    if (tm_rtn_bit_set(parentPtr->rtnNSBitMask, key))  \
    { \
        tm_rt_right_child(parentPtr) = childPtr; \
    } \
    else \
    { \
        tm_rt_left_child(parentPtr) = childPtr; \
    } \
}

/*
 * Given a child's key, set the left and right child of its parent (parentPtr)
 * to its children leaf and node (leafPtr, nodePtr). We know leafPtr is
 * a leaf, but nodePtr could be either a leaf or a node.
 *
 * parentPtr, leafPtr, leafKey, nodePtr value args
 */
#define tm_rt_set_children_key(parentPtr, leafPtr, leafKey, nodePtr) \
{ \
    if (tm_rtn_bit_set(parentPtr->rtnNSBitMask, leafKey))  \
    { \
        tm_rt_right_child(parentPtr) = leafPtr; \
        tm_rt_left_child(parentPtr) = nodePtr; \
    } \
    else \
    { \
        tm_rt_left_child(parentPtr) = leafPtr; \
        tm_rt_right_child(parentPtr) = nodePtr; \
    } \
}

#define tm_rt_set_parent(parentPtr, childPtr) \
{ \
    tm_rt_parent(childPtr) = parentPtr; \
}

/*
 * Given a child's key, set the left or right child of its parent (parentPtr)
 * to its child node (childPtr). Set the child node (childPtr)'s parent to
 * parentPtr (childPtr's current grand-parent).
 *
 * parentPtr, childPtr, key value args.
 */
#define tm_rt_set_child_parent_key(parentPtr, childPtr, key) \
{ \
    tm_rt_set_child_key(parentPtr, childPtr, key); \
    tm_rt_set_parent(parentPtr, childPtr); \
}

/*
 * Given a child's key, set the left and right child of its parent (parentPtr)
 * to its children leaf and node (leafPtr, nodePtr). We know leafPtr is
 * a leaf, but nodePtr could be either a leaf or a node. Set both children's
 * parent to the parent (parentPtr).
 *
 * parentPtr, leafPtr, leafKey, nodePtr value args
 */
#define tm_rt_set_children_parent(parentPtr, leafPtr, leafKey, nodePtr) \
{ \
    tm_rt_set_children_key(parentPtr, leafPtr, leafKey, nodePtr); \
    tm_rt_set_parent(parentPtr, leafPtr); \
    tm_rt_set_parent(parentPtr, nodePtr); \
}


/*
 * Given a parent, and one of its children, set the left or right child
 * to its new child node (childPtr).
 *
 * parentPtr, childPtr, key value args.
 */
#define tm_rt_set_new_child(parentPtr, oldChildPtr, newChildPtr) \
{ \
    if (tm_rt_left_child(parentPtr) == oldChildPtr) \
    { \
        tm_rt_left_child(parentPtr) = newChildPtr; \
    } \
    else \
    { \
        tm_rt_right_child(parentPtr) = newChildPtr; \
    } \
}

/*
 * Find insertion point in the tree. We walk up the tree from a reached
 * leaf until we find the parent and (left or right) child for the
 * node that we want to insert (the one that has bitOffset). Our new
 * parent should be the first node that we find on our way up that has a
 * smaller bit offset than the entry that we want to insert.
 * This piece of code is also used to find the node in the tree where
 * we want to insert the non host leaf (for network matches). The match
 * is the child of the node that has a rtnBitOffset (matching bits) < mask
 * length.
 * Note that this piece of code is called with a non zero bitOffset. So
 * a match is guaranteed since the root has a rtnBitoffset of zero.
 *
 * childPtr var arg, parentPtr non initialized var arg, bitOffset value arg.
 */
#define tm_rt_tree_find_insert(childPtr, parentPtr, bitOffset) \
{ \
    parentPtr = tm_rt_parent(childPtr); \
    while (tm_rt_matching_bits(parentPtr) >= bitOffset) \
    { \
        childPtr = parentPtr; \
        parentPtr = tm_rt_parent(childPtr); \
    } \
}

#ifdef TM_ERROR_CHECKING
#define tm_rt_check_dup_nodes(childPtr, bitOffset) \
{ \
    if (   tm_16bit_one_bit_set(childPtr->rtnFlags, TM_RTN_NODE) \
        && (tm_rt_matching_bits(childPtr) == bitOffset) ) \
    { \
        tfKernelError("tfRtAddEntry", " inserting a duplicate node"); \
        tm_call_unlock(&tm_context(tvRtTreeLock)); \
        tm_thread_stop; \
    } \
}
#endif /* TM_ERROR_CHECKING */

/*
 * Given a mask length find the node in which to insert the network leaf.
 *
 * nodePtr var arg, tempPtr temp var, bitOffset value arg.
 */
#define tm_rt_tree_find_net_list(nodePtr, tempPtr, bitOffset) \
{ \
    if (bitOffset != TM_16BIT_ZERO) \
    { \
        tm_rt_tree_find_insert(nodePtr, tempPtr, bitOffset); \
    } \
    else \
    { \
        nodePtr = tm_context(tvRtTreeHeadPtr); \
    } \
}

/*
 * Check whether a leaf has the same mask as netMask whose length is maskBits.
 *
 * leafPtr, maskBits, netMask value args.
 */
#ifdef TM_ALL_MASKS_CONTIGUOUS
#define tm_rt_same_mask(leafPtr, maskBits, netMask) \
    (tm_rt_mask_len(leafPtr) == maskBits)
#else /* TM_ALL_MASKS_CONTIGUOUS */
#define tm_rt_same_mask(leafPtr, maskBits, netMask) \
    (tm_ip_match(leafPtr->rtnLSMask, netMask))
#endif /* TM_ALL_MASKS_CONTIGUOUS */

/*
 * Remove a leaf from a doubly linked list of network entries. It has
 * already been verified that leafPtr is part of a list of network entries.
 *
 * leafPtr value arg
 */
#define tm_rt_remove_net(leafPtr) \
{ \
    tm_rt_next_net(tm_rt_prev_net(leafPtr)) = tm_rt_next_net(leafPtr); \
    if (tm_rt_next_net(leafPtr) != TM_RADIX_NULL_PTR) \
    { \
        tm_rt_prev_net(tm_rt_next_net(leafPtr)) = tm_rt_prev_net(leafPtr); \
    } \
}

/*
 * Remove a leaf from a doubly linked list of duplicates.
 *
 * leafPtr value arg, prevDupPtr value arg, nxtDupPtr value arg
 */
#define tm_rt_remove_dup_member(leafPtr, prevDupPtr, nxtDupPtr) \
{ \
    tm_rt_next_dup(prevDupPtr) = tm_rt_next_dup(leafPtr); \
    if (nxtDupPtr != TM_RADIX_NULL_PTR) \
    { \
        tm_rt_prev_dup(nxtDupPtr) = prevDupPtr; \
    } \
}
   

#ifdef TM_RTN_SHIFT_CHAR
/*
 * compute the number of leading bits that are the same at the beginning
 * of key and ipAddr.
 *
 * key value arg, ipAddr value arg, bittest temp var, bits var arg
 */
#ifdef TM_RT_ERROR_PARAM
#define tm_rt_bit_offset(key, ipAddr, bittest, bits) \
{ \
   (void)bittest; \
   bits = tfRtBitOffset(key, ipAddr, (ttIpAddressPtr)0, 0, (ttIntPtr)0); \
}
#else /* !TM_RT_ERROR_PARAM */
#define tm_rt_bit_offset(key, ipAddr, bittest, bits) \
{ \
   (void)bittest; \
   bits = tfRtBitOffset(key, ipAddr, (ttIpAddressPtr)0); \
}
#endif /* TM_RT_ERROR_PARAM */

/*
 * Length of netmask: Number of leading contiguous 1's.
 * We XOR with TM_IP_ALL_ONES to zero the leading contiguous 1's.
 * netMask value arg, bits var arg, bittest temp var
 */
#define tm_rt_len_mask(netMask, bits, bittest) \
    tm_rt_bit_offset(netMask, TM_IP_ALL_ONES, bittest, bits)

/*
 * Compute the length of the network mask. Reject non contiguous masks. 
 *
 * Length of netmask: Number of leading contiguous 1's. See above.
 * We also check on, and reject a non contiguous mask by checking for a zero
 * bit on the XOR'ed value in the non zero part. If we want to optimize for
 * speed (not for space), we can test for the contiguous mask by comparing
 * the mask with the set of 32 possible contiguous masks (initialized in an
 * array) at the end of the loop.
 *
 * netMask value arg, bits var arg, bittest temp var.
 */
#ifdef TM_ALL_MASKS_CONTIGUOUS
#ifdef TM_OPTIMIZE_SPEED
#define tm_rt_len_mask_check(netMask, bits, bittest) \
{ \
    tm_rt_len_mask(netMask, bits, bittest); \
    if (tm_ip_not_match(tlRt32ContiguousBits[bits], netMask)) \
    { \
        return TM_EINVAL; \
    } \
}
#endif /* TM_OPTIMIZE_SPEED */
#endif /* TM_ALL_MASKS_CONTIGUOUS */


#else /* !TM_RTN_SHIFT_CHAR */

/*
 * compute the number of leading bits that are the same at the beginning
 * of key and ipAddr.
 *
 * key value arg, ipAddr value arg, bittest temp var, bits var arg
 * 1. keep only the bits that differ
 * 2. assume all bits match 
 * 3. Shift right until no more bits are different 
 *   .Decrease by the number of bits that differ
 *   .shift rightmost bit right
 */
#define tm_rt_bit_offset(key, ipAddr, bittest, bits) \
{ \
    bittest = tm_ip_xor(key, ipAddr); \
    bits = tm_bytes_to_bits(tm_byte_count(sizeof(ttIpAddress))); \
    while (tm_rtn_is_not_zero(bittest)) \
    { \
        bits--; \
        bittest >>= 1; \
    } \
}

/*
 * Length of netmask: Number of leading contiguous 1's.
 * We XOR with TM_IP_ALL_ONES to zero the leading contiguous 1's.
 * We then check on the non-leading part of the mask. The advantage is
 * that most masks will be more than 16 bits (even more than 24 bits), so
 * we only have to check on less than 16 bits (or even less than 8 bits).
 *
 * netMask value arg, bits var arg, bittest temp var
 */
#define tm_rt_len_mask(netMask, bits, bittest) \
   tm_rt_bit_offset(netMask, TM_IP_ALL_ONES, bittest, bits)

/*
 * Length of netmask: Number of leading contiguous 1's. See above
 * We also check on, and reject a non contiguous mask by checking for a zero
 * bit on the XOR'ed value in the non zero part. If we want to optimize for
 * speed (not for space), we can test for the contiguous mask by comparing
 * the mask with the set of 32 possible contiguous masks (initialized in an
 * array) at the end of the loop.
 *
 * netMask value arg, bits var arg, bittest temp var.
 */
#ifdef TM_ALL_MASKS_CONTIGUOUS
#ifdef TM_OPTIMIZE_SPEED
#define tm_rt_len_mask_check(netMask, bits, bittest) \
{ \
    tm_rt_len_mask(netMask, bits, bittest); \
    if (tm_ip_not_match(tlRt32ContiguousBits[bits], netMask)) \
    { \
        return TM_EINVAL; \
    } \
}
#else /* !TM_OPTIMIZE_SPEED */
/*
 * 1. keep only the bits that differ (xor)
 * 2. assume all bits one
 * 3. not ALL one's mask (non host route)
 *    . Check for non contiguous bits (a 0 bit on the XOR'ed value when
 *      the XOR'ed value is not all 0) (hole in the mask)
 *    . shift rightmost bit right
 *    . decrease by the number of non matching bits at the end
 */
#define tm_rt_len_mask_check(netMask, bits, bittest) \
{ \
   bittest = tm_ip_xor(netMask, TM_IP_ALL_ONES); \
   bits = tm_bytes_to_bits(tm_byte_count(sizeof(ttIpAddress))); \
   while (tm_rtn_is_not_zero(bittest)) \
   { \
       if ( tm_rtn_bit_not_set(TM_RTN_LOW_BIT, bittest) ) \
       { \
            return TM_EINVAL; \
       } \
       bittest >>= 1; \
       bits--; \
    } \
}
#endif /* TM_OPTIMIZE_SPEED */
#endif /* TM_ALL_MASKS_CONTIGUOUS */

#endif /* TM_RTN_SHIFT_CHAR */

#ifdef TM_RT_ERROR_PARAM
/* Compute the length of the network mask. Check for non contiguous bits */
#define  tm_rt_len_mask_err(netMask, bits, errp) \
{ \
    bits = tfRtBitOffset(netMask, TM_IP_ALL_ONES, (ttIpAddressPtr)0, 1, errp); \
    if (*errp == TM_EINVAL) \
    { \
        return TM_EINVAL; \
    } \
}
#else /* !TM_RT_ERROR_PARAM */

#ifdef TM_ALL_MASK_CONTIGUOUS
#define  tm_rt_len_mask_err(netMask, maskBits, bittest) \
    tm_rt_len_mask_check(netMask, maskBits, bittest)
#else /* !TM_ALL_MASK_CONTIGUOUS */
#define  tm_rt_len_mask_err(netMask, maskBits, bittest) \
    tm_rt_len_mask(netMask, maskBits, bittest)
#endif /* TM_ALL_MASK_CONTIGUOUS */

#endif /* TM_RT_ERROR_PARAM */

/*
 * Global Functions
 */

/* Called by the Treck initialization routine
 * 1. We initialize the lock entry for the routing table (Patricia Tree)
 * 1. We initialize the pointer to the head of the Patricia tree:
 *    tvRtTreeHeadPtr points to the  address of tvRtRadixTreeHead.rhHeadNode.
 * 3. We then initialize an empty Patricia tree. It is a structure containing
 *    three nodes. The middle node is the head of the tree, and the left
 *    node is the leftmost leaf of the tree (all bits in the key set to
 *    zero), and the right node is the rightmost leaf of the tree (all bits
 *    in the key set to 1). We zero this Patricia tree head structure
 *    tvRtRadixTreeHead, and then we make the  parent pointer of the head
 *    node of the tree point to itself. We make the left leaf parent pointer,
 *    and the right leaf parent pointer point to the head node.
 *    The flags of the left and right leaves indicate that the nodes are
 *    part of the tree, they are at the root structure, and they are
 *    leaves. The flags of the head node indicate that it is root,
 *    part of the tree, and an internal node. The left pointer
 *    of the head node point to the left leaf, and the right pointer of
 *    the head node point to the right leaf. The bit mask of the head
 *    node (used to make the left/right decision) is set to 0x80000000UL for
 *    big endian and 0x00000080UL for little endian CPUS,
 *    which means that we start testing the first bit
 *    (in network byte order). The right leaf key is 0xFFFFFFFFUL. All
 *    other fields are zeroes.
 * 4. We then initialize the router entries recycle queue and its lock
 */

void tfRtInit ( void  )
{
#ifdef TM_LOCK_NEEDED
/* Initialize global lock structure for Patricia tree, and pointer to it */
    tm_bzero((ttVoidPtr)&tm_context(tvRtTreeLock), sizeof(ttLockEntry));
#endif /* TM_LOCK_NEEDED */
/* Initialize global pointer to head of Patricia tree */
    tm_context(tvRtTreeHeadPtr) = &tm_context(tvRtRadixTreeHead).rthHeadNode;
/* Initialize Patricia tree head structure, which contains the head node,
 * the leftmost and rightmost leaf nodes.
 */
    tm_bzero( (ttVoidPtr)&tm_context(tvRtRadixTreeHead),
              sizeof(ttRtRadixHeadEntry) );
/* parent of head is head itself */
    tm_context(tvRtTreeHeadPtr)->rtnParentPtr = tm_context(tvRtTreeHeadPtr);
/* parent of leftmost leaf is head of tree */
    tm_context(tvRtRadixTreeHead).rthLeftEndNode.rtnParentPtr =
                                                tm_context(tvRtTreeHeadPtr);
/* parent of righmost leaf is head of tree */
    tm_context(tvRtRadixTreeHead).rthRightEndNode.rtnParentPtr =
                                                tm_context(tvRtTreeHeadPtr);
/* leaf in the tree, in root structure */
    tm_context(tvRtRadixTreeHead).rthLeftEndNode.rtnFlags =
                                                TM_RTN_IN|TM_RTN_ROOT;
/* leaf in the tree, in root structure */
    tm_context(tvRtRadixTreeHead).rthRightEndNode.rtnFlags =
                                                TM_RTN_IN|TM_RTN_ROOT;
/* node in the tree, in root structure */
    tm_context(tvRtTreeHeadPtr)->rtnFlags = TM_RTN_IN|TM_RTN_ROOT|TM_RTN_NODE;
/* left child of root node */
    tm_rt_left_child(tm_context(tvRtTreeHeadPtr)) =
                               &tm_context(tvRtRadixTreeHead).rthLeftEndNode;
/* right child of root node */
    tm_rt_right_child(tm_context(tvRtTreeHeadPtr)) =
                               &tm_context(tvRtRadixTreeHead).rthRightEndNode;
/* bit mask for left/right decision in root node */
    tm_ip_copy(TM_IP_ONE_HIGH_BIT, tm_context(tvRtTreeHeadPtr)->rtnNSBitMask);
/* right most leaf has invalid destination IP address (or key)*/
    tm_ip_copy( TM_IP_ALL_ONES,
                tm_context(tvRtRadixTreeHead).rthRightEndNode.rtnLSKey );
    tm_ip_copy( TM_IP_ALL_ONES,
                tm_context(tvRtRadixTreeHead).rthRightEndNode.rtnLSMask);
#ifdef TM_ERROR_CHECKING
/* Number of routing entries out of the tree, but not in the recycle queue */
    tm_context(tvRteLimboCount) = 0;
#endif /* TM_ERROR_CHECKING */
    tm_context(tvRtEntriesCount) = 0;
    tm_context(tvRtTimerPtr) = TM_TMR_NULL_PTR;
    tm_context(tvRtArpEntriesCount) = 0;
    tm_context(tvRtArpTimerPtr) = TM_TMR_NULL_PTR;
}


/*
 * set physical address mapping to a routing table ARP Entry
 * Called by the ARP interface, or user interface to set a physical address
 * mapping
 * Parameters: rtePtr pointer to ARP entry in routing table
 *             physAddrPtr pointer to ethernet address
 */
int tfRtArpAddByRte ( ttRteEntryPtr    rtePtr,
                      tt8BitPtr        physAddrPtr )
{
    int errorCode;
    
#ifdef TM_ERROR_CHECKING
    if (   (physAddrPtr == TM_8BIT_NULL_PTR)
        || (rtePtr == TM_RTE_NULL_PTR))
    {
        tfKernelError("tfRtArpAddByRte", "bad parameters");
        tm_thread_stop;
    }
#endif
/* Check that the entry is an ARP entry, and that it is up */
    if (    tm_16bit_all_bits_set( rtePtr->rteFlags,
                                   TM_RTE_ARP | TM_RTE_CLONED )
         && tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                   TM_RTE2_HOST | TM_RTE2_UP ) )
    {
        if (rtePtr->rteFlags & TM_RTE_LINK_LAYER)
        {
/* reset previous mapping */
            rtePtr->rteFlags &= ~TM_RTE_LINK_LAYER;
        }
        tm_ether_copy(physAddrPtr, rtePtr->rteHSEnetAdd);
        rtePtr->rteFlags |= TM_RTE_LINK_LAYER;
        rtePtr->rteTtl = tm_context(tvArpTimeout);
        errorCode = TM_ENOERROR;
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return errorCode;
}

/*
 * tfRtArpAddEntry function description:
 * Add/Set an ARP Entry to routing table for a given destination IP address.
 * Called by the ARP interface, or User interface to set a physical
 * address mapping
 * Parameters: ipAddress LAN Ip address to map
 *             physAddrPtr pointer to ethernet address
 * return values:
 * 0                success
 * TM_EINVAL        bad parameter
 * TM_EHOSTUNREACH  No network for the ip address parameter
 */
int tfRtArpAddEntry ( ttIpAddress      ipAddress,
                      tt8BitPtr        physAddrPtr,
                      tt32Bit          ttl )
{
auto    ttRtCacheEntry  rtcCache;
        ttRteEntryPtr   rtePtr;
        int             errorCode;

    tm_ip_copy(ipAddress, rtcCache.rtcDestIpAddr);
    errorCode = tfRtGet(&rtcCache);
    if (errorCode == TM_ENOERROR)
    {
        rtePtr = rtcCache.rtcRtePtr;
        errorCode = tfRtArpAddByRte(rtePtr, physAddrPtr);
        if (errorCode == TM_ENOERROR)
        {
            rtePtr->rteTtl = ttl;
            if (ttl == TM_RTE_INF)
/* Permanent ARP entry */
            {
                rtePtr->rteFlags |= TM_RTE_STATIC;
            }
        }
/*
 * Release ownership, since we are not keeping the cache around
 */
        tfRtUnGet(rtePtr);
    }
    return errorCode;
}


/*
 * Called by the socket API interface.
 * Walk the tree, to find an ARP entry corresponding to the valid
 * field in arpMapping structure, and execute the command in arpmCommand
 * field of ttArpMapping structure as follows:
 * TM_ARP_GET_BY_PHYS:
 * Get an ARP Entry mapping in routing table using Physical address to
 * locate.
 * TM_ARP_GET_BY_IP:
 * Get an ARP Entry mapping in routing table using IP address to locate 
 * TM_ARP_DEL_BY_IP:
 * Erase an ARP Entry mapping in routing table using IP address to locate
 * TM_ARP_DEL_BY_PHYS:
 * Erase an ARP Entry mapping in routing table using Physical address to
 * locate.
 * TM_ARP_SET_TTL
 * Change ttl of ARP entry.
 * TM_ARP_SET_PHYS
 * Change physical address of ARP entry.
 * Parameters:
 * arpMappingPtr Pointer to structure containing ARP table command
 *               to execute, and its parameters.
 * Return values: 0         success
 *                TM_ENOENT no such Arp entry
 *                TM_EINVAL unrecognized ARP command
 */
int tfRtArpCommand (ttArpMappingPtr arpMappingPtr)
{
    ttRteEntryPtr rtePtr;
    int           errorCode;
    tt8Bit        arpCommand;

    arpCommand = arpMappingPtr->arpmCommand;
/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
    switch (arpCommand)
    {
        case TM_ARP_GET_BY_PHYS:
        case TM_ARP_DEL_BY_PHYS:
/* No key. No choice but to walk the tree */
            errorCode = tfRtTreeWalk( tfRtArpMapping,
                                      (ttVoidPtr)arpMappingPtr,
                                      TM_8BIT_ZERO );
            break;
        case TM_ARP_GET_BY_IP:
        case TM_ARP_DEL_BY_IP:
        case TM_ARP_SET_TTL:
        case TM_ARP_SET_PHYS:
        default:
/* Locate ARP entry in the tree, using the key, and host mask */
            errorCode = TM_ENOENT;
            rtePtr = tfRtFindIpAddrIpNet( arpMappingPtr->arpmIpAddress,
                                          TM_IP_HOST_MASK);
            if (    (rtePtr != (ttRteEntryPtr)0)
                 && tm_16bit_one_bit_set( rtePtr->rteFlags, TM_RTE_ARP )
                 && tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                           TM_RTE2_HOST | TM_RTE2_UP ) )
            {
                if (arpCommand == TM_ARP_DEL_BY_IP)
/* Delete even non resolved ARP entry */
                {
                    errorCode = TM_ENOERROR;
                    tfRtArpDelByRte(rtePtr);
                }
                else
/*
 * All other commands valid on resolved ARP entries only, i.e. if
 * TM_RTE_LINK_LAYER set
 */
                {
                    if ( tm_16bit_one_bit_set(rtePtr->rteFlags, 
                                              TM_RTE_LINK_LAYER ) )
                    {
                        switch(arpCommand)
                        {
                        case TM_ARP_GET_BY_IP:
                            errorCode = TM_ENOERROR; /* ARP entry found */
                            tm_ether_copy( rtePtr->rteHSEnetAdd,
                                           arpMappingPtr->arpmEnetAddress );
/* ecr: get the devIndex and TTL for the SNMP Agent */
                            arpMappingPtr->arpmDevIndex =
                                rtePtr->rteDevPtr->devIndex;
                            arpMappingPtr->arpmTtl = rtePtr->rteTtl;
                            break;
                        case TM_ARP_SET_TTL:
                            if (tm_ether_match( arpMappingPtr->arpmEnetAddress,
                                                rtePtr->rteHSEnetAdd) )
                            {
                                errorCode = TM_ENOERROR; /* ARP entry found */
                                rtePtr->rteTtl = arpMappingPtr->arpmTtl;
                                if (rtePtr->rteTtl == TM_RTE_INF)
                                {
/* static ARP cache entry (one created by the user) has an infinite lifetime */
                                    rtePtr->rteFlags |= TM_RTE_STATIC;
                                }
                                else
                                {
/* dynamic ARP cache entry (one resolved by ARP) has a finite lifetime */
                                    rtePtr->rteFlags &= ~TM_RTE_STATIC;
                                }
                            }
                            break;
                        case TM_ARP_SET_PHYS:
                            errorCode = TM_ENOERROR; /* ARP entry found */
                            tm_ether_copy(
                                arpMappingPtr->arpmEnetAddress,
                                rtePtr->rteHSEnetAdd);
                            break;
                        default:
/* someone passed us an unrecognized command code, return an error */
                            errorCode = TM_EINVAL;
                            break;
                        }
                    }
                }
            }
            break;
    }
/* UNLOCK to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
    return errorCode;
}

/*
 * Tree walk process routine. Called for each entry in the
 * routing tree, to execute the user command passed to tfRtArpCommand()
 * (TM_ARP_GET_BY_PHYS, or TM_ARP_DEL_BY_PHYS).
 * Returns with no error if the routing entry is an ARP entry corresponding
 * to the ttArpMapping structure entry.
 */
static int tfRtArpMapping (ttRteEntryPtr rtePtr, ttVoidPtr voidPtr)
{
    int errorCode;
#define arpMappingPtr ((ttArpMappingPtr)voidPtr)

    errorCode = TM_ENOENT;
/* Check that the routing entry is an ARP entry, and that it is up */
    if (    tm_16bit_all_bits_set( rtePtr->rteFlags,
                                   TM_RTE_LINK_LAYER | TM_RTE_ARP )
         && tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                   TM_RTE2_HOST | TM_RTE2_UP ) )
    {
        if (tm_ether_match( arpMappingPtr->arpmEnetAddress,
                            rtePtr->rteHSEnetAdd))
        {
            if (arpMappingPtr->arpmCommand == TM_ARP_GET_BY_PHYS)
            {
                tm_ip_copy(rtePtr->rteLeafNode.rtnLSKey,
                           arpMappingPtr->arpmIpAddress);
                arpMappingPtr->arpmDevIndex = rtePtr->rteDevPtr->devIndex;
            }
            else
            {
                tfRtArpDelByRte(rtePtr);
            }
            errorCode = TM_ENOERROR; /* done */
        }
    }
    return errorCode; /* ask for next entry, if errorCode is TM_ENOENT */
#undef arpMappingPtr
}


static void tfRtArpDelByRte (ttRteEntryPtr rtePtr)
{
/*
 * If a cache entry or a gateway is pointing to the entry, and if the
 * entry is an ARP entry, invalidate the mapping.
 * Also set the ttl to 0, so that the Arp timer, at the next tick,
 * will check again on the entry ownership to try and remove the entry.
 */
    if (rtePtr->rteOwnerCount > 1)
    {
        if ( tm_16bit_all_bits_set( rtePtr->rteFlags,
                                    TM_RTE_LINK_LAYER | TM_RTE_ARP ) )
        {
            rtePtr->rteFlags &= ~TM_RTE_LINK_LAYER;
        }
        rtePtr->rteTtl = TM_UL(0);
    }
/* otherwise remove it */
    else
    {
        tfRtRemoveEntry(rtePtr);
    }
    return;
}


/*
 * Function called from the socket interface to delete a static route from the
 * routing table and by tfRemoveInterface() to delete a local route from the
 * routing table.
 * Parameters:
 * DestIpAddress: Destination IP address (key) of the route
 * myNetMask:     IP network mask of the route
 * rteCreateFlag: Deletor ID, one of TM_RTE_STATIC, TM_RTE_LOCAL
 * Return values:
 *   0 on success
 *   TM_ENOENT if routing enty cannot be found
 *
 */
int tfDelRoute ( ttIpAddress destIpAddress,
                 ttIpAddress destNetMask,
                 tt16Bit     rteCreateFlag )
{
    ttRteEntryPtr      rtePtr;
    int                errorCode;

    errorCode = TM_ENOERROR;
#ifdef TM_ERROR_CHECKING
    if (tm_context(tvRtTreeHeadPtr) == TM_RADIX_NULL_PTR)
    {
        tfKernelError("tfDelRoute",
                      "Routing table corrupted or not initialized");
/* Severe Error */
        tm_thread_stop;
    }
#endif /* TM_ERROR_CHECKING */
/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
/*
 * Check whether this IP address/network mask is in the routing table.
 */
    rtePtr = tfRtFindIpAddrIpNet(destIpAddress, destNetMask);
    if (rtePtr != TM_RTE_NULL_PTR)
/* If entry already exists in the routing table */
    {
        if (    tm_ip_zero(destNetMask) /* called by tfDelDefaultGateway */
/* user specified gateway (non zero) */
             && tm_ip_not_zero(destIpAddress)
/* user specified gateway, different from current route gateway */
             && tm_ip_not_match(destIpAddress, rtePtr->rteGSGateway) )
        {
            errorCode = TM_ENOENT;
        }
        else
        {
            if (    tm_16bit_bits_not_set( rtePtr->rteFlags, TM_RTE_ARP )
                 && tm_16bit_one_bit_set(rtePtr->rteFlags, rteCreateFlag) )
/*
 * If entry is not ARP entry, and deletor is identical to creator,
 * delete the entry.
 */
            {
                tfRtRemoveEntry(rtePtr);
            }
            else
            {
                errorCode = TM_EPERM;
            }
        }
    }
    else
    {
        errorCode = TM_ENOENT;
    }
/* UNLOCK the tree to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
    return errorCode;
}

/*
 * Function called from the socket interface to get the default gateway
 * from the routing table
 * Parameters:
 * gatewayIpAddressPtr: pointer to gateway IP address to store result into.
 * Return values:
 *   0 on success
 *   TM_ENOENT if routing enty cannot be found
 *
 */
int tfRtGetDefault (ttIpAddressPtr gatewayIpAddressPtr)
{
    ttRteEntryPtr      rtePtr;
    int                errorCode;

    errorCode = TM_ENOENT;
/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
/*
 * Check whether this IP address/network mask is in the routing table.
 */
    rtePtr = tfRtFindIpAddrIpNet(TM_IP_ZERO, TM_IP_ZERO);
    if (rtePtr != TM_RTE_NULL_PTR)
/* If entry already exists in the routing table */
    {
        tm_ip_copy(rtePtr->rteGSGateway, *gatewayIpAddressPtr);
        errorCode = TM_ENOERROR;
    }
/* UNLOCK the tree to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
    return errorCode;
}



/*
 * Function called to add a local route in the routing table.
 * Parameters:
 * devPtr: pointer to device entry for the local route
 * Destination IP address: IP address of the network or of the remote
 * side for Point to point network.
 * myNetMask: IP network mask to be used on this device
 * myIpAddress: IP address to be used on this device
 * myMhomeIndex: Multihome Index on this device for IP address
 * Return values:
 * 0 on success
 * TM_EINVAL for parameter problems.
 */
int tfRtAddLocal ( ttDeviceEntryPtr devPtr,
                   ttIpAddress      destIpAddress,
                   ttIpAddress      myNetMask,
                   ttIpAddress      myIpAddress,
                   tt8Bit           myMhomeIndex )
{
    ttRteHostGwayUnion  hostUnion;
    int                 is_lan;
    int                 errorCode;
    tt16Bit             flags;

    is_lan = tm_ll_is_lan(devPtr);
#ifdef TM_ERROR_CHECKING
/* Loop back should be on loop back interface */
    if (    tm_ip_is_loop_back(myIpAddress)
         && (devPtr != tm_context(tvLoopbackDevPtr)) )
    {
        tfKernelError("tfRtAddLocal" ,
                      "Loop back address on non loopback interface");
        errorCode = TM_EINVAL;
    }
    else
#endif
    {
/* Allow cloning for local ethernet address. */
        if (is_lan)
        {
            flags = TM_RTE_CLONE | TM_RTE_LOCAL;
        }
        else
        {
            flags = TM_RTE_LOCAL;
        }
        tm_bzero((ttVoidPtr)&hostUnion, sizeof(ttRteHostGwayUnion));
        tm_ip_copy(myIpAddress, hostUnion.HSDevIpAdd);
        errorCode = tfRtLockAdd( devPtr, destIpAddress, myNetMask,
                                 &hostUnion, myMhomeIndex, 0, TM_RTE_INF,
                                 flags, (tt8Bit)1 );
    }
    return errorCode;
}

/*
 * Given a destination IP address in the cache, obtain a pointer
 * to the corresponding routing table and store it in the cache.
 * 1. Obtain exclusive access to the routing table.
 * 2. Get a routing entry corresponding to the given destination address
 * 3. If a match has been found we store it in the second field of the cache 
 * entry, increase the ownership count of the routing entry. error is 0.
 * 3. If a match has not been found, we store a null pointer in the second 
 * field. error is TM_EHOSTUNREACH
 * 4. We release exclusive access to the routing table.
 * 5. We return the error.
 * Parameter   Description
 * ttRtCachePtr    Pointer to a cache entry where the destination IP address
 *                 is stored. On successful return, the route entry pointer 
 *                 inside the cache entry is initialized
 * 
 * Returns
 * 0               no error
 * TM_EHOSTUNREACH no match
 * TM_EINVAL       parameter error
 * TM_EWOULDBLOCK  routing table was locked and the user did not want to wait
 */
int tfRtGet (ttRtCacheEntryPtr rtcCachePtr)
{
    int                   errorCode;
    ttRteEntryPtr         rtePtr;
    ttIpAddress           destIpAddr;

#ifdef TM_ERROR_CHECKING
    if (rtcCachePtr == TM_RTC_NULL_PTR)
    {
        errorCode = TM_EINVAL;
        goto outGet;
    }
#endif /* TM_ERROR_CHECKING */
/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
/* Find an entry in the routing table for the destination IP address */
/* If entry is a LAN network destination, clone for specific host */
    destIpAddr = rtcCachePtr->rtcDestIpAddr;
    rtePtr = tfRtFindNClone(destIpAddr);
    if (rtePtr != TM_RTE_NULL_PTR)
    {
/* If one found, store in cache and increase owner count */
        tm_incr_owner_count(rtePtr->rteOwnerCount);
        rtcCachePtr->rtcRtePtr = rtePtr;
        errorCode = TM_ENOERROR;
    }
    else
    {
        errorCode = TM_EHOSTUNREACH;
    }
/* UNLOCK the tree to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
#ifdef TM_ERROR_CHECKING
outGet:
#endif /* TM_ERROR_CHECKING */
    return errorCode;
}

/*
 * tfRtUnget Function Description:
 * Release ownership to a routing entry. If ownership is zero, recycle the
 * entry.
 * 1. We decrease the ownership count of the routing entry.
 * 2. If the ownership count is zero
 *    a. If entry is a gateway entry and points to a local/Arp entry,
 *       decrease ownership of the entry the gateway points to.
 *    b. recycle the routing entry.
 * Note about owner count and UP/IN flag: We have to use ownership count
 * to keep track of number of people pointing to a routing entry. We
 * have to use the UP/IN flag to figure out whether a route is still valid
 * (in the tree). We can only recycle the entry when owner count reaches 0.
 *
 * Parameter    Description
 * ttRtEntryPtr Pointer to a routing entry
 *
 * Return values none:
 */

void tfRtUnGet (ttRteEntryPtr rtePtr)
{
    tt16Bit               ownerCount;

#ifdef TM_ERROR_CHECKING
/* Ownership count on a routing entry should be != 0 before an unget */
    if (rtePtr->rteOwnerCount == 0)
    {
        tfKernelError("tfRtUnGet", "ownership count of routing entry < 0\n");
    }
#endif /* TM_ERROR_CHECKING */
    tm_decr_owner_count(ownerCount, rtePtr->rteOwnerCount);
/*
 * if owner count is 0, entry no longer in the tree, and nobody is
 * pointing to it
 */
    if (ownerCount == TM_16BIT_ZERO)
    {
#ifdef TM_ERROR_CHECKING
/* The leaf node/internal node better not be root, or in the tree */
        if (    tm_16bit_one_bit_set(rtePtr->rteFlags2, TM_RTE2_UP)
             || tm_16bit_one_bit_set( (   rtePtr->rteLeafNode.rtnFlags
                                        | rtePtr->rteInternalNode.rtnFlags),
                                      ( TM_RTN_IN | TM_RTN_ROOT ) ) )
        {
            rtePtr->rteOwnerCount = 1; /* Do not recycle the entry */
            tfKernelError("tfRtUnGet",
        "Attempting to free a routing entry still in the tree, or a root!\n");
        }
        else
#endif /* TM_ERROR_CHECKING */
        {
            if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_INDIRECT) )
/* If gateway entry */
            {
                if (rtePtr->rteClonedPtr != TM_RTE_NULL_PTR)
                {
/* If gateway entry points to cloned route, dereference cloned entry. */
                    tfRtUnGet(rtePtr->rteClonedPtr);
                }
            }
/* Put back the entry in the recycle queue */
            tm_recycle_free(rtePtr, TM_RECY_RTE);
#ifdef TM_ERROR_CHECKING
/* Keep track of out of tree non recycled entries */
            tm_context(tvRteLimboCount)--;
#endif /* TM_ERROR_CHECKING */
        }
    }
}

/*
 * tfRtEchoReply Function Description:
 * Called by ICMP when an echo reply has been received 
 * If ipAddress is in routing table and entry is routing discovery,
 * RIP or Redirect, increase time to live
 */
void tfRtEchoReply (ttIpAddress ipAddress)
{
   ttRteEntryPtr   rtePtr;

/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
    rtePtr = tfRtFind(ipAddress);
    if (rtePtr != TM_RTE_NULL_PTR)
    {
        if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_ROUTE_DYNAMIC) )
/* RIP, Router Discovery, or REDIRECT gateway entry */
        {
            rtePtr->rteTtl = tm_context(tvRtTimeout); /* 3 minutes */
        }
    }
/* UNLOCK the tree to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
}

/*
 * tfRtDestExists Function Description:
 * Called by the user to find out if there exists a route to a given
 * destination (given by destination IP address/destination netmask).
 * Parameters
 * Parameter        Description
 * ipAddress        Destination IP address
 * netMask          Destination netmask
 * Returns
 * 0                Route to destination IP address found
 * TM_EHOSTUNREACH  no Route to the destination IP address.
 */
int tfRtDestExists (ttIpAddress ipAddress, ttIpAddress netMask)
{
   ttRteEntryPtr   rtePtr;
   int             errorCode;

    errorCode = TM_EHOSTUNREACH;
/* Destination network */
    tm_ip_copy(tm_ip_net(ipAddress, netMask), ipAddress);
/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
    rtePtr = tfRtFind(ipAddress);
    if (rtePtr != TM_RTE_NULL_PTR)
    {
        errorCode = TM_ENOERROR;
    }
/* UNLOCK the tree to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
    return errorCode;
}

#ifdef TM_PMTU_DISC
/*
 * tfRtNextHopMtu Function Description.
 * 1. Called by ICMP when a UNREACH for fragment arrives (iphPtr non null)
 * 2. Or called by the user tfDisablePathMtuDisc() when the user
 *    wants to disable PATH MTU discovery on a host route (iphPtr null).
 * Algorithm.
 * Lock the tree
 * Find route entry in routing table.
 * If routing entry is found:
 * . If function called by the user, set timeout value to infinity,
 *   and set new routing entry flags to static, and to disable
 *   path MTU.
 * . If function is called from ICMP, set timeout to default path MTU
 *   discovery timeout (10 minutes), and set new routing entry flags to
 *   dynamic path MTU discovery. If routing entry is a host entry,
 *   return an error if path MTU is not allowed (by setting errorCode).
 *   ErrorCode is checked in all next statements. Next check the next Hop MTU
 *   found in the ICMP header. If none was set (router
 *   which does not implement RFC1191), then find the next plateau MTU as
 *   described in RFC 1191. If we were already at the lowest possible MTU,
 *   set the flags to disable path MTU. If the next hop MTU is bigger than
 *   the previously cached MTU, do not allow a change in the MTU.
 *   If we are not going to change the MTU, and we were not changing the
 *   routing entry flags either, then set the errorCode to disallow
 *   the routing entry change/addition.
 * . If errorCode not set, call tfRtAddPathMtuEntry() to delete the current
 *   routing entry if it is a host entry, and to add new host routing
 *   with timeout value, flags, and MTU as found earlier.
 * . UnLock the tree
 * . Return the errorCode.
 * Parameters
 * Parameter    Description
 * ipAddress    destination IP address of the path MTU discovery
 * nextHopMtu   New Path MTU to try
 * iphPtr       Pointer to IP header when called from ICMP fragment
 *              error.
 *
 * Return values 
 * TM_ENOERROR      New host path MTU routing entry was added
 * TM_EHOSTUNREACH  Destination IP address unreachable
 * TM_ENOBUFS       Not enough memory to allocate new routing entry
 * TM_ENOENT        Could not insert host entry
 * TM_EPERM         Path MTU discovery not allowed.
 */
int tfRtNextHopMtu ( ttIpAddress    ipAddress,
                     tt16Bit        nextHopMtu,
                     ttIpHeaderPtr  iphPtr )
{
    ttRteEntryPtr    rtePtr;
    tt32Bit          timeout;
    int              errorCode;
    tt16Bit          oldIpHdrLength;
    tt16Bit          flags;
    tt16Bit          oldMtu;
    tt16Bit          rteMtu;

    errorCode = TM_ENOERROR;
/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
/* Find routing entry for destination IP address */
    rtePtr = tfRtFind(ipAddress);
    if (rtePtr != TM_RTE_NULL_PTR)
    {
        if ( tm_16bit_one_bit_set( rtePtr->rteFlags, TM_RTE_INDIRECT) )
/* Indirect routing entry found */
        {
            rteMtu = rtePtr->rteMtu;
            if (iphPtr == (ttIpHeaderPtr)0)
            {
/*
 * Called from the user, Make the host entry static. Disable Path MTU
 * discovery
 */
                timeout = TM_RTE_INF;
                flags =   TM_RTE_INDIRECT | TM_RTE_STATIC
                        | TM_RTE_NO_PMTU_DISC;
/* Note: MTU will Default to device MTU if not set by the user */
            }
            else
            {
/*
 * Called from ICMP. Make the host entry a dynamic path MTU discovery entry.
 * Do not disable Path MTU discovery
 */
                flags =  TM_RTE_INDIRECT | TM_RTE_PMTU_DISC;
/* 10 minutes */
                timeout = tm_context(tvRtDecreasedMtuTimeout);
                if (    tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                               TM_RTE2_HOST | TM_RTE2_UP) )
/*
 * If there was a host entry to the remote, we cannot change the routing
 * entry if path MTU discovery was not allowed.
 */
                {
                    if ( tm_16bit_one_bit_set( rtePtr->rteFlags,
                                               TM_RTE_NO_PMTU_DISC) )
                    {
/* Disallow modification of the routing table */
                        errorCode = TM_EPERM;
                    }
                }
                if (errorCode == TM_ENOERROR)
/* Change allowed so far */
                {
                    if (nextHopMtu == 0)
/*
 * Router not implementing RFC 1191 (not setting the next hop MTU field).
 * We need to estimate the next lower Path MTU to try.
 */
                    {
/*
 * From RFC 1191:
 * The ICMP Destination Unreachable message, contains the IP header
 * of the original datagram, which contains the Total length of the
 * datagram that was too big to be forwarded without fragmentation.
 * Since this Total Length may be less than the current
 * PMTU estimate, but is nonetheless larger than the actual PMTU, it may
 * be a good input to the method for choosing the next PMTU estimate.
 */
                        tm_ntohs(iphPtr->iphTotalLength, oldMtu);
#ifdef TM_LINT
LINT_UNINIT_SYM_BEGIN(oldMtu)
#endif/* TM_LINT */
                        if (oldMtu > rteMtu)
#ifdef TM_LINT
LINT_UNINIT_SYM_END(oldMtu)
#endif/* TM_LINT */
                        {
/*
 * RFC 1191:
 * Note: routers based on implementations derived from 4.2BSD
 * Unix send an incorrect value for the Total Length of the
 * original IP datagram.  The value sent by these routers is the
 * sum of the original Total Length and the original Header
 * Length (expressed in octets).  Since it is impossible for the
 * host receiving such a Datagram Too Big message to know if it
 * sent by one of these routers, the host must be conservative
 * and assume that it is.  If the Total Length field returned is
 * not less than the current PMTU estimate, it must be reduced by
 * 4 times the value of the returned Header Length field.
 */
                            oldIpHdrLength =
                                            tm_ip_hdr_len(iphPtr->iphVersLen);
                            oldIpHdrLength = (tt16Bit)(4 * oldIpHdrLength);
                            if (oldMtu > oldIpHdrLength)
                            {
                                oldMtu = (tt16Bit)(oldMtu - oldIpHdrLength);
                            }
                            else
                            {
/*
 * Information from the ICMP error message cannot be trusted. Use the
 * cache value.
 */
                                oldMtu = rteMtu;
                            }
                        }
                        nextHopMtu = tfRtPickNextPlateauMtu( oldMtu,
                                                             TM_PMTU_LOWER );
                    }
                    if (nextHopMtu < TM_PMTU_MINIMUM)
/* Our minimum PMTU is set at 296 bytes */
                    {
                        nextHopMtu = TM_PMTU_MINIMUM;
/*
 * Do not try to increase the Path MTU at the route timeout.
 * Packets are fragmented even with our smallest possible MTU.
 * When the route timeout, we will switch to the non host route, and
 * retry the path MTU discovery starting at the device IP MTU.
 */
                        flags =   TM_RTE_INDIRECT | TM_RTE_PMTU_DISC
                                | TM_RTE_NO_PMTU_DISC;
                    }
                    if (nextHopMtu >= rteMtu)
/*
 * RFC 1191
 * Do not increase MTU beyond our previously cached entry,
 * as a result of a don't fragment error
 */
                    {
/* No MTU change */
                        nextHopMtu = rteMtu;
                        if ( flags == (TM_RTE_INDIRECT | TM_RTE_PMTU_DISC) )
/*
 * If we are not changing the flags either, then there is no need to
 * add/replace the routing entry.
 */
                        {
                            errorCode = TM_EPERM;
                        }
                    }
                }
            }
            if (errorCode == TM_ENOERROR)
/*
 * No error if command was from the user, or there was no host entry with
 * PATH MTU disabled.
 */
            {
                errorCode = tfRtAddPathMtuEntry(rtePtr, ipAddress, timeout,
                                                flags, nextHopMtu);
            }
        }
        else
        {
            errorCode = TM_EPERM;
        }
    }
    else
    {
/* No routing entry found for destination IP address */
        errorCode = TM_EHOSTUNREACH;
    }
/* UNLOCK the tree to release access to the routing table */
    tm_call_unlock(&tm_context(tvRtTreeLock));
    return errorCode;
}
#endif /* TM_PMTU_DISC */

/*
 * tfRtRedirect() Function description
 * Called by ICMP when a redirect has been received 
 * 1. Check that 'gateway' is on the same connected (sub-net) through
 *    which the redirect arrived (netMatch on 'devPtr'/'mhomeIndex'),
 *    and that it is not our own IP address.
 *    (otherwise we silently ignore the redirect) (RFC 1122)
 * 2. Lock the tree, and get current routing entry for 'destIpAddr'.
 * 3. Check that 'srcIpAddr' is valid source for the Redirect (it should be
 *    the current first-hop gateway for 'destIpAddr', information that we
 *    get from the current routing entry)) ( otherwise we silently ignore
 *    the redirect) (RFC 1122)
 * 4. Delete current routing entry only if it is a host route (only
 *    delete host route, i.e DO NOT DELETE NETWORK ROUTE!)
 *    (RFC 1122).
 * 5. Add new entry with new 'gateway' using the host netmask
 *    (all ones). (Need to unlock since tfRtLockAdd() locks/unlocks the tree.)
 * 6. Unlock the tree, if not done in step 5.
 *
 * Parameters:
 * devPtr      Interface through which the redirect came
 * mhomeIndex  Interface multi home index through which the redirect came
 * destIpAddr  Original destination IP address that caused the redirect
 * gateway     New gateway to use for the redirect
 * srcIpAddr   source of the redirect.
 *
 * No return value
 */
void tfRtRedirect ( ttDeviceEntryPtr devPtr,
                    tt8Bit           mhomeIndex,
                    ttIpAddress      destIpAddr,
                    ttIpAddress      gateway,
                    ttIpAddress      srcIpAddr )
{
    ttIpAddress         intfIpAddr;
    ttIpAddress         intfNetMask;
    ttRteHostGwayUnion  gwayUnion;
    ttRteEntryPtr       rtePtr;
#ifndef TM_SINGLE_INTERFACE_HOME
    ttDeviceEntryPtr    anyDevPtr;
    tt8Bit              anyMhomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
/*
 * 1. Check that 'gateway' is on the same connected (sub-net) through
 *    which the redirect arrived (netMatch on 'devPtr'/'mhomeIndex'),
 *    and that it is not our own IP address.
 *    (otherwise we silently ignore the redirect) (RFC 1122)
 */
    tm_ip_copy(tm_ip_dev_addr(devPtr, mhomeIndex), intfIpAddr);
    tm_ip_copy(tm_ip_dev_mask(devPtr, mhomeIndex), intfNetMask);
    if (    tm_ip_net_match(gateway, intfIpAddr, intfNetMask)
         && !tm_ip_match(gateway, intfIpAddr) )
    {
/* 2. LOCK the tree, and get current routing entry for 'destIpAddr'. */
        tm_call_lock_wait(&tm_context(tvRtTreeLock));
        rtePtr = tfRtFind(destIpAddr);
        if (rtePtr != TM_RTE_NULL_PTR)
        {
/*
 * 3. Check that 'srcIpAddr' is valid source for the Redirect (it should be
 *    the current first-hop gateway for 'destIpAddr', information that we
 *    get from the current routing entry)) ( otherwise we silently ignore
 *    the redirect) (RFC 1122)
 */
            if (    tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_INDIRECT)
                 && tm_ip_match(rtePtr->rteGSGateway, srcIpAddr)

#ifndef TM_SINGLE_INTERFACE_HOME
                 && rtePtr->rteMhomeIndex == mhomeIndex
#endif /* TM_SINGLE_INTERFACE_HOME */
                 && rtePtr->rteDevPtr == devPtr)
            {
#ifndef TM_SINGLE_INTERFACE_HOME
/* Check that gateway is not one of our own IP address on another interface */
                anyDevPtr = tfIfaceMatch( gateway,
                                          tfMhomeAddrMatch,
                                          &anyMhomeIndex );
                if ( anyDevPtr == (ttDeviceEntryPtr)0 )
#endif /* TM_SINGLE_INTERFACE_HOME */
                {
                    if ( tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                                TM_RTE2_HOST | TM_RTE2_UP ) )
/*
 * 4. Delete current routing entry only if it is a host route (only
 *    delete host route, i.e DO NOT DELETE NETWORK ROUTE!)
 *    (RFC 1122). Note that we delete, and do not modify the existing routing
 *    entry, since individual routing entries are never locked.
 */
                    {
                        tfRtRemoveEntry(rtePtr);
                    }
/*
 * 5. Add new entry with new 'gateway' using the host netmask
 *    (all ones). tfRtLockAdd() should not lock/unlock the tree.
 */
                    tm_bzero((ttVoidPtr)&gwayUnion, sizeof(ttRteHostGwayUnion));
                    tm_ip_copy(gateway, gwayUnion.GSGateway);
                    (void)tfRtLockAdd(devPtr, destIpAddr, TM_IP_HOST_MASK,
                                      &gwayUnion, mhomeIndex, 1,
                                      tm_context(tvRtTimeout),
                                      TM_RTE_INDIRECT|TM_RTE_REDIRECT,
/* no need to lock */
                                      TM_8BIT_ZERO);
                }
            } /* source IP address is valid for redirect */
        } /* Destination in routing table */
/* UNLOCK the tree to release access to the routing table */
        tm_call_unlock(&tm_context(tvRtTreeLock));
    } /* netMatch of gateway */
}


/*
 * tfRtRip description
 * Called by tfRipRecvCB when an incoming RIP response arrives.
 * 1. LOCK the tree to obtain exclusive access to the routing table
 * 2. Check wheter we have already a route for this destination/mask
 * 3. Do not overwrite a route created by local user.
 * 4. If the existing route has same gateway, update the TTL, metrics,
 *    and if metrics is Infinity, remove entry from the routing tree.
 * 5. If the existing route does not have the same gateway, replace the
 *    route only if metrics is lower. If metrics is the same, replace only
 *    if timeout of the current route is at least halfway to the expiration
 *    point.
 * To remove, add, or replace an entry, the local variables needRemoveEntry,
 * and needAddEntry are used; replace is achieved by setting both
 * needRemoveEntry, and needAddEntry.
 * If needRemoveEntry is set, the current routing entry is removed.
 * If needAddEntry is set, the new route is added. 
 *
 * Parameters      description
 * devPtr:         device for the route
 * mHomeIndex:     multihome index for the route
 * destIpAddr:     destination Ip address
 * destNetMask:    destination network address
 * nextHop:        gateway IP address for the route
 * metrics:        number of hops to destination
 * routeTag:       Rip route tag
 *
 * Return value:
 * no return
 */
void tfRtRip ( ttDeviceEntryPtr devPtr, tt8Bit mhomeIndex,
               ttIpAddress destIpAddr, ttIpAddress destNetMask,
               ttIpAddress nextHop, int metrics, ttIpAddress routeTag )
{
    ttRteEntryPtr       rtePtr;
    ttRteHostGwayUnion  gwayUnion;
    tt16Bit             creator;
    tt8Bit              needAddEntry;
    tt8Bit              needRemoveEntry;

/* LOCK the tree to obtain exclusive access to the routing table */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));
/* Do we have an entry for this destination/mask */
    rtePtr = tfRtFindIpAddrIpNet(destIpAddr, destNetMask);
    needAddEntry = TM_8BIT_ZERO;
    needRemoveEntry = TM_8BIT_ZERO;
    if (rtePtr != TM_RTE_NULL_PTR)
/* If route already exists */
    {
/* Get route creator */
        creator = (tt16Bit)(rtePtr->rteFlags & TM_RTE_CREATE_MASK);
        if (creator >= TM_RTE_RIP)
/* If route creator is not local or static */
        {
/*
 * RFC 1058:
 * If there is an existing route, first compare gateways.
 */
            if ( tm_ip_match(nextHop, rtePtr->rteGSGateway) )
            {
/*
 * RFC 1058:
 * If this datagram is from the same gateway as the existing route,
 * reinitialize the timeout.
 */
                rtePtr->rteTtl = tm_context(tvRtTimeout);
/*
 * RFC 1058:
 * same gateway and different metrics: update timeout. update metrics
 */
                rtePtr->rteHops = (tt32Bit)metrics;
/*
 * RFC 1058:
 * If the new metric is 16 (infinity), this starts the process for
 * deleting the route.  The route is no longer used for routing packets.
 * REVNOTE: we just remove the routing entry, we will not start a deletion
 * process since we are just a listener.
 */
                if ( metrics == TM_RIP_INF_METRIC )
                {
                    needRemoveEntry = TM_8BIT_YES;
                }
            }
            else
            {
/*
 * RFC1058:
 * Route is from a different gateway. Only replace the route if metrics
 * is lower
 */
                if ( (tt32Bit)metrics < rtePtr->rteHops )
                {
                    needRemoveEntry = TM_8BIT_YES;
                    needAddEntry = TM_8BIT_YES;
                }
/* RFC 1058:
 * If the new metric is the same as the old one, it is simplest to do
 * nothing further (beyond reinitializing the timeout, as specified
 * above).  However, the 4BSD routed uses an additional heuristic here.
 * Normally, it is senseless to change to a route with the same metric
 * as the existing route but a different gateway.  If the existing route
 * is showing signs of timing out, though, it may be better to switch to
 * an equally-good alternative route immediately, rather than waiting
 * for the timeout to happen.  (See section 3.3 for a discussion of
 * timeouts.)  Therefore, if the new metric is the same as the old one,
 * routed looks at the timeout for the existing route.  If it is at
 * least halfway to the expiration point, routed switches to the new
 * route.  That is, the gateway is changed to the source of the current
 * message.  This heuristic is optional.
 */
                else
                {
                    if ( (tt32Bit)metrics == rtePtr->rteHops )
/* If same metrics */
                    {
                        if ( rtePtr->rteTtl < (tm_context(tvRtTimeout)/2) )
/* If the timeout is at least halfway to the expiration point */
                        {
                            needRemoveEntry = TM_8BIT_YES;
                            needAddEntry = TM_8BIT_YES;
                        }
                    }
                }
            }
        } /* if (creator >= TM_RTE_RIP) */
    }
    else
    {
        if ( metrics != TM_RIP_INF_METRIC )
        {
            needAddEntry = TM_8BIT_YES;
        }
    }
    if ( needRemoveEntry != TM_8BIT_ZERO )
    {
        tfRtRemoveEntry(rtePtr);
    }
    if ( needAddEntry != TM_8BIT_ZERO )
    {
        tm_bzero((ttVoidPtr)&gwayUnion, sizeof(ttRteHostGwayUnion));
        tm_ip_copy(nextHop, gwayUnion.GSGateway);
        tm_ip_copy(routeTag, gwayUnion.GSTag);
        (void)tfRtLockAdd(devPtr, destIpAddr, destNetMask,
                          &gwayUnion, mhomeIndex, metrics,
                          tm_context(tvRtTimeout),
                          TM_RTE_INDIRECT|TM_RTE_RIP, TM_8BIT_ZERO);
    }
   tm_call_unlock(&tm_context(tvRtTreeLock));
}


/*
 * Static functions
 */

/*
 * Route Arp timer. Fired every tvArpResolution (60 seconds) to check on a
 * route Arp entry. Need to lock the tree to prevent insertion of a
 * new ARP entry, while we are walking down the list.
 * If timer expires, reset the mapping
 */
static void tfRtArpTimer (ttVoidPtr voidPtr)
{
    (void)tfRtTreeWalk(tfRtArpAgeEntry, voidPtr, TM_8BIT_YES);
    return;
}

/*
 * Walk down the tree and age all RIP and Indirect routes.
 *
 * We call the walk down tree routing, passing the function
 * tfRtAgeEntry() as a parameter, which will be called for each
 * leaf, with the corresponding routing entry as a parameter.
 */
static void tfRtTimer (ttVoidPtr voidPtr)
{
    (void)tfRtTreeWalk(tfRtAgeEntry, voidPtr, TM_8BIT_YES);
    return;
}

/*
 * tfRtTreeWalk function description:
 * Walk down the tree, and for each reached leaf call the routing entry
 * processing function. We stop when we have walked down the whole tree,
 * or when the processing function returns with no error.
 *
 * 1) We try and find the leftmost leaf first
 * 2) Then in a loop, we get the next leaf from the tree (see
 *    tm_rt_get_next_leaf() for details, and process the
 *    current leaf and its duplicates while the next leaf is not the
 *    rightmost root leaf.
 *
 * Algorithm to process the current leaf and its duplicates:
 * In a loop, we get the next duplicate, and call the processing function
 * passing the routing entry corresponding to the current leaf,
 * while there is a next duplicate.
 *
 *
 * In both loops, care is taken to compute the next leaf, before processing
 * the current leaf since current leaf might be removed from the tree.
 *
 */
int tfRtTreeWalk ( ttIntRtFuncPtr processRtePtr, ttVoidPtr voidPtr,
                   tt8Bit         needLock )
{
    ttRtRadixNodePtr    nodePtr;
    ttRtRadixNodePtr    nextPtr;
    ttRtRadixNodePtr    nextDupPtr;
    int                 errorCode;

#ifdef TM_LOCK_NEEDED
    if (needLock != TM_8BIT_ZERO)
    {
/* LOCK the tree to obtain exclusive access to the routing table */
        tm_call_lock_wait(&tm_context(tvRtTreeLock));
    }
#else
    needLock = needLock;
#endif /* TM_LOCK_NEEDED */
/* start at root of the tree */
    nodePtr = tm_context(tvRtTreeHeadPtr);
/* Go all the way to the left. Starting leaf to check */
    tm_rt_tree_leftmost_leaf(nodePtr);
#ifdef TM_ERROR_CHECKING
    tm_rt_check_null_leaf(nodePtr); /* check that the leaf is non null */
#endif /* TM_ERROR_CHECKING */
    nextPtr = nodePtr; /* starting point to search next leaf */
    errorCode = TM_ENOENT;
    do
    {
/* Get next leaf to check */
        tm_rt_tree_next_leaf(nextPtr);
#ifdef TM_ERROR_CHECKING
        tm_rt_check_null_leaf(nextPtr); /* check that the leaf is non null */
#endif /* TM_ERROR_CHECKING */
/* process the current leaf nodePtr and its duplicates */
        nextDupPtr = nodePtr; /* starting point of duplicate search */
        do
        {
/* compute the next duplicate since currrent leaf could be removed */
            nextDupPtr = tm_rt_next_dup(nextDupPtr);
/* process current leaf/duplicate nodePtr (root nodes are not leaves) */
            if ( tm_16bit_bits_not_set(nodePtr->rtnFlags, TM_RTN_ROOT) )
            {
#ifdef TM_ERROR_CHECKING
                if ( (tm_rt_leaf_to_rte(nodePtr))->rteOwnerCount == 0 )
                {
                    tfKernelError("tfRtTreeWalk", "Corrupted Patricia tree");
                }
#endif /* TM_ERROR_CHECKING */
                errorCode = (*processRtePtr)( tm_rt_leaf_to_rte(nodePtr),
                                              voidPtr );
                if (errorCode == TM_ENOERROR)
                {
                    goto treeWalkExit;
                }
            }
/* process next duplicate */
            nodePtr = nextDupPtr;
        }
        while (nodePtr != TM_RADIX_NULL_PTR);
/* end of processing the current leaf and its duplicates */
/* process the next leaf. Save pointer to reached leaf */
        nodePtr = nextPtr;
/* We are done when we have reached the rightmost root leaf */
    }
    while ( tm_16bit_bits_not_set(nodePtr->rtnFlags, TM_RTN_ROOT) );
treeWalkExit:
#ifdef TM_LOCK_NEEDED
    if (needLock != TM_8BIT_ZERO)
    {
/* UNLOCK the tree to release access to the routing table */
        tm_call_unlock(&tm_context(tvRtTreeLock));
    }
#endif /* TM_LOCK_NEEDED */
    return errorCode;
}


/*
 * Algorithm to age the passed routing entry:
 * It routing entry is a REDIRECT or RIP routing entry, or SNMP routing
 * entry, or router discovery, path MTU discovery entry we
 * decrease the routing entry TTL by 1, and if it reaches zero for a
 * non path MTU discovery entry, we remove the entry. If the entry is a
 * Path MTU discovery entry (TM_RTE_PMTU_DISC set, and TM_RTE_NO_PMTU_DISC
 * not set, and it reaches zero, try and pick the next plateau MTU value.
 * If there is a next plateau MTU, and it is not bigger than the device
 * MTU, then add a new host entry with a 2 minutes timeout, otherwise
 * remove the entry.
 */
static int tfRtAgeEntry (ttRteEntryPtr rtePtr, ttVoidPtr voidPtr)
{
#ifdef TM_PMTU_DISC
   tt16Bit  nextMtu;
   tt8Bit   needRemoveEntry;
#endif /* TM_PMTU_DISC */

/* Unused Parameter */
    voidPtr=voidPtr;
    if ( tm_16bit_one_bit_set( rtePtr->rteFlags, TM_RTE_DYNAMIC) )
/* RIP, Router Discovery, Path MTU discovery, or REDIRECT gateway entry */
    {
        if ( rtePtr->rteTtl != TM_RTE_INF )
        {
/* decrease time to live */
            if ( rtePtr->rteTtl > tm_context(tvRtTimerResolution) )
            {
                rtePtr->rteTtl -= tm_context(tvRtTimerResolution);
            }
            else
            {
/* if zero remove entry */
#ifdef TM_PMTU_DISC
                needRemoveEntry = TM_8BIT_YES;
                if (    tm_16bit_one_bit_set(rtePtr->rteFlags,
                                             TM_RTE_PMTU_DISC)
                     && tm_16bit_bits_not_set(rtePtr->rteFlags,
                                             TM_RTE_NO_PMTU_DISC) )
/*
 * If entry is path MTU discovery, and Path MTU discovery is allowed.
 */
                {
                    nextMtu = tfRtPickNextPlateauMtu( rtePtr->rteMtu,
                                                      TM_PMTU_HIGHER );
                    if (    (nextMtu != 0)
/* PATH MTU Maximum not reached */
                         && (nextMtu <= rtePtr->rteDevPtr->devMtu) )
/* and Next MTU does not exceed our interface MTU */
                    {
/* Enter new entry with bigger MTU */
                        (void)tfRtAddPathMtuEntry(
                                            rtePtr,
                                            rtePtr->rteDest,
/*
 * Our Path MTU discovery timed out. Attempt a larger MTU with a 2 minutes
 * timeout
 */
                                            tm_context(tvRtLargerMtuTimeout),
                                              TM_RTE_INDIRECT
                                            | TM_RTE_PMTU_DISC,
                                            nextMtu);
/* Entry has been replaced, do not remove it */
                        needRemoveEntry = TM_8BIT_ZERO;
                    }
                }
                if (needRemoveEntry != TM_8BIT_ZERO)
#endif /* TM_PMTU_DISC */
                {
/* if zero remove entry */
                    tfRtRemoveEntry(rtePtr);
                }
            }
        }
    }
    return TM_ENOENT; /* ask for next entry */
}

/*
 * Function called from tfRtTreeWalk.
 * If the passed routing entry pointer parameter is an ARP entry, or
 * cloned MULTICAST mapping entry, age it.
 * If timeout has expired remove the entry from the tree.
 */
static int tfRtArpAgeEntry (ttRteEntryPtr rtePtr, ttVoidPtr voidPtr)
{
    voidPtr = voidPtr; /* avoid compiler warning */

/* If valid host cloned entry, ( ARP/multicast/broadcast mapping entry): */
    if (    tm_16bit_one_bit_set( rtePtr->rteFlags, TM_RTE_CLONED )
         && tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                   TM_RTE2_HOST | TM_RTE2_UP )
         && ( rtePtr->rteTtl != TM_RTE_INF ) )
    {
        if ( rtePtr->rteTtl > tm_context(tvArpResolution) )
/* Decrease time to live by ARP resolution (60000 milliseconds) */
        {
            rtePtr->rteTtl -= tm_context(tvArpResolution);
            if (rtePtr->rteTtl <= tm_context(tvArpResolution))
/* If ARP entry time to live was <= 2 * tvArpResolution */
            {
/* Indicate that ARP entry should be refreshed */
                rtePtr->rteRefresh = TM_8BIT_YES;
            }
        }
        else
        {
            tfRtArpDelByRte(rtePtr);
        }
    }
    return TM_ENOENT;
}

/*
 * If rtePtr is an ARP entry not being resolved and not being referenced
 * by another pointer, or a multicast mapping entry, check whether its TTL
 * is less than the current used ARP entry if any (stored in
 * leastUsedRtePtrPtr). It if is less, or there was none stored in
 * leastUsedRtePtrPtr, store it in leastUsedRtePtrPtr.
 */
static int tfRtArpGetLeastUsed ( ttRteEntryPtr rtePtr,
                                 ttVoidPtr leastUsedRtePtrPtr )
{
    ttRteEntryPtr leastUsedRtePtr;

    leastUsedRtePtr = *((ttRteEntryPtr *)leastUsedRtePtrPtr);
    if (   tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                  TM_RTE2_HOST | TM_RTE2_UP )
/* If ARP/MCAST/BCAST mapping entry */
        && tm_16bit_one_bit_set( rtePtr->rteFlags, TM_RTE_CLONED )
/* and not being resolved, and not being static */
        && ( rtePtr->rteTtl != TM_RTE_INF )
/* and nobody points to it */
        && ( rtePtr->rteOwnerCount == 1 ) )
    {
        if (    ( leastUsedRtePtr == TM_RTE_NULL_PTR )
             || ( rtePtr->rteTtl < leastUsedRtePtr->rteTtl ) )
        {
            *((ttRteEntryPtr *)leastUsedRtePtrPtr) = rtePtr;
        }
    }
    return TM_ENOENT;
}

/*
 * Remove any entry using device/multihome index of routing entry voidPtr
 */
static int tfRtRemObs (ttRteEntryPtr rtePtr, ttVoidPtr voidPtr)
{
#define lRtePtr ((ttRteEntryPtr)voidPtr)

    if (    ( rtePtr != lRtePtr )
         && ( rtePtr->rteDevPtr == lRtePtr->rteDevPtr )
         && ( rtePtr->rteMhomeIndex == lRtePtr->rteMhomeIndex ) )
    {
        tfRtRemoveEntry(rtePtr);
    }
/* ask for the next entry. We need to check the whole tree */
    return TM_ENOENT;
#undef lRtePtr
}

/*
 * Find an entry in the routing table for the destination IP address
 * This function is called after exclusive access to the routing
 * table has been obtained.
 * Based on the passed destination IP address passed, we scan the routing
 * table to find the best match.
 * 1) We first go down the tree, and when we reach a leaf check  for a
 * host/network match.
 * 2) If this fails we check for a network match on the duplicate keys of
 * the leaf
 * 3) If this fails too, we backtrack up the tree until we find a network
 * match.
 * 4) We return a pointer to a tree leaf on success, null pointer
 * otherwise. Note that since a tree leaf is the first structure of a
 * routing entry, the tree leaf pointer is also a routing entry pointer.
 * Parameter:
 *   Destination Ip address for which we want to obtain a routing table
 *   entry pointer.
 * Return values:
 *   Routing entry pointer on success
 *   Null routing entry pointer otherwise.
 */
static ttRteEntryPtr tfRtFind (ttIpAddress destIpAddr)
{
    ttRtRadixNodePtr      nodePtr;
    ttRtRadixNodePtr      leafPtr;
    ttRteEntryPtr         foundRtePtr;
#ifdef TM_TRY_BIT_OFFSET
    ttIpAddress           bittest;
    tt16Bit               bits;
#endif /* TM_TRY_BIT_OFFSET */
/*    ttIpAddress       mask, nKey;*/
 
    foundRtePtr = (ttRteEntryPtr)0; /* assume not found */
/* Start at head of tree */
    nodePtr = tm_context(tvRtTreeHeadPtr);
/* Go down the tree until we reach a leaf. nodePtr changed to a leaf */
    tm_rt_tree_search(nodePtr, destIpAddr);
#ifdef TM_ERROR_CHECKING
    tm_rt_check_null_leaf(nodePtr); /* check that the leaf is non null */
#endif /* TM_ERROR_CHECKING */
/*
 * We have now reached a leaf. Check for host or network match. Note that
 * we check for network match on the first leaf of the chain of duplicate
 * keys, but this would yield the host match as well since the most
 * specific route (host) would be first and would match that way (mask
 * all one's).
 */
    if (tm_ip_net_match(nodePtr->rtnLSKey, destIpAddr, nodePtr->rtnLSMask))
    {
/*
 * Were we asked for the default entry? If so, make sure we point to it.
 * (If there is no default entry, next duplicate is NULL, and we will
 * return a null pointer (no match).) Note that this check will also
 * return a null pointer, in case the user had requested a route to
 * limited broadcast address.
 */
        if (tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_ROOT))
        {
             nodePtr = tm_rt_next_dup(nodePtr);
        }
        foundRtePtr = tm_rt_leaf_to_rte(nodePtr);
        goto rtFindExit;
     }
/*
 * No host match. Let us check for other network matches. First check through
 * all duplicate keys of the leaf we are at (network routes).
 */
#ifdef TM_TRY_BIT_OFFSET
/* a bit more work here.
 *
 * bittest temp var, bits var arg. Other parameters unchanged. Result
 * stored in bits.
 */
    tm_rt_bit_offset(nodePtr->rtnLSkey, destIpAddr, bittest, bits);
#endif /* TM_TRY_BIT_OFFSET */
/* save nodePtr, use leafPtr to go down the list of duplicates */
    leafPtr = tm_rt_next_dup(nodePtr);
    while (leafPtr != TM_RADIX_NULL_PTR)
    {
/* Network portion of addresses match ? */
#ifdef TM_TRY_BIT_OFFSET
/* less work here */
        if (bits >= tm_rt_mask_len(leafPtr)) /* matching bits cover netmask */
#else /* TM_TRY_BIT_OFFSET */
        if ( tm_ip_net_match( leafPtr->rtnLSKey, destIpAddr,
                              leafPtr->rtnLSMask ) )
#endif /* TM_TRY_BIT_OFFSET */
        {
            foundRtePtr = tm_rt_leaf_to_rte(leafPtr);
            goto rtFindExit;
        }
        leafPtr = tm_rt_next_dup(leafPtr); /* get duplicate key leaf */
    }
/*
 * No match yet. Backup up the tree for network matches until we
 * find a network match or we reach the root
 */
    do {
/* Back up the tree. nodePtr moves up the tree */
       nodePtr = tm_rt_parent(nodePtr);
/* Check list of non host route entries for the subtree */
/* leafPtr is used to go down the linked list of network leaves */
       leafPtr = tm_rt_next_net(nodePtr);
       while (leafPtr != TM_RADIX_NULL_PTR)
       {
/* Check for a network match */
#ifdef TM_TRY_BIT_OFFSET
/* matching bits cover netmask (less work here) */
            if (bits >= tm_rt_mask_len(leafPtr))
#else /* TM_TRY_BIT_OFFSET */
            if ( tm_ip_net_match( destIpAddr, leafPtr->rtnLSKey,
                                  leafPtr->rtnLSMask ) )
            {
                foundRtePtr = tm_rt_leaf_to_rte(leafPtr);
                goto rtFindExit;
            }
#endif /* TM_TRY_BIT_OFFSET */
/* next non host leaf to check for this subtree */
            leafPtr = tm_rt_next_net(leafPtr);
        }
    }
    while (nodePtr != tm_context(tvRtTreeHeadPtr));
rtFindExit:
    return foundRtePtr;
}

/*
 * Called by tfRtLockAdd(), tfRtGet(), to insert a routing entry to
 * the Patricia tree
 * 1) Initialize the routing entry with passed parameters
 * 2) If there is already an entry for ipAddr/Netmask, if local remove it
 *    otherwise return error.
 * 3) Add the entry to the tree
 * 4) If indirect entry, add ARP router entry for the gateway and point to it.
 *
 * Parameters
 * rtePtr: new routing entry to be initialized and inserted.
 * devPtr: device for the route 
 * ipAddr: Destination Ip address 
 * netMask: destination network address 
 * mhomeIndex: multihome index for local routes
 * gateway: Gateway IP address for non local routes, interface IP address
 *          for local routes.
 * hops: number of hops to destination (0 for local route)
 * ttl: Time to live for the route entry
 * flags: flag to indicate creator local/static/redirect/RIP, host route etc.
 *
 * Return value:
 * O on success
 * TM_?, when
 */

static int tfRtAddEntry (
    ttRtRadixNodePtr        nodePtr, /* Node to start the search at */
    ttRteEntryPtr           rtePtr, /* new routing entry */
    ttDeviceEntryPtr        devPtr, /* device for the route */
    ttIpAddress             ipAddr, /* Destination Ip address */
    ttIpAddress             netMask, /* destination network address */
/* Gateway for non local routes, interface IP address for local routes, etc. */
    ttRteHostGwayUnionPtr   hostGwayUnionPtr,
/* multihome index for local routes */
    tt8Bit                  mhomeIndex,
    int                     hops, /* metrics for non local routes */
    tt32Bit                 ttl,
/* flag to indicate creator local/static/redirect/RIP */
    tt16Bit                 flags )
{
        ttRtRadixNodePtr    leafPtr; /* leaf node to be inserted */
        ttRtRadixNodePtr    intNodePtr; /* internal node to be inserted */
        ttRtRadixNodePtr    parentPtr; /* temporary */
        ttRtRadixNodePtr    nextPtr; /* temporary */
        ttRtRadixNodePtr    nextTempPtr; /* temporary */
        ttRteEntryPtr       oRtePtr; /* temporary */
        tt16Bit             keyBits; /* bitoffset for internal node */
        tt16Bit             maskBits; /* bitoffset for leaf */
        tt16Bit             maskLength; /* temporary */
auto    ttIpAddress         bittest; /* temporary */
auto    int                 errorCode;


    errorCode = TM_ENOERROR;
    tm_ip_copy(TM_IP_ZERO, bittest);
/*
 * Compute the key IP address. We need to mask the given IP address
 * with the network mask for local addition (tfConfigInterface), and also
 * for static route, in case the user did not do it properly.
 */
    ipAddr = tm_ip_net(ipAddr, netMask);
/*
 * Check whether this network IP address/network mask is already in the
 * routing table
 */
    oRtePtr = tfRtFindIpAddrIpNet(ipAddr, netMask);
    if (oRtePtr != TM_RTE_NULL_PTR)
    {
/* Remove any existing routing entry for our local route */
        if (tm_16bit_one_bit_set(flags, TM_RTE_LOCAL))
        {
/*
 * If the new local route entry is on the same interface as the old local
 * route entry, then don't remove the old one
 */
            if (    (oRtePtr->rteDevPtr != devPtr)
                 || tm_16bit_bits_not_set(oRtePtr->rteFlags, TM_RTE_LOCAL) )
            {
                tfRtRemoveEntry(oRtePtr);
            }
            else
            {
                errorCode = TM_EALREADY;
                goto rtAddEntryExit;
            }
        }
        else
        {
/* If creator is same, just update the ttl */
            if ((tt16Bit)(oRtePtr->rteFlags & TM_RTE_CREATE_MASK) == flags)
            {
                oRtePtr->rteTtl = ttl;
            }
/* Do not allow the user to add a static route without removing it first */
            errorCode = TM_EALREADY;
            goto rtAddEntryExit;
        }
    }
    if (    tm_16bit_one_bit_set( flags, TM_RTE_DYNAMIC)
/* RIP, Router Discovery, or REDIRECT gateway entry */
         && (tm_context(tvRtEntriesCount) >= tm_context(tvRtMaxEntries)) )
    {
#ifdef TM_SNMP_MIB
/*
 * Number of routing entries which were chosen to be
 * discarded even though they are valid.
 */
        tm_context(tvIpData).ipRoutingDiscards++;
#endif /* TM_SNMP_MIB */
        errorCode = TM_ENOBUFS;
        goto rtAddEntryExit;
    }
/* Initialize the routing entry with passed parameters */
    rtePtr->rteMhomeIndex = mhomeIndex;
    rtePtr->rteDevPtr = devPtr;
/*
 * No need to add to device owner count, since device will delete
 * routing entry first.
 */
    rtePtr->rteHops = (tt32Bit)hops;
/* gateway/tag, or interface IP address, or Ethernet address */
    tm_bcopy( hostGwayUnionPtr, &rtePtr->rteHostGwayUnion,
              sizeof(ttRteHostGwayUnion) );
    rtePtr->rteMtu = devPtr->devMtu;
    rtePtr->rteTtl = ttl;
/* for the time being, we only use clones with local routes */
    if (tm_16bit_one_bit_set(flags, TM_RTE_CLONE))
    {
        tm_ip_copy(TM_IP_ALL_ONES, rtePtr->rteCloneMask);
    }
/* Pointers to leaf node and internal node of routing entry */
    leafPtr = &rtePtr->rteLeafNode;
    intNodePtr = &rtePtr->rteInternalNode;
#ifdef TM_RT_ERROR_PARAM
/* Compute the length of the network mask.*/
    tm_rt_len_mask_err(netMask, maskBits, &errorCode);
#else /* TM_RT_ERROR_PARAM */
    tm_rt_len_mask_err(netMask, maskBits, bittest);
#endif /* TM_RT_ERROR_PARAM */
/* Leaf node initialization. We store the key and network mask */
    tm_rt_mask_len(leafPtr) = maskBits; /* length of netmask */
    tm_ip_copy(ipAddr, leafPtr->rtnLSKey);
    tm_ip_copy(netMask, leafPtr->rtnLSMask);
/* End of routing entry Initialization */
/* Add a brand new entry */
    {
/* start the search at nodePtr. Key is ipAddr. Network mask is netMask */
/* search down the tree until we find a leaf */
        tm_rt_tree_search(nodePtr, ipAddr);
#ifdef TM_ERROR_CHECKING
        tm_rt_check_null_leaf(nodePtr);
#endif /* TM_ERROR_CHECKING */
/* check whether we have duplicate key */
        if (tm_ip_match(nodePtr->rtnLSKey, ipAddr))
        {
/*
 * Duplicate key. insert LeafPtr in list of duplicate keys, sorted
 * by decreasing length of masks. If entry is already in, return error.
 */
            if (    (tm_rt_mask_len(nodePtr) > maskBits)
                 || (tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_ROOT)) )
            {
/*
 * Entry has a shorter mask or is default; insert inside the list of
 * duplicates
 */
/*
 * keep nodePtr as pointer to head of duplicate list. Use parentPtr, and
 * nextPtr to move pointers around.
 */
                parentPtr = nodePtr;
                nextPtr = tm_rt_next_dup(parentPtr);
                while (nextPtr != TM_RADIX_NULL_PTR)
                {
/* Insert leaf with the longest masks first */
                    if ( tm_rt_mask_len(nextPtr) < maskBits )
                    {
/* insert leafPtr before nextPtr  (next previous is leafPtr) */
                        tm_rt_prev_dup(nextPtr) = leafPtr;
                        break;
                    }
/* if routing entry already in (duplicate key with same mask), return error */
                    if ( tm_rt_same_mask(nextPtr, maskBits, netMask) )
                    {
                        errorCode = TM_EALREADY;
                        goto rtAddEntryExit;
                    }
/* Since this is not a circular list we need to keep track of the parent */
                    parentPtr = nextPtr;
                    nextPtr = tm_rt_next_dup(parentPtr);
                }
/*
 * insert leafPtr between parentPtr and nextPtr (next three macros)
 */
                tm_rt_next_dup(leafPtr) = nextPtr; /* leaf next is nextPtr */
/* leaf previous is parentPtr */
                tm_rt_prev_dup(leafPtr) = parentPtr;
/* parent next is leafPtr */
                tm_rt_next_dup(parentPtr) = leafPtr;
/* nodePtr point to head of list of duplicates */
            }
            else
            { 
/*
 * Leaf has a longer mask than or same mask as the current head and is not
 * root
 */
                if ( tm_rt_same_mask(nodePtr, maskBits, netMask) )
                {
                   errorCode = TM_EALREADY;
                   goto rtAddEntryExit;
                }
/*
 * insert leafPtr at head of list of duplicates, before the current head
 * (nodePtr)
 */
                parentPtr = tm_rt_parent(nodePtr);
                tm_rt_set_child_parent_key(parentPtr, leafPtr, ipAddr);
                tm_rt_prev_dup(nodePtr) = leafPtr;
                tm_rt_next_dup(leafPtr) = nodePtr;
/* nodePtr points to current head's internal node */
                nodePtr = tm_rt_leaf_to_int_node(nodePtr);
#ifdef TM_ERROR_CHECKING
/* Make sure there is a grandparent */
                if ( tm_16bit_one_bit_set(parentPtr->rtnFlags, TM_RTN_ROOT) )
                {
                    tfKernelError("tfRtAddEntry",
                                  "Duplicate head and no grandfather");
                    tm_call_unlock(&tm_context(tvRtTreeLock));
                    tm_thread_stop;
                }
/* Verify that current head internal node is in the tree */
                if ( tm_16bit_bits_not_set( nodePtr->rtnFlags,
                                            TM_RTN_IN) )
                {
                    tfKernelError("tfRtAddEntry",
                                  "Duplicate head internal node not in tree");
                    tm_call_unlock(&tm_context(tvRtTreeLock));
                    tm_thread_stop;
                }
#endif /* TM_ERROR_CHECKING */
/*
 * tfRtCopyNode will copy internal node of current head to internal node
 * of new head, and will reset the TM_RTN_IN flag in internal node of
 * current head. (That way only the head of a list of duplicates will
 * have its internal node in the tree. This is necessary so that we
 * are able to swap node, if we need to, when we remove the duplicate head
 * routing entry from the tree (see tfRtRemoveEntry() for algorithm).)
 */
                tfRtCopyNode(nodePtr, intNodePtr);
                nodePtr = leafPtr; /* point to head of list of duplicates */
            }
        }
        else
        {
/*
 * Not a duplicate key.
 * Find the number of leading key bits that match
 */
#ifdef TM_RTN_SHIFT_CHAR
            keyBits = tfRtBitOffset(nodePtr->rtnLSKey, ipAddr, &bittest);
#else /* !TM_RTN_SHIFT_CHAR */
/* rtnLSkey value arg, ipAddr value arg, bittest temp var, keyBits var arg */
            tm_rt_bit_offset(nodePtr->rtnLSKey, ipAddr, bittest, keyBits);
#endif /* TM_RTN_SHIFT_CHAR */
#ifdef TM_ERROR_CHECKING
            if (    (keyBits > 
                        tm_bytes_to_bits(tm_byte_count(sizeof(ttIpAddress))))
                 || (keyBits == 0))
            {
                tfKernelError("tfRtAddEntry", "Corrupted Patricia Tree");
                tm_call_unlock(&tm_context(tvRtTreeLock));
                tm_thread_stop;
            }
#endif
/*
 * IntNodePtr internal node to insert. Set its bitOffset (used for addition
 * decisions) and BitMask (used for left/right decision when we search the
 * tree down).
 */
            /* Offset to first bit that differs */
            tm_rt_matching_bits(intNodePtr) = keyBits;
            /* bitmask of bit to be tested */
#ifdef TM_RTN_SHIFT_CHAR
            tm_ip_copy(bittest, intNodePtr->rtnNSBitMask);
#else /* !TM_RTN_SHIFT_CHAR */
            tm_ip_copy(tm_rtn_bit_mask(keyBits), intNodePtr->rtnNSBitMask);
#endif /* TM_RTN_SHIFT_CHAR */
/*
 * Find insertion point in the tree for intNodePtr. We know that one
 * of its children will be leafPtr. We need to find intNodePtr's parent
 * and its other child. We walk up the tree from the reached leaf (nodePtr),
 * using nodePtr and parentPtr to climb up the tree  until we find a parent/
 * child pair that will be intNodePtr's new parent (parentPtr)
 * and intNodePtr's new other child (nodePtr)). Our new parent should be the
 * first node that we find on  our way up that has a smaller bit offset than
 * the entry that we want to insert. The new child is the current child of
 * the new parent in the branch we climbed up.
 * nodePtr var arg, parentPtr non initialized var arg, keyBits value arg
 */
            tm_rt_tree_find_insert(nodePtr, parentPtr, keyBits);
/* Check whether we are not inserting a duplicate node */
#ifdef TM_ERROR_CHECKING
            tm_rt_check_dup_nodes(nodePtr, keyBits);
#endif /* TM_ERROR_CHECKING */

/*
 * Insertion point: parentPtr is parent, nodePtr will be one of the children
 * of IntNodePtr. Make intNodePtr the child of this parent 
 */
            tm_rt_set_child_parent_key(parentPtr, intNodePtr, ipAddr);
/* set children of intNodePtr (new entry leaf leafPtr, and nodePtr) */
            tm_rt_set_children_parent(intNodePtr, leafPtr, ipAddr, nodePtr);
            intNodePtr->rtnFlags = TM_RTN_IN|TM_RTN_NODE;
            if ( tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_NODE) )
            {
/*
 * If intNodePtr's other child (nodePtr) is a node,
 * move network entries from nodePtr network list whose mask lengths are <=
 * intNodePtr->rtnBitOffset (keyBits) to intNodePtr network list.
 * nodePtr walks the list of network entries of nodePtr.
 */
                nodePtr = tm_rt_next_net(nodePtr);
/*
 * Insert mask in parent node. parentPtr walks the list of network entries
 * for intNodePtr
 */
                parentPtr = intNodePtr;
                while (nodePtr != TM_RADIX_NULL_PTR)
                {
                    nextTempPtr = tm_rt_next_net(nodePtr);
                    maskLength = tm_rt_mask_len(nodePtr);
                    if ( maskLength <= keyBits )
                    {
/* remove network entry from current node. nodePtr value arg */
                        tm_rt_remove_net(nodePtr);
                        tfRtInsertNet(parentPtr, nodePtr, (int) maskLength);
/*
 * nodePtr has been inserted in intNodePtr list, start next insertion at
 * current nodePtr.
 */
                        parentPtr = nodePtr;
                    }
                    nodePtr = nextTempPtr;
                }
            }
            else
            {
                if (   tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_NETWORK)
                    && tm_16bit_bits_not_set( nodePtr->rtnFlags,
                                              TM_RTN_LIST_NETWORK) )
                {
/*
 * If intNodePtr's other child (nodePtr) is a leaf routing network entry
 * and if it is not already inserted in a tree node's network list,
 * insert it in intNodePtr network list, if its mask length is smaller
 * or equal to the bit offset for intNodePtr.
 */
                    maskLength = tm_rt_mask_len(nodePtr); /* mask length */
                    if (maskLength <= keyBits)
                    {
                        parentPtr = intNodePtr;
                        tfRtInsertNet(parentPtr, nodePtr, (int) maskLength);
                        nodePtr->rtnFlags |= TM_RTN_LIST_NETWORK;
                    }
                }
            }
            nodePtr = leafPtr; /* starting point of searching up the tree */
        }
/*
 * Node(s) inserted in tree. Insert leaf network entry in network list.
 * Set leaf and internal node flags
 */
        if ( maskBits != tm_bytes_to_bits(tm_byte_count(sizeof(ttIpAddress))) )
/* non host route (leaf network entry) */
        {
/*
 * If leaf network entry insert leaf node in appropriate network list.
 * Go up the tree (from the new leaf/head of duplicates) to add new node
 * in network list of the last node from leaf (first node from top)
 * that has its rtnBitOffset >= mask length.
 *
 * nodePtr points to leaf/head of duplicates. parentPtr is don't care
 * nodePtr var arg, parentPtr temp var, maskBits value arg.
 */
            tm_rt_tree_find_net_list(nodePtr, parentPtr, maskBits);
            if (tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_NODE))
            {
/*
 * nodePtr points to non leaf node where we want to insert network entry.
 * Insert leafPtr into network list of nodePtr. parentPtr is don't
 * care.
 * nodePtr value arg/temp var, parentPtr temp var, leafPtr, maskBits value
 * args
 */
                tfRtInsertNet(nodePtr, leafPtr, (int) maskBits);
                leafPtr->rtnFlags |= TM_RTN_LIST_NETWORK;
            }
/* Set route entry and leaf flags */
            rtePtr->rteFlags2 = TM_RTE2_UP;
            leafPtr->rtnFlags |= (tt16Bit)(TM_RTN_IN | TM_RTN_NETWORK);
        }
        else
        {
/* host route */
/* Set route entry and leaf flags */
            rtePtr->rteFlags2 = (tt16Bit)(TM_RTE2_UP | TM_RTE2_HOST);
            leafPtr->rtnFlags = TM_RTN_IN;
        }
        rtePtr->rteFlags = flags;
    }
/* If ARP/MCAST/BCAST mapping entry */
    if ( tm_16bit_one_bit_set(flags, TM_RTE_CLONED) )
    {
/* add a timer for cloned entries */
        if ( tm_context(tvRtArpEntriesCount) == 0 )
        {
            tm_context(tvRtArpTimerPtr) = tfTimerAdd(
                                                  tfRtArpTimer,
                                                  (ttVoidPtr)0,
                                                  tm_context(tvArpResolution),
                                                  TM_TIM_AUTO );
/* Do not check on errors from timer, since timer stops thread on failure */
        }
        tm_context(tvRtArpEntriesCount)++;
    }
/* End of adding entry in tree */
    if (tm_16bit_one_bit_set(flags, TM_RTE_INDIRECT))
    {
/*
 * Get router entry for the gateway. If we got a network routing entry
 * and network is LAN, the following code will clone to the ARP router
 * entry
 */
        oRtePtr = tfRtFindNClone(hostGwayUnionPtr->GSGateway);
        if (    (oRtePtr != TM_RTE_NULL_PTR)
             && tm_16bit_bits_not_set( oRtePtr->rteFlags,
                                       TM_RTE_INDIRECT) )
        {
            errorCode = TM_ENOERROR;
/* If one found in the tree, increase the ownership count */
            tm_incr_owner_count(oRtePtr->rteOwnerCount);
            if (    tm_16bit_one_bit_set(oRtePtr->rteFlags, TM_RTE_ARP)
/* ARP entry */
                 && tm_16bit_bits_not_set(oRtePtr->rteFlags, TM_RTE_STATIC)
/* ARP entry not entered by the user */
                 && (oRtePtr->rteTtl == TM_RTE_INF) )
/* Newly created ARP entry without a mapping */
            {
/*
 * A newly created unmapped ARP entry has its rteTtl initialized to
 * TM_RTE_INF. Make sure that the ARP entry can be removed if the route is
 * removed without ever having its ARP entry mapped.
 */
                oRtePtr->rteTtl = tm_context(tvRtTimeout);
            }
/* Point to it */
            rtePtr->rteClonedPtr = oRtePtr;
/* Copy device/mhome, MTU */
            rtePtr->rteMhomeIndex = oRtePtr->rteMhomeIndex;
            rtePtr->rteDevPtr = oRtePtr->rteDevPtr;
            rtePtr->rteMtu = oRtePtr->rteMtu;
/* Reset all routing entry caches pointing to indirect routes */
            tfRtResetCaches(TM_RTE_INDIRECT);
            if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_DYNAMIC) )
/* RIP, Router Discovery, or REDIRECT gateway entry */
            {
                if ( tm_context(tvRtEntriesCount) == 0 )
                {
                    tm_context(tvRtTimerPtr) =
                                  tfTimerAdd( tfRtTimer,
                                              (ttVoidPtr)0,
                                              tm_context(tvRtTimerResolution),
                                              TM_TIM_AUTO);
                }
/*
 * Keep track of RIP, redirect entries, Path MTu and router discovery
 * entries
 */
                tm_context(tvRtEntriesCount)++;
            }
            else
            {
/* 
 * If the default gateway is to one of our interface IP address, then
 * make the default gateway entry clonable, so that ARP entry will be
 * created on the fly for any IP address that does not get found in
 * the tree
 */
#ifdef TM_LOOP_TO_DRIVER
                if (    (tm_ll_is_lan(oRtePtr->rteDevPtr))
                     && tm_ip_match(hostGwayUnionPtr->GSGateway,
                                    tm_ip_dev_addr(oRtePtr->rteDevPtr, 
                                                   oRtePtr->rteMhomeIndex) ) )
                {
/* Make the entry clonable */
                    rtePtr->rteFlags |= TM_RTE_CLONE;
                    tm_ip_copy(TM_IP_ALL_ONES, rtePtr->rteCloneMask);
                }
#else /* !TM_LOOP_TO_DRIVER */
#ifdef TM_CHECK_USER_DEVPTR
                if (    (oRtePtr->rteDevPtr == tm_context(tvLoopbackDevPtr))
                     && ( tm_ip_match( hostGwayUnionPtr->GSGateway,
                                       oRtePtr->rteHSDevIpAdd) ) )
                {
                    devPtr = tfIfaceMatch( hostGwayUnionPtr->GSGateway,
                                           tfMhomeAddrMatch,
                                           &(rtePtr->rteMhomeIndex) );
                    if (    (devPtr != (ttDeviceEntryPtr)0)
                         && tm_ll_is_lan(devPtr) )
                    {
                        rtePtr->rteDevPtr = devPtr;
/* Make the entry clonable */
                        rtePtr->rteFlags |= TM_RTE_CLONE;
                        tm_ip_copy(TM_IP_ALL_ONES, rtePtr->rteCloneMask);
                    }
                }
#else /* !TM_CHECK_USER_DEVPTR */
                if (    (tm_ll_is_lan(devPtr))
                     && (oRtePtr->rteDevPtr == tm_context(tvLoopbackDevPtr))
                     && ( tm_ip_match( hostGwayUnionPtr->GSGateway,
                                       oRtePtr->rteHSDevIpAdd) ) )
                {
                    errorCode = tfMhomeAddrMatch(devPtr,
                                                 hostGwayUnionPtr->GSGateway,
                                                 &(rtePtr->rteMhomeIndex) );
                    if (errorCode == TM_ENOERROR)
                    {
                        rtePtr->rteDevPtr = devPtr;
/* Make the entry clonable */
                        rtePtr->rteFlags |= TM_RTE_CLONE;
                        tm_ip_copy(TM_IP_ALL_ONES, rtePtr->rteCloneMask);
                    }
                }
#endif /* !TM_CHECK_USER_DEVPTR */
#endif /* !TM_LOOP_TO_DRIVER */
            }
        }
        else
        {
/* tfRtRemoveEntry will decrease the owner count */
            rtePtr->rteOwnerCount++;
            tfRtRemoveEntry(rtePtr);
            errorCode = TM_EHOSTUNREACH;
        }
    }
rtAddEntryExit:
    return errorCode;
}

#ifdef TM_SNMP_MIB
/****************************************************************************
* FUNCTION: tfSnmpRtFindIpRouteDest
*
* PURPOSE: Called by the SNMP Agent to get a snapshot of a routing entry
*
* PARAMETERS:
*   ipRouteEntryPtr:
*       Points to a buffer allocated by the SNMP Agent which, on return,
*       has been set to a copy of the routing entry that was found.
*   ipRouteDest:
*       The key of the routing entry in the routing tree that we want to
*       find. This already has the mask applied. This is set to the value of
*       the ipRouteDest field of the ipRouteEntry by the SNMP Agent.
*
* RETURNS:
*   TM_ENOERROR:
*       Successfully found routing entry.
*   TM_ENOENT:
*       Could not find routing entry.
*
* NOTES:
*
****************************************************************************/
int tfSnmpRtFindIpRouteDest(ttRteEntryPtr ipRouteEntryPtr, tt32Bit ipRouteDest)
{
    ttRteEntryPtr rtePtr;
    int retVal;

/* initialize default values */
    retVal = TM_ENOENT; /* assume row not found */

/* validate input parameters */
    tm_assert(tfSnmpRtFindIpRouteDest, (ipRouteEntryPtr != TM_RTE_NULL_PTR));

/* lock the routing tree for tfRtFindIpAddrIpNet */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));

/* attempt to find the routing entry */
    rtePtr = tfRtFind(ipRouteDest);
    if (rtePtr != TM_RTE_NULL_PTR)
    {
/* we found the routing entry having the specified key */
        retVal = TM_ENOERROR;

/* grab a snapshot of the routing entry for the SNMP Agent */
        tm_bcopy(rtePtr, ipRouteEntryPtr, sizeof(ttRteEntry));
    }

/* unlock the routing tree */
    tm_call_unlock(&tm_context(tvRtTreeLock));

    return retVal;
}
#endif /* TM_SNMP_MIB */

/*
 * tfRtFindIpAddrIpNet() is called by tfDelRoute() and by tfRtAddEntry() to
 * try and find the unique route entry for a given destination IP address
 * destination network mask.
 * Function is called with routing table locked. So we don't need to
 * lock the table.
 * Parameters:
 * ipAddress: destination Ip address
 * netMask: destination network mask
 * Return value:
 * Pointer to a routing entry if match is found
 * Null pointer otherwise
 */
static ttRteEntryPtr tfRtFindIpAddrIpNet ( tt32Bit ipAddress,
                                           tt32Bit netMask )
{
    ttRtRadixNodePtr    nodePtr;
    ttRteEntryPtr       rtePtr;

    rtePtr = TM_RTE_NULL_PTR;
/* Mask the Ip address to get the key */
    ipAddress = tm_ip_net(ipAddress, netMask);
/* Start at head of tree */
    nodePtr = tm_context(tvRtTreeHeadPtr);
/* Go down the tree until we reach a leaf */
    tm_rt_tree_search(nodePtr, ipAddress);
#ifdef TM_ERROR_CHECKING
    tm_rt_check_null_leaf(nodePtr);
#endif /* TM_ERROR_CHECKING */
/* We have now reached a leaf. Do keys match exactly? */
    if ( tm_ip_match(nodePtr->rtnLSKey, ipAddress) )
    {
/*
 * Yes. Check for default entry.
 * Were we asked for the default entry? If so, make sure we point to it.
 * (If there is no default entry, next duplicate is NULL, and we will
 * return a null pointer (no match).) Note that this check will also
 * return a null pointer, in case the user had requested a route to
 * limited broadcast address.
 */
        if ( tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_ROOT) )
        {
            rtePtr = tm_rt_leaf_to_rte(tm_rt_next_dup(nodePtr));
            goto findIpAdrrIpNetExit;
        }
/*
 * Not the default entry. Check the list of duplicate (same key) for an
 * exact network mask match.
 */
        while (   (nodePtr != TM_RADIX_NULL_PTR )
               && (tm_ip_not_match(nodePtr->rtnLSMask, netMask)) )
        {
            nodePtr = tm_rt_next_dup(nodePtr);
        }
        rtePtr = tm_rt_leaf_to_rte(nodePtr);
    }
findIpAdrrIpNetExit:
    return rtePtr;
}


/*
 * tfRtRemoveEntry function description:
 * This function is called with the routing table locked.
 * Try and remove the router table entry pointed to by rtEntryPtr, from
 * the routing tree.
 * 1) Derefence leafPtr, and remove the leaf from the tree
 *   Note that since we are removing a routing entry, and a routing entry
 *   contains a leaf node and an internal node, we have to make sure that
 *   its internal node is not in the tree. If the routing entry internal node
 *   is in the tree, we need to copy its contents in a free internal node.
 *     a. If Leaf is part of a network list, remove from the list
 *     b. If duplicate member (parent is a leaf), remove from duplicate
 *        chain. (We know that routing entry internal node is free (see
 *        tfRtAddEntry.)
 *     c. else If duplicate head (next duplicate non nil), make the
 *        next duplicate in the chain of duplicates, the head of the chain,
 *        by making the current duplicate head's parent the parent of the
 *        next duplicate. If routing entry internal node is in the tree,
 *        swap it with the next duplicate internal node which we know is
 *        not in the tree (see tfRtAddEntry()).
 *    d. else (not a duplicate), remove the node (parent of the leaf) from
 *       the tree, and make the grandparent of the leaf (parent of the node)
 *       the parent of the node's other child. If the node has a network list
 *       attached to it, move it to the node's other child if it is a node.
 *       If the other child is not a node, just remove all the leaves from
 *       the node's network list. If routing entry internal node is in the
 *       tree, swap it with node (parent of the leaf) which is free since
 *       we were about to remove it.
 * 2) If entry is cloneable, remove loop back routing entry.
 * 3) Deal with local route removal:
 *       If we are removing a local entry, Remove any entry sharing same
 *       device/multihome index as the local entry we are removing,
 *       (i.e ARP/MCAST/BCAST mapping entry, or gateway
 *        entry pointing to the removed (non up) local entry or gateway
 *        entry pointing to an ARP entry for the local entry to be removed)
 * 4) Free the entry:
 *    a. We reset the TM_RTE2_UP and TM_RTN_IN flags.
 *    b. We call tfRtUnGet() which will decrease the owner count and
 *       free the entry if the owner count is 0.
 * Parameters:
 * rtePtr: pointer to routing entry we want to remove
 *
 */
static void tfRtRemoveEntry ( ttRteEntryPtr rtePtr )
{
    ttRteEntryPtr       clonedRtePtr;
    ttRtRadixNodePtr    leafPtr; /* leaf and temporary */
    ttRtRadixNodePtr    nodePtr; /* internal node to be removed */
    ttRtRadixNodePtr    otherNodePtr; /* temporary */
    ttRtRadixNodePtr    nextPtr; /* temporary */
    ttRtRadixNodePtr    nextTempPtr; /* temporary */
    ttIpAddress         key;
    tt16Bit             maskLength;
    tt16Bit             leafFlags;

#ifdef TM_ERROR_CHECKING

    if (rtePtr == TM_RTE_NULL_PTR)
    {
        tfKernelError("tfRtRemoveEntry", "null pointer removal");
                            /* Severe Error */
        tm_call_unlock(&tm_context(tvRtTreeLock));
        tm_thread_stop;
    }
#endif /* TM_ERROR_CHECKING */
    otherNodePtr = (ttRtRadixNodePtr)0; /* to avoid compiler warning */
/*
 * Remove ARP timer if removing the last alive ARP/MCAST/BCAST
 * mapping entry.
 */
    if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_CLONED ) )
    {
        tm_context(tvRtArpEntriesCount)--;
        if (tm_context(tvRtArpEntriesCount) == 0)
        {
            tm_timer_remove(tm_context(tvRtArpTimerPtr));
        }
    }
/*
 * If we are removing the last Router Discovery, REDIRECT or RIP entry,
 * remove the dynamic routing entry aging timer.
 */
    if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_DYNAMIC) )
    {
/* decrease the timer count */
        tm_context(tvRtEntriesCount)--;
        if (tm_context(tvRtEntriesCount) == 0)
        {
/* This could be called from the timer thread. */
            tm_timer_remove(tm_context(tvRtTimerPtr));
        }
    }
/* End of timer removals */
/* point to leaf node */
    leafPtr = &rtePtr->rteLeafNode;
    leafFlags = leafPtr->rtnFlags;
    key = leafPtr->rtnLSKey;
#ifdef TM_ERROR_CHECKING
/*
 * Make sure routing entry is not corrupted. leaf node better not be a
 * root or an internal node. Also check that the entry has
 * not been removed before.
 */
    if (   tm_16bit_one_bit_set(leafFlags, TM_RTN_ROOT|TM_RTN_NODE)
        || tm_16bit_bits_not_set(leafFlags, TM_RTN_IN) )
    {
        tfKernelError("tfRtRemoveEntry",
                      "Routing entry root or corrupted or removed twice");
                            /* Severe Error */
        tm_call_unlock(&tm_context(tvRtTreeLock));
        tm_thread_stop;
    }
#endif /* TM_ERROR_CHECKING */
/* Remove entry from the tree */
    if ( tm_16bit_one_bit_set(leafFlags, TM_RTN_LIST_NETWORK) )
    {
/* If Leaf is a network route, remove from its network list */
#ifdef TM_ERROR_CHECKING
        if (tm_rt_prev_net(leafPtr) == TM_RADIX_NULL_PTR)
        {
            tfKernelError("tfRtRemoveEntry",
                          "Network routing entry not on a network list");
                            /* Severe Error */
            tm_call_unlock(&tm_context(tvRtTreeLock));
            tm_thread_stop;
        }
#endif /* TM_ERROR_CHECKING */
/* remove from the list. leafPtr value arg */
        tm_rt_remove_net(leafPtr);
        leafPtr->rtnFlags &= ~TM_RTN_LIST_NETWORK;
    }
    nodePtr = tm_rt_parent(leafPtr);
    nextPtr = tm_rt_next_dup(leafPtr);
/*
 * check whether parent is a leaf.
 */
    if ( tm_16bit_bits_not_set(nodePtr->rtnFlags, TM_RTN_NODE) )
    {
/* Duplicate member (parent is a leaf), remove from duplicate chain */
#ifdef TM_ERROR_CHECKING
        if (tm_ip_not_match(nodePtr->rtnLSKey, key))
        {
            tfKernelError("tfRtRemoveEntry",
                          "duplicate chain with non duplicate keys!");
                            /* Severe Error */
            tm_call_unlock(&tm_context(tvRtTreeLock));
            tm_thread_stop;
        }
/* The duplicate member internal node should not be in the tree */
        if ( tm_16bit_one_bit_set( rtePtr->rteInternalNode.rtnFlags,
                                   TM_RTN_IN) )
        {
            tfKernelError("tfRtRemoveEntry",
                          "duplicate member with internal node in tree!");
                        /* Severe Error */
            tm_call_unlock(&tm_context(tvRtTreeLock));
            tm_thread_stop;
        }
#endif /* TM_ERROR_CHECKING */
        tm_rt_remove_dup_member(leafPtr, nodePtr, nextPtr); /* value args */
    }
    else
    {
        if (nextPtr != TM_RADIX_NULL_PTR)
        {
/* duplicate head (next duplicate non nil, and parent is node) */
#ifdef TM_ERROR_CHECKING
            if (   tm_16bit_one_bit_set(nextPtr->rtnFlags, TM_RTN_NODE)
                || tm_ip_not_match(nextPtr->rtnLSKey, key) )
            {
                tfKernelError("tfRtRemoveEntry",
                              "duplicate chain with non duplicate!");
                            /* Severe Error */
                tm_call_unlock(&tm_context(tvRtTreeLock));
                tm_thread_stop;
            }
#endif /* TM_ERROR_CHECKING */
/*
 * make the next duplicate in the chain of duplicates, the head of the chain.
 * otherNodePtr is parent, nextPtr (next duplicate) is child.
 */
            otherNodePtr = nodePtr;
            tm_rt_set_child_parent_key(otherNodePtr, nextPtr, key);
/*
 * Get internal node of nextPtr. This is the free internal node we can use to
 * copy internal node of the routing entry that we are removing. See below.
 */
            nodePtr = tm_rt_leaf_to_int_node(nextPtr);
#ifdef TM_ERROR_CHECKING
/* The next duplicate internal node should not be in the tree */
            if (tm_16bit_one_bit_set(nodePtr->rtnFlags, TM_RTN_IN))
            {
                tfKernelError("tfRtRemoveEntry",
                              "next duplicate internal node is not free!");
                            /* Severe Error */
                tm_call_unlock(&tm_context(tvRtTreeLock));
                tm_thread_stop;
            }
#endif /* TM_ERROR_CHECKING */
        }
        else
/*
 * Not a duplicate: remove nodePtr (parent of the leaf) from the tree, and
 *   make the grandparent the parent of nodePtr's other child.
 *   If nodePtr has a network list attached to it, move it to
 *   nodePtr 's other child if it is a node. If the other child
 *   is not a node, just remove all the leaves from nodePtr's network list.
 *   Since we are removing the routing entry, and the routing entry contains
 *   a leaf node and an internal node, we have to make sure that its internal
 *   node is not in the tree. If routing entry internal node is in the tree,
 *   copy its contents in nodePtr and keep nodePtr around.
 */
        {
            nextPtr = tm_rt_parent(nodePtr); /* grandparent */
            otherNodePtr = tm_rt_get_other_child(nodePtr, leafPtr);
/*
 * make grandparent (nextPtr) the parent of the parent (nodePtr)'s
 * other child (otherNodePtr).
 */
            tm_rt_set_child_parent_key(nextPtr, otherNodePtr, key);
            if ( tm_16bit_one_bit_set(otherNodePtr->rtnFlags, TM_RTN_NODE) )
            {
                nextPtr = tm_rt_next_net(nodePtr);
                while (nextPtr != TM_RADIX_NULL_PTR)
                {
                    maskLength = tm_rt_mask_len(nextPtr);
                    nextTempPtr = tm_rt_next_net(nextPtr);
/* remove network entry from nodePtr' network list */
                    tm_rt_remove_net(nextPtr); /* nextPtr value arg */
                    tfRtInsertNet(otherNodePtr, nextPtr, (int) maskLength);
/*
 * nextPtr has been inserted in other child's list, start next insertion at
 * current node (nextPtr).
 */
                    otherNodePtr = nextPtr;
                    nextPtr = nextTempPtr;
                }
            }
            else
/*
 * Other child is a leaf. Just reset network list flag from all the leaves
 1. New APIs are in snmp\agtsrc\confapi.c and snmp\agtsrc\modconfs.c. 
2. They are only implemented in the frame work of SNMPv3. So the customer needs to compile a trilingual SNMP agent in order to use the new APIs.
3. Documentation for the modconfs.c API is in pdf\modconf.txt.
* from nodePtr's network list.
 */
            {
                nextPtr = tm_rt_next_net(nodePtr);
                tm_rt_next_net(nodePtr) = TM_RADIX_NULL_PTR;
                while (nextPtr != TM_RADIX_NULL_PTR)
                {
                    nextPtr->rtnFlags &= ~TM_RTN_LIST_NETWORK;
                    nextPtr = tm_rt_next_net(nextPtr);
/* remove mask from node */
                }
            }
        }

/* nodePtr no longer in the tree */
        nodePtr->rtnFlags &= ~TM_RTN_IN;
        otherNodePtr = &rtePtr->rteInternalNode; /* internal node */
        if (tm_16bit_one_bit_set(otherNodePtr->rtnFlags, TM_RTN_IN))
        {
/*
 * internal node (otherNodePtr) is in the tree. We need to save
 * its contents in free nodePtr. That way otherNodePtr can be freed
 * along with the leafPtr. (They are both members of the same
 * routing entry.) tfRtCopyNode will reset the TM_RTN_IN flag in
 * otherNodePtr. After the copy, nodePtr is in the tree.
 */
            tfRtCopyNode(otherNodePtr, nodePtr);
        }
    }
/* End of removal from the tree */

/* If entry is cloneable, remove loop back routing entry if any. */
    if ( tm_16bit_all_bits_set(rtePtr->rteFlags, TM_RTE_CLONE | TM_RTE_LOCAL) )
    {
        clonedRtePtr = rtePtr->rteClonedPtr;
        if (clonedRtePtr != (ttRteEntryPtr)0)
        {
            rtePtr->rteClonedPtr = (ttRteEntryPtr)0;
            tfRtRemoveEntry(clonedRtePtr);
        }
    }

/* If entry is a local entry */
    if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_LOCAL) )
    {
/*
 * remove any entry sharing same device/multihome index as the local
 * entry we are removing (i.e ARP/MCAST/BCAST mapping entry,
 * or gateway entry pointing to the removed (non up) local entry or
 * associated ARP entry)
 */
        (void)tfRtTreeWalk(tfRtRemObs, rtePtr, TM_8BIT_ZERO);
    }
#ifdef TM_SNMP_CACHE
    if (rtePtr->rtePrevCachePtr != (ttRteEntryPtr)0)
    {
        tfSnmpdCacheDeleteRoute(rtePtr);
    }
#endif /* TM_SNMP_CACHE */
/* Free the entry */
    rtePtr->rteLeafNode.rtnFlags &= ~TM_RTN_IN;
    rtePtr->rteFlags2 &= ~TM_RTE2_UP;
#ifdef TM_ERROR_CHECKING
/* Keep track of out of tree non recycled entries */
    tm_context(tvRteLimboCount)++;
#endif /* TM_ERROR_CHECKING */
    tfRtUnGet(rtePtr);
/* End of freeing the entry */
}


/*
 * Called by tfRtAddLocal(), tfAddStaticRoute(), tfAddDefaultGateway(), or
 * tfRtRedirect() to add a routing entry to the Patricia tree
 * 1) Allocate a new routing entry
 * 2) Obtain exclusive accesss to the tree
 * 3) call tfRtAddEntry() to insert the entry in the Patricia tree.
 * Parameters
 * devPtr: device for the route 
 * ipAddr: Destination Ip address 
 * netMask: destination network address 
 * mHomeIndex: multihome index for local routes
 * gateway: Gateway IP address for non local routes, interface IP address
 *          for local routes.
 * hops: number of hops to destination (0 for local route)
 * ttl: Time to live for the route entry
 * flags: flag to indicate creator local/static/redirect/RIP, host route etc.
 *
 * Return value:
 * O on success
 * TM_ENOBUFS, when routing entry could not be allocated
 */
int tfRtLockAdd (
    ttDeviceEntryPtr        devPtr, /* device for the route */
    ttIpAddress             ipAddr, /* Destination Ip address, key */
    ttIpAddress             netMask, /* destination network address */
/* Gateway for non local routes, interface IP address for local routes, etc. */
    ttRteHostGwayUnionPtr   hostGwayUnionPtr,
/* multihome index for local routes */
    tt8Bit                  mhomeIndex,
    int                     hops, /* metrics for non local routes */
    tt32Bit                 ttl,
/* flag to indicate creator local/static/redirect/RIP */
    tt16Bit                 flags,
    tt8Bit                  needLock )
{
    ttRteEntryPtr       rtePtr;
    int                 errorCode;

#ifdef TM_ERROR_CHECKING
/* Check that routing tree has been initialized, and is not corrupted */
    if (tm_context(tvRtTreeHeadPtr) == TM_RADIX_NULL_PTR)
    {
        tfKernelError("tfRtLockAdd",
                      "Routing table corrupted or not initialized");
        tm_thread_stop;
    }
#endif /* TM_ERROR_CHECKING */
/* Allocate a new routing entry */
    rtePtr = (ttRteEntryPtr)tm_recycle_alloc( (unsigned)sizeof(ttRteEntry),
                                              TM_RECY_RTE );

    if (rtePtr != TM_RTE_NULL_PTR)
    {
/* Brand new entry. Initialize owner count */
        rtePtr->rteOwnerCount = 1; /* no need to be critical here */
/* LOCK the tree to obtain exclusive access to the routing table */
        if (needLock)
        {
            tm_call_lock_wait(&tm_context(tvRtTreeLock));
        }
        errorCode = tfRtAddEntry(
                            tm_context(tvRtTreeHeadPtr), rtePtr, devPtr,
                            ipAddr, netMask, hostGwayUnionPtr, mhomeIndex,
                            hops, ttl, flags );
#ifdef TM_SNMP_CACHE
        if (errorCode == TM_ENOERROR)
        {
            tfSnmpdCacheInsertRoute(rtePtr, TM_SNMPC_ROUTE_INDEX);
        }
#endif /* TM_SNMP_CACHE */
/* UNLOCK the tree to release access to the routing table */
        if (needLock)
        {
            tm_call_unlock(&tm_context(tvRtTreeLock));
        }
        if (errorCode != TM_ENOERROR)
        {
/* routing entry could not be inserted. Recycle it */
            tfRtUnGet(rtePtr);
/*
 * special case for local route entry: pretend no error occurred, since
 * the existing local route entry is for the same interface.
 */
            if (    tm_16bit_one_bit_set(flags, TM_RTE_LOCAL)
                 && (errorCode == TM_EALREADY) )
            {
                errorCode = TM_ENOERROR;
            }
        }
    }
    else
    {
        errorCode =  TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * Clone a routing entry for ARP entry, our own IP address, directed
 * broadcast or multicast entry. Called with routing tree lock set. Called
 * by tfRtGet() via (tfRtFindNClone) (itself called from the layers 3-4
 * (including ARP), or from user add ARP entry) or tfRtAddEntry() (for an
 * indirect route for the gateway ARP router entry).
 * 0) Check for permanent cloned entries (our own IP address,
 *    multicast/broadcast)
 * 1) We allocate a new routing entry
 * 2) We use the routing fields from the routing entry we want to clone
 *    (for the mask field we use the clone mask field)
 * 3) Insert the cloned routing entry in the tree.
 * 4) return cloned routing entry.
 *
 * rtePtr       pointer to local Ethernet network routing entry,
 * destIpAddr   destination IP address
 */

static ttRteEntryPtr tfRtClone (ttRteEntryPtr rtePtr, ttIpAddress destIpAddr)
{
    ttRteEntryPtr       cloneRtePtr;
    ttDeviceEntryPtr    devPtr;
    ttRteHostGwayUnion  hostUnion;
    tt32Bit             ttlTimeout;
    int                 etherBroadMcast;
    int                 errorCode;
    tt16Bit             flags;
    ttEnetAddress       enetAddress; /* ethernet address */
    tt8BitPtr           destEtherPtr;
    tt8Bit              mhomeIndex;
    tt8Bit              failed;

/*
 * Default timeout for an ARP entry is TM_RTE_INF before a link
 * layer mapping is found.
 * ARP timeout initialized when the ARP code/User store a mapping.
 * If this ARP entry is created because a route is being inserted, then
 * ARP timeout will be overwritten with tvRtTimeout in tfRtAddEntry(),
 * to make sure that the ARP cache entry will be eventually removed,
 * if we fail to get an ARP reply from the gateway.
 */
    cloneRtePtr = TM_RTE_NULL_PTR;
    etherBroadMcast = TM_ETHER_UCAST;
    ttlTimeout = tm_context(tvArpTimeout);
/*
 * First check for permanent cloned routing entries (our own IP address,
 * or multicast/broadcast).
 */
    if ( tm_ip_match(destIpAddr, rtePtr->rteHSDevIpAdd) )
/* If destination is to our own interface, interface is loopback */
    {
        mhomeIndex = TM_8BIT_ZERO;
/* Mapped entry */
#if ( (defined(TM_SINGLE_INTERFACE_HOME) || defined(TM_LOOP_TO_DRIVER)) )

        devPtr = rtePtr->rteDevPtr;
/* Make the entry non permanent, since it points to the local device */
        flags = TM_RTE_CLONED | TM_RTE_LINK_LAYER;
        etherBroadMcast = -1; /* So that the physical address is copied below */

#else /* !(defined(TM_SINGLE_INTERFACE_HOME) || defined(TM_LOOP_TO_DRIVER)) */

        devPtr = tm_context(tvLoopbackDevPtr);
        if (devPtr == TM_DEV_NULL_PTR)
        {
#ifdef TM_ERROR_CHECKING
            tfKernelWarning("tfRtClone",
                            "No loop back driver configured");
#endif /* TM_ERROR_CHECKING */
            goto rtCloneExit;
        }
        flags = TM_RTE_LINK_LAYER; /* permanent entry */
        ttlTimeout = TM_RTE_INF; /* permanent entry */

#endif /* defined(TM_SINGLE_INTERFACE_HOME) || defined(TM_LOOP_TO_DRIVER) */
    }
    else
    {
        devPtr = rtePtr->rteDevPtr;
        mhomeIndex = rtePtr->rteMhomeIndex;
        etherBroadMcast = tfIpBroadMcastToLan( destIpAddr,
                                               devPtr,
                                               mhomeIndex,
                                               (tt8BitPtr)enetAddress );
        if ( etherBroadMcast == TM_ETHER_UCAST )
        {
/* Arp entry */
            flags = TM_RTE_CLONED | TM_RTE_ARP;
        }
        else
/*
 * If we mapped to Broadcast or multicast ethernet address
 */
        {
            if (etherBroadMcast == TM_ETHER_MULTI)
            {
/*
 * Multicast entry.
 */
                flags = (tt16Bit)(   TM_RTE_CLONED
                                   | TM_RTE_LINK_LAYER
                                   | TM_RTE_MCAST );
            }
            else
            {
/*
 * Broadcast entry.
 */
                flags = (tt16Bit)(   TM_RTE_CLONED
                                   | TM_RTE_LINK_LAYER
                                   | TM_RTE_BCAST );
            }
        }
    }
/* If not permanent entry, check on ARP cache limit */
    if (    (flags != TM_RTE_LINK_LAYER)
         && (tm_context(tvRtArpEntriesCount) >= tm_context(tvArpMaxEntries) ) )
    {
        failed = TM_8BIT_ZERO;
        do
        {
/* We reached the limit. Try and find the least used entry. */
            (void)tfRtTreeWalk( tfRtArpGetLeastUsed, &cloneRtePtr,
                                TM_8BIT_ZERO );
            if (cloneRtePtr != TM_RTE_NULL_PTR)
            {
/* Remove the least used ARP entry */
                tfRtRemoveEntry(cloneRtePtr);
                break;
            }
            else
            {
                failed++;
                if (failed == TM_8BIT_YES)
                {
/* Try and free as many ARP/MCAST/BCAST mapping entries as we can */
                    tfRtResetCaches(TM_RTE_CLONED);
                }
                else
                {
#ifdef TM_ERROR_CHECKING
                    tfKernelWarning("tfRtClone", "ARP cache full");
#endif /* TM_ERROR_CHECKING */
                    goto rtCloneExit;
                }
            }
        }
        while (failed == TM_8BIT_YES);
    }
/* Add it to the Patricia tree */
/* Allocate a new routing entry */
    cloneRtePtr = (ttRteEntryPtr)tm_recycle_alloc(
                                                (unsigned)sizeof(ttRteEntry),
                                                 TM_RECY_RTE );
    if (cloneRtePtr != TM_RTE_NULL_PTR)
    { 
/* Brand new entry. Initialize owner count */
        cloneRtePtr->rteOwnerCount = 1; /* no need to be critical here */
        tm_bzero((ttVoidPtr)&hostUnion, sizeof(ttRteHostGwayUnion));
        tm_ip_copy(rtePtr->rteHSDevIpAdd, hostUnion.HSDevIpAdd);
        errorCode = tfRtAddEntry( tm_context(tvRtTreeHeadPtr),
                                  cloneRtePtr,
                                  devPtr,
                                  destIpAddr,
                                  rtePtr->rteCloneMask,
                                  &hostUnion,
                                  mhomeIndex,
                                  (int)rtePtr->rteHops,
                                  ttlTimeout,
                                  flags );
        if (errorCode == TM_ENOERROR)
        {
            if (etherBroadMcast != TM_ETHER_UCAST)
            {
/* Broadcast/multicast/driver ethernet address, store the mapping */
                destEtherPtr = &(cloneRtePtr->rteHSEnetAdd[0]);
                if (etherBroadMcast != -1)
                {
/* Broadcast/multicast */
#ifdef TM_LINT
LINT_UNINIT_AUTO_BEGIN(enetAddress)
#endif/* TM_LINT */
                    tm_ether_copy(enetAddress, destEtherPtr);
#ifdef TM_LINT
LINT_UNINIT_AUTO_END(enetAddress)
#endif/* TM_LINT */
                }
                else
                {
/* Sending to our own IP address. Store Ethernet address. */
                    tm_ether_copy(devPtr->devPhysAddrArr, destEtherPtr);
                }
            }
#ifdef TM_SNMP_CACHE
            else
            {
                if (flags == (TM_RTE_CLONED | TM_RTE_ARP))
                {
                    tfSnmpdCacheInsertRoute(cloneRtePtr, TM_SNMPC_ARP_INDEX);
                }
            }
#endif /* TM_SNMP_CACHE */
            if (flags == TM_RTE_LINK_LAYER) /* permanent loop back entry */
            {
/*
 * Make the device local routing entry rteClonedPtr point to the permanent
 * loop back entry for our own IP address, so that the permanent loop back
 * entry can be removed when the device is unconfigured.
 */
                rtePtr->rteClonedPtr = cloneRtePtr;
            }
        }
        else
        {
/* routing entry could not be inserted. Recycle it */
            tfRtUnGet(cloneRtePtr);
            cloneRtePtr = TM_RTE_NULL_PTR;
        }
    }
#ifdef TM_ERROR_CHECKING
    else
    {
        tfKernelError("tfRtClone", "No buffer to allocate clone entry");
    }
#endif /* TM_ERROR_CHECKING */
rtCloneExit:
/* return cloned entry */
    return cloneRtePtr;
}

/*
 * Get router entry for the Destination IP address 
 * If REJECT flag is set, return null pointer.
 * If we got a LAN network entry (TM_RTE_CLONE set), clone a ARP router entry.
 *
 * destIpAddr value arg
 */
static ttRteEntryPtr tfRtFindNClone (ttIpAddress destIpAddr)
{ 
    ttRteEntryPtr rtePtr;

    rtePtr = tfRtFind(destIpAddr);
    if (rtePtr != TM_RTE_NULL_PTR) 
    {
        if ( tm_16bit_bits_not_set(rtePtr->rteFlags, TM_RTE_REJECT) )
        {
            if ( tm_16bit_one_bit_set(rtePtr->rteFlags, TM_RTE_CLONE) )
/* If entry is for a LAN network destination, clone for specific host */
            {
                rtePtr = tfRtClone(rtePtr, destIpAddr);
            }
        }
        else
        {
            rtePtr = TM_RTE_NULL_PTR;
        }
    }
    return rtePtr;
}

/*
 * tfRtResetCaches() Function Description
 * Called by the router code with TM_RTE_INDIRECT, or TM_RTE_CLONED
 * when all the socket and IP send and forward routing cache
 * entries need to be reset, because a new route has been added
 * (TM_RTE_INDIRECT flag), or because there is no more room in the ARP
 * cache (TM_RTE_CLONED).
 *
 * Parameter       Description
 * rteFlag         TM_RTE_INDIRECT, or TM_RTE_ARP
 *
 * No Return
 */
static void tfRtResetCaches (tt16Bit rteFlag)
{
    tfIpResetCaches(rteFlag);
    tfSocketResetCaches(rteFlag);
}

/*
 * tfRtCacheReset() Function Description
 * Called by the socket interface when the user closes the socket
 * to release the socket routing cache entry with rteFlag == 0xFFFF, or
 * by tfRtResetCaches() to reset an individual cache
 * pointing to an ARP/MCAST/BCAST entry (rteFlag == TM_RTE_CLONED),
 * or pointing to an indirect route (rteFlag == TM_RTE_INDIRECT).
 * We release the routing cache entry, if it corresponds to the type
 * specified in the rteFlag parameter.
 *
 * Parameters
 * Parameter       Description
 * rtcPtr         Pointer to the cache entry
 * rteFlag        either 0xFFFF (any type), or TM_RTE_CLONED
 *                or TM_RTE_INDIRECT (indirect route).
 *
 * No Return
 */

void tfRtCacheReset (ttRtCacheEntryPtr rtcPtr, tt16Bit rteFlag)
{
    ttRteEntryPtr rtePtr;

    if (rtcPtr->rtcRtePtr != TM_RTE_NULL_PTR)
    {
        rtePtr = rtcPtr->rtcRtePtr;
        if ( tm_16bit_one_bit_set(rtePtr->rteFlags, rteFlag) )
        {
            tfRtUnGet(rtcPtr->rtcRtePtr);
            rtcPtr->rtcRtePtr = TM_RTE_NULL_PTR;
        }
    }
}


/*
 * copy oldNode to newNode, reset old node's in flag
 *
 * oldNodePtr value arg, newNodePtr value arg, tempPtr temp var
 */
static void tfRtCopyNode ( ttRtRadixNodePtr oldNodePtr,
                           ttRtRadixNodePtr newNodePtr )
{
    ttRtRadixNodePtr tempPtr;

    *newNodePtr = *oldNodePtr; /* copy old node to new node */
/*
 * If there is a network list attached to old node, make it point to
 * new node
 */
    tempPtr = tm_rt_next_net(oldNodePtr);
    if (tempPtr != TM_RADIX_NULL_PTR)
    {
        tm_rt_prev_net(tempPtr) = newNodePtr;
    }
/* Make the old node's children point to the new node */
    tm_rt_parent(tm_rt_left_child(oldNodePtr)) = newNodePtr;
    tm_rt_parent(tm_rt_right_child(oldNodePtr)) = newNodePtr;
    tempPtr = tm_rt_parent(oldNodePtr); /* parent */
/* Make the old node's parent  point to new node */
    tm_rt_set_new_child(tempPtr, oldNodePtr, newNodePtr);
    oldNodePtr->rtnFlags &= ~TM_RTN_IN; /* no longer in the tree */
}

/*
 * Insert network entry (leafPtr) in sorted list of network entries whose
 * head is nodePtr. On return nodePtr will be leafPtr previous, and nextPtr
 * will be leafPtr next.
 *
 * nodePtr value arg/temp var, nextPtr temp var, leafPtr, maskLen value args
 */
static void tfRtInsertNet ( ttRtRadixNodePtr nodePtr,
                            ttRtRadixNodePtr leafPtr,
                            int              maskLen )
{
    ttRtRadixNodePtr nextPtr;

    nextPtr = tm_rt_next_net(nodePtr);
    while (nextPtr != TM_RADIX_NULL_PTR)
    {
/* Insert leaf with with the longest masks first */
        if ( maskLen > (int)(tm_rt_mask_len(nextPtr)) ) 
        {
            tm_rt_prev_net(nextPtr) = leafPtr;
            break;
        }
/* need to move nodePtr around since list is not cicular */
        nodePtr = nextPtr;
        nextPtr = tm_rt_next_net(nextPtr);
    }
    tm_rt_next_net(leafPtr) = nextPtr;
    tm_rt_prev_net(leafPtr) = nodePtr;
    tm_rt_next_net(nodePtr) = leafPtr;
}

#ifdef TM_RTN_SHIFT_CHAR

static tt16Bit tfRtBitOffset( ttIpAddress    key
                             ,ttIpAddress    ipAddr
                             ,ttIpAddressPtr bitMaskPtr
#ifdef TM_RT_ERROR_PARAM
                             ,int         checkCont
                             ,ttIntPtr    errp
#endif /* TM_RT_ERROR_PARAM */
                             )
{ 
auto    ttIpAddress     bittest;
        tt8BitPtr       ucp;
        tt8BitPtr       ucp2;
        tt8Bit          uc;
        tt16Bit         bits;
        tt16Bit         bytes;

    bittest = tm_ip_xor(key, ipAddr); /* keep only the bits that differ */
    ucp = (tt8BitPtr)&bittest;
    bytes = (tt16Bit)0;
#ifdef TM_TMS320_C3_C5
    while ((((*ucp >> (bytes << 3)) & 0xFF) == TM_8BIT_ZERO) && 
            (bytes < (sizeof(ttIpAddress) << 2)))
    { 
        bytes++;
    } 
    if (bytes != (sizeof(ttIpAddress) << 2))
    {
        bits = TM_RT_BITS_PER_BYTE; /* assume all bits match */
        uc = (*ucp >> (bytes << 3)) & 0xFF;
/* decrease by the number of non matching bits in the failing byte */
        while (uc != TM_8BIT_ZERO)
        {
            bits--;
            uc >>= 1;
        }
#ifdef TM_RT_ERROR_PARAM
        if (checkCont)
        {
            if (((*ucp >> (bytes << 3)) & 0xFF) != tlRt8ContiguousBits[bits])
            {
                *errp = TM_EINVAL;
            }
        }
#endif /* TM_RT_ERROR_PARAM */
    }
    else
    {
        bits = (tt16Bit)0;
    }
    if (bitMaskPtr != (ttIpAddressPtr)0)
    {
        tm_ip_copy(TM_IP_ZERO, *bitMaskPtr);
        *ucp2 |= (0xffffffff & (((TM_RTN_HIGH_BIT >> bits) & 0xFF) << 
                    (bytes << 3)));
    }
#else /* !TM_TMS320_C3_C5 */
    while ((*ucp == TM_8BIT_ZERO) && (bytes < sizeof(ttIpAddress)))
    { 
        ucp++;
        bytes++;
    } 
    if (bytes != sizeof(ttIpAddress))
    {
        bits = TM_RT_BITS_PER_BYTE; /* assume all bits match */
        uc = *ucp;
/* decrease by the number of non matching bits in the failing byte */
        while (uc != TM_8BIT_ZERO)
        {
            bits--;
            uc >>= 1;
        }
#ifdef TM_RT_ERROR_PARAM
        if (checkCont)
        {
            if (*ucp != tlRt8ContiguousBits[bits])
            {
                *errp = TM_EINVAL;
            }
        }
#endif /* TM_RT_ERROR_PARAM */
    }
    else
    {
        bits = (tt16Bit)0;
    }
    if (bitMaskPtr != (ttIpAddressPtr)0)
    {
        tm_ip_copy(TM_IP_ZERO, *bitMaskPtr);
        ucp2 = (tt8BitPtr)bitMaskPtr + bytes;
        *ucp2 = (tt8Bit)( (TM_RTN_HIGH_BIT >> bits) & 0xFF );
    }
#endif /* TM_TMS320_C3_C5 */
    bits = (tt16Bit)(bits + tm_bytes_to_bits(bytes));
#ifdef TM_RT_ERROR_PARAM
    if ((checkCont) && (*errp != TM_EINVAL))
    {
        while (++bytes != sizeof(ttIpAddress))
        {
            if (*++ucp != TM_8BIT_ZERO)
            {
                *errp = TM_EINVAL;
                break;
            }
        }
    }
#endif /* TM_RT_ERROR_PARAM */
    return bits;
}

#endif /* TM_RTN_SHIFT_CHAR */

#ifdef TM_PMTU_DISC
/*
 * tfRtPickNextPlateauMtu function description
 * Find next Path MTU to try.
 * Called with flag parameter set to TM_PMTU_LOWER, if we just have received
 * an ICMP error message with a message size error because we had set the
 * DF bit in the original message, and the IP datagram was too big, and the
 * router sending the ICMP message did not set the next hop MTU field.
 * We need to pick as the next PMTU estimate the greatest plateau value
 * that is less than the current MTU.
 * Called with the flag parameter set to TM_PMTU_HIGHER, if we have
 * successfully sent IP datagrams without occuring fragmentation for
 * the timeout period, and we want to try the next higher Path MTU
 * estimate at the end of the timeout period.
 * Parameters
 * Parameter       Description
 * currentMtu      Current IP Path MTU estimate used
 * flag            either TM_PMTU_LOWER or TM_PMTU_HIGHER
 * Return value
 * Next IP MTU to try
 */
static tt16Bit
tfRtPickNextPlateauMtu(tt16Bit currentMtu, tt8Bit flag)
{
    int     plateauIndex;

    plateauIndex = 0;
/*
 * Find the index to the greatest plateau value that is less or equal
 * than the current MTU.
 */
    while (plateauIndex < TM_PMTU_ENTRIES)
    {
        if (currentMtu >= tlMtuPlateauValues[plateauIndex])
        {
            break;
        }
        plateauIndex++;
    }
/* Pick next plateau MTU to try (lower or higher) */
    if (flag == TM_PMTU_LOWER)
/*
 * Pick as the next PMTU estimate the greatest plateau value that is less
 * than the current MTU.
 */
    {
/*
 * If in the while loop above, we did not find a lower MTU plateau value
 * (plateauIndex == TM_PMTU_ENTRIES), do nothing. We will just return
 * the null entry at the end of the table.
 */
        if (plateauIndex < TM_PMTU_ENTRIES)
/*
 * If in the while loop above, we found the entry that is less or equal than
 * the current MTU.
 */
        {
            if (currentMtu == tlMtuPlateauValues[plateauIndex])
/*
 * If the entry is the same as the current MTU, pick the
 * next value down by increasing  the index. No need to check
 * for table overflow since plateauIndex is less than TM_PMTU_ENTRIES
 * and the table goes from 0 to TM_PMTU_ENTRIES.
 */
            {
                plateauIndex++;
            }
/* 
 * If it is less, do nothing, we will just return that lesser value at the
 * current index.
 */
        }
    }
    else
/* Pick next higher MTU */
    {
        if (plateauIndex != 0)
        {
            plateauIndex--;
        }
        else
        {
/*
 * If we are currently at the biggest possible MTU. There is no new MTU
 * to try. Just return 0, so that we know we do not need try a new value.
 * (Table index goes from 0, to TM_PMTU_ENTRIES, and value at index
 *  TM_PMTU_ENTRIES is 0.)
 */
            plateauIndex = TM_PMTU_ENTRIES;
        }
    }
    return tlMtuPlateauValues[plateauIndex];
}

/*
 * tfRtAddPathMtuEntry function description
 * Add a new host path MTU routing entry.
 * . If routing entry is host routing entry, delete it.
 * . Add new host routing with timeout value, and flags parameters
 * . Get new routing entry, and check that it is a host entry
 * . If nextMtu is non zero, set the routing entry MTU with it.
 * Parameters
 * Parameter    Description
 * rtePtr       Pointer to current routing entry to destination IP address.
 * timeout      Timeout value of new routing entry to insert.
 * flags        Flags value of new routing entry to insert.
 * nextMtu   New Path MTU to use
 *
 * Return values 
 * TM_ENOERROR      New host path MTU routing entry was added
 * TM_EHOSTUNREACH  Destination IP address unreachable
 * TM_ENOBUFS       Not enough memory to allocate new routing entry
 * TM_ENOENT        Could not insert host entry
 */
static int tfRtAddPathMtuEntry( ttRteEntryPtr rtePtr,
                                ttIpAddress   destIpAddress,
                                tt32Bit       timeout,
                                tt16Bit       flags,
                                tt16Bit       nextMtu )
{
    ttDeviceEntryPtr    rteDevPtr;
    ttRteHostGwayUnion  gwayUnion;
    int                 errorCode;
    tt8Bit              rteMhomeIndex;

    rteDevPtr = rtePtr->rteDevPtr;
    rteMhomeIndex = rtePtr->rteMhomeIndex;
    tm_bcopy(&rtePtr->rteHostGwayUnion, &gwayUnion,
             sizeof(ttRteHostGwayUnion));
    if (    tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                   TM_RTE2_HOST | TM_RTE2_UP) )
/*
 * If the current entry is a host entry, remove it.
 */
    {
        tfRtRemoveEntry(rtePtr);
    }
/* Entry added with device MTU */
    errorCode = tfRtLockAdd( rteDevPtr,
                             destIpAddress,
                             TM_IP_HOST_MASK,
                             &gwayUnion,
                             rteMhomeIndex, 1,
                             timeout,
                             flags,
/* no need to lock */
                             TM_8BIT_ZERO);
    if (errorCode == TM_ENOERROR)
    {
        rtePtr = tfRtFind(destIpAddress);
        errorCode = TM_EPERM;
        if (rtePtr != TM_RTE_NULL_PTR)
        {
            if ( tm_16bit_all_bits_set( rtePtr->rteFlags2,
                                        TM_RTE2_HOST | TM_RTE2_UP ) )
            {
                if (nextMtu != 0)
/*
 * If User did not set the MTU, use default MTU (device MTU), otherwise
 * set the MTU to the parameter value.
 */
                {
                    rtePtr->rteMtu = nextMtu;
                }
                errorCode = TM_ENOERROR;
            }
        }
    }
    return errorCode;
}
#endif /* TM_PMTU_DISC */

#ifdef TM_RT_OUTPUT

void tfRtTreePrint (void)
{
    (void)tfRtTreeWalk(tfRtPrintEntry, TM_VOID_NULL_PTR, TM_8BIT_YES);
}


static int tfRtPrintEntry (ttRteEntryPtr rtePtr, ttVoidPtr voidPtr)
{
    ttRtRadixNodePtr    leafPtr;
#ifdef TM_RT_INT_OUTPUT
    ttRtRadixNodePtr    parentPtr;
    ttRtRadixNodePtr    intNodePtr;
    ttRtRadixNodePtr    otherPtr;
    int                 validIntNode;
#endif /* TM_RT_INT_OUTPUT */

    voidPtr = voidPtr; /* compiler */
    leafPtr = tm_rt_rte_to_leaf(rtePtr);
    printf("RTE FLAGS 0x%x 0x%x gway 0x%lx TTL 0x%lx Owner %d clonedPtr 0x%x\n",
                                                (unsigned)rtePtr->rteFlags,
                                                (unsigned)rtePtr->rteFlags2,
                                                ntohl(rtePtr->rteGSGateway),
                                                rtePtr->rteTtl,
                                                (int)rtePtr->rteOwnerCount,
                                                rtePtr->rteClonedPtr);
    tfRtPrintLeaf("LEAF", leafPtr);
#ifdef TM_RT_INT_OUTPUT
    parentPtr = tm_rt_parent(leafPtr);
    if (tm_16bit_one_bit_set(parentPtr->rtnFlags, TM_RTN_NODE))
    {
        tfRtPrintNode("PARENT NODE", parentPtr);
        otherPtr = tm_rt_left_child(parentPtr);
        if (otherPtr != leafPtr)
        {
            if (tm_16bit_one_bit_set(otherPtr->rtnFlags, TM_RTN_NODE))
            {
                tfRtPrintNode("PARENT LEFT CHILD NODE", otherPtr);
            }
            else
            {
                tfRtPrintLeaf("PARENT LEFT CHILD LEAF", otherPtr);
            }
            printf("LEAF IS RIGHT CHILD OF PARENT\n");
        }
        else
        {
            printf("LEAF IS LEFT CHILD OF PARENT\n");
            otherPtr = tm_rt_right_child(parentPtr);
            if (tm_16bit_one_bit_set(otherPtr->rtnFlags, TM_RTN_NODE))
            {
                tfRtPrintNode("PARENT RIGHT CHILD NODE", otherPtr);
            }
            else
            {
                tfRtPrintLeaf("PARENT RIGHT CHILD LEAF", otherPtr);
            }
        }
    }
    else
    {
        tfRtPrintLeaf("LEAF DUP PREV", parentPtr);
        otherPtr = tm_rt_next_dup(leafPtr);
        if (otherPtr != TM_RADIX_NULL_PTR)
        {
            tfRtPrintLeaf("LEAF DUP NEXT", otherPtr);
        }
    }
    intNodePtr = tm_rt_rte_to_int_node(rtePtr);
    validIntNode = tm_16bit_one_bit_set(intNodePtr->rtnFlags, TM_RTN_IN);
    if (validIntNode)
    {
        tfRtPrintNode("INTNODE", intNodePtr);
        otherPtr = tm_rt_parent(intNodePtr);
        tfRtPrintNode("INTNODE PARENT", otherPtr);
        otherPtr = tm_rt_left_child(intNodePtr);
        if (tm_16bit_one_bit_set(otherPtr->rtnFlags, TM_RTN_NODE))
        {
            tfRtPrintNode("INTNODE LEFT CHILD NODE", otherPtr);
        }
        else
        {
            tfRtPrintLeaf("INTNODE LEFT CHILD LEAF", otherPtr);
        }
        otherPtr = tm_rt_right_child(intNodePtr);
        if (tm_16bit_one_bit_set(otherPtr->rtnFlags, TM_RTN_NODE))
        {
            tfRtPrintNode("INTNODE RIGHT CHILD NODE", otherPtr);
        }
        else
        {
            tfRtPrintLeaf("INTNODE RIGHT CHILD LEAF", otherPtr);
        }
        otherPtr = tm_rt_next_net(intNodePtr);
        while (otherPtr != TM_RADIX_NULL_PTR)
        {
            tfRtPrintLeaf("INTNODE NETWORK LIST LEAF", otherPtr);
            otherPtr = tm_rt_next_net(otherPtr);
        }
    }
#endif /* TM_RT_INT_OUTPUT */
    printf("**************************************************\n");
    return TM_ENOENT; /* ask for another entry */
}

static void tfRtPrintLeaf (ttCharPtr msg, ttRtRadixNodePtr leafPtr)
{
    printf( "%s: 0x%x", msg, leafPtr);
    printf( " flags 0x%x destIPAddr 0x%lx destMask 0x%lx\n",
             (unsigned)leafPtr->rtnFlags, ntohl(leafPtr->rtnLSKey),
             ntohl(leafPtr->rtnLSMask) );
}

#ifdef TM_RT_INT_OUTPUT
static void tfRtPrintNode (ttCharPtr msg, ttRtRadixNodePtr nodePtr)
{
    printf( "%s: 0x%x", msg, nodePtr);
    printf( " flags 0x%x bitOffset %d bitMask 0x%lx\n",
            (unsigned)nodePtr->rtnFlags,
            (int)tm_rt_matching_bits(nodePtr),
            ntohl(nodePtr->rtnNSBitMask) );
}
#endif /* TM_RT_INT_OUTPUT */

#endif /* TM_RT_OUTPUT */

/*
 * tfRtModifyDefGatewayMhome function description
 * Update the multihome index for the default gateway routing entry.
 *
 * Parameters
 * Parameter    Description
 * mhomeIndex   new multihome index for the default gateway
 *
 * Return values 
 * TM_ENOERROR  Multihome index successfully updated
 * TM_ENOENT    Could not modify multihome index (entry not found)
 */
int tfRtModifyDefGatewayMhome(tt8Bit mhomeIndex)
{
    ttRteEntryPtr      rtePtr;
    int                errorCode;

    errorCode = TM_ENOENT;

/* 
 * Lock the routing table since tfRtFindIpAddrIpNet requires the tree to be
 * locked, and so we can modify the default gateway entry.
 */
    tm_call_lock_wait(&tm_context(tvRtTreeLock));

/* Find routing table entry for the default gateway */
    rtePtr = tfRtFindIpAddrIpNet(TM_IP_ZERO, TM_IP_ZERO);

/* If default GW exists in the routing table, update it's multihome index */
    if (rtePtr != TM_RTE_NULL_PTR)
    {
        rtePtr->rteMhomeIndex = mhomeIndex;
        errorCode = TM_ENOERROR;
    }


    tm_call_unlock(&tm_context(tvRtTreeLock));

    return errorCode;

}
