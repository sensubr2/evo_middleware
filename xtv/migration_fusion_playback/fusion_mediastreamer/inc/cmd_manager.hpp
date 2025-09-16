/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/** @addtogroup
 * @{
 */
/**
 *
* @file   cmd_manager.hpp
* @author Erez Turjeman
* @date   April 28 14:00:00 2011
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/cmd_manager.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */
#ifndef CMDMANAGER_H_
#define CMDMANAGER_H_

#include "event_mgr.hpp"
#include "ms_utils.hpp"

#ifdef __cplusplus
extern "C"
{
#endif //__cplusplus
#include "ms_types.h"
#include "cdi_server.h"
#ifdef __cplusplus
}
#endif //__cplusplus

#ifdef __cplusplus
#define MAX_NUM_OF_BLOCKS 64

namespace MSCPP
{
class CMDManager : private virtual NonCopyable
{
public:
    /**
    @brief   Initialization function for the CMDManager object. Since the class is a singleton,
    the initialization of its instance is done using this static function.
    The function will call the method 'InitManager'. See 'InitManager' documentation.
    @return  void
    @temporal Synchronous
    */
    static void Init();

    /**
    @brief   Allocation function for the CMDManager object. Since the class is a singleton,
    the allocation operation of its instance is done using this static function.
    The function will call the method 'AllocateBuffer'. See 'AllocateBuffer' documentation.
    @param[in]   size the size of the requested allocation.
    @param[out]   buffer_address the address of the allocated buffer.
    @param[out]   buffer_offset the offset of the allocated buffer relative to the device (cmd) base address.
    @return  void
    @temporal Synchronous
    */
    static void alloc(_in_ XULONG size, _out_ char ** buffer_address, _out_ uint32_t * buffer_offset);



    /**
    @brief   Allocation function for the CMDManager object. Since the class is a singleton,
    the allocation operation of its instance is done using this static function.
    The function will call the method 'AllocateBuffer'. See 'AllocateBuffer' documentation.
    @param[out]   buffer_address the address of the allocated buffer.
    @param[out]   buffer_offset the offset of the allocated buffer relative to the device (cmd) base address.
    @param[out]   size the size of the allocated buffer. The size will be set by the CMDManager module.
    @return  void
    @temporal Synchronous
    */
    static void alloc(_out_ char ** buffer_address, _out_ uint32_t * buffer_offset, _out_ XULONG *size);


    /**
    @brief   DeAllocation function for the CMDManager object. Since the class is a singleton,
    the deallocation operation of its instance is done using this static function.
    The function will call the method 'FreeBuffer'. See 'FreeBuffer' documentation.
    @param[in]   ptr a pointer to the buffer.
    @return  void*
    @temporal Synchronous
    */
    static void free(void * ptr);

    /**
    @brief   Returns the relevant CMD device DEVICE_INSTANCE.
    @return  DEVICE_INSTANCE
    @temporal Synchronous
    */
    static DeviceInstance GetDeviceInstance(); 

    
    /** 
     * @brief function to retrieve values from config file from which accordingly we'll allocate CMD per dest. 
     * @temporal synchronous, immediate 
     */
    static void RetrieveCFValues(); 

    /**
    @brief   Termination function for the CMDManager object. Since the class is a singleton,
    the termination of its instance is done using this static function.
    The function will call the method 'InitManager'. See 'InitManager' documentation.
    @return  void
    @temporal Synchronous
    */
    static void Term();

    /** 
     * @brief if CMD memory is cached, any DMA operation must follow flush operation,
     *        so the data wont get out of sync.
     * 
     * @return true - if flush is needed (CMD memory is cached). else, false.
     *  
     * @temporal synchronous 
     */
    static bool ShouldFlushBeforeDMA();

private:
    /* The class is a singleton. This is the only instance of the class*/
    static CMDManager s_m_cmd_manager;


private:
    /* This structure represents a block of memory within the CMD device memory */
    struct Block{
        char   *m_addr;     /* a pointer to the memory segment */
        XULONG m_size;      /* the size of the memory segment */
        bool   m_is_free;   /* a flag which indicates whether the bloc is free*/

        /**
        @brief   default constructor.
        @return  Block
        @temporal Synchronous, Immediate
        */
        Block();
    };

    enum STATE{
        UNINITIALIZED,
        WAIT_CMD_REGISTERED,
        WAIT_CMD_ALLOC,
        PREPARED,
        WAIT_CMD_DEALLOC,
        INVALID
    };

    enum EVENT{
        INIT_EVENT,
        REGISTER_CMD_CALLBACK_EVENT,
        ALLOCATE_CMD_CALLBACK_EVENT,
        DEALLOCATE_CMD_CALLBACK_EVENT,
        TERM_EVENT
    };


    struct FSM_EVENT
    {
        EVENT type;
        MS_STATUS ms_status;
        union
        {
            CDISERVER_NFY_DATA * cdi_server_data;
        } data;
    };

    /**
    * The current state of the object
    */
    STATE m_state;

    /**
    * An array of blocks representing the memory segments on the CMD device memory
    */
    Block m_blocks[MAX_NUM_OF_BLOCKS];

    /**
    * A pointer to the CMD device memory
    */
    char * m_base_address;

    /**
    * The size of the CMD device memory
    */
    uint32_t m_size;

    /**
     * The maximum amount of CMD memory that is allowed to be allocated.
     */
    static int m_max_size;

    /**
    * The maximal number of client that is supported by the config file.
    */
    static int m_max_clients;

    static char s_cmd_device_path[256];

    /**
    * The file descriptor of the CMD device
    */
    int m_cmd_fd;

    /**
     * The CMD device DEVICE_INSTANCE
     */
    DeviceInstance m_device_instance;

    /**
     * CMD memory type - CACHED or NON_CACHED
     */
     uint32_t m_memory_type;

private:

    /**
    @brief   Default constructor.
    @return  CMDManager
    @temporal Synchronous, Immediate
    */
    CMDManager(void);

    /**
    @brief   Default destructor.
    @return  void
    @temporal Synchronous, Immediate
    */
    virtual ~CMDManager(void);

    /**
    @brief   The method initializes the CMD manager object.
    The function will open and map the CDI device "contiguousmemory0".
    The function will also initialize the object's data structures.
    After this call the object will move to PREPARED mode, meaning that it is available for allocations and deallocations.
    @return  void
    @temporal Synchronous
    */
    void InitManager(void);

    /**
    @brief   The method terminates the CMD manager object.
    It will un-map and close its CMD device (using CDI call) and it will initialize the objects data structure.
    After this call the object will move from PREPARED mode, meaning that it is not available for allocations and deallocations.
    @return  void
    @temporal Synchronous
    */
    void TermManager(void);

    /**
    @brief   This method allocates a CMD buffer.
    Upon success it will return a pointer to the allocated buffer. It will return a NULL pointer for failure.
    @param[in]   size the requested allocation length.
    @param[out]   buffer_address the address of the allocated buffer.
    @param[out]   buffer_offset the offset of the allocated buffer relative to the device (cmd) base address.
    @return  void
    @temporal Synchronous, Immediate
    */
    void AllocateBuffer(_in_ XULONG size, _out_ char ** buffer_address, _out_ uint32_t * buffer_offset);

    /**
    @brief   This method allocates a CMD buffer.
    Upon success it will return a pointer to the allocated buffer. It will return a NULL pointer for failure.
    @param[out]   buffer_address the address of the allocated buffer.
    @param[out]   buffer_offset the offset of the allocated buffer relative to the device (cmd) base address.
    @param[out]   size          the given allocation length.
    @return  void
    @temporal Synchronous, Immediate
    */
    void AllocateBuffer(_out_ char ** buffer_address, _out_ uint32_t * buffer_offset, _out_ XULONG *size);


    /**
    @brief   The method returns the relevant CMD device DEVICE_INSTANCE using an out parameter.
    @param[out] p_device_instance
    @return  void
    @temporal Synchronous
    */
    void GetDeviceInstance(_out_ DeviceInstance *p_device_instance); 


    /**
    @brief   This method deallocates a buffer.
    @param[in]   ptr a pointer to the buffer.
    @return  void
    @temporal Synchronous, Immediate
    */
    void FreeBuffer(_in_ void * ptr);

    /* see ShouldFlushBeforeDMA static function */
    bool ShouldFlushMemoryBeforeDMA();

    /**
    @brief   The Object machine state manager. This method will dispatch the event handling to the corresponding handler.
    @param[in]   p_event a pointer to the event data structure
    @return  void
    @temporal
    */
    void Fsm(_in_ FSM_EVENT * p_event);

    /**
    @brief   Setter to the FSM state
    @param[in]   new_state the new state
    @return  void
    @temporal Synchronous, Immediate
    */
    void SetFSMState(_in_ STATE new_state);

    /**
    @brief   Handler for INIT events
    @param[in]   p_event a pointer to the event data structure
    @return  void
    */
    void HandleInitEvent(_in_ FSM_EVENT * p_event);

    /**
    @brief   Handler for REGISTER_CMD_CALLBACK events
    @param[in]   p_event a pointer to the event data structure
    @return  void
    */
    void HandleRegisterCMDCallbackEvent(_in_ FSM_EVENT * p_event);


    /**
    @brief   Handler for ALLOCATE_CMD_CALLBACK events
    @param[in]   p_event a pointer to the event data structure
    @return  void
    */
    void HandleAllocateCMDCallbackEvent(_in_ FSM_EVENT * p_event);

    /**
    @brief   Handler for DEALLOCATE_CMD_CALLBACK events
    @param[in]   p_event a pointer to the event data structure
    @return  void
    */
    void HandleDeAllocateCMDCallbackEvent(_in_ FSM_EVENT * p_event);

    /**
    @brief   Handler for TERM events
    @param[in]   p_event a pointer to the event data structure
    @return  void
    */
    void HandleTermEvent(_in_ FSM_EVENT * p_event);

    /**
    @brief   Callback function for the CDI server CDI_SERVER_RegisterCMD call
    @param[in]   p_data a pointer to the CDISERVER_NFY_DATA structure
    @return  void
    */
    static void RegisterCMDCallback(_in_ CDISERVER_NFY_DATA * p_data);

    /**
    @brief   Callback function for the CDI server CDISERVER_AllocateCMD call
    @param[in]   p_data a pointer to the CDISERVER_NFY_DATA structure
    @return  void
    */
    static void AllocateCMDCallback(_in_ CDISERVER_NFY_DATA * p_data);

    /**
    @brief   Callback function for the CDI server CDISERVER_DeallocateCMD call
    @param[in]   p_data a pointer to the CDISERVER_NFY_DATA structure
    @return  void
    */
    static void DeAllocateCMDCallback(_in_ CDISERVER_NFY_DATA * p_data);

    /**
      @brief	The function will be called upon init in order to switch to the EVENTMGR thread.
      @return  	void
      @temporal
     */
    static void CallCMDManagerInit(void);

    /**
      @brief	This function will be called by the EVENTMGR thread upon init.
      @param	nfy_data
      @return  	void
      @temporal
     */
    static void CallCMDManagerInitCallback(_in_ EVENTMGR_NFY_DATA nfy_data);

    /**
      @brief	The function will be called upon term in order to switch to the EVENTMGR thread.
      @return  	void
      @temporal
     */
    static void CallCMDManagerTerm(void);

    /**
      @brief    This function will be called by the EVENTMGR thread upon termination.
      @param    nfy_data
      @return   void
      @temporal
     */
    static void CallCMDManagerTermCallback(_in_ EVENTMGR_NFY_DATA nfy_data);
};
};
#endif /* cplusplus  */
#endif /* CMDMANAGER_H_ */
