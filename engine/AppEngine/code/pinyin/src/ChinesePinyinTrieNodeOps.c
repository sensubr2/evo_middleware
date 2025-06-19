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
*  File Name           :  ChinesePinyinAPI.c                                  *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Definitions of functions regarding trie tree node   *
*                           and candidate node operations of Pinyin IME       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#include <string.h>
#ifndef WIN32_VC
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#endif
#include "ChinesePinyinCfg.h"
#include "ChinesePinyinOSSupport.h"
#include "ChinesePinyinTrieNodeOps.h"

#ifdef FEATURE_CHINESE_INPUT_METHOD

static PINYIN_IME_TRIE_TREE_NODE *last_allocated_trie_tree_node = PINYIN_IME_INVALID_NODE;

PINYIN_IME_STATUS PinyinTrie_TraverseTrieTreeFromNode(
    PINYIN_IME_TRIE_TREE_NODE *from_this_node,
    PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_HANDLER traverse_trie_tree_node_handler,
    void *args
    )
{
    PINYIN_IME_TRIE_TREE_NODE *trie_node_tmp = from_this_node;

    PINYIN_IME_TRIE_TREE_NODE *trie_node_stack[20];
    PINYIN_IME_SIZE_TYPE trie_node_stack_depth = 0;

    PINYIN_IME_STATUS status;

    if ( ( from_this_node == PINYIN_IME_INVALID_NODE ) ||
        ( args == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Don't forget to process candidate nodes of current node */
    if ( traverse_trie_tree_node_handler != NULL )
    {
        status = (*traverse_trie_tree_node_handler)( from_this_node, args );
    }

    /* Start node walkings from given trie node */
    trie_node_tmp = PinyinTrie_GetLeftChildNode( from_this_node );

    /* Traverse the sub-tree(view trie_node_current as root) with depth first approach */
    while ( trie_node_tmp != PINYIN_IME_INVALID_NODE ||
            trie_node_stack_depth >= 0 )
    {
        while ( trie_node_tmp != PINYIN_IME_INVALID_NODE )
        {
            /* First traverse its child nodes */
            if ( traverse_trie_tree_node_handler != NULL )
            {
                status = (*traverse_trie_tree_node_handler)( trie_node_tmp, args );
            }

            /* Push stack */
            trie_node_stack[ trie_node_stack_depth++ ] = trie_node_tmp;
            trie_node_tmp = PinyinTrie_GetLeftChildNode( trie_node_tmp );
        }

        /* Then siblings */
        if ( trie_node_stack_depth > 0 )
        {
            /* Only pop stack once there're nodes inside stack */
            trie_node_tmp = trie_node_stack[ trie_node_stack_depth - 1 ];
            trie_node_stack_depth--;
            trie_node_stack[ trie_node_stack_depth ] = 0;

            trie_node_tmp = PinyinTrie_GetNextSiblingNode( trie_node_tmp );
        }
        else
        {
            /* Stack empty: time to exit */
            break;
        }
    }

    return ( PINYIN_IME_STATUS_OK );

}

PINYIN_IME_STATUS PinyinTrie_GetNodeDepth(
    PINYIN_IME_TRIE_TREE_NODE *from_this_node,
    PINYIN_IME_SIZE_TYPE *node_depth
    )
{
    PINYIN_IME_TRIE_TREE_NODE *root_node;

    if ( ( from_this_node == PINYIN_IME_INVALID_NODE ) ||
         ( node_depth == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    root_node = PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_tree_root_node;

    while ( from_this_node != root_node )
    {
        ( *node_depth )++;
        from_this_node = PinyinTrie_GetParentNode( from_this_node );
    }

    return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinTrie_AllocNewTrieNode(
    PINYIN_IME_TRIE_TREE_NODE **new_memory_block )
{
#ifdef EPG_PINYIN_IME_DBG
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.trie_tree_node_count_in_trie++;
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used +=
        ( sizeof( PINYIN_IME_TRIE_TREE_NODE ) - 1 - PINYIN_MAX_INPUT_LEN );
#endif

    /* Allocate memory for new trie tree node */
    if ( PinyinOS_MemoryAlloc(
        sizeof( PINYIN_IME_TRIE_TREE_NODE ),
        (void**)new_memory_block ) != PINYIN_IME_STATUS_OK )
    {
        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
    }

    /* Initialize trie tree associations and link list associations */
    PinyinDS_InitializeTrieNode( &( ( *new_memory_block )->trie_tree_associations ) );
    PinyinDS_InitializeListNode( &( ( *new_memory_block )->link_list_associations ) );

    /* Initialize data members */
    ( *new_memory_block )->number_key_value = 0;
    ( *new_memory_block )->candidate_nodes = NULL;

    /* Append this new trie node into global trie tree node list */
    if ( last_allocated_trie_tree_node != PINYIN_IME_INVALID_NODE )
    {
        PinyinTrie_SetNextTrieNode( last_allocated_trie_tree_node, *new_memory_block );
    }

    last_allocated_trie_tree_node = *new_memory_block;

    return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinTrie_AllocNewCandidateNode(
    PINYIN_IME_CANDIDATE_NODE **new_memory_block )
{

#ifdef EPG_PINYIN_IME_DBG
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.candidate_node_count_in_trie++;
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used +=
        ( sizeof( PINYIN_IME_CANDIDATE_NODE ) - 1 );
#endif

    /* Allocate memory for new candidate node */
    if ( PinyinOS_MemoryAlloc(
        sizeof( PINYIN_IME_CANDIDATE_NODE ),
        (void**)new_memory_block ) != PINYIN_IME_STATUS_OK )
    {
        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
    }

    /* Initialize link list associations */
    PinyinDS_InitializeListNode( &( ( *new_memory_block )->link_list_associations ) );

    /* Initialize data members */
    ( *new_memory_block )->pinyin_str_len = 0;
    ( *new_memory_block )->pinyin_str = NULL;
    ( *new_memory_block )->chinese_candidates_str = NULL;

    return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinTrie_FreeTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node )
{
    PINYIN_IME_STATUS status;

    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    if ( current_node->candidate_nodes != PINYIN_IME_INVALID_NODE )
    {
        PINYIN_IME_CANDIDATE_NODE *chinese_candidate_str = current_node->candidate_nodes;
        PINYIN_IME_CANDIDATE_NODE *next_candidate_node;

        /* Free all candidate nodes under given trie node */
        while ( chinese_candidate_str != PINYIN_IME_INVALID_NODE )
        {
            next_candidate_node = PinyinTrie_GetNextCandidatesNode( chinese_candidate_str );
            PinyinTrie_FreeCandidateNode( chinese_candidate_str );

            chinese_candidate_str = next_candidate_node;
        }
    }

    status = PinyinOS_MemoryFree( current_node );
    current_node = NULL;

    return status;
}

PINYIN_IME_STATUS PinyinTrie_FreeCandidateNode(
    PINYIN_IME_CANDIDATE_NODE *current_node )
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;

    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    if ( current_node->pinyin_str != NULL )
    {
        status = PinyinOS_MemoryFree( current_node->pinyin_str );
        current_node->pinyin_str = NULL;
    }

    if ( current_node->chinese_candidates_str != NULL )
    {
        status = PinyinOS_MemoryFree( current_node->chinese_candidates_str );
        current_node->chinese_candidates_str = NULL;
    }

    status = PinyinOS_MemoryFree( current_node );
    current_node = NULL;

    return status;
}

void PinyinTrie_ResetLastNode( void )
{
    /* Called during destruction of trie tree */
    last_allocated_trie_tree_node = PINYIN_IME_INVALID_NODE;
#ifdef EPG_PINYIN_IME_DBG
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.trie_tree_node_count_in_trie = 0;
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.candidate_node_count_in_trie = 0;
    PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used = 0;
#endif
}

PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetNextSiblingNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node )
{
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node = current_node;

    if ( current_node == NULL )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    trie_tree_node = LINKABLES_GET_NODE_CONTENT(
        PinyinDS_GetNextSiblingTrieNode( &trie_tree_node->trie_tree_associations ),
        trie_tree_associations,
        PINYIN_IME_TRIE_TREE_NODE );

    return ( trie_tree_node );
}

PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetSiblingNodeByKeyValue(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    UBYTE number )
{
    SIBLING_TREE_NODE *sibling_tree_node;
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node = current_node;

    if ( current_node == NULL )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    /* Walk through all siblings and find matching node */
    while( trie_tree_node != PINYIN_IME_INVALID_NODE )
    {
        if ( trie_tree_node->number_key_value == number )
        {
            return trie_tree_node;
        }

        sibling_tree_node = PinyinDS_GetNextSiblingTrieNode(
            &trie_tree_node->trie_tree_associations );

        trie_tree_node = LINKABLES_GET_NODE_CONTENT(
            sibling_tree_node,
            trie_tree_associations,
            PINYIN_IME_TRIE_TREE_NODE );

    }

    return (PINYIN_IME_INVALID_NODE);
}

PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetLeftChildNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node )
{
    SIBLING_TREE_NODE *left_child_node;

    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    left_child_node = PinyinDS_GetLeftChildTrieNode(
        &( current_node->trie_tree_associations ) );

    return LINKABLES_GET_NODE_CONTENT(
        left_child_node,
        trie_tree_associations,
        PINYIN_IME_TRIE_TREE_NODE );
}

PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetParentNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node )
{
    SIBLING_TREE_NODE *parent_node;

    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    parent_node = PinyinDS_GetParentTrieNode(
        &( current_node->trie_tree_associations ) );

    return LINKABLES_GET_NODE_CONTENT(
        parent_node,
        trie_tree_associations,
        PINYIN_IME_TRIE_TREE_NODE );

}
PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetNextTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    return LINKABLES_GET_NODE_CONTENT(
        PinyinDS_GetNextListNode( &current_node->link_list_associations ),
        link_list_associations,
        PINYIN_IME_TRIE_TREE_NODE );
}

PINYIN_IME_STATUS PinyinTrie_SetNextTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *next_trie_node )
{
    return PinyinDS_InsertListNodeAt(
        &( next_trie_node->link_list_associations ),
        &( current_node->link_list_associations ) );
}

PINYIN_IME_STATUS PinyinTrie_SetLeftChildNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *left_child_node )
{
    return PinyinDS_SetLeftChildTrieNode(
        &( current_node->trie_tree_associations ),
        &( left_child_node->trie_tree_associations ) );
}

PINYIN_IME_STATUS PinyinTrie_SetParentNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *parent_node )
{
    return PinyinDS_SetParentTrieNode(
        &( parent_node->trie_tree_associations ),
        &( current_node->trie_tree_associations ) );
}

PINYIN_IME_STATUS PinyinTrie_InsertSiblingNodeAt(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *insert_after_this_node )
{
    return PinyinDS_InsertTrieNodeAsSibling(
        &( current_node->trie_tree_associations ),
        &( insert_after_this_node->trie_tree_associations ) );
}

PINYIN_IME_STATUS PinyinTrie_InsertSiblingNodeAtLastPos(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *new_sibling_node )
{
    PINYIN_IME_TRIE_TREE_NODE *last_sibling_node = new_sibling_node;

    if ( last_sibling_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Get last sibling trie node first */
    while ( new_sibling_node != PINYIN_IME_INVALID_NODE )
    {
        last_sibling_node = new_sibling_node;
        new_sibling_node = PinyinTrie_GetNextSiblingNode( new_sibling_node );
    }

    return PinyinTrie_InsertSiblingNodeAt( current_node, last_sibling_node );
}

PINYIN_IME_CANDIDATE_NODE *PinyinTrie_GetNextCandidatesNode(
    PINYIN_IME_CANDIDATE_NODE *current_node )
{
    PINYIN_IME_CANDIDATE_NODE *trie_tree_node = current_node;

    if ( current_node == NULL )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    trie_tree_node = LINKABLES_GET_NODE_CONTENT(
        PinyinDS_GetNextListNode( &trie_tree_node->link_list_associations ),
        link_list_associations,
        PINYIN_IME_CANDIDATE_NODE );

    return trie_tree_node;
}

PINYIN_IME_CANDIDATE_NODE *PinyinTrie_GetCandidatesNodeByValue(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    UBYTE *value_str,
    PINYIN_IME_SIZE_TYPE pinyin_str_len )
{
    PINYIN_IME_CANDIDATE_NODE *candidate_node;
    LINK_LIST_NODE *link_list_node;

    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    candidate_node = current_node->candidate_nodes;

    if ( candidate_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    link_list_node = PinyinDS_GetNextListNode(
        &( candidate_node->link_list_associations ) );

    /* Walk through the list of candidate nodes for given trie node
       and find matching candidate node */
    while ( link_list_node != PINYIN_IME_INVALID_NODE )
    {
        candidate_node = LINKABLES_GET_NODE_CONTENT(
            candidate_node,
            link_list_associations,
            PINYIN_IME_CANDIDATE_NODE );

        if ( ( candidate_node != PINYIN_IME_INVALID_NODE ) &&
             ( candidate_node->pinyin_str != NULL ) &&
             ( memcmp( candidate_node->pinyin_str, value_str, pinyin_str_len ) == 0 ) )
        {
            return candidate_node;
        }

        link_list_node = PinyinDS_GetNextListNode( link_list_node );
    }

    return ( PINYIN_IME_INVALID_NODE );
}

PINYIN_IME_STATUS PinyinTrie_InsertCandidateNodeAt(
    PINYIN_IME_CANDIDATE_NODE *current_node,
    PINYIN_IME_CANDIDATE_NODE *insert_after_this_node )
{
    return PinyinDS_InsertListNodeAt(
        &( current_node->link_list_associations ),
        &( insert_after_this_node->link_list_associations ) );
}

PINYIN_IME_STATUS PinyinTrie_InsertCandidateNodeAtLastPos(
    PINYIN_IME_CANDIDATE_NODE *current_node,
    PINYIN_IME_CANDIDATE_NODE *node_to_insert_at_list_end )
{
    PINYIN_IME_CANDIDATE_NODE *last_candidate_node = node_to_insert_at_list_end;

    if ( node_to_insert_at_list_end == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Find last candidate node in list first */
    while ( node_to_insert_at_list_end != PINYIN_IME_INVALID_NODE )
    {
        last_candidate_node = node_to_insert_at_list_end;
        node_to_insert_at_list_end = 
            PinyinTrie_GetNextCandidatesNode( node_to_insert_at_list_end );
    }

    return PinyinTrie_InsertCandidateNodeAt( current_node, last_candidate_node );
}

PINYIN_IME_SIZE_TYPE PinyinTrie_GetCandidateNodeCount(
    PINYIN_IME_TRIE_TREE_NODE *current_node )
{
    PINYIN_IME_SIZE_TYPE candidate_node_count = 0;
    PINYIN_IME_CANDIDATE_NODE *candidate_node = PINYIN_IME_INVALID_NODE;

    if ( ( current_node == PINYIN_IME_INVALID_NODE ) ||
        ( current_node->candidate_nodes == PINYIN_IME_INVALID_NODE ) )
    {
        return 0;
    }

    candidate_node = current_node->candidate_nodes;

    while ( candidate_node != PINYIN_IME_INVALID_NODE )
    {
        ++candidate_node_count;
        candidate_node = PinyinTrie_GetNextCandidatesNode( candidate_node );
    }

    return candidate_node_count;
}

#endif

