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
*  File Name           :  ChinesePinyinDataStructures.c                       *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Definitions of functions to operate linkable        *
*                           objects for Pinyin IME module                     *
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
#include "ChinesePinyinDataStructures.h"

#ifdef FEATURE_CHINESE_INPUT_METHOD

/* Sibling tree node operations */

SIBLING_TREE_NODE *PinyinDS_GetParentTrieNode(
    SIBLING_TREE_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    return ( current_node->parent_node );
}

PINYIN_IME_STATUS PinyinDS_SetParentTrieNode(
    SIBLING_TREE_NODE *parent_node,
    SIBLING_TREE_NODE *current_node )
{
    if ( ( current_node == PINYIN_IME_INVALID_NODE ) ||
        ( parent_node == PINYIN_IME_INVALID_NODE ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Should check if current_node already have a parent? */
    current_node->parent_node = parent_node;

    return ( PINYIN_IME_STATUS_OK );
}

SIBLING_TREE_NODE *PinyinDS_GetNextSiblingTrieNode(
    SIBLING_TREE_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    return ( current_node->right_sibling_node );
}

PINYIN_IME_STATUS PinyinDS_InsertTrieNodeAsSibling(
    SIBLING_TREE_NODE *new_sibling_node,
    SIBLING_TREE_NODE *insert_after_this_node )
{
    if ( ( insert_after_this_node == PINYIN_IME_INVALID_NODE ) ||
        ( new_sibling_node == PINYIN_IME_INVALID_NODE ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Case 1: Rightmost sibling: Append this node to sibling list end */
    if ( insert_after_this_node->right_sibling_node == PINYIN_IME_INVALID_NODE )
    {
        insert_after_this_node->right_sibling_node = new_sibling_node;
    }
    /* Case 2: Ordinary case: Insert this node into the sibling list */
    else
    {
        SIBLING_TREE_NODE *temp_node;
        temp_node = insert_after_this_node->right_sibling_node;
        insert_after_this_node->right_sibling_node = new_sibling_node;
        new_sibling_node->right_sibling_node = temp_node;
    }

    return ( PINYIN_IME_STATUS_OK );
}

SIBLING_TREE_NODE *PinyinDS_GetLeftChildTrieNode(
    SIBLING_TREE_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    return ( current_node->left_child_node );
}

PINYIN_IME_STATUS PinyinDS_SetLeftChildTrieNode(
    SIBLING_TREE_NODE *current_node,
    SIBLING_TREE_NODE *child_node )
{
    if ( ( child_node == PINYIN_IME_INVALID_NODE ) ||
        ( current_node == PINYIN_IME_INVALID_NODE ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    current_node->left_child_node = child_node;

    return ( PINYIN_IME_STATUS_OK );
}

SIBLING_TREE_NODE *PinyinDS_GetLastSiblingTrieNode(
    SIBLING_TREE_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    while ( ( current_node->right_sibling_node ) != PINYIN_IME_INVALID_NODE )
    {
        current_node = current_node->right_sibling_node;
    }

    return current_node;
}

PINYIN_IME_STATUS PinyinDS_InitializeTrieNode(
    SIBLING_TREE_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    current_node->left_child_node = PINYIN_IME_INVALID_NODE;
    current_node->right_sibling_node = PINYIN_IME_INVALID_NODE;
    current_node->parent_node = PINYIN_IME_INVALID_NODE;
#ifdef EPG_PINYIN_IME_DBG
    current_node->number_key_value = 0;
#endif

    return ( PINYIN_IME_STATUS_OK );
}

/* LinkList Operations */


LINK_LIST_NODE *PinyinDS_GetNextListNode(
    LINK_LIST_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_INVALID_NODE );
    }

    return ( current_node->next_node );
}

PINYIN_IME_STATUS PinyinDS_InsertListNodeAt(
    LINK_LIST_NODE *new_link_list_node,
    LINK_LIST_NODE *insert_after_this_node )
{
    if ( ( new_link_list_node == PINYIN_IME_INVALID_NODE ) ||
        ( insert_after_this_node == PINYIN_IME_INVALID_NODE ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Case 1: Last node: Append current node to end of list */
    if ( insert_after_this_node->next_node == PINYIN_IME_INVALID_NODE )
    {
        insert_after_this_node->next_node = new_link_list_node;
    }
    /* Case 2: Ordinary Case: Insert current node to specified position */
    else
    {
        LINK_LIST_NODE *temp_node;
        temp_node = insert_after_this_node->next_node;
        insert_after_this_node->next_node = new_link_list_node;
        new_link_list_node->next_node = temp_node;
    }

    return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinDS_InitializeListNode(
    LINK_LIST_NODE *current_node )
{
    if ( current_node == PINYIN_IME_INVALID_NODE )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    current_node->next_node = PINYIN_IME_INVALID_NODE;
#ifdef EPG_PINYIN_IME_DBG
    memset( current_node->pinyin_str_value, 0, PINYIN_MAX_INPUT_LEN );
#endif

    return ( PINYIN_IME_STATUS_OK );
}

#endif

