import os
f = open('pid.txt', 'w') 
f.write("pid=" + str(os.getpid()) + "\n")
f.close()
active_pan_wrapper = None

if not os.environ.get('DISABLE_XMLRPC'):
    from framework.driver_xml_rpc import DriverXMLRPC
    url = os.environ.get('URL')
    if url is None:
        active_pan_wrapper = DriverXMLRPC()        
    else:
        active_pan_wrapper = DriverXMLRPC(url=url)

def getActiveWrapper():
    return active_pan_wrapper

def setActiveWrapper(obj):
    active_pan_wrapper = obj
