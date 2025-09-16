/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: generic mechanism for adding a string to every debug print, identifying the context of that print.

\*****************************************************************************/

#ifndef TRACE_ASSOCIATION_H
#define TRACE_ASSOCIATION_H

#ifndef __cplusplus
#error
#endif

/* that's a really big number of an association string, but since handling of "not enough place" is difficult
in the sense that the simple and safe solution is to have partial string, I prefer having large space and handling
too big strings by changing their representation when they disturb. */
#define MAX_ASSOCIATION_STRING (50)

namespace MSCPP
{
    class TRACE_ASSOCIATION
    {
    public:	

	char *GetAssociationString() const; /* Returns the association string to be printed in the log. Should not be overridden by an inheriting class. */

	int AppendAssociationStrings(char *buffer, const int bufsize) const; /* Fills buffer with "parents'" strings and then "self" string.
									  Used as part of the framework mechanism and should not be overridden by an inheriting class. */

	void SetParentTraceAssociation(TRACE_ASSOCIATION *p_parent); /* Sets the parent of this object (e.g., for a filter the parent will be an item etc.) */
	

	TRACE_ASSOCIATION();
	~TRACE_ASSOCIATION();

    protected:
	virtual const char *GetSelfAssociationContext() const; /* This is the only function that needs to be overriden if the class has anything to add to the
							  context string. By default implemented as returning an empty string. */

    private:
	void PrepareAssociationString() const; /* called when GetAssociationString() is called and the string is not ready. 
					    After being called the string is ready (m_is_association_string_ready will be set to true) */

	/* sometimes we need to update the association in const objects,
	 *  so we declare the trace members mutable */
	mutable TRACE_ASSOCIATION *m_p_parent;
	mutable bool m_is_association_string_ready;
	mutable char m_association_string[MAX_ASSOCIATION_STRING];

    };
};

#endif /* TRACE_ASSOCIATION_H */
