
#include "net_layer.hpp"
#include "udp_net_layer.hpp"
#include "usbtuner.h"
#include <pthread.h>

#define DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH 1347584
/* This macro stands for the chunk size according
   to the VLC UDP Multicast server. The size equals
   to seven mpeg packets, 7*188=1316.
*/
#define DTT_SIMULATOR_UDP_CHUNK 1316  

#ifdef __cplusplus


class DTT_SIMULATOR: public MSCPP::UDP_NET_LAYER
{
public:
    class CHUNKS_GENERATOR
    {
    public:
	CHUNKS_GENERATOR();
	virtual ~CHUNKS_GENERATOR();
	virtual void Configure(XCONNECTION xcon, char * buffer, size_t size, MS_USBTUNER_DATA_READY_CALLBACK new_chunk_listener);
	virtual void Unconfigure();
	virtual void AddChunk(size_t size);
	virtual void GetWritePointer(char **p_buff, size_t *size);
	virtual void ReleaseChunk(int id); 
    protected:

	MS_USBTUNER_DATA_READY_CALLBACK m_new_chunks_listener; 
	char * m_buff;
	size_t m_size;
	char m_intermidiate_buffer[DTT_SIMULATOR_INTERMIDIATE_BUFFER_LENGTH]; /*0x20210 == 131600 (1316*100)*/
    };
    DTT_SIMULATOR(_in_ const IP_ADDRESS_INFO *group_address,
		  _in_ uint32_t              bind_port);
    
    DTT_SIMULATOR();

    virtual ~DTT_SIMULATOR();
    
    void Start();
    void Stop();
    void SetChunksGenerator(CHUNKS_GENERATOR *p_chunks_generator);
    CHUNKS_GENERATOR *GetChunksGenerator();
    void RemoveChunksGenerator();
    void ReleaseChunk(int chunk_id);
    void Configure(
        XCONNECTION xcon,
        char * buffer, 
        size_t size, 
        MS_USBTUNER_DATA_READY_CALLBACK new_chunk_listener);
    void Unconfigure();

    int GetSocket();

    static DTT_SIMULATOR m_udp_client;

private:
    enum CONTROL_MESSAGE
    {
	E_CONTROL_MESSAGE_INVALID = 0,
	E_CONTROL_MESSAGE_KILL,
	E_CONTROL_MESSAGE_REGISTER,
	E_CONTROL_MESSAGE_UNREGISTER,
	E_CONTROL_MESSAGE_RELEASE,
	E_CONTROL_MESSAGE_LAST
    };

    struct WORKER_THREAED_MESSAGE
    {
	CONTROL_MESSAGE message;
	pthread_mutex_t *p_mutex;
    };
    
    CHUNKS_GENERATOR m_default_chunks_generator;
    CHUNKS_GENERATOR *m_p_chunks_generator;

    int m_control_read_fd;
    int m_control_write_fd;

    bool m_is_running;

    pthread_t m_thread;
    FILE * m_dest_file;

    unsigned int DoRecvEx(char *p_buff, size_t size);
    void ReadControlMessage(void);
    void ReadFromUDPServer(void);
    void ThreadFunc();
    static void *ThreadFuncStatic(void *arg);
};


class SIMPLE_CHUNKS_GENERATOR: public DTT_SIMULATOR::CHUNKS_GENERATOR
{
/* The SIMPLE_CHUNKS_GENERATOR implements s CHUNKS_GENERATOR according to the following rules:
   1. GetWritePointer will give a pointer to one chunk or no pointer at all. The size of each 
   chunk is fixed to DTT_SIMULATOR_UDP_CHUNK.
   2. There will be a 100 chunks at most. This means that a greater buffer
   (>1316*100) will not be fully used. Also, since each chunked is fixed to 
   1316, the object will use at most x-x%1316, assuming x is the buffer size.
   */
protected:
    int m_free_chunk_id;
    int m_oldest_taken_chunk_id;
    int m_num_of_chunks;
    size_t m_chunk_size;
    XUSBTunerChunkDescriptor chunks[100];
    XCONNECTION m_xconn;

public:
    SIMPLE_CHUNKS_GENERATOR();
    ~SIMPLE_CHUNKS_GENERATOR();
    void Configure(
	XCONNECTION xcon,
	char * buffer, 
	size_t size, 
	MS_USBTUNER_DATA_READY_CALLBACK new_chunk_listener);
    void Unconfigure();
    void GetWritePointer(char **p_buff, size_t *size);
    void AddChunk(size_t size);
    void ReleaseChunk(int id);
};


#else
void DTT_SIMULATOR_Init(_in_ const IP_ADDRESS_INFO *bind_address,
			_in_ uint32_t               bind_port,
			_in_ uint32_t               chunksize);
void DTT_SIMULATOR_Start();
void DTT_SIMULATOR_Stop();
void DTT_SIMULATOR_Term();
#endif

