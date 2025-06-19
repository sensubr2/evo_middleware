/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Pinyin IME                                          *
*  File Name           :  ChinesePinyinDataStructures.h                       *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Data structure definitions and declarations of      *
*                            functions to operate linkable objects for        *
*                            Pinyin IME module                                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_CHINESE_INPUT_METHOD

#ifndef _CHINESE_PINYIN_IME_DATA_STRUCTURES_H_
#define _CHINESE_PINYIN_IME_DATA_STRUCTURES_H_

#include "ChinesePinyinTypes.h"
#include "ChinesePinyinCfg.h"

/* Consider these generic-purpose nodes as guest nodes, and also consider 
    instances of any other types of data structures that you want to make them 
    into trie trees or linked lists as host nodes. To do this, just put 
    guest node into the declaration of host nodes. */

/* Get the content of host nodes from guest nodes */
/* Taken from implementations of list_head in Linux. Data alignments won't affect
   anything here */
#define LINKABLES_GET_NODE_CONTENT( ptr, link_obj_member_name, node_data_type ) \
    ( ptr == PINYIN_IME_INVALID_NODE )? \
    ( PINYIN_IME_INVALID_NODE ): \
    ( ( node_data_type * )( ( UBYTE * )( ptr )- \
      ( UBYTE * )( &( (node_data_type * )0 )->link_obj_member_name ) ) )

/* Left-most child, right sibling representation of trie tree */
/* Generic sibling tree node */
typedef struct sibling_tree_node
{
    struct  sibling_tree_node    *left_child_node;      /* Left-most child */
    struct  sibling_tree_node    *right_sibling_node;   /* Right sibling */
    struct  sibling_tree_node    *parent_node;          /* Parent node */
#ifdef EPG_PINYIN_IME_DBG
    UBYTE   number_key_value;                           /* Debug only: digit key value for current trie node */
#endif
} SIBLING_TREE_NODE;

/* Generic link list node */
typedef struct  link_list_node
{
    struct  link_list_node  *next_node;                 /* Next node in the list */
#ifdef EPG_PINYIN_IME_DBG
    UBYTE   pinyin_str_value[PINYIN_MAX_INPUT_LEN];     /* Debug only: pinyin string value for current candidate node */
#endif
} LINK_LIST_NODE;

/* Operations of generic sibling tree nodes */
/* Get parent node */
SIBLING_TREE_NODE *PinyinDS_GetParentTrieNode( 
    SIBLING_TREE_NODE *current_node );

/* Set parent node */
PINYIN_IME_STATUS PinyinDS_SetParentTrieNode( 
    SIBLING_TREE_NODE *parent_node,
    SIBLING_TREE_NODE *current_node );

/* Get right sibling node of input node */
SIBLING_TREE_NODE *PinyinDS_GetNextSiblingTrieNode( 
    SIBLING_TREE_NODE *current_node );

/* Set input node as the right sibiling of a given node */
PINYIN_IME_STATUS PinyinDS_InsertTrieNodeAsSibling( 
    SIBLING_TREE_NODE *new_sibling_node,
    SIBLING_TREE_NODE *insert_after_this_node );

/* Get Left child node */
SIBLING_TREE_NODE *PinyinDS_GetLeftChildTrieNode( 
    SIBLING_TREE_NODE *current_node );

/* Set Left child node */
PINYIN_IME_STATUS PinyinDS_SetLeftChildTrieNode( 
    SIBLING_TREE_NODE *current_node, 
    SIBLING_TREE_NODE *child_node );

/* Get right-most sibling of given node */
SIBLING_TREE_NODE *PinyinDS_GetLastSiblingTrieNode( 
    SIBLING_TREE_NODE *current_node );

/* Initialize a trie node: set all associates and members to default value */
PINYIN_IME_STATUS PinyinDS_InitializeTrieNode( 
    SIBLING_TREE_NODE *current_node );

/* Operations of generic link list nodes */

/* Get next node of given node */
LINK_LIST_NODE *PinyinDS_GetNextListNode( 
    LINK_LIST_NODE *current_node );

/* Set next node for given node */
PINYIN_IME_STATUS PinyinDS_InsertListNodeAt( 
    LINK_LIST_NODE *new_link_list_node, 
    LINK_LIST_NODE *insert_after_this_node );

/* Initialize a link list node */
PINYIN_IME_STATUS PinyinDS_InitializeListNode( 
    LINK_LIST_NODE *current_node );

#endif

#endif

