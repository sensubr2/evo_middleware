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
*  Description         :  Definitions of functions regarding pinyin           *
*                           dictionary file's reading/parsing for Pinyin IME  *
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
#include "apixdbg.h"
#include "apiofs.h"
#include "applog.h"
#endif

#include "ChinesePinyinCfg.h"

#include "ChinesePinyinOSSupport.h"
#include "ChinesePinyinDataStructures.h"
#include "ChinesePinyinTrieFileOps.h"
#include "ChinesePinyinTrieNodeOps.h"

#ifdef FEATURE_CHINESE_INPUT_METHOD

/* Read data from dictionary file and split contents into lines */
static PINYIN_IME_STATUS PinyinTrie_ReadDataFromFile(
    const UBYTE *file_name,
    PINYIN_TRIE_PROCESS_LINE_FROM_FILE_HANDLER line_handler,
    void *args );

/* Process a line of dictionary file */ 
static PINYIN_IME_STATUS PinyinTrie_ProcessLineTrieFile(
    const UBYTE *read_buffer,
    PINYIN_IME_SIZE_TYPE section_length,
    void *args );

#ifdef EPG_PINYIN_IME_DBG
#define EPGE_DBG(param)	EPGE_PINYIN_DBG(param)
#else
#define EPGE_DBG(param)
#endif

PINYIN_IME_STATUS PinyinTrie_ProcessLineTrieFile(
    const UBYTE *read_buffer,
    PINYIN_IME_SIZE_TYPE line_str_len,
    void *args )
{
    /*
     * A line in dictionary file is like this:
     *
     * [NUMBER_STR][SPACE][PINYIN_STR][SPACE][CHINESE_CHARS][NEWLINE]
     *
     * 1. [NUMBER_STR] is composed of digits from 2-9, with length variable from 1 to 6
     * 2. [PINYIN_STR] is composed of lower case letters, with same length of NUMBER_STR
     * 3. [CHINESE_CHARS] is composed of UTF-8 encoded Chinese chars.
     *
     * A line in dictionary file contains 3 sections: KeyStroke(NUMBER_STR),
     *  PinyinString, ChineseChars.
     *
     * KeyStroke(NUMBER_STR) stands for key press sequence(e.g., '264','34', etc)
     * PinyinString stands for one of possible combinations of chars that a
     *  KeyStroke can denotes
     * ChineseChars stands for all Chinese characters that has same pronounciation
     *  with PinyinString.
     *
     * Example of a line in trie file:
     * 28 bu 补哺捕不布步怖部埠簿
     * [NUMBER_STR] is "28"
     * [PINYIN_STR] is "bu"
     * [CHINESE_CHARS] is "补哺捕不布步怖部埠簿"
     */

    PINYIN_IME_SIZE_TYPE candidate_node_count = 0;
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INTERNAL_ERR;
    PINYIN_IME_SIZE_TYPE char_index_in_line = 0;
    PINYIN_IME_SIZE_TYPE i = 0;
    PINYIN_IME_SIZE_TYPE pinyin_str_len = 0; /* Used as both number string and pinyin string length */
    PINYIN_IME_SIZE_TYPE pinyin_str_begin_index = 0;
    PINYIN_IME_SIZE_TYPE candidate_chars_begin_index = 0;
    PINYIN_IME_SIZE_TYPE candidate_str_len = 0;
    UBYTE number_str[PINYIN_MAX_INPUT_LEN];
    UBYTE pinyin_str[PINYIN_MAX_INPUT_LEN];
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node;
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node_position;
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node_position_last;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinTrie_ProcessLineTrieFile()"));

    args = args; /* suppress warnings */

    /* Sanity checks */
    if ( ( read_buffer == NULL ) ||
       ( line_str_len ) == 0 )
    {
        EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile(): Invalid arguments" ));
        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
    }

    memset( number_str, 0 ,PINYIN_MAX_INPUT_LEN );
    memset( pinyin_str, 0, PINYIN_MAX_INPUT_LEN );

    EPGE_DBG(("[PINYIN][INFO] PinyinTrie_ProcessLineTrieFile():Length of Line: %d", line_str_len ));

    while( read_buffer[char_index_in_line++] != PINYIN_DB_FILE_SECTION_SEPARATOR_CHAR )
    {
        /* Extract Key Stroke sequence */
        /* Actually pinyin string length equals to key stroke len for T9 Pinyin IMEs */
        pinyin_str_len++;
    }

    /* Sanity checks: KeyStroke length must be less than 8, and must be composed by numbers */
    if ( ( pinyin_str_len > PINYIN_MAX_INPUT_LEN ) ||
        ( pinyin_str_len == 0 ) )
    {
        EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile():pinyin_str_len invalid: %d", pinyin_str_len ));
        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
    }

    /* Check if number string contains invalid chars */
    for ( i = 0; i < pinyin_str_len; i++ )
    {
        /* Digits from 2 to 9 are allowed */
        if ( ( read_buffer[i] < PINYIN_VALID_T9_NUM_KEY_MIN ) ||
            ( read_buffer[i] > PINYIN_VALID_T9_NUM_KEY_MAX ) )
        {
            EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile():number_str invalid"));
            return ( PINYIN_IME_STATUS_INTERNAL_ERR );
        }
    }

    /* Update maximum pinyin string length */
    if ( pinyin_str_len >
           PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_pinyin_str_len )
    {
        PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_pinyin_str_len = pinyin_str_len;
    }

    memcpy( number_str, read_buffer, pinyin_str_len );

    EPGE_DBG(("[PINYIN][INFO] PinyinTrie_ProcessLineTrieFile():Number string: %s", number_str ));

    i = 0;

    /* This is where pinyin string begins in the line */
    pinyin_str_begin_index = char_index_in_line;

    while( read_buffer[char_index_in_line++] != PINYIN_DB_FILE_SECTION_SEPARATOR_CHAR )
    {
        /* Extract Pinyin String */
        i++;
    }

    /* Validity checks: */
    /* 1. PinyinString length must be equal to KeyStroke Len */
    if ( i != pinyin_str_len )
    {
        EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile():PinyinString length mismatch: %d, %d",i, pinyin_str_len ));
        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
    }
    /* 2. PinyinString must be composed of lower case chars */
    for ( i = 0; i < pinyin_str_len; i++ )
    {
        if ( read_buffer[ i + pinyin_str_begin_index ] < PINYIN_DB_FILE_VALID_PINYIN_CHAR_MIN ||
            read_buffer[ i + pinyin_str_begin_index ] > PINYIN_DB_FILE_VALID_PINYIN_CHAR_MAX )
        {
            EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile():PinyinString contains invalid char %d:%d", i, read_buffer[ i + pinyin_str_begin_index ]));
            return ( PINYIN_IME_STATUS_INTERNAL_ERR );
        }
    }

    memcpy( pinyin_str, read_buffer + pinyin_str_begin_index, pinyin_str_len );

    EPGE_DBG(("[PINYIN][INFO] PinyinTrie_ProcessLineTrieFile():PinyinString: %s", pinyin_str ));

    /* From char_index_in_line starts ChineseChars */
    candidate_chars_begin_index = char_index_in_line;
    candidate_str_len = ( line_str_len - char_index_in_line );

    EPGE_DBG(("[PINYIN][INFO] PinyinTrie_ProcessLineTrieFile():Candidate string length: %d", candidate_str_len ));

    /* Validity check: candidate string length cannot be too long. */
    if ( ( candidate_str_len > PINYIN_MAX_STRING_LENGTH_CHINESE_CHAR ) ||
        ( candidate_chars_begin_index + candidate_str_len > line_str_len ) ) /* unlikely */
    {
        EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile():Chinese candidate char string too long: %d", candidate_str_len ));
        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
    }

    /* validity check: candidate string whose length greater than 2, and should
       contain only ascii greater than 0x80. Candidate string with length
       smaller than 2(for UTF8) would be considered as 'no candidates'
       for current line. */
    if ( candidate_str_len >= PINYIN_MIN_LEN_SINGLE_CHINESE_CHAR_ENCODED )
    {
        for ( i = candidate_chars_begin_index; i < line_str_len; i++ )
        {
            if ( read_buffer[i] < 0x80 )
            {
                EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile():Chinese candidate string contain invalid chars: %x", read_buffer[i] ));
                return ( PINYIN_IME_STATUS_INTERNAL_ERR );
            }
        }
    }

    /*
     * Now all info inside a line are ready:
     * 1. Key Strokes are used for Trie tree making
     * 2. Pinyin String is used make Candidates Node.
     * 3. Chinese Chars will be added into this Candidate node.
     */

    /* Walk through Trie tree from root */
    trie_tree_node_position = PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_tree_root_node;

    /* 1st trie node contains actual data */
    trie_tree_node_position_last = PinyinTrie_GetLeftChildNode( trie_tree_node_position );

    /* Find proper TrieNode according to KeyStroke string extracted.
       Each digit in key stroke string will lead the tree walking one level down. */
    for ( i = 0; i < pinyin_str_len; i++ )
    {
        /* Case 1: Current trie node has no child available */
        if ( trie_tree_node_position_last == PINYIN_IME_INVALID_NODE )
        {
            /* Create a Child node for current trie node */
            if ( ( status = PinyinTrie_AllocNewTrieNode( &trie_tree_node ) )
                != PINYIN_IME_STATUS_OK )
            {
                EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile(): Memory allocation failed - 1" ));
                return status;
            }

            /* Set this new trie node as children of current trie node */
            PinyinTrie_SetLeftChildNode( trie_tree_node_position, trie_tree_node );

            /* Set Parent relationship for this new trie node */
            PinyinTrie_SetParentNode( trie_tree_node, trie_tree_node_position );

            /* Set Key stroke value for this new trie node */
            trie_tree_node->number_key_value = number_str[i];

#ifdef EPG_PINYIN_IME_DBG
            trie_tree_node->trie_tree_associations.number_key_value = number_str[i];
#endif

        }
        /* Case 2: Current trie node has children trie nodes, then ok to level down */
        else
        {
            PINYIN_IME_TRIE_TREE_NODE *trie_sibling_node_tmp;
            /* Get a sibling trie node whose key value is equal to current digit */
            trie_sibling_node_tmp =
                PinyinTrie_GetSiblingNodeByKeyValue(
                    trie_tree_node_position_last,
                    number_str[i] );

            /* No matching sibling found: Create a sibling trie node and associate
               it with current trie node */
            if ( trie_sibling_node_tmp == PINYIN_IME_INVALID_NODE )
            {
                /* Allocate a new trie node */
                if ( ( status = PinyinTrie_AllocNewTrieNode( &trie_tree_node ) )
                    != PINYIN_IME_STATUS_OK )
                {
                    EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile(): Memory allocation failed - 2", status ));
                    return ( PINYIN_IME_STATUS_INTERNAL_ERR );
                }

                /* Associate it with trie_sibling_node_tmp(left most sibling in this level) */
                PinyinTrie_InsertSiblingNodeAtLastPos(
                    trie_tree_node,
                    trie_tree_node_position_last );

                /* Set Parental relationship */
                PinyinTrie_SetParentNode(
                    trie_tree_node,
                    trie_tree_node_position );

                /* Set Key stroke value for this node */
                trie_tree_node->number_key_value = number_str[i];
#ifdef EPG_PINYIN_IME_DBG
                trie_tree_node->trie_tree_associations.number_key_value = number_str[i];
#endif

            }
            else
            {
                /* Sibling node with matching key value(digit) found.
                   Use this node as start point for searching of next char in KeyStroke */
                trie_tree_node = trie_sibling_node_tmp;
            }
        }

        /* Last char in KeyStroke string. Now it's time to create a CandidateNode
           for current trie node */
        if ( i == ( pinyin_str_len - 1 ) )
        {
            PINYIN_IME_CANDIDATE_NODE *candidate_node;
            PINYIN_IME_CANDIDATE_NODE *candidate_node_tmp;

            /* Check if we need to create a candidate node for current trie node
               If current trie node has a candidate node matching pinyin string
               extracted from current line, then ignore this line */
            candidate_node_tmp = PinyinTrie_GetCandidatesNodeByValue(
                trie_tree_node,
                pinyin_str,
                pinyin_str_len );

            /* If no matching candidate nodes found, create it */
            if ( candidate_node_tmp == PINYIN_IME_INVALID_NODE )
            {
                /* Create a new candidate node */
                if ( ( status = PinyinTrie_AllocNewCandidateNode( &candidate_node ) ) != PINYIN_IME_STATUS_OK )
                {
                    EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile(): Memory allocation failed - 3" ));
                    return ( PINYIN_IME_STATUS_INTERNAL_ERR );
                }

                /* Set its pinyin str */
                if ( ( status = PinyinOS_MemoryAlloc(
                        pinyin_str_len + 1,
                        (void**)&( candidate_node->pinyin_str ) ) ) != PINYIN_IME_STATUS_OK )
                {
                    EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ProcessLineTrieFile(): Memory allocation failed - 4"));
                    return ( PINYIN_IME_STATUS_INTERNAL_ERR );
                }

#ifdef EPG_PINYIN_IME_DBG
                PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used +=
                    ( pinyin_str_len + 1 );
#endif
                /* Copy pinyin string into candidate node */
                memcpy( candidate_node->pinyin_str, pinyin_str, pinyin_str_len );

                /* Add ternimator */
                candidate_node->pinyin_str[ pinyin_str_len ] = '\0';
                candidate_node->pinyin_str_len = pinyin_str_len;

                /* Set its Candidates str */
                if ( candidate_str_len >= PINYIN_MIN_LEN_SINGLE_CHINESE_CHAR_ENCODED )
                {
                    /* Allocate space for candidate chars */
                    if ( ( status = PinyinOS_MemoryAlloc(
                        candidate_str_len + 1,
                        (void**)&( candidate_node->chinese_candidates_str ) ) ) != PINYIN_IME_STATUS_OK )
                    {
                        EPGE_DBG(("[PINYIN][ERROR]PinyinTrie_ProcessLineTrieFile(): Memory Allocation failed - 5" ));
                        return ( PINYIN_IME_STATUS_INTERNAL_ERR );
                    }

#ifdef EPG_PINYIN_IME_DBG
                PinyinTrie_GetPinyinTrieInstance()->pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used +=
                    ( candidate_str_len + 1 );
#endif
                    /* Update maximum length of candidate char string */
                    if ( candidate_str_len >
                        PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_chinese_chars_str_len )
                    {
                        PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_chinese_chars_str_len = candidate_str_len;
                    }

                    /* Copy candidate string into candidate node */
                    memcpy( candidate_node->chinese_candidates_str,
                        read_buffer + candidate_chars_begin_index ,
                        candidate_str_len );

                    candidate_node->chinese_candidates_str[ candidate_str_len ] = '\0';

#ifdef EPG_PINYIN_IME_DBG
                    memcpy( candidate_node->link_list_associations.pinyin_str_value, pinyin_str, pinyin_str_len );
#endif
                }
                /* Associate it with current Trie node: */
                /* Case 1: If current Trie Node has no candidate nodes, make
                           this node as 1st candidate of this trie node */
                if ( trie_tree_node->candidate_nodes == NULL )
                {
                    trie_tree_node->candidate_nodes = candidate_node;
                }
                /* Case 2: If current Trie Nod has candidates, insert it at
                           head of candidates list */
                else
                {
                     PinyinTrie_InsertCandidateNodeAtLastPos( candidate_node, trie_tree_node->candidate_nodes );
                }
            }
            else
            {
                /* Candidate found with current PinyinString. Skip it. Actually this
                   case is unexpected(should not happen) */
                ;
            }
        }

        /* Level down, and get ready for next time treenode searching */
        trie_tree_node_position = trie_tree_node;
        trie_tree_node_position_last = PinyinTrie_GetLeftChildNode( trie_tree_node_position );

        /* Update candidate node count for current trie node */
        candidate_node_count = PinyinTrie_GetCandidateNodeCount( trie_tree_node_position );

        if ( candidate_node_count > PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_pinyin_cnt_for_each_num_str )
        {
            PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_pinyin_cnt_for_each_num_str = candidate_node_count;
        }
    }

	EPGE_EXIT_DBG(("[PINYIN][EXIT]PinyinTrie_ProcessLineTrieFile()"));

    return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinTrie_BuildTrieTree( 
    const UBYTE *file_name )
{
    return PinyinTrie_ReadDataFromFile( 
        file_name, 
        PinyinTrie_ProcessLineTrieFile,
        NULL );
}

PINYIN_IME_STATUS PinyinTrie_ReadDataFromFile( 
    const UBYTE *file_name, 
    PINYIN_TRIE_PROCESS_LINE_FROM_FILE_HANDLER line_handler,
    void *args )
{
    PINYIN_FILE_HANDLE file_handle;
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;
    UBYTE *file_read_buf;
    PINYIN_IME_SIZE_TYPE file_read_position = 0;
    PINYIN_IME_SIZE_TYPE file_actual_read_bytes = 0;
    PINYIN_IME_SIZE_TYPE file_length = 0;
    PINYIN_IME_SIZE_TYPE bytes_to_read = 0;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY]PinyinTrie_ReadDataFromFile()"));

    /* Sanity checks */
    if ( ( file_name == NULL ) ||
        ( line_handler == NULL ) )
    {
		EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ReadDataFromFile() : Invalid arguments"));
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Open dictionary file */
    if ( ( status = PinyinOS_FileOpenForRead( file_name, &file_handle, &file_length ) ) != PINYIN_IME_STATUS_OK )
    {
        EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ReadDataFromFile() : Open file failed"));
        return status;
    }

    /* Skip file header for UTF-8 encoding files: 0xEF 0xBB 0xBF */
    file_read_position += PINYIN_DB_FILE_UTF8_BOM_LENGTH;

    /* Initialize bytes_to_read: */
    if ( ( file_length > file_read_position ) &&
        ( ( file_length - file_read_position ) > PINYIN_FILE_READ_STEP_LEN ) )
    {
		/* Read a block */
        bytes_to_read = PINYIN_FILE_READ_STEP_LEN;
    }
    else
    {
		/* Read last part of file: Some FS drivers don't support to read file
		   longer than actual length */
        if ( file_length > file_read_position )
        {
            bytes_to_read = ( file_length - file_read_position );
        }
        else
        {
            bytes_to_read = 0;
        }
    }

	/* Alloc file reading buffer */
    if ( ( status = PinyinOS_MemoryAlloc(
        PINYIN_FILE_READ_STEP_LEN,
        (void **)&file_read_buf) ) != PINYIN_IME_STATUS_OK )
    {
        EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ReadDataFromFile() : Memory allocation failed - 1"));
        return status;
    }

    memset( file_read_buf, 0, PINYIN_FILE_READ_STEP_LEN );

    /* If bytes_to_read reached 0, EOF is reached. */
    while( bytes_to_read != 0 )
    {
        PINYIN_IME_SIZE_TYPE char_index_in_line = 0;

        memset( file_read_buf, 0, PINYIN_FILE_READ_STEP_LEN );

        /* Read file into buffer */
        if ( ( status = PinyinOS_FileRead(
                            &file_handle,
                            file_read_buf,
                            file_read_position,
                            bytes_to_read,
                            &file_actual_read_bytes ) ) != PINYIN_IME_STATUS_OK )
        {
            EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ReadDataFromFile() : Read file failed"));

            break;
        }

        /* Find where a line ends(0 is the ternimator of last line) */
        while( ( file_read_buf[char_index_in_line] != '\n' ) &&
            ( file_read_buf[char_index_in_line] != 0 ) )
        {
            char_index_in_line++;
        }

        /* If no terminators found inside the buffer, consider this line as invalid */
        if ( char_index_in_line > PINYIN_FILE_READ_STEP_LEN )
        {
            status = PINYIN_IME_STATUS_INTERNAL_ERR;
            EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_ReadDataFromFile() : Line terminator not found in buffer" )) ;
            break;
        }

        /* Process a line */
        status = line_handler(
            file_read_buf,
            char_index_in_line,
            args );

        if ( status != PINYIN_IME_STATUS_OK )
        {
            EPGE_DBG(( "[PINYIN][ERROR] PinyinTrie_ReadDataFromFile() : Line process error")) ;
            break;
        }

        /* Skip '\n' */
        file_read_position += char_index_in_line + PINYIN_DB_NEWLINE_CHAR_LENGTH;

        /* Update bytes_to_read: how many bytes should be read next time. */
		if ( ( file_length > file_read_position ) &&
			( ( file_length - file_read_position ) > PINYIN_FILE_READ_STEP_LEN ) )
		{
			/* Read a block */
			bytes_to_read = PINYIN_FILE_READ_STEP_LEN;
		}
		else
		{
			/* Read last part of file: Some FS drivers don't support to read file
			   longer than actual length */
			if ( file_length > file_read_position )
			{
				bytes_to_read = ( file_length - file_read_position );
			}
			else
			{
				bytes_to_read = 0;
			}
		}

	}

    /* All lines in dictionary file are processed. Close the file */
    PinyinOS_FileClose( &file_handle );

    /* Release file buffer */
    PinyinOS_MemoryFree( file_read_buf );
    file_read_buf = NULL;

	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinTrie_ReadDataFromFile()"));

    return ( status );
}

#endif

