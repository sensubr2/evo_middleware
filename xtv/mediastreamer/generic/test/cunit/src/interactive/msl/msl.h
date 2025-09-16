//gsoap ns service name:	msl
//gsoap ns service style:	rpc
//gsoap ns service encoding:	encoded
//gsoap ns service namespace:	http://localhost/msl.wsdl
//gsoap ns service location:	http://localhost/msl_server


struct ns__GetSessionIDResult {
    int32_t            dummy;
    int32_t            id;
    int32_t            result;
};

struct ns__GetServicesResult {
    int32_t            dummy;
    char*              names;
    int32_t            result;
};

struct ns__GetEntriesResult {
    int32_t            dummy;
    char*              names;
    int32_t            result;
};


struct ns__PlaybackGetSpeedResult {
    int32_t dummy;
    int32_t speed;
    int32_t result;
};

struct ns__PlaybackGetPositionResult {
    int32_t dummy;
    int64_t position;
    int32_t result;
};

struct ns__MsTestSessionIdAllocatedResult
{
    int32_t dummy;
    int32_t session_id;
    int32_t result;
}

enum POSITION_REF{
    E_POSITION_REF_BEGIN,
    E_POSITION_REF_CURRENT,
    E_POSITION_REF_END
};


//gsoap ns schema namespace: urn:msl
int ns__GetSessionID(struct ns__GetSessionIDResult *p_result);

int ns__GetServices(struct ns__GetServicesResult *p_result);
int ns__GetEntries(struct ns__GetEntriesResult *p_result);

int ns__LiveStart(char *channel_name, int32_t *p_result);
int ns__LiveStop(char *channel_name, int32_t *p_result);

int ns__RecordStart(char *channel_name, char *file_name, int32_t *p_result);
int ns__RecordStop(char *file_name, int32_t *p_result);
int ns__RecordDelete(char *file_name, int32_t *p_result);

int ns__PlaybackStart(char *file_name, int32_t *p_result);
int ns__PlaybackStop(char *file_name, int32_t *p_result);
int ns__PlaybackSetSpeed(char *file_name, int32_t speed, int32_t *p_result);
int ns__PlaybackGetSpeed(char *file_name, struct ns__PlaybackGetSpeedResult *p_result);
int ns__PlaybackSetPosition(char *file_name, int64_t position, enum POSITION_REF ref, int32_t *p_result);
int ns__PlaybackGetPosition(char *file_name,  struct ns__PlaybackGetPositionResult *p_result);

int ns__SubstLiveStart(char *channel_name, int32_t scenario, int32_t time_before_switch_to_set_splicedef, struct ns__MsTestSessionIdAllocatedResult *p_result); 
int ns__SubstLiveEnd(int32_t session_id, int32_t *p_result); 

int ns__SubstPlaybackStart(char *file_name, int32_t scenario, int32_t time_before_switch_to_set_splicedef, int32_t mode, struct ns__MsTestSessionIdAllocatedResult *p_result); 
int ns__SubstPlaybackEnd(int32_t session_id, int32_t *p_result); 

int ns__SubstPlaybackSetSpeed(int32_t session_id, int32_t speed, int32_t *p_result); 
int ns__SubstPlaybackSetPosition(int32_t session_id, int64_t position, enum POSITION_REF ref, int32_t *p_result);

int ns__SubstPlaybackGetSpeed(int32_t session_id, struct ns__PlaybackGetSpeedResult *p_result); 
int ns__SubstPlaybackGetPosition(int32_t session_id, struct ns__PlaybackGetPositionResult *p_result); 

int ns__UserContentPlaybackStart(char *url, int32_t *p_result);
int ns__UserContentPlaybackStop(char *url, int32_t *p_result);
int ns__UserContentPlaybackSetPosition(long position, int32_t *p_result);
int ns__UserContentPlaybackSetSpeed(int new_speed, int32_t *p_result);




