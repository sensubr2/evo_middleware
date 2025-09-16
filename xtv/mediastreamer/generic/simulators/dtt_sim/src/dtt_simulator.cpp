#include "dtt_simulator.hpp"
#include <cstdio>
#include <pthread.h>

extern "C"
{
#include "ms_xdebug.h"
#include "ms_port_mem.h"
}

/*****************************************************************************\
  \Constants
\*****************************************************************************/

uint32_t g_chunk_size = 0;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_INJECTION_LIMITER_FILE_ID, "DTT_SIMULATOR");

enum DTT_SERVER_MESSAGE
{
    E_DTT_SERVER_MESSAGE_INVALID = 0,
    E_DTT_SERVER_MESSAGE_REGISTER_CALLBACK,
    E_DTT_SERVER_MESSAGE_UNREGISTER_CALLBACK,
    E_DTT_SERVER_MESSAGE_KILL,
    E_DTT_SERVER_MESSAGE_LAST
};

void net_nfy_func(MSCPP::NET_LAYER::NET_NFY_INFO *p_info);


SIMPLE_CHUNKS_GENERATOR::SIMPLE_CHUNKS_GENERATOR(): m_free_chunk_id(-1), m_oldest_taken_chunk_id(-1){}
SIMPLE_CHUNKS_GENERATOR::~SIMPLE_CHUNKS_GENERATOR(){}
void SIMPLE_CHUNKS_GENERATOR::Configure(
    XCONNECTION xcon,
    char * buffer, 
    size_t size, 
    MS_USBTUNER_DATA_READY_CALLBACK new_chunk_listener)
{
    int i;
    m_buff = buffer;
    m_size = size;
    m_new_chunks_listener = new_chunk_listener;
    m_xconn = xcon;
    m_free_chunk_id = 0;
    m_oldest_taken_chunk_id = -1;    
    m_chunk_size = g_chunk_size;

    /* Note: the results is expected to be rounded down. */
    m_num_of_chunks = size / g_chunk_size; 
    /* m_chunks is limited to 100 chunks */
    m_num_of_chunks = (m_num_of_chunks > 100)? 100:m_num_of_chunks;

    for(i=0; i<m_num_of_chunks; i++)
    {
	chunks[i].buffer = (uint8_t*)(buffer + (i*g_chunk_size));
	chunks[i].length = g_chunk_size;
    }
}

void SIMPLE_CHUNKS_GENERATOR::Unconfigure()
{
    m_buff = m_intermidiate_buffer;
    m_size = DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH;
    m_new_chunks_listener = NULL;
    m_free_chunk_id = -1;
    m_oldest_taken_chunk_id = -1;
}

void SIMPLE_CHUNKS_GENERATOR::GetWritePointer(char **p_buff, size_t *size)
{
    XDEBUG_DEFINE_FUNC_INFO("SIMPLE_CHUNKS_GENERATOR::GetWritePointer");
    XDEBUG_TRACE1_0("in");
    if (m_free_chunk_id == -1)
    {
	*p_buff = m_intermidiate_buffer;
	*size = DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH;
	XDEBUG_TRACE1_0("No free chunk, using the intermidiate buffer");
	return;
    }
    *p_buff = (char*)chunks[m_free_chunk_id].buffer;
    *size = chunks[m_free_chunk_id].length;
}


void SIMPLE_CHUNKS_GENERATOR::AddChunk(size_t size)
{
    XDEBUG_DEFINE_FUNC_INFO("SIMPLE_CHUNKS_GENERATOR::AddChunk");
    int new_chunk;
    XDEBUG_TRACE1_2("In. m_oldest_taken_chunk_id=%d, m_free_chunk_id=%d", m_oldest_taken_chunk_id, m_free_chunk_id);
    if  (m_free_chunk_id == -1)
    {
	/* This is not an error */
	return;
    }
    XERR_GO(size == m_chunk_size);
    new_chunk = m_free_chunk_id;
    m_free_chunk_id = (new_chunk == (m_num_of_chunks - 1))? 
	0: new_chunk+1;
    m_oldest_taken_chunk_id = (m_oldest_taken_chunk_id == -1)? 
	new_chunk:m_oldest_taken_chunk_id;
    m_free_chunk_id = (m_free_chunk_id == m_oldest_taken_chunk_id)? 
	-1:m_free_chunk_id;
    
    if (m_new_chunks_listener != NULL)
    {
	m_new_chunks_listener(m_xconn, new_chunk, 1, &chunks[new_chunk]);
    }
    XDEBUG_TRACE1_3("new_chunk=%d, m_free_chunk_id=%d, m_oldest_taken_chunk_id=%d", 
		    new_chunk, m_free_chunk_id, m_oldest_taken_chunk_id);
XDEBUG_EXIT_POINT:
    return;
}



void SIMPLE_CHUNKS_GENERATOR::ReleaseChunk(int id)
{
    XDEBUG_DEFINE_FUNC_INFO("SIMPLE_CHUNKS_GENERATOR::ReleaseChunk");
    int t;
    XDEBUG_TRACE1_3("In. Releasing chunk #%d, m_free_chunk_id=%d, m_oldest_taken_chunk_id=%d", id, m_free_chunk_id, m_oldest_taken_chunk_id);
    XERR_GO(m_oldest_taken_chunk_id != -1);
    t = ((m_oldest_taken_chunk_id+1) == (m_num_of_chunks))? 0:m_oldest_taken_chunk_id+1;
    if (m_free_chunk_id == -1)
    {
	XDEBUG_TRACE1_0("m_free_chunk_id == -1");
	m_free_chunk_id = m_oldest_taken_chunk_id;
	m_oldest_taken_chunk_id = t;
    }
    else if (t == m_free_chunk_id)
    {
	XDEBUG_TRACE1_0("t == m_free_chunk_id");
	m_oldest_taken_chunk_id = -1;
    }
    else
    {
	XDEBUG_TRACE1_0("else");
	m_oldest_taken_chunk_id = t;
    }
    XDEBUG_TRACE1_3("t=%d, m_free_chunk_id=%d, m_oldest_taken_chunk_id=%d", t, m_free_chunk_id, m_oldest_taken_chunk_id);
XDEBUG_EXIT_POINT:
    return;
    
}  






DTT_SIMULATOR::CHUNKS_GENERATOR::CHUNKS_GENERATOR()
{
    m_buff = m_intermidiate_buffer;
    m_size = DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH;
}
DTT_SIMULATOR::CHUNKS_GENERATOR::~CHUNKS_GENERATOR(){}
void DTT_SIMULATOR::CHUNKS_GENERATOR::Configure(
    XCONNECTION xcon,
    char * buffer, 
    size_t size, 
    MS_USBTUNER_DATA_READY_CALLBACK new_chunk_listener)
{
    
}

void DTT_SIMULATOR::CHUNKS_GENERATOR::Unconfigure()
{
    m_buff = m_intermidiate_buffer;
    m_size = DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH;
    m_new_chunks_listener = NULL;
}


void DTT_SIMULATOR::CHUNKS_GENERATOR::AddChunk(size_t size)
{
    
}

void DTT_SIMULATOR::CHUNKS_GENERATOR::GetWritePointer(char **p_buff, size_t *size)
{
    p_buff = &m_buff;
    size = &m_size;
}

void DTT_SIMULATOR::CHUNKS_GENERATOR::ReleaseChunk(int id)
{

}



char chunk_generator_instance_buff[sizeof(SIMPLE_CHUNKS_GENERATOR)];
DTT_SIMULATOR::CHUNKS_GENERATOR *p_chunks_generator;
char buff[DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH];


DTT_SIMULATOR::DTT_SIMULATOR m_udp_client;


FILE *dest_file;




void data_ready_callback(XCONNECTION xcon,
			 uint32_t chunkListId,
			 uint32_t numChunks,
			 XUSBTunerChunkDescriptor *chunkList)
{
    uint32_t i;
    for(i=0; i<numChunks; i++)
    {
	fwrite((char*)chunkList[i].buffer, 1, (size_t)chunkList[i].length, dest_file);
    }
    m_udp_client.ReleaseChunk((int)chunkListId);
}


extern "C"
{
    void MS_DTT_PROXY_GetSize(XCONNECTION xcon)
    {

    }
    
    
    void DTT_SIMULATOR_Init(_in_ const IP_ADDRESS_INFO *group_address,
			    _in_ uint32_t               bind_port,
			    _in_ uint32_t               chunksize)
    {
	XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR_Init");
	XDEBUG_TRACE1_0("in");
	g_chunk_size = chunksize;
	new (&m_udp_client) DTT_SIMULATOR(
	    group_address,
	    bind_port);
	

	p_chunks_generator = new(chunk_generator_instance_buff) SIMPLE_CHUNKS_GENERATOR();
	m_udp_client.SetChunksGenerator(p_chunks_generator);
    }
    void DTT_SIMULATOR_Start()
    {
	XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR_Start");
	XDEBUG_TRACE1_0("in");
	m_udp_client.Start();
    }
    void DTT_SIMULATOR_Stop()
    {
	XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR_Stop");
	XDEBUG_TRACE1_0("in");
	m_udp_client.Stop();
    }
    void DTT_SIMULATOR_Term()
    {
	/* fclose(dest_file); */
	XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR_Term ");
	XDEBUG_TRACE1_0("in");
	p_chunks_generator->~CHUNKS_GENERATOR();
	m_udp_client.~DTT_SIMULATOR();
    }
    
    
    int USBTuner_GetBufferSize(XCONNECTION xcon,
			  uint32_t *tsBufferSize)
    {
	*tsBufferSize = DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH;
	return 0;
    }
    
    int USBTuner_Configure(XCONNECTION 			xcon,
		      uint32_t                		alignment,
		      void*                   		tsBuffer,
		      MS_USBTUNER_DATA_READY_CALLBACK  	ms_data_ready_callback,
		      uint32_t*               		jitter)
    {
        m_udp_client.Configure(xcon, (char*)tsBuffer, DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH, ms_data_ready_callback);
	return 0;
    }
    
    void USBTuner_TransferComplete(XCONNECTION xcon,
			      uint32_t  chunkListID)
    {
	m_udp_client.ReleaseChunk((int)chunkListID);
    }
    
    void USBTuner_Stop(XCONNECTION xcon)
    {
        m_udp_client.Unconfigure();
    }
    
    
}


void net_nfy_func(MSCPP::NET_LAYER::NET_NFY_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("net_nfy_func");
    if (p_info->ms_status != MS_STATUS_OK)
    {
        XDEBUG_TRACE1_0("Failed");
    }
    else
    {
        XDEBUG_TRACE1_0("Succeeded");
    }
}

void DTT_SIMULATOR::ReleaseChunk(int chunk_id)
{
    m_p_chunks_generator->ReleaseChunk(chunk_id);
}




DTT_SIMULATOR::DTT_SIMULATOR(_in_ const IP_ADDRESS_INFO *group_address,
			     _in_ uint32_t               bind_port):
    UDP_NET_LAYER(group_address,
		  NULL,
		  NULL,
		  bind_port,		  
		  0x1000,
		  net_nfy_func,
		  NULL)
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::DTT_SIMULATOR");
    XDEBUG_TRACE1_0("In");
    m_send_recv_timeout = 5000;
    m_p_chunks_generator = &m_default_chunks_generator;
    m_is_running = false;
}


DTT_SIMULATOR::DTT_SIMULATOR():
    UDP_NET_LAYER(NULL,
		  NULL,
		  NULL,
		  0,
		  0x0,
		  net_nfy_func,
		  NULL)
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::DTT_SIMULATOR");
    XDEBUG_TRACE1_0("In");
}







DTT_SIMULATOR::~DTT_SIMULATOR()
{

}

void DTT_SIMULATOR::SetChunksGenerator(CHUNKS_GENERATOR *p_chunks_generator_local)
{
    m_p_chunks_generator = p_chunks_generator_local;
}

DTT_SIMULATOR::CHUNKS_GENERATOR *DTT_SIMULATOR::GetChunksGenerator()
{
    return m_p_chunks_generator;
}

void DTT_SIMULATOR::RemoveChunksGenerator()
{
    m_p_chunks_generator = &m_default_chunks_generator;
}


void DTT_SIMULATOR::Configure(
        XCONNECTION xcon,
        char * buffer, 
        size_t size, 
        MS_USBTUNER_DATA_READY_CALLBACK new_chunk_listener)
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::Configure");
    XDEBUG_TRACE1_0("In");
   	(GetChunksGenerator())->Configure(xcon, (char*)buffer, size, new_chunk_listener);
}
        
void DTT_SIMULATOR::Unconfigure()
{   
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::Unconfigure");
    WORKER_THREAED_MESSAGE msg;
    int bytes_written = 0;
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    XDEBUG_TRACE1_0("In");
    (GetChunksGenerator())->Unconfigure();
    pthread_mutex_lock(&mutex);
    msg.message = E_CONTROL_MESSAGE_UNREGISTER;
    msg.p_mutex = &mutex;
    bytes_written = write(m_control_write_fd, &msg, sizeof(WORKER_THREAED_MESSAGE));
    if (bytes_written != sizeof(WORKER_THREAED_MESSAGE))
    {
        perror("write to m_control_write_fd failed");
        return;
    }
    pthread_mutex_lock(&mutex);
    pthread_mutex_unlock(&mutex);   
}

unsigned int DTT_SIMULATOR::DoRecvEx(char *p_buff, size_t size)
{
    NETWORK_CHUNK  chunk;
    MSCPP::NET_CONTAINER<NETWORK_CHUNK>      net_chunks;
    unsigned int bytes_read = 0;
    XBOOL is_eof;
    MS_STATUS status;
    m_is_valid = XTRUE;
    chunk.m_buff_length = size;
    chunk.m_p_buff = p_buff;
    net_chunks.Clear();
    net_chunks.Insert(&chunk);
    status = DoRecv(&net_chunks, &bytes_read, &is_eof);
    m_is_valid = XFALSE;
    return (status == MS_STATUS_OK)?
	bytes_read:0;
}

int DTT_SIMULATOR::GetSocket()
{
    return m_socket_fd;
}


void DTT_SIMULATOR::ReadControlMessage(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::ReadControlMessage");
    unsigned int bytes_read = 0;
    WORKER_THREAED_MESSAGE msg;
    XDEBUG_TRACE1_0("in");
    bytes_read = read(m_control_read_fd, &msg, sizeof(WORKER_THREAED_MESSAGE));
    XERR_GO(bytes_read == sizeof(WORKER_THREAED_MESSAGE));
    switch (msg.message)
    {
        case E_CONTROL_MESSAGE_KILL:
	    XDEBUG_TRACE1_0("msg = E_CONTROL_MESSAGE_KILL");
	    m_is_running = false;
            break;
        case E_CONTROL_MESSAGE_REGISTER:
            break;
        case E_CONTROL_MESSAGE_UNREGISTER:
       	    XDEBUG_TRACE1_0("msg = E_CONTROL_MESSAGE_UNREGISTER");
            pthread_mutex_unlock(msg.p_mutex);   
            break;
        case E_CONTROL_MESSAGE_RELEASE:
            break;
        case E_CONTROL_MESSAGE_INVALID:
        case E_CONTROL_MESSAGE_LAST:
            fprintf (stderr, "Invalid message\n");
            break;
    }
    
XDEBUG_EXIT_POINT:
    return;
}


void DTT_SIMULATOR::Start()
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::Start");
    int fd[2];
    XDEBUG_TRACE1_0("in");
    Open(); /* Call the UDP_NET_LAYER::Open */
    pipe(fd);
    m_control_read_fd = fd[0];
    m_control_write_fd = fd[1];
    m_is_running = true;
    pthread_create(&m_thread, NULL, ThreadFuncStatic, this);
}

void DTT_SIMULATOR::Stop()
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::Stop");
    WORKER_THREAED_MESSAGE msg;
    int bytes_written = 0;
    XDEBUG_TRACE1_0("in");
    msg.message = E_CONTROL_MESSAGE_KILL;
    bytes_written = write(m_control_write_fd, &msg, sizeof(WORKER_THREAED_MESSAGE));
    if (bytes_written != sizeof(WORKER_THREAED_MESSAGE))
    {
	perror("write to m_control_write_fd failed");
	return;
    }
    pthread_join(m_thread, NULL);
    Close(); /* Call the UDP_NET_LAYER::Close */
}


void DTT_SIMULATOR::ReadFromUDPServer(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::ReadFromUDPServer");
    char * l_buff;
    size_t size;
    unsigned int bytes_read = 0;
    m_p_chunks_generator->GetWritePointer(&l_buff, &size);
    
    bytes_read = DoRecvEx(l_buff, size);
    if (bytes_read == 0)
    {
	XDEBUG_WARN1_0("bytes_read == 0");
	return;
    }
    
    m_p_chunks_generator->AddChunk(size);
    
}



void DTT_SIMULATOR::ThreadFunc(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DTT_SIMULATOR::ThreadFunc");
    fd_set read_fds;
    int max_fd = -1, ret_val;
    struct timeval time = {1L, 0L}; /* Set to 1s*/
    m_dest_file = fopen("/NDS/erez.ts", "wb");

    FD_ZERO(&read_fds);
    FD_SET(m_control_read_fd, &read_fds);
    max_fd = (max_fd > m_control_read_fd)? max_fd:m_control_read_fd;
    FD_SET(m_socket_fd, &read_fds);
    max_fd = (max_fd > m_socket_fd)? max_fd:m_socket_fd;
    XDEBUG_TRACE1_1("max_fd=%d", max_fd);
    while (m_is_running)
    {
	time.tv_sec = 1L;
	time.tv_usec = 0L;	
	FD_ZERO(&read_fds);
	FD_SET(m_control_read_fd, &read_fds);
	FD_SET(m_socket_fd, &read_fds);
    ret_val = select(max_fd + 1, &read_fds, NULL, NULL, &time);
	XDEBUG_TRACE1_1("ret_val=%d", ret_val);
    if (FD_ISSET(m_control_read_fd, &read_fds))
    {
        ReadControlMessage();
    }
	else if(FD_ISSET(m_socket_fd, &read_fds))
	{
	    ReadFromUDPServer();
	}
	else
	{
	    XDEBUG_TRACE1_0("timeout");
	}
    }
    
    if (m_dest_file)
	fclose(m_dest_file);
    XDEBUG_TRACE1_0("done");
}

void *DTT_SIMULATOR::ThreadFuncStatic(void *arg)
{
    DTT_SIMULATOR * p_this = (DTT_SIMULATOR*)arg;
    p_this->ThreadFunc();
    return NULL;
}
