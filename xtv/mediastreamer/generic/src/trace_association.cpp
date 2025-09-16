/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "trace_association.hpp"
#include <string.h>
#include <stdio.h> //TBD remove

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ASSOCIATION_PREFFIX "< "
#define ASSOCIATION_SUFFIX " >"


using namespace MSCPP;


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

TRACE_ASSOCIATION::TRACE_ASSOCIATION()
{
    m_is_association_string_ready=false;
    m_p_parent=NULL;
    
}

TRACE_ASSOCIATION::~TRACE_ASSOCIATION()
{

}

void TRACE_ASSOCIATION::SetParentTraceAssociation(TRACE_ASSOCIATION *p_parent)
{
    m_p_parent = p_parent;
    m_is_association_string_ready=false;
}


char* TRACE_ASSOCIATION::GetAssociationString() const
{
    if (m_is_association_string_ready == false)
    {
	PrepareAssociationString();
    }
    return m_association_string;
}

int TRACE_ASSOCIATION::AppendAssociationStrings(char *buffer, const int bufsize) const
{
    int bytes_left = bufsize;
    const char *self_context = GetSelfAssociationContext();
    int self_context_size = strlen(self_context);
    int offset=0;
    bool parent_added_context=false;

    if (m_p_parent != NULL)
    {
	bytes_left = m_p_parent->AppendAssociationStrings(buffer, bytes_left);	
	offset=bufsize-bytes_left;

	if (bytes_left != bufsize)
	{
	    parent_added_context=true;
	}
    }

    /* add a space character between the parents' strings and the child context, if both parent and child strings
     are not empty and there is space for the space character */
    if ((parent_added_context == true) && (self_context_size != 0) && (bytes_left > 0))
    {
	buffer[offset]=' ';
	bytes_left -= 1;
	offset++;
    }

    if (self_context_size <= bytes_left)
    {
	memcpy(buffer + offset, self_context, self_context_size);
	bytes_left -= self_context_size;
    }

    return bytes_left;
}

/* default implementation - empty string. */
const char* TRACE_ASSOCIATION::GetSelfAssociationContext() const
{
    return "";
}

void TRACE_ASSOCIATION::PrepareAssociationString() const
{
    int bytes_left = MAX_ASSOCIATION_STRING-(strlen(ASSOCIATION_PREFFIX) + strlen(ASSOCIATION_SUFFIX) + 1/* null termination*/);
    int orig_bytes = bytes_left;
    int offset = 0;

    /* Add prefix */
    memcpy(m_association_string + offset, ASSOCIATION_PREFFIX, strlen(ASSOCIATION_PREFFIX));
    offset+=strlen(ASSOCIATION_PREFFIX);
      
    /* Add strings from parents and self */
    bytes_left = AppendAssociationStrings(m_association_string + offset, bytes_left);
    offset+=(orig_bytes-bytes_left);

    /* Add suffix */   
    memcpy(m_association_string + offset, ASSOCIATION_SUFFIX, strlen(ASSOCIATION_SUFFIX));
    offset+=strlen(ASSOCIATION_SUFFIX);

    
    m_association_string[offset]=0; /* string termination */
    
    m_is_association_string_ready=true;
}
