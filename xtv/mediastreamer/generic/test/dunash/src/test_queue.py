from Queue import Queue
import time



# TODO: define events for the queue here
class EventType:        
    # TODO: when we just want to confirm that a passive was called
    # passive_called = "passive_called" # payload is [ function_name ]
    
    MOCK_EXECUTED = "MOCK_EXECUTED"  # payload is [mock_name]
    SYSINIT_API_NotifyRunLevelChanged = "SYSINIT_API_NotifyRunLevelChanged"  # payload is [component, level]    
    SIM_SI_RetrieveLocatedObject = "SIM_SI_RetrieveLocatedObject" # payload is [client_session_create_handle, srm_listener, locator, user_tag]
    SIM_SI_ProgrammeInstance_RetrieveObject = "SIM_SI_ProgrammeInstance_RetrieveObject" # payload is [prog_instance_handle listener user_tag]    
    VGC_API_PpvAction_PreparePurchasePacket = "VGC_API_PpvAction_PreparePurchasePacket" # payload is [obj_handle]
    
    

class TestsQueue(Queue):
    def get(self, block=True, timeout=None,*args):
        rt = timeout
        st = time.time()   
        if len(args) == 0: 
            return Queue.get(self,block, timeout)         
            #super(TestsQueue,self).get(block, timeout)
        else:
            events = list(args)
            ret = []
            for i in range(len(args)):               
                if timeout != None:                                 
                    et = time.time() - st                                                    
                    if et > timeout:                         
                        raise Exception("timeout reached")
                    rt = timeout - et
                msg = super(TestsQueue,self).get(block,rt)                
                if msg[0] in events:
                    ret.append(msg)
                    events.remove(msg[0])                
                else:
                    raise Exception("unexpected event %s",msg[0])
            return ret
        
    def wait_for_event(self,event,timeout=None):
        msg = Queue.get(self,True,timeout)
        #msg = super(TestsQueue,self).get(True,timeout)        
        if msg[0] == event:
            return msg[1:]
        else:
            raise Exception("Unexpected event: Expected event = %s, Received event = %s"%(event,msg[0]))
                
    def wait_for_run_level(self,component, level, timeout=15):
        payload = self.wait_for_event(EventType.SYSINIT_API_NotifyRunLevelChanged, timeout)
        		
        if component != payload[0] or level != payload[1]:
            # This Workaround handles the current fact that both VWSS and VWSC return Shutdown Notification
            # All other runlevel Notifications are returned by VWSC only
            if payload[0] == 1234 and payload[1] == 6:
                payload = self.wait_for_event(EventType.SYSINIT_API_NotifyRunLevelChanged, timeout)
                if component != payload[0] or level != payload[1]:
                    raise Exception("Unexpected payload (component,level) for event=%s Expected payload=(%s,%s), Received payload=%s"%(EventType.SYSINIT_API_NotifyRunLevelChanged,component,level,payload))                                    
            else:
                raise Exception("Unexpected payload (component,level) for event=%s Expected payload=(%s,%s), Received payload=%s"%(EventType.SYSINIT_API_NotifyRunLevelChanged,component,level,payload))                                    
    
    def wait_for_mock_executed(self, mock_name, timeout=15):
        payload = self.wait_for_event(EventType.MOCK_EXECUTED, timeout)
          
        if mock_name != payload[0]:
            raise Exception("Unexpected MOCK_NAME for event=%s Expected MOCK_NAME=%s, Received MOCK_NAME=%s"%(EventType.MOCK_EXECUTED,mock_name,payload))                                    
        
# message in the queue is a list where the first entry (0) is the event type and the rest are payload parameters                        
tests_q = TestsQueue()
    

