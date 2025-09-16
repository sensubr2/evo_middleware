#include "soapH.h"
#include "msl.nsmap"
#include "string.h"

void init();

int main(int argc, char **argv)
{ int m, s; /* master and slave sockets */
  struct soap soap;
  soap_init(&soap);
  if (argc < 2)
    soap_serve(&soap);	/* serve as CGI application */
  else
  { 
      init();
      m = soap_bind(&soap, NULL, atoi(argv[1]), 100);
    if (m < 0)
    { soap_print_fault(&soap, stderr);
      exit(-1);
    }
    fprintf(stderr, "Socket connection successful: master socket = %d\n", m);
    for ( ; ; )
    { s = soap_accept(&soap);
      fprintf(stderr, "Socket connection successful: slave socket = %d\n", s);
      if (s < 0)
      { soap_print_fault(&soap, stderr);
        exit(-1);
      } 
      soap_serve(&soap);
      soap_end(&soap);
    }
  }
  return 0;
} 

static int SessionID = 0;

void init()
{
   srand(time(NULL));
   SessionID = rand();
}


int ns__GetSessionID(struct soap *p_soap, struct ns__GetSessionIDResult *p_result)
{     
    p_result->id = SessionID;
    p_result->result = 1;
    return SOAP_OK;
}


int ns__GetServices(struct soap *p_soap, struct ns__GetServicesResult *p_result)
{
    p_result->result = 0;
    strcpy(p_result->names, "BBC;Sky News;Travel Channel");
    return SOAP_OK;
}

int ns__GetEntries(struct soap *p_soap, struct ns__GetEntriesResult *p_result)
{
    p_result->result = 0;
    strcpy(p_result->names, "MPEG2_travel_clear;MPEG4_canal_scrambled;");
    return SOAP_OK;
}

int ns__RecordStart(struct soap *p_soap, char *channel_name, char *file_name, int32_t *p_result)
{
    printf("RecordStart called channel_name=%s, file_name=%s\n", channel_name, file_name);
    *p_result = 1;
    return SOAP_OK;
}

int ns__RecordStop(struct soap *p_soap, char *file_name, int32_t *p_result)
{
    printf("RecordStop called file_name=%s\n", file_name);
    *p_result = 0;
    return SOAP_OK;
}

int ns__RecordDelete(struct soap *p_soap, char *file_name, int32_t *p_result)
{
    printf("RecordDelete called file_name=%s\n", file_name);
    *p_result = 0;
    return SOAP_OK;
}


int ns__PlaybackStart(struct soap *p_soap, char *file_name, int32_t *p_result)
{
    printf("PlaybackStart called file_name=%s\n", file_name);
    *p_result = 0;
    return SOAP_OK;
}

int ns__PlaybackStop(struct soap *p_soap, char *file_name, int32_t *p_result)
{
    printf("PlaybackStop called file_name=%s\n", file_name);
    *p_result = 0;
    return SOAP_OK;
}

int ns__PlaybackSetSpeed(struct soap *p_soap, char *file_name, int32_t speed, int32_t *p_result)
{
    printf("PlaybackSetSpeed called file_name=%s speed=%d\n", file_name, speed);
    *p_result = 0;
    return SOAP_OK;
}

int ns__PlaybackGetSpeed(struct soap *p_soap, char *file_name, struct ns__PlaybackGetSpeedResult *p_result)
{
    printf("PlaybackGetSpeed called file_name=%s\n", file_name);
    p_result->speed = 1000;
    p_result->result = 0;
    return SOAP_OK;
}

int ns__PlaybackSetPosition(struct soap *p_soap, char *file_name, int64_t position, int32_t *p_result)
{
    printf("PlaybackSetPosition called file_name=%s position=%d\n", file_name, position);
    *p_result = 0;
    return SOAP_OK;
}

static int pos_counter = 0;

int ns__PlaybackGetPosition(struct soap *p_soap, char *file_name,  struct ns__PlaybackGetPositionResult *p_result)
{
    printf("PlaybackGetPosition called file_name=%s\n", file_name);
    p_result->position = 1000*pos_counter;
    ++pos_counter;
    p_result->result = 0;
    return SOAP_OK;
}

