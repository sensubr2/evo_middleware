#ifndef FS_XML_PARSER_PRIVATE_H
#define FS_XML_PARSER_PRIVATE_H

#include "fs_stack.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FS_XML_MAX_TAGS            100
#define FS_XML_BUFFER_SIZE         16
#define FS_XML_MAX_TAG_LENGTH      128
#define FS_XML_NO_USER_HANDLE      -1
#define FS_END_TAG_BIT             0x80000000

typedef struct FsXmlTagRecord
{
    FILECHAR      m_TagName[FS_XML_MAX_TAG_LENGTH];
    FS_LONG       m_UserHandle;    
    FS_LONG       m_InternalHandle;
} FsXmlTagRecord;

typedef struct FsXmlParser
{
    FS_BYTE*        m_Buffer;                       /* The Loaded file / passed in buffer. */
    FS_BYTE*        m_CurrentByte;                  /* Place holder int m_Buffer. */
    FS_BYTE*        m_CurrentTag;                   /* Points to start of current tag. */
    FS_BYTE*        m_EOF;                          /* Points to end of m_Buffer. */
    FS_BOOLEAN      m_FromFile;                     /* Did we load a file or passed a buffer. */
    FsStack         m_TagStack;                     /* Stack of seen tags for xml validation. */
    FS_BOOLEAN      m_FormatError;

    FsXmlTagRecord  m_TagRecords[FS_XML_MAX_TAGS];  /* List of tags were looking for. */
    int             m_NumTags;

    FILE*           m_pFile;
} FsXmlParser;

#ifdef __cplusplus
}
#endif

#endif
