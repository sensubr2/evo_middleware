#include <stdio.h>
/*#include <unistd.h>*/
#include <stdlib.h>
#include <string.h>

#include "xtvtypes.h"
#include "sml_api.h"



/*
static union
{
    SML_CONTENT_HEADER content_header;
    SML_PMT_HEADER     pmt_header;
} SmlHeaderUnion;
																						Arv*************/

/* server side functions */
PUBFUNC XSTATUS SML_SendContent(_in_   XCONNECTION         xconn,
                                _in_   SML_CONTENT_HEADER  *p_sml_header,
                                _in_   int                 content_len,
                                _in_   char                *p_content,
				_in_   int                 content_aux_len,
				_in_   char                *p_content_aux)
{
        return XSTATUS_ERROR;
}


PUBFUNC XSTATUS SML_SendPMT(_in_   XCONNECTION      xconn,
                            _in_   SML_PMT_HEADER   *p_pmt_header,
                            _in_   int              pmt_length,
                            _in_   char             *p_pmt_data)
{
        return XSTATUS_ERROR;
}
