import time
import threading
from rpyc.utils.server import ThreadedServer
from rpyc.core import SlaveService

def run():
    
    print "Starting RPyC Server port=10101" 
    HOSTNAME = "0.0.0.0"
    rpyc_t = ThreadedServer(SlaveService, hostname=HOSTNAME, port=10101, auto_register=False)
    rpyc_t.start()
