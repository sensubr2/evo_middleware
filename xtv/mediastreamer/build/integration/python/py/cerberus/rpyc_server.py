import sys
import rpyc

if __name__ == "__main__":
    from rpyc.core import SlaveService
    from rpyc.utils.server import ThreadedServer
    
    # start server with port 0, OS will automaticly choose port
    t = ThreadedServer(SlaveService, port = 0)
     
    port = t.listener.getsockname()[1]
    name = sys.argv[1]
    type = sys.argv[2]
    
    # save the config file
    config = ' "%s": { "hostname":"127.0.0.1", "port":%d, "type":"%s"} ' % (name, port, type)
    with open("%s.conf" % name, "w") as f:
        f.write(config)
 
    t.start()

