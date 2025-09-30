from fw_common import transport_logger

class Driver(object):

    def __init__(self):
	self.logger = transport_logger 
    
    def sendDict(self,d):
        raise NotImplementedError('SendDict method must be implemented')
        
    def echo(self, m):
        raise NotImplementedError('echo method must be implemented')
        
    def reboot(self, msg=None, auto_init=True):
        raise NotImplementedError('reboot method must be implemented')
        
        
    def init(self, acs_url=None):
        pass
        
    def notifyValueChanged(self, param, newvalue):
        pass
