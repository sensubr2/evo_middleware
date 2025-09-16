#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <poll.h>
#include <assert.h>

#include <string.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#include "xporting.h"
#include "sml_api.h"

/* server side functions */
PUBFUNC XSTATUS SML_SendContent(_in_   XCONNECTION         xconn,
                                _in_   SML_CONTENT_HEADER  *p_sml_header,
                                _in_   int                 content_len,
                                _in_   char                *p_content,
				_in_   int                 content_aux_len,
				_in_   char                *p_content_aux)
{
  return 0;
}


PUBFUNC XSTATUS SML_SendPMT(_in_   XCONNECTION      xconn,
                            _in_   SML_PMT_HEADER   *p_pmt_header,
                            _in_   int              pmt_length,
                            _in_   char             *p_pmt_data)
{
  return 0;
}

