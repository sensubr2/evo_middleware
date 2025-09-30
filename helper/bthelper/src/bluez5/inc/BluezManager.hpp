/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : BluezManager.hpp
* Author                   : Bala
* Description              : Managing BThelper stack.
***********************************************************************/

#ifndef __BLUEZ_MANAGER__HPP___
#define __BLUEZ_MANAGER__HPP___

class BluezManager
{
private:
    bool runningStatus;
    Adapter *runningAdapter;
    ObjectManager *objectManager;
    AgentManager *agentManager;
    AgentServer *agentServer;
    DBus::Connection *connection;
    std::vector<Adapter*> adapter;
    int iocapability;
    uint32_t req_id;
public:
    int start();
    bool isRunning();		
    int registerAgent( );
    Adapter* getAdapter();	
    Adapter* getAdapter(char *interface);        
    int startAdapter(const char* objpath);	
    int createThread(int priority);
    BluezManager(int priority,XBT_IO  io_method); 	 
    DBus::Connection* getConnection();	   
    void addAdapter(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp);
    void createRequestID(uint32_t *request_id);
    static void* run(void *);
    static BluezManager* getbluezManagerInstance();	
    static int createBluezManagerInstance(XB5_SETUP *setup);
};
#endif // __BLUEZ_MANAGER__HPP___
