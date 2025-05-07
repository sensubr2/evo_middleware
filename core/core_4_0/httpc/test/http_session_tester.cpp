#include "CppUTest/TestHarness.h"
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_session_internal.h"
#include "httpresponseprocessor_int.h"


extern "C" SOCKET_STATUS InitWinSocket(SOCKET_OBJECT *socket_obj);
STATUS status;
ULONG  test_obj_id = 0;


extern "C" STRATEGY_RET_STATUS InitSocketSessionObkectId(HTTP_SESSION *session,void *arg)
{
	session->obj_tag = ++test_obj_id;
	return CONTINUE;
}

extern "C" STRATEGY_RET_STATUS InitSocketSessionStateToSendingRequest(HTTP_SESSION *session, void *args)
{
	session->state = SENDING_REQUEST;
	return CONTINUE;
}

extern "C" STRATEGY_RET_STATUS InitSocketSessionStateTo_ObjectLengthKnown(HTTP_SESSION *session, void *args)
{
	session->state = OBJECT_LENGTH_KNOWN;
	return CONTINUE;
}

extern "C" STRATEGY_RET_STATUS InitSocketSessionStateToAwaitingResponse(HTTP_SESSION *session, void *args)
{
	session->state = AWAITING_RESPONSE;
	return CONTINUE;
}

TEST_GROUP(HTTP_SESSION_TESTER)
{
	HTTP_SESSION session;
	HTTP_SESSION *p_session_test;	
	PSESSIONSTRATEGY strategy ;
	STRATEGY_RET_STATUS api_status;
	void *strategy_args;
	void invokesessionapi(void)
	{	
		test_obj_id = 0;
		strategy = (PSESSIONSTRATEGY)InitSocketSessionObkectId;
		SocketSessionIterator(InitSocketSessionObkectId,strategy_args);
	};
	void InitSocketSessionState(void)
 	{
		SocketSessionIterator(InitSocketSessionStateToSendingRequest,strategy_args);
	}

	void InitSocketSessionStateforMatchingPsessionwthObjectID(void)
 	{
		SocketSessionIterator(InitSocketSessionStateTo_ObjectLengthKnown,strategy_args);
	}

	void invoke_objectID_func(void *payload)
	{	
		InitSocketSessionState();
		p_session_test = SocketSessionIterator((PSESSIONSTRATEGY) MatchAbortObjectIdFromOfsPayload, (void *)payload);
	}
	void invoke_Dispatch(HTTP_SESSION *p_session_test)
	{
		CloseCurrentSessionAndDispatchNext(p_session_test);
	}
	void invoke_match_objectID_with_p_session(void *payload)
	{
		InitSocketSessionStateforMatchingPsessionwthObjectID();
		p_session_test = SocketSessionIterator((PSESSIONSTRATEGY) IsPsessionObjectIdMatchWithPayloadObjectId, (void *)payload);
		
	}
};

TEST(HTTP_SESSION_TESTER,iterator_invocation)
{
	test_obj_id = 0;
	invokesessionapi();
	CHECK(test_obj_id==MAX_SOCKET_SESSIONS);
}

TEST(HTTP_SESSION_TESTER,MatchAbortObjectIdFromOfsPayload_should_give_proper_P_session)
{
	p_session_test = &session;
	HTTP_PL_READ_OBJECT read_object;
	HTTP_PL_READ_OBJECT *object = &read_object;
	object->object_tag = 16;
	invokesessionapi();
	invoke_objectID_func(object);
	CHECK(p_session_test->obj_tag==16);
}


TEST(HTTP_SESSION_TESTER,IsPsessionObjectIdMatchWithPayloadObjectIdreturn_breakwithsuccess)
{
	STRATEGY_RET_STATUS api_status;
	p_session_test = &session;
	HTTP_PL_READ_OBJECT read_object;
	HTTP_PL_READ_OBJECT *object = &read_object;
	object->object_tag=20;
	invokesessionapi();
	invoke_match_objectID_with_p_session(object);
	CHECK(p_session_test->obj_tag==20)
	
}

TEST(HTTP_SESSION_TESTER,IsPsessionObjectIdMatchWithPayloadObjectIdreturn_continue)
{
	p_session_test = &session;
	STRATEGY_RET_STATUS api_status;
	HTTP_PL_READ_OBJECT read_object;
	HTTP_PL_READ_OBJECT *object = &read_object;
	object->object_tag=20;
	api_status = IsPsessionObjectIdMatchWithPayloadObjectId(p_session_test, object);
	CHECK(api_status == CONTINUE);
	
}


TEST_GROUP(CLOSECURRENTSESSIONANDDISPATCHNEXT)
{
	HTTP_SESSION session;
	HTTP_SESSION *p_session_test;
	SOCKET_STATUS  status;
	void init(void)
	{
		p_session_test = &session;
		p_session_test->Request.postData_tag = NULL;
		/*p_session_test->buffer_tag = NULL;
		p_session_test->relativeuUli_tag = NULL;*/
		
		p_session_test->http_socket_object.socket_obj.socket_number = INVALID_SOCKET;
		p_session_test->header_buff_obj.curr_indx_to_buffer = 0;
		p_session_test->header_buff_obj.hdr_mem_obj.ptr = NULL;
		p_session_test->header_buff_obj.hdr_mem_obj.size = 0;
		p_session_test->header_buff_obj.hdr_mem_obj.tag = NULL;

		p_session_test->resp_buff_obj.client_buffer = NULL;
		p_session_test->resp_buff_obj.client_buffer_size = 0;
		p_session_test->resp_buff_obj.curr_indx_to_buffer = 0;
		p_session_test->resp_buff_obj.total_bytes_already_read = 0;


		InitWinSocket(&p_session_test->http_socket_object.socket_obj);
	};

	void invokeapi(HTTP_SESSION *p_session_test)
	{		
		CloseCurrentSessionAndDispatchNext(p_session_test);
	}

};

TEST(CLOSECURRENTSESSIONANDDISPATCHNEXT, Make_close_sock_pending_ToTrue)
{
	init();
	invokeapi(p_session_test);
	CHECK(p_session_test->http_socket_object.close_sock_pending ==TRUE);
}
TEST(CLOSECURRENTSESSIONANDDISPATCHNEXT, Make_persistent_conn_used_ToFalse)
{
	init();
	
	invokeapi(p_session_test);
	CHECK(p_session_test->http_socket_object.persistent_conn_used == FALSE);
}
TEST(CLOSECURRENTSESSIONANDDISPATCHNEXT, Make_socket_idle_timer_to_zero)
{
	init();
	
	invokeapi(p_session_test);
	CHECK(p_session_test->http_socket_object.socket_idle_timer == 0);
}
 
TEST(CLOSECURRENTSESSIONANDDISPATCHNEXT, Make_max_number_of_addresses_to_zero)
{
	init();
	
	invokeapi(p_session_test);
	CHECK(p_session_test->http_socket_object.max_number_of_addresses == 0);
}
TEST(CLOSECURRENTSESSIONANDDISPATCHNEXT, Make_current_address_index_to_zero)
{
	init();
	
	invokeapi(p_session_test);
	CHECK(p_session_test->http_socket_object.current_address_index == 0);
}
 
	


TEST_GROUP(ACTION_ABORT_OBJECT_SHOULD)

{
	HTTP_SESSION session;
	HTTP_SESSION *p_session_test;
	HTTP_PL_READ_OBJECT read_object;
	HTTP_PL_READ_OBJECT *object;
	PSESSIONSTRATEGY strategy ;
	void *strategy_args;
	void invokesessionapi(void)
	{	
		test_obj_id = 0;
		strategy = (PSESSIONSTRATEGY)InitSocketSessionObkectId;
		SocketSessionIterator(InitSocketSessionObkectId,strategy_args);
	};
	void InitSocketSessionState(void)
 	{
		SocketSessionIterator(InitSocketSessionStateToAwaitingResponse,strategy_args);
	}

	void invokefuncActionAbort(HTTP_PL_ABORT_OBJECT *payload)
	{
		ActionAbortObject(payload);
	}

	
};
TEST(ACTION_ABORT_OBJECT_SHOULD, OFS_PL_HTTP_RESULT_payload_check)
{
	HTTP_PL_ABORT_OBJECT read_object;
	HTTP_PL_ABORT_OBJECT *object;
	object = &read_object;
	invokesessionapi();
	invokefuncActionAbort(object);

}

TEST_GROUP(CLOSESESSIONWITHOUTCLOSINGSOCKETANDDISPATCHNEXTREQUEST)
{
	HTTP_SESSION session;

	void initSocket_session(HTTP_SESSION *session)
	{
		memset(session,0,sizeof(HTTP_SESSION));
	};

	void invoke_CloseSessionWithoutClosingSocketAndDispatchNextRequest(HTTP_SESSION *session)
	{
		CloseSessionWithoutClosingSocketAndDispatchNextRequest(session);
	}
};

TEST(CLOSESESSIONWITHOUTCLOSINGSOCKETANDDISPATCHNEXTREQUEST,should_give_persistent_connection_asFalse)
{
	initSocket_session(&session);
	invoke_CloseSessionWithoutClosingSocketAndDispatchNextRequest(&session);
	CHECK(session.http_socket_object.persistent_conn_used == FALSE);

}

TEST_GROUP(HANDLECOMPLETEDATADOWNLOADEDWITHHEADER)
{
	HTTP_SESSION session;
	HTTP_PL_READ_OBJECT payload;

	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.resp_buff_obj.client_buffer = (UBYTE *)malloc(39);
		memset((char*)session.resp_buff_obj.client_buffer, 0 , 39);
		session.resp_buff_obj.curr_indx_to_buffer = 0;
		session.resp_buff_obj.total_bytes_already_read = 0;
			InitResponseHandlerToDefault(&(session.response_handler));
	};

	void init_header()
	{
		session.header_buff_obj.hdr_mem_obj.tag = NULL;
		session.header_buff_obj.hdr_mem_obj.ptr = NULL;
		session.header_buff_obj.curr_indx_to_buffer = 0;
		
		session.header_buff_obj.hdr_mem_obj.size = 39;
		status = RequestMemory(&(session.header_buff_obj.hdr_mem_obj));		
		memset((char*)session.header_buff_obj.hdr_mem_obj.ptr, 0, 39);
		strcpy ((char*)session.header_buff_obj.hdr_mem_obj.ptr, "HANDLECOMPLETEDATADOWNLOADEDWITHHEADER");

	}
	void invoke_HandleCompleteDataDownloadedWithHeader(HTTP_SESSION *current_session, ULONG object_file_total_size)
	{
		HandleCompleteDataDownloadedWithHeader(current_session,object_file_total_size);
	};
};

TEST(HANDLECOMPLETEDATADOWNLOADEDWITHHEADER,should_give_session_object_size_as_payload_object_size_20)
{
	ULONG size = 39;
	init_session();
	
	init_header();
	invoke_HandleCompleteDataDownloadedWithHeader(&session,size);
	CHECK(session.resp_buff_obj.total_bytes_already_read == 39);
}

TEST(HANDLECOMPLETEDATADOWNLOADEDWITHHEADER,should_give_session_object_ptr_as_PAYLOAD_OBJECT)
{
	ULONG size = 39;
	init_session();
	
	init_header();

	invoke_HandleCompleteDataDownloadedWithHeader(&session,size);
	CHECK(strcmp((char*)session.resp_buff_obj.client_buffer,"HANDLECOMPLETEDATADOWNLOADEDWITHHEADER") == 0);
}

TEST_GROUP(GETREADSTATUSFORCURRENTSESSION)
{
	HTTP_SESSION session;
	HTTP_PL_READ_OBJECT payload;
	HTTP_READ_STATUS rd_status;
	void initSession(HTTP_SESSION *session)
	{
	memset(session, 0 , sizeof(HTTP_SESSION));
	InitResponseHandlerToDefault(&session->response_handler);
	};

	void initpayload(HTTP_PL_READ_OBJECT *payload)
	{
		memset(payload, 0 , sizeof(HTTP_PL_READ_OBJECT));
	};

	HTTP_READ_STATUS invoke_GetReadStatusForCurrentSession(HTTP_SESSION *current_session)
	{
		return GetReadStatusForCurrentSession(current_session);
	};

};

TEST(GETREADSTATUSFORCURRENTSESSION,Should_return_HTT_RESULT_)
{
	HTTP_READ_STATUS status;
	initSession(&session);
	status = invoke_GetReadStatusForCurrentSession(&session);
	CHECK(status == READ_COMPLETED);
}

TEST_GROUP(ISENTIREFILEDOWNLOADEDWITHHEADER)
{
	BOOLEAN invoke_IsEntireFileDownloadedWithHeader(ULONG left_out_data_length, ULONG object_file_total_size)
	{
		return IsEntireFileDownloadedWithHeader(left_out_data_length,object_file_total_size);
	};

};
TEST(ISENTIREFILEDOWNLOADEDWITHHEADER,IsEntireFileDownloadedWithHeader_shall_returnFALSE)
{
	ULONG remaining_data = 1024;
	ULONG total_size = 2048;
	CHECK(invoke_IsEntireFileDownloadedWithHeader(remaining_data,total_size) == FALSE);

}
TEST(ISENTIREFILEDOWNLOADEDWITHHEADER,IsEntireFileDownloadedWithHeader_shall_returnTRUE)
{
	ULONG remaining_data = 1024;
	ULONG total_size = 512;
	CHECK(invoke_IsEntireFileDownloadedWithHeader(remaining_data,total_size) == TRUE);
}

TEST_GROUP(INITIALISEPERSISTENCONNECTIONSTRATEGY)
{
	ADDR_OBJECT addresses_to_match;
	UBYTE number_of_address ;
	PERSITENT_CONN_STRATEGY_PLOAD addresses_to_match_pload;

	void init_addr_object()
	{
		memset(&addresses_to_match,0,sizeof(ADDR_OBJECT));
	}

	void init_persistent_conn_strategy_payload()
	{
		memset(&addresses_to_match_pload,0,sizeof(PERSITENT_CONN_STRATEGY_PLOAD));
	}


	void invoke_InitialisePersistenConnectionStrategy(ADDR_OBJECT *addresses_to_match, UBYTE number_of_address, PERSITENT_CONN_STRATEGY_PLOAD *addresses_to_match_pload)
	{
		InitialisePersistenConnectionStrategy(addresses_to_match,number_of_address,addresses_to_match_pload);
	}
};

TEST(INITIALISEPERSISTENCONNECTIONSTRATEGY,should_assign_index_as_INVALID_MATCHING_INDEX)
{
	UBYTE addr_num = 4;
	init_addr_object();
	init_persistent_conn_strategy_payload();
	invoke_InitialisePersistenConnectionStrategy(&addresses_to_match,addr_num,&addresses_to_match_pload);
	CHECK(addresses_to_match_pload.match_index == INVALID_MATCHING_INDEX)
}

TEST(INITIALISEPERSISTENCONNECTIONSTRATEGY,should_assign_addr_num_as_4)
{
	UBYTE addr_num = 4;
	init_addr_object();
	init_persistent_conn_strategy_payload();
	invoke_InitialisePersistenConnectionStrategy(&addresses_to_match,addr_num,&addresses_to_match_pload);
	CHECK(addresses_to_match_pload.number_of_address == 4)
}

TEST_GROUP(ISSOCKETIDLEANDSECURE)
{
	HTTP_SESSION p_session_test;

	void init_session()
	{
		memset(&p_session_test,0,sizeof(HTTP_SESSION));
	};
	BOOLEAN invoke_IsSocketIdleAndSecure(HTTP_SESSION *session)
	{
		return IsSocketIdleAndSecure(session);
	};
};


TEST(ISSOCKETIDLEANDSECURE,should_return_false)
{
	init_session();
	CHECK(invoke_IsSocketIdleAndSecure(&p_session_test) == FALSE);
}


TEST_GROUP(FINDFIRSTIDLESECURESOCKET_STRATEGY)
{
	HTTP_SESSION p_session_test;
	
	void init_session()
	{
		memset(&p_session_test,0,sizeof(HTTP_SESSION));
	};
	STRATEGY_RET_STATUS invoke_FindFirstIdleSecureSocket_strategy(HTTP_SESSION *session, void *payload)
	{
		return FindFirstIdleSecureSocket_strategy(session,payload );
	};
};

TEST(FINDFIRSTIDLESECURESOCKET_STRATEGY, FindFirstIdleSecureSocket_strategy_should_return_CONTINUE)
{
	void *payload = NULL;
	init_session();
	CHECK(invoke_FindFirstIdleSecureSocket_strategy(&p_session_test,payload) == CONTINUE);
}

	

TEST_GROUP(FINDDISCONNECTEDSOCKETENTRY_STRAGEGY)
{
	HTTP_SESSION p_session_test;
	
	void init_session_state()
	{
		memset(&p_session_test,0,sizeof(HTTP_SESSION));
		p_session_test.state = DISCONNECTED;
	};

	void init_session()
	{
		memset(&p_session_test,0,sizeof(HTTP_SESSION));
		p_session_test.state = IDLE;
	};


	STRATEGY_RET_STATUS invoke_FindDisconnectedSocketEntry_stragegy(HTTP_SESSION *session, void *payload)
	{
		return FindDisconnectedSocketEntry_stragegy(session,payload );
	};
};
TEST(FINDDISCONNECTEDSOCKETENTRY_STRAGEGY, should_return_break_with_successon_disconnected_state)
{
	void *payload = NULL;
	init_session_state();
	CHECK(invoke_FindDisconnectedSocketEntry_stragegy(&p_session_test,payload) == BREAK_WITH_SUCCESS);

}

TEST(FINDDISCONNECTEDSOCKETENTRY_STRAGEGY, should_return_continue_ifnot_equals_disconnected_state)
{
	void *payload = NULL;
	init_session();
	CHECK(invoke_FindDisconnectedSocketEntry_stragegy(&p_session_test,payload) == CONTINUE);

}

TEST_GROUP(CLOSECURRENTSESSION)
{
	HTTP_SESSION session;
	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		InitWinSocket(&session.http_socket_object.socket_obj);
	};
	void invoke_CloseCurrentSession(HTTP_SESSION *test_session)
	{
		 CloseCurrentSession(test_session);
	};
};

TEST(CLOSECURRENTSESSION, should_return_close_sock_pending_as_TRUE)
{
	init_session();
	invoke_CloseCurrentSession(&session);
	CHECK(session.http_socket_object.close_sock_pending == TRUE);
}

TEST(CLOSECURRENTSESSION, should_return_persistent_conn_as_FALSE)
{
	init_session();
	invoke_CloseCurrentSession(&session);
	CHECK(session.http_socket_object.persistent_conn_used == FALSE);
}

TEST_GROUP(GETOBJECT_FILE_TOTAL_SIZE)
{
	HTTP_SESSION session;
	HTTP_PL_READ_OBJECT payload_obj;

	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.parsed_response.content.size = 1024;
	};

	void init_payload()
	{
		memset(&payload_obj,0,sizeof(HTTP_PL_READ_OBJECT));
		payload_obj.object_size = 512;
	};

	ULONG invoke_GetObject_file_total_size(HTTP_SESSION *test_session, HTTP_PL_READ_OBJECT *test_payload)
	{
		return GetObject_file_total_size(test_session,test_payload);
	};
};

TEST(GETOBJECT_FILE_TOTAL_SIZE,should_return_parsed_content_size)
{
	init_session();
	init_payload();
	CHECK(invoke_GetObject_file_total_size(&session,&payload_obj) == 512);
}

TEST_GROUP(INITIALIZESOCKETSESSIONBUFFERWITHPAYLOADBUFFERSIZE)
{
	HTTP_SESSION session;
	HTTP_PL_READ_OBJECT payload_obj;
	

	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
	};
	void init_payload()
	{
		memset(&payload_obj,0,sizeof(HTTP_PL_READ_OBJECT));
		payload_obj.object_size = 512;
		payload_obj.ptr_object = (UBYTE *)"INITIALIZE";
	};

	void invoke_InitIalizeSocketSessionBufferWithPayloadBufferSize(RESPONSE_BUFFER_OBJECT *buffer, HTTP_PL_READ_OBJECT *test_payload)
	{
		InitIalizeSocketSessionBufferWithPayloadBufferSize(buffer,test_payload);
	};
};

TEST(INITIALIZESOCKETSESSIONBUFFERWITHPAYLOADBUFFERSIZE,should_copy_payload_size_toSession_size)
{
	init_session();
	init_payload();
	invoke_InitIalizeSocketSessionBufferWithPayloadBufferSize(&(session.resp_buff_obj),&payload_obj);
	CHECK(session.resp_buff_obj.client_buffer_size == 512);
}

TEST(INITIALIZESOCKETSESSIONBUFFERWITHPAYLOADBUFFERSIZE,should_copy_payload_ptyr_object_to_session_buffer_ptr)
{
	init_session();
	init_payload();
	invoke_InitIalizeSocketSessionBufferWithPayloadBufferSize(&(session.resp_buff_obj),&payload_obj);
	CHECK(strcmp((char*)session.resp_buff_obj.client_buffer,"INITIALIZE")== 0);
}

TEST_GROUP(GETTOTALBYTESREADMINUSHEADERLENGTH)
{
	HTTP_SESSION session;
	HEADER_BUFFER_OBJECT hdr_buffer;

	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		hdr_buffer.hdr_mem_obj.size = 512;
		hdr_buffer.curr_indx_to_buffer = 256;
	};

	ULONG invoke_GetTotalBytesReadMinusHeaderLength(HEADER_BUFFER_OBJECT *buffer)
	{
		return GetTotalBytesReadMinusHeaderLength(buffer);
	};
};
TEST(GETTOTALBYTESREADMINUSHEADERLENGTH, should_return_the_difference_as_256)
{
	init_session();
	CHECK(invoke_GetTotalBytesReadMinusHeaderLength(&hdr_buffer) == 256);

}


TEST_GROUP(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER)
{
	
	ADDR_OBJECT test_addr;  
	HTTP_SOCKET_OBJECT current_test_session_http_object;
	
	void init_addr_object()
	{
		memset(&test_addr,0,sizeof(ADDR_OBJECT));
	};

	void init_sock_object()
	{
		memset(&current_test_session_http_object,0,sizeof(HTTP_SOCKET_OBJECT));
	};

	void invoke_InitCurrentSessionHttpObjectWithRequredParameter(SOCKET_TYPE socket_type,ADDR_OBJECT *test_addr_obj,
					UBYTE count,BOOLEAN streaming_data,HTTP_SOCKET_OBJECT *test_session_http_object)
	{
		InitCurrentSessionHttpObjectWithRequredParameter(socket_type,test_addr_obj,count,streaming_data,test_session_http_object);
	};
};

TEST(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER, should_assign_socket_idle_timer_as_zero)
{
	UBYTE count = 3;
	BOOLEAN streaming_data = TRUE;
	init_addr_object();
	init_sock_object();
	invoke_InitCurrentSessionHttpObjectWithRequredParameter(LinuxIPV4,&test_addr,count,streaming_data,&current_test_session_http_object);
	CHECK(current_test_session_http_object.socket_idle_timer == 0);
}

TEST(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER, should_assign_socket_sec_ref_as_zero)
{
	UBYTE count = 3;
	BOOLEAN streaming_data = TRUE;
	init_addr_object();
	init_sock_object();
	invoke_InitCurrentSessionHttpObjectWithRequredParameter(LinuxIPV4,&test_addr,count,streaming_data,&current_test_session_http_object);
	CHECK(current_test_session_http_object.socket_obj.sec_sock_ref == 0);
}

TEST(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER, should_assign_socket_num_as_invalid)
{
	UBYTE count = 3;
	BOOLEAN streaming_data = TRUE;
	init_addr_object();
	init_sock_object();
	invoke_InitCurrentSessionHttpObjectWithRequredParameter(LinuxIPV4,&test_addr,count,streaming_data,&current_test_session_http_object);
	CHECK(current_test_session_http_object.socket_obj.socket_number == INVALID_SOCKET);
}

TEST(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER, should_assign_socket_type_as_LINUXIPV4)
{
	UBYTE count = 3;
	BOOLEAN streaming_data = TRUE;
	init_addr_object();
	init_sock_object();
	invoke_InitCurrentSessionHttpObjectWithRequredParameter(LinuxIPV4,&test_addr,count,streaming_data,&current_test_session_http_object);
	CHECK(current_test_session_http_object.socket_obj.socket_type == LinuxIPV4);
}

TEST(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER, should_assign_max_num_socket_as_count_3)
{
	UBYTE count = 3;
	BOOLEAN streaming_data = TRUE;
	init_addr_object();
	init_sock_object();
	invoke_InitCurrentSessionHttpObjectWithRequredParameter(LinuxIPV4,&test_addr,count,streaming_data,&current_test_session_http_object);
	CHECK(current_test_session_http_object.max_number_of_addresses == count);
}

TEST(INITCURRENTSESSIONHTTPOBJECTWITHREQUREDPARAMETER, should_assign_current_address_index_as_zero)
{
	UBYTE count = 3;
	BOOLEAN streaming_data = TRUE;
	init_addr_object();
	init_sock_object();
	invoke_InitCurrentSessionHttpObjectWithRequredParameter(LinuxIPV4,&test_addr,count,streaming_data,&current_test_session_http_object);
	CHECK(current_test_session_http_object.current_address_index == 0);
}

TEST_GROUP(INITIAIALIZESOCKETSESSIONDATA)
{
	HTTP_SESSION session;
	ADDR_OBJECT test_addr;
	 
	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
	};
	
	void invoke_InitiaializeSocketSessionData(HTTP_SESSION *test_session, ADDR_OBJECT *test_addr_obj, UBYTE copy_count, 
									SOCKET_TYPE socket_type, BOOLEAN security_used,BOOLEAN streaming_data)
	{
		InitiaializeSocketSessionData(test_session,test_addr_obj,copy_count,socket_type,security_used,streaming_data);
	};
};

TEST(INITIAIALIZESOCKETSESSIONDATA, should_return_ashttp_security_used)
{
	BOOLEAN streaming_data = TRUE;
	init_session();
	invoke_InitiaializeSocketSessionData(&session,&test_addr,1,LinuxIPV4,TRUE,TRUE);
	CHECK(session.http_socket_object.IsSecureSocket == TRUE);
}




TEST_GROUP(COPYFEWLEFTOUTDATATOOFSOBJECTAREA)
{
	char payload_ptr[40];
	HTTP_SESSION session;
	HTTP_PL_READ_OBJECT payload_obj;
	STATUS status;


	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.resp_buff_obj.client_buffer = (UBYTE *)malloc(sizeof(payload_ptr));
		strcpy((char*)session.resp_buff_obj.client_buffer,payload_ptr);
		session.resp_buff_obj.curr_indx_to_buffer = 0;
		session.resp_buff_obj.total_bytes_already_read = 0;
	};
	void init_payload()
	{
		memset(&payload_obj,0,sizeof(HTTP_PL_READ_OBJECT));
		payload_obj.ptr_object = (UBYTE *)malloc(sizeof(payload_ptr));
	};
	void init_header()
	{
		session.header_buff_obj.hdr_mem_obj.tag = NULL;
		session.header_buff_obj.hdr_mem_obj.ptr = NULL;
		session.header_buff_obj.curr_indx_to_buffer = 0;
		
		session.header_buff_obj.hdr_mem_obj.size = 34;
		status = RequestMemory (&(session.header_buff_obj.hdr_mem_obj));
		
		memset((char*)session.header_buff_obj.hdr_mem_obj.ptr, 0, 34);
		strcpy ((char*)session.header_buff_obj.hdr_mem_obj.ptr, "HANDLEFEWBYTESREADWITHHEADER");

	}

	void invoke_CopyFewLeftOutDataToOFSObjectArea(HEADER_BUFFER_OBJECT *header_buff, RESPONSE_BUFFER_OBJECT *resp_buff, ULONG rem_data)
	{
		CopyFewLeftOutDataToOFSObjectArea(header_buff,resp_buff,rem_data);
	};

};

TEST(COPYFEWLEFTOUTDATATOOFSOBJECTAREA, payload_buffer_should_copy_session_buffer_ptr)
{
	ULONG data_length = 33;
	strcpy(payload_ptr,"HANDLEFEWBYTESREADWITHHEADER");
	init_session();
	init_payload();
		init_header();
	invoke_CopyFewLeftOutDataToOFSObjectArea(&(session.header_buff_obj),&(session.resp_buff_obj),data_length);
	CHECK(strcmp((const char *)session.resp_buff_obj.client_buffer, "HANDLEFEWBYTESREADWITHHEADER") == 0);
}
 
TEST_GROUP(HANDLEFEWBYTESREADWITHHEADER)
{
	char payload_ptr[40];
	HTTP_SESSION session;
	HTTP_PL_READ_OBJECT payload_obj;
	STATUS status;


	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
		session.resp_buff_obj.client_buffer = (UBYTE *)malloc(sizeof(payload_ptr));
		strcpy((char*)session.resp_buff_obj.client_buffer,payload_ptr);
		session.resp_buff_obj.curr_indx_to_buffer = 0;
		session.resp_buff_obj.total_bytes_already_read = 0;
	};
	void init_payload()
	{
		memset(&payload_obj,0,sizeof(HTTP_PL_READ_OBJECT));
		payload_obj.ptr_object = (UBYTE *)malloc(sizeof(payload_ptr));
	};
	void init_header()
	{
		session.header_buff_obj.hdr_mem_obj.tag = NULL;
		session.header_buff_obj.hdr_mem_obj.ptr = NULL;
		session.header_buff_obj.curr_indx_to_buffer = 0;
		
		session.header_buff_obj.hdr_mem_obj.size = 34;
		status = RequestMemory (&(session.header_buff_obj.hdr_mem_obj));		
		memset((char*)session.header_buff_obj.hdr_mem_obj.ptr, 0, 34);
		strcpy ((char*)session.header_buff_obj.hdr_mem_obj.ptr, "HANDLEFEWBYTESREADWITHHEADER");

	}
	void invoke_HandleFewBytesReadWIthHeader(HTTP_SESSION *session,
											  ULONG rem_data,ULONG rem_file_size)
	{

		HandleFewBytesReadWIthHeader(session,rem_data,rem_file_size);
	};
};



TEST(HANDLEFEWBYTESREADWITHHEADER,should_set_buffer_tag_as_NULL)
{
	ULONG data_length = 29;
	ULONG file_size = 1024;

	strcpy(payload_ptr,"HANDLEFEWBYTESREADWITHHEADER");
	init_session();
	init_payload();
	init_header();
	invoke_HandleFewBytesReadWIthHeader(&session,data_length,file_size);
	CHECK(session.header_buff_obj.hdr_mem_obj.tag == NULL);

}

TEST(HANDLEFEWBYTESREADWITHHEADER,should_byte_count_as_data_length)
{
	ULONG data_length = 29;
	ULONG file_size = 1024;
	strcpy(payload_ptr,"HANDLEFEWBYTESREADWITHHEADER");
	init_session();
	init_payload();
		init_header();
	invoke_HandleFewBytesReadWIthHeader(&session,data_length,file_size);
	CHECK(session.resp_buff_obj.curr_indx_to_buffer == data_length);

}



TEST(HANDLEFEWBYTESREADWITHHEADER,should_assign_state_as_READING_OBJECT)
{
	ULONG data_length = 29;
	ULONG file_size = 1024;
	strcpy(payload_ptr,"HANDLEFEWBYTESREADWITHHEADER");
	init_session();
	init_payload();
		init_header();
	invoke_HandleFewBytesReadWIthHeader(&session,data_length,file_size);
	CHECK(session.state == READING_OBJECT);

}

TEST_GROUP(COPYADDRESSFROMSOURCETODESTINATION)
{
	ADDR_OBJECT src_addr,dest_addr;

	void init_addr_object()
	{
		memset(&src_addr,0,sizeof(ADDR_OBJECT));
		memset(&dest_addr,0,sizeof(ADDR_OBJECT));
		strcpy(src_addr.ip_addr,"192.168.0.201");
		src_addr.port = 80;
		src_addr.address_type = IP_V4;
	}
	void invoke_CopyAddressFromSourceToDestination(ADDR_OBJECT *test_addr1, ADDR_OBJECT* test_addr2, UBYTE addr_num)
	{
		CopyAddressFromSourceToDestination(test_addr1,test_addr2,addr_num);
	}
};
TEST(COPYADDRESSFROMSOURCETODESTINATION, destination_addr_should_return_src_port_80)
{
	init_addr_object();
	invoke_CopyAddressFromSourceToDestination(&src_addr,&dest_addr,1);
	CHECK(dest_addr.port == 80);
}

TEST(COPYADDRESSFROMSOURCETODESTINATION, destination_addr_should_return_addr_type_as_0)
{
	init_addr_object();
	invoke_CopyAddressFromSourceToDestination(&src_addr,&dest_addr,1);
	CHECK(dest_addr.address_type == IP_V4);
}

TEST(COPYADDRESSFROMSOURCETODESTINATION, destination_addr_should_return_ip_addr_as_src_addr_ip)
{
	init_addr_object();
	invoke_CopyAddressFromSourceToDestination(&src_addr,&dest_addr,1);
	CHECK(strcmp(dest_addr.ip_addr,"192.168.0.201") == 0);
}
//
//TEST_GROUP(FINDOLDESTIDLESOCKETENTRY_STRAGEGY)
//{
//	HTTP_SESSION session;
//	OLDEST_IDLE_CONNECTION_STRATEGY_PLOAD idle_strategy_pld;
//	void init_session()
//	{
//		memset(&session,0,sizeof(HTTP_SESSION));
//		session.state = IDLE;
//	};
//	void init_idle_strategy_pld()
//	{
//		memset(&idle_strategy_pld,0,sizeof(OLDEST_IDLE_CONNECTION_STRATEGY_PLOAD));
//	};
//
//	STRATEGY_RET_STATUS invoke_FindOldestIdleSocketEntry_stragegy(HTTP_SESSION *test_session, void *test_strategy_pload)
//	{
//		return FindOldestIdleSocketEntry_stragegy(test_session,test_strategy_pload);
//	};
//};
//TEST(FINDOLDESTIDLESOCKETENTRY_STRAGEGY, should_return_strategy_timer_assocket_idle_timer)
//{
//	void *payload = NULL;
//	init_session();
//	init_idle_strategy_pld();
//	CHECK(invoke_FindOldestIdleSocketEntry_stragegy(&session,payload) == CONTINUE);
//
//}

TEST_GROUP(GETMATCHINGADDRESSINDEX)
{
	PERSITENT_CONN_STRATEGY_PLOAD test_addr_to_match_pload;
	ADDR_OBJECT search_addr;
	SOCKET_OBJECT test_sock_obj;

	void init_strategy_pload()
	{
		memset(&test_addr_to_match_pload,0,sizeof(PERSITENT_CONN_STRATEGY_PLOAD));
	}
	void init_addr()
	{
		memset(&search_addr,0,sizeof(ADDR_OBJECT));
	}
	void init_sock_obj()
	{
		memset(&test_sock_obj,0,sizeof(SOCKET_OBJECT));
	};

	BOOLEAN invoke_GetMatchingAddressIndex(PERSITENT_CONN_STRATEGY_PLOAD *strategy_addr, 
								ADDR_OBJECT *test_addr,SOCKET_OBJECT *test_obj)
	{
		return GetMatchingAddressIndex(strategy_addr,test_addr,test_obj);
	};

};


TEST_GROUP(INITIALISEHTTPSOCKETOBJECTFORREUSE)
{
	HTTP_SOCKET_OBJECT test_session_sock_obj;
	ADDR_OBJECT test_addr;
	void init_sock_object()
	{
		memset(&test_session_sock_obj,0,sizeof(HTTP_SOCKET_OBJECT));
	};
	void init_addr()
	{
		memset(&test_addr,0,sizeof(ADDR_OBJECT));
		strcpy(test_addr.ip_addr,"192.168.0.201");
		test_addr.port = 80;
		test_addr.address_type = IP_V4;
	};

	void invoke_InitialiseHttpSocketObjectForReuse(HTTP_SOCKET_OBJECT *test_obj, 
										SOCKET_TYPE sock_type, 
										ADDR_OBJECT *addr, UBYTE count)
	{
		InitialiseHttpSocketObjectForReuse(test_obj,sock_type,addr,count);
	};
};

TEST(INITIALISEHTTPSOCKETOBJECTFORREUSE,should_return_max_number_of_addresses_as_count)
{
	init_sock_object();
	init_addr();
	invoke_InitialiseHttpSocketObjectForReuse(&test_session_sock_obj,LinuxIPV4,&test_addr,1);
	CHECK(test_session_sock_obj.max_number_of_addresses == 1);

}

TEST(INITIALISEHTTPSOCKETOBJECTFORREUSE,should_return_current_address_index_as_zero)
{
	init_sock_object();
	init_addr();
	invoke_InitialiseHttpSocketObjectForReuse(&test_session_sock_obj,LinuxIPV4,&test_addr,1);
	CHECK(test_session_sock_obj.current_address_index == 0);

}

TEST(INITIALISEHTTPSOCKETOBJECTFORREUSE,should_return_socket_idle_timer_as_zero)
{
	init_sock_object();
	init_addr();
	invoke_InitialiseHttpSocketObjectForReuse(&test_session_sock_obj,LinuxIPV4,&test_addr,1);
	CHECK(test_session_sock_obj.socket_idle_timer == 0);

}

TEST(INITIALISEHTTPSOCKETOBJECTFORREUSE,should_return_socket_type_as_LinuxIPV4)
{
	init_sock_object();
	init_addr();
	invoke_InitialiseHttpSocketObjectForReuse(&test_session_sock_obj,LinuxIPV4,&test_addr,1);
	CHECK(test_session_sock_obj.socket_obj.socket_type == LinuxIPV4);

}

TEST_GROUP(PREPARESOCKETSESSIONFORREUSE)
{
	HTTP_SESSION session;
	ADDR_OBJECT test_addr;
	STATUS api_status;

	void init_session()
	{
		memset(&session,0,sizeof(HTTP_SESSION));
	};

	void init_addr()
	{
		memset(&test_addr,0,sizeof(ADDR_OBJECT));
		strcpy(test_addr.ip_addr,"192.168.0.201");
		test_addr.port = 80;
		test_addr.address_type = IP_V4;
	};
	STATUS invoke_PrepareSocketSessionForReuse(HTTP_SESSION *reuse_session,BOOLEAN secure,
												SOCKET_TYPE sock_type,ADDR_OBJECT *addr,UBYTE count)

	{
		return PrepareSocketSessionForReuse(reuse_session,secure,sock_type,addr,count);
	};
};

TEST(PREPARESOCKETSESSIONFORREUSE,should_return_api_status_asOK)
{
	init_session();
	init_addr();
	api_status = invoke_PrepareSocketSessionForReuse(&session,FALSE,LinuxIPV4,&test_addr,1);
	CHECK(api_status == OK);
}

TEST_GROUP(COPYPEERADDRESSTOLOCALADDRESS)
{
	ADDR_OBJECT local_addr,peer_addr;
	
	void init_addr()
	{
		memset(&local_addr,0,sizeof(ADDR_OBJECT));
		memset(&peer_addr,0,sizeof(ADDR_OBJECT));
		strcpy(peer_addr.ip_addr,"192.168.0.40");
		peer_addr.port = 80;
	};
	void invoke_CopyPeerAddressToLocalAddress(ADDR_OBJECT *peer_addr_obj, ADDR_OBJECT *local_addr_obj)
	{
		CopyPeerAddressToLocalAddress(peer_addr_obj,local_addr_obj);
	}
};

TEST(COPYPEERADDRESSTOLOCALADDRESS,should_return_local_addr_ip_Addr_aspeer_ip_addr)
{
	init_addr();
	invoke_CopyPeerAddressToLocalAddress(&peer_addr,&local_addr);
	CHECK(strcmp(local_addr.ip_addr,"192.168.0.40") == 0);
}

TEST(COPYPEERADDRESSTOLOCALADDRESS,should_return_local_addr_port_as80)
{
	init_addr();
	invoke_CopyPeerAddressToLocalAddress(&peer_addr,&local_addr);
	CHECK(local_addr.port == 80);
}

TEST_GROUP(IFPOSSIBLECOPYTOLOCALADDRESSANDPORT)
{
	ADDR_OBJECT local_addr,peer_addr;
	
	void init_addr()
	{
		memset(&local_addr,0,sizeof(ADDR_OBJECT));
		memset(&peer_addr,0,sizeof(ADDR_OBJECT));
		strcpy(peer_addr.ip_addr,"192.168.0.40");
		peer_addr.port = 80;
	};
	void invoke_IfPossibleCopyToLocalAddressAndPort(ADDR_OBJECT *peer_addr_obj, ADDR_OBJECT *local_addr_obj, UBYTE position_to_copy)
	{
		IfPossibleCopyToLocalAddressAndPort(peer_addr_obj,local_addr_obj, position_to_copy);
	}
};

TEST(IFPOSSIBLECOPYTOLOCALADDRESSANDPORT,should_return_local_addr_ip_Addr_aspeer_ip_addr)
{
	init_addr();
	invoke_IfPossibleCopyToLocalAddressAndPort(&peer_addr,&local_addr,1);
	CHECK(strcmp(local_addr.ip_addr,"192.168.0.40") == 0);
}

TEST(IFPOSSIBLECOPYTOLOCALADDRESSANDPORT,should_return_local_addr_port_as80)
{
	init_addr();
	invoke_IfPossibleCopyToLocalAddressAndPort(&peer_addr,&local_addr,2);
	CHECK(local_addr.port == 80);
}

