/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    File Manager
*  Task/Module Name    :    FILE
*  File Name           :    FMDir.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File directory handling
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.16  $$Author:   HOWROYDN  $$Date:   Mar 16 2001 16:26:36  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "file_int.h"


/* define DEBUG_FM on command line for verification of file links etc. */
#ifdef DEBUG_FM
  /* This debug code works with the ST20 toolset and may
     need to be amended for debugging on other platforms
  */
  #define FM_ASSERT(cond, msg) \
  if (!(cond))                 \
  {                            \
    FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveDirBlock", msg));         \
    assert(0);              \
  }
#else
  #define FM_ASSERT(cond, msg) /* nothing */
#endif /* DEBUG_FM */



/*******************************************************************************
 *
 *  Function Name : FindFile
 *  Description   : Find a file in the directory structure
 *
 *  Parameters    : file_name       The file name including the path
 *                  file_flags      The flags to open the file
 *                  dir_tag         The returned directory block
 *                  dir_entry_no    The returned directory offset
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS FindFile(const UBYTE *file_name, UBYTE *file_flags, MEMORY_TAG *dir_tag, UBYTE *dir_entry_no)
{
    STATUS status = OK;
    FM_DIRECTORY *directory;
    BOOLEAN     sub_directory;
    BOOLEAN     exit;
    BOOLEAN     stop;
    MEMORY_TAG  next_dir_tag;
    MEMORY_TAG  last_dir_tag;
    UBYTE       last_dir_entry;
    int     name_len;
    int     name_pos;
    int     full_len;
    int     dir_no = 0;
    char    *dir_filename;
    BOOLEAN isSameName;

    /* find the length of the directory and file name  without the extra guf*/
    if(file_name == NULL
                 || (name_len = (int)strlen((char*)file_name)) == 0)
	{
    return NOT_OK;
	}

    /* look along the string until ? or # found */
    for (full_len = 0; full_len < name_len; full_len++)
    {
        if (ValidSchemeChar(file_name[full_len]) == FALSE)
            break;
    }

    /* set up the start of the directory tree */
    *dir_tag = g_file_data.dir_start;

    /* loop through the directory and file name */
    for (name_pos = 0; name_pos < full_len;  )
    {
        /* reset variables */
        exit = FALSE;
        stop = FALSE;
        sub_directory = FALSE;

        /* skip over any leading '/'s */
        while (name_pos < full_len && file_name[name_pos] == '/')
        {
            name_pos++;
        }

        /* look for the '/' or the end of the string */
        for (name_len = 0; (name_pos + name_len) < full_len; name_len++)
        {
            if (file_name[name_pos + name_len] == '/')
            {
                /* This is a directory name */
                sub_directory = TRUE;
                break;
            }
            else if (ValidSchemeChar(file_name[name_pos + name_len]) == FALSE)
            {
                break;
            }
        }

        /* loop through the directory pages */
        do
        {
            if (name_len > MAX_NAME_LENGTH)
            {
                /* The length restriction is applied to each component of the pathname */
                status = ERR_FILE_NOT_FOUND;
                exit = TRUE;
            }
            else
            {
                /* lock the directory block so we can scan it */
                status = CMIMemoryLock (*dir_tag, (void**)&directory);
            }

            if (status == OK)
            {
                /* get the default next directory tag */
                next_dir_tag = directory->dir_header.next_dir_tag;

                /* loop through the directory entries */
                for (dir_no = 0; dir_no < FM_NO_DIR_PER_BLOCK; dir_no++)
                {
                    /* if the directory is not empty and the names are the same length */
                    if (directory->dir_entry[dir_no].name_length != 0 &&
                        directory->dir_entry[dir_no].name_length == name_len)
                    {
                        isSameName = FALSE;

                        /* Lock filename memory while we compare it */
                        if (CMIMemoryLock(directory->dir_entry[dir_no].name_tag, (void**)&dir_filename) == OK)
                        {
                            /* Compare filenames */
                            if (strncmp((char*)&file_name[name_pos], dir_filename, name_len) == 0)
                            {
                                isSameName = TRUE;
                            }

                            CMIMemoryUnlock(directory->dir_entry[dir_no].name_tag);
                        }

                        /* if the filenames are the same */
                        if (isSameName)
                        {
                            /* if we are looking at a sub directory */
                            if (directory->dir_entry[dir_no].flags & DIRECTORY)
                            {
                                /* and file we where looking for a directory update the next tag and exit
                                 * else carry on */
                                if (sub_directory == TRUE)
                                {
                                    /* exit do while and for loops */
                                    next_dir_tag = directory->dir_entry[dir_no].ram_tag;
                                    exit = TRUE;
                                    break;
                                }
                            }
                            else
                            {
                                /* if not trying to open a flash file for writing.
                                 * this will allow non flash files with the same name.
                                 */
                                if (!((directory->dir_entry[dir_no].flags & FLASH_FILE) &&
                                    (*file_flags & WRITE)))
                                {
                                    /* exit do while and for loops */
                                    exit = TRUE;
                                    break;
                                }
                            }
                        }
                    }
                }

                /* if file not found and file create and at the end of the directory search */
                if ((exit == FALSE) &&
                    (*file_flags & WRITE) &&
                    (next_dir_tag == FM_END_OF_DIR_LIST))
                {
                    /* find a free entry from the bottom of the directory struct */
                    for (dir_no = (FM_NO_DIR_PER_BLOCK - 1); dir_no >= 0; dir_no--)
                    {
                        /* if directory entry is free stop */
                        if (directory->dir_entry[dir_no].name_length == 0)
                            break;
                    }

                    /* if no free entries in directory block */
                    if (dir_no < 0)
                    {
                        /* go back to the top of the directory list and create new entry there */
                        while (status == OK && stop == FALSE)
                        {
                            /* find the previous dir block */
                            last_dir_tag   = directory->dir_header.previous_dir_tag;
                            last_dir_entry = directory->dir_header.previous_dir_entry;

                            /* if not at the start of the root dir and not at the start of this dir */
                            if (last_dir_tag != FM_END_OF_DIR_LIST && last_dir_entry == FM_NO_DIR_ENTRY_NO)
                            {
                                status = CMIMemoryUnlock(*dir_tag);

                                if (status == OK)
                                {
                                    /* look in the last directory for a free space */
                                    *dir_tag = last_dir_tag;

                                    /* lock the directory block so we can scan it */
                                    status = CMIMemoryLock(*dir_tag, (void**)&directory);

                                    if (status == OK)
                                    {
                                        /* find a free entry from the bottom of the directory struct */
                                        for (dir_no = (FM_NO_DIR_PER_BLOCK - 1); dir_no >= 0; dir_no--)
                                        {
                                            /* if directory entry is free stop */
                                            if (directory->dir_entry[dir_no].name_length == 0)
                                                break;
                                        }

                                        /* if free entry found then stop */
                                        if (dir_no >= 0)
                                            stop = TRUE;
                                    }
                                }
                            }
                            else
                            {
                                /* set the current block up */
                                next_dir_tag = *dir_tag;

                                /* build the new directory at the top of this dir structure or exit with an error */
                                status = CreateDirBlock(&next_dir_tag, directory->dir_header.previous_dir_tag, directory->dir_header.previous_dir_entry);

                                if (status == OK)
                                {
                                    /* make the entry at the bottom of the list and exit loop */
                                    dir_no = (FM_NO_DIR_PER_BLOCK - 1);
                                    stop = TRUE;

                                    /* set the link to the new block and clear the prev entry no */
                                    directory->dir_header.previous_dir_tag = next_dir_tag;
                                    directory->dir_header.previous_dir_entry = FM_NO_DIR_ENTRY_NO;

                                    /* unlock current block */
                                    status = CMIMemoryUnlock(*dir_tag);

                                    if (status == OK)
                                    {
                                        /* look in the new dir */
                                        *dir_tag = next_dir_tag;

                                        /* lock the new directory block so we can use it */
                                        status = CMIMemoryLock(*dir_tag, (void**)&directory);
                                    }
                                }
                            }
                        }
                    }

                    if ((status == OK) && (dir_no >= 0) && (dir_no < FM_NO_DIR_PER_BLOCK)) 
                    {
                        /* if we get here exit */
                        exit = TRUE;

                        /* update the directory struct */
                        /* allocate memory for the filename */
                        status = CMIMemoryRequest(&directory->dir_entry[dir_no].name_tag, 0, (size_t)(name_len + 1));

                        /* if we got the memory */
                        if (status == OK)
                        {
                            /* get the memory's address */
                            status = CMIMemoryLock(directory->dir_entry[dir_no].name_tag, (void**)&dir_filename);
                        }
                        else
                        {
                            status = ERR_FILE_NO_MEMORY;
                        }

                        /* if we also locked the memory */
                        if (status == OK)
                        {
                            strncpy(dir_filename, (char*)&file_name[name_pos], name_len);
                            dir_filename[name_len] = '\0';  /* add null-termination */

                            /* now unlock the filename memory (too bad if it fails!) */
                            CMIMemoryUnlock(directory->dir_entry[dir_no].name_tag);

                            directory->dir_entry[dir_no].name_length = name_len;
                            directory->dir_entry[dir_no].flags = 0;

                            /* if a sub dir create and update */
                            if (sub_directory == TRUE)
                            {
                                /* add directory flag */
                                directory->dir_entry[dir_no].flags |= DIRECTORY;

                                /* unlock current block so we can create a new one */
                                status = CMIMemoryUnlock(*dir_tag);

                                if (status == OK)
                                {
                                    next_dir_tag = FM_END_OF_DIR_LIST;

                                    /* build the new directory structure or exit with an error */
                                    status = CreateDirBlock(&next_dir_tag, *dir_tag, dir_no);

                                    if (status == OK)
                                    {
                                        /* look in the new dir */
                                        *dir_tag = next_dir_tag;

                                        /* lock the new directory block so we can use it */
                                        status = CMIMemoryLock(*dir_tag, (void**)&directory);
                                    }
                                }
                            }
                        }
                    }
                }

                /* return the directory struct to the mem manager */
                if (status == OK)
                    status = CMIMemoryUnlock(*dir_tag);
                else
                    CMIMemoryUnlock(*dir_tag);

                /* look at the next directory */
                if (status == OK)
                {
                    /* if at the end of the directory tree exit */
                    if (next_dir_tag == FM_END_OF_DIR_LIST && exit == FALSE)
                    {
                        exit = TRUE;
                        status = ERR_FILE_NOT_FOUND;
                    }
                    else if (!(sub_directory == FALSE && exit == TRUE))
                    {
                        /* look in the next dirctory */
                        *dir_tag = next_dir_tag;
                    }
                }
            }

        } while (exit == FALSE && status == OK);

        /* on error exit for */
        if (status != OK)
            break;

        /* update start position in string */
        name_pos += name_len;

    }

    /* return dir entry no */
    *dir_entry_no = dir_no;

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ValidSchemeChar
 *  Description   : check for invalid scheme UBYTEs
 *
 *  Parameters    : source      The UBYTE to be checked
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN ValidSchemeChar(UBYTE source)
{
    BOOLEAN result = TRUE;

    /* the # and ? UBYTE are used in http but not in file */
    if (source == '#')
        result = FALSE;
    else if (source == '?')
        result = FALSE;

    return (result);
}

/*******************************************************************************
 *
 *  Function Name : CreateDirBlock
 *  Description   : create a new linked directory block may be linked to a file
 *                  entry or the root directory
 *
 *  Parameters    : linked_dir_tag  Previous directory tag
 *                  org_dir_tag     Next directory tag
 *                  dir_entry_no    The entry no of the dir entry to link to
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CreateDirBlock(MEMORY_TAG *linked_dir_tag, MEMORY_TAG org_dir_tag, UBYTE dir_entry_no)
{
    STATUS          status;
    MEMORY_TAG      new_dir_tag;
    FM_DIRECTORY    *pdir;
    FM_DIRECTORY    *plinked_dir;

    /* alocate the new directory block */
    status = CMIMemoryRequest(&new_dir_tag, 0, sizeof (FM_DIRECTORY));

    /* if we got the memory */
    if (status == OK)
    {
        /* get the memorys address */
        status = CMIMemoryLock(new_dir_tag, (void**)&pdir);

        if (status == OK)
        {
            /* clear the memory down */
            memset(pdir, 0, sizeof (FM_DIRECTORY));

            /* update the linked list */
            pdir->dir_header.previous_dir_tag   = org_dir_tag;
            pdir->dir_header.previous_dir_entry = dir_entry_no;
            pdir->dir_header.next_dir_tag       = *linked_dir_tag;

            /* if the first dir in list point to root */
            if (org_dir_tag == FM_END_OF_DIR_LIST)
                g_file_data.dir_start = new_dir_tag;
            else
            {
                /* lock the linked directory for updating */
                status = CMIMemoryLock(org_dir_tag, (void**)&plinked_dir);

                if (status == OK)
                {
                    /* if updating a dir block linked to a dir block or a Dir entry */
                    if (dir_entry_no == FM_NO_DIR_PER_BLOCK)
                    {
                        /* update the linked list */
                        plinked_dir->dir_header.previous_dir_tag = new_dir_tag;
                        plinked_dir->dir_header.previous_dir_entry = FM_NO_DIR_ENTRY_NO;
                    }
                    else
                    {
                        /* update the linked dir entry */
                        plinked_dir->dir_entry[dir_entry_no].ram_tag = new_dir_tag;
                    }

                    /* re lock the memory */
                    status = CMIMemoryUnlock(org_dir_tag);
                }
            }

            /* update the directory start point */
            *linked_dir_tag = new_dir_tag;

            /* re lock the memory */
            if (status == OK)
                status = CMIMemoryUnlock(new_dir_tag);
            else
                CMIMemoryUnlock(new_dir_tag);
        }
    }
    else
    {
      status = ERR_FILE_NO_MEMORY;
    }


    return (status);
}

/*******************************************************************************
 *
 *  Function Name : RemoveDirBlock
 *  Description   : Remove a linked directory block. May be linked to a file
 *                  entry or the root directory. The block is assumed to be
 *                  empty when the function is called (ie. no entries in use)
 *
 *  Parameters    : dir_tag     The linked directory list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS RemoveDirBlock(MEMORY_TAG *dir_tag)
{
  STATUS          status;
  FM_DIRECTORY    *pdir;

  union dir_union      /* unioned because we only use one at a time */
  {
    FM_DIRECTORY  *next;
    FM_DIRECTORY  *prev;
  }               dir;

  MEMORY_TAG      next_dir_tag = NULL;
  MEMORY_TAG      prev_dir_tag = NULL;
  UBYTE           prev_dir_entry = 0;

  /* lock the memory containing the CURRENT directory block */
  status = CMIMemoryLock(*dir_tag, (void**)&pdir);

  /* if we locked the memory */
  if (status == OK)
  {
    /* if a further block is chained from this one, we must update its PREVIOUS reference */
    if (pdir->dir_header.next_dir_tag != FM_END_OF_DIR_LIST)
    {
      /* lock the memory containing the NEXT directory block */
      status = CMIMemoryLock(pdir->dir_header.next_dir_tag, (void**)&dir.next);

      if (status == OK)
      {
        FM_ASSERT((dir.next->dir_header.previous_dir_tag == *dir_tag),
                  "FMDir, RemoveDirBlock: NEXT block had bad PREVIOUS tag\n");

        FM_ASSERT((dir.next->dir_header.previous_dir_entry == FM_NO_DIR_ENTRY_NO),
                  "FMDir, RemoveDirBlock: NEXT block had bad PREVIOUS entry number\n");

        /* update linked list: copy PREVIOUS reference from CURRENT block */
        dir.next->dir_header.previous_dir_tag = pdir->dir_header.previous_dir_tag;
        dir.next->dir_header.previous_dir_entry = pdir->dir_header.previous_dir_entry;

        /* unlock the NEXT block */
        status = CMIMemoryUnlock(pdir->dir_header.next_dir_tag);
        dir.next = NULL;                    /* make sure we don't use this again! */

        /* NOTE: we don't expect any error here, but we must carry on regardless */

        FM_ASSERT((status == OK),
                  "FMDir, RemoveDirBlock: failed to unlock NEXT block\n");
      }
      else
      {
        /* ERROR: We failed to lock the NEXT block! (Bad tag?)
           The best we can do is terminate the chain cleanly at the CURRENT block */

        FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveDirBlock", "Failed to lock NEXT block - truncating chain"));

        pdir->dir_header.next_dir_tag = FM_END_OF_DIR_LIST;
      }
    }

    /* Carry on regardless of any errors above */
    status = OK;

    /* With the sole exception of the ROOT block, there will always be a PREVIOUS block
       from which the CURRENT block is referenced - this now needs to be updated to
       refer to the NEXT block (if any) */
    if (pdir->dir_header.previous_dir_tag != FM_END_OF_DIR_LIST)
    {
      /* lock the memory containing the PREVIOUS directory block */
      status = CMIMemoryLock(pdir->dir_header.previous_dir_tag, (void**)&dir.prev);

      if (status == OK)
      {
        if (pdir->dir_header.previous_dir_entry == FM_NO_DIR_ENTRY_NO)
        {
          FM_ASSERT((dir.prev->dir_header.next_dir_tag == *dir_tag),
                    "FMDir, RemoveDirBlock: PREVIOUS block had bad NEXT tag\n");

          /* PREVIOUS reference is to a chained directory directory block,
             so we simply need to update its NEXT reference to skip over the
             CURRENT block */

          /* update linked list: copy NEXT reference from CURRENT block */
          dir.prev->dir_header.next_dir_tag = pdir->dir_header.next_dir_tag;
        }
        else
        {
          FM_ASSERT((pdir->dir_header.previous_dir_entry < FM_NO_DIR_PER_BLOCK),
                    "FMDir, RemoveDirBlock: block had illegal PREVIOUS entry number\n");

          FM_ASSERT((dir.prev->dir_entry[pdir->dir_header.previous_dir_entry].ram_tag == *dir_tag),
                    "FMDir, RemoveDirBlock: entry in PREVIOUS block had bad RAM tag\n");

          FM_ASSERT((dir.prev->dir_entry[pdir->dir_header.previous_dir_entry].flags & DIRECTORY),
                    "FMDir, RemoveDirBlock: parent entry is not a DIRECTORY\n");

          /* PREVIOUS reference is to a directory entry, which now needs to
             be updated */

          dir.prev->dir_entry[pdir->dir_header.previous_dir_entry].ram_tag = pdir->dir_header.next_dir_tag;

          /* If this tag is FM_END_OF_DIR_LIST, we will need to delete the
             entry that we've just updated (see recursive call at the end of this function) */
        }

        /* unlock the PREVIOUS block */
        status = CMIMemoryUnlock(pdir->dir_header.previous_dir_tag);
        dir.prev = NULL;                /* make sure we don't use this again! */

        /* NOTE: we don't expect any error here, but we must carry on regardless */

        FM_ASSERT((status == OK),
                  "FMDir, RemoveDirBlock: failed to unlock PREVIOUS block\n");
      }
      else
      {
        FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveDirBlock", "Failed to lock PREVIOUS block - creating orphan"));

        /* ERROR: We failed to lock the PREVIOUS block! (Bad tag?)
           The best we can do is terminate the chain cleanly at the CURRENT block,
           making it a new ROOT block! But we won't link it to the global root tag,
           so we actually end up with a separate parent-less tree. */
        pdir->dir_header.previous_dir_tag = FM_END_OF_DIR_LIST;
        pdir->dir_header.previous_dir_entry = FM_NO_DIR_ENTRY_NO;
      }
    }

    /* save references for recursive removal */
    next_dir_tag   = pdir->dir_header.next_dir_tag;
    prev_dir_tag   = pdir->dir_header.previous_dir_tag;
    prev_dir_entry = pdir->dir_header.previous_dir_entry;

    /* unlock the CURRENT block (regardless of errors, and ignoring errors returned) */
    (void)CMIMemoryUnlock(*dir_tag);
    pdir = NULL;                      /* make sure we don't use this again! */

    /* free CURRENT block - unless it's a ROOT block */
    if (prev_dir_tag != FM_END_OF_DIR_LIST)
    {
      status = CMIMemoryRelease(dir_tag);
    }

    /* if a previous directory linked by reference then may be required to be removed
     * but not if the first dir block (RECURSIVE CALL)
     */
    if (next_dir_tag == FM_END_OF_DIR_LIST &&
        prev_dir_entry != FM_NO_DIR_ENTRY_NO)
    {
      status = RemoveDirEntry(&prev_dir_tag, prev_dir_entry);
    }
  }

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : RemoveDirEntry
 *  Description   : File removal from directory tree via dir tag
 *
 *  Parameters    : dir_tag         The dir tag of the block
 *                  dir_entry_no    The entry no of the object entry
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS RemoveDirEntry(MEMORY_TAG *dir_tag, UBYTE dir_entry_no)
{
    BOOLEAN      remove_dir_block = FALSE;
    FM_DIRECTORY *pdir;
    STATUS       status;
    int          dir_no;

    /* lock the directory for modification */
    status = CMIMemoryLock(*dir_tag, (void**)&pdir);

    if (status == OK)
    {
        /* only change if not a flash file */
        if (!(pdir->dir_entry[dir_entry_no].flags & FLASH_FILE))
        {
            /* if the file is in use somewhere else and not a directory set error */
            if (!(pdir->dir_entry[dir_entry_no].flags & DIRECTORY) &&
                pdir->dir_entry[dir_entry_no].no_of_opens > 0)
            {
                status = ERR_FILE_FILE_IN_USE;
            }
            else
            {
#ifdef DEBUG_FM
                {
                  UBYTE buff[80];
                  UBYTE *pname;
                  if(CMIMemoryLock(pdir->dir_entry[dir_entry_no].name_tag, (void**)&pname) == OK)
                  {
	                  sprintf(buff,
	                          "FMDir, RemoveDirEntry: %s%s\n",
	                          pname,
	                          (pdir->dir_entry[dir_entry_no].flags & DIRECTORY) ? "\\" : "");
	                  CMIMemoryUnlock(pdir->dir_entry[dir_entry_no].name_tag);
	                  FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveDirEntry", "%s", (char *)buff));
                  }
                }
#endif
                /* free the filename buffer */
                status = CMIMemoryRelease(&(pdir->dir_entry[dir_entry_no].name_tag));

                /* mark the directory entry as empty */
                pdir->dir_entry[dir_entry_no].name_length = 0;

                /* release the file's ram if not a directory */
                if (!(pdir->dir_entry[dir_entry_no].flags & DIRECTORY))
                {
                    status = CMIMemoryRelease (&(pdir->dir_entry[dir_entry_no].ram_tag));
                    pdir->dir_entry[dir_entry_no].ram_tag = NULL;
                }
                else /*This is a directory*/
                {
                    /*All files/dirs above should have been deleted by now!*/
                    pdir->dir_entry[dir_entry_no].ram_tag = NULL;
                }


                if (status == OK)
                {
                    /* loop to check if directory empty */
                    for (dir_no = 0; dir_no < FM_NO_DIR_PER_BLOCK; dir_no++)
                    {
                        if (pdir->dir_entry[dir_no].name_length != 0)
                            break;
                    }

                    /* directory block empty */
                    if (dir_no == FM_NO_DIR_PER_BLOCK)
                    {
                        /* collapse directory struct */
                        remove_dir_block = TRUE;
                    }
                }
            }
        }

        /* release the directory block */
        if (status == OK)
        {
            status = CMIMemoryUnlock(*dir_tag);
        }
        else
        {
            CMIMemoryUnlock(*dir_tag);
        }

        /* remove directory block now unlocked ( Recursive Call )*/
        if (status == OK && remove_dir_block == TRUE && *dir_tag != g_file_data.dir_start)
        {
            status = RemoveDirBlock(dir_tag);
        }
    }

    return (status);
}


