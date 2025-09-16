import rpyc
import mock

class CerberusServer(object):
    connections = None

    def __init__(self, name, hostname, port, *args, **kwargs):
        self.name = name
        self.hostname = hostname
        self.port = port

    def Connect(self):
        # Avoid Cyclic import, TODO: pass UnitTest as parameter to CerberusServer/MslServer
        from .system import MslSystem

        if MslSystem.UnitTest:
            self.connection = "MOCK ??"
            self._setup_mocks()
        else:
            self.connection = rpyc.classic.connect(self.hostname, self.port)

            self.connections = {
                "CLIENT" : self.connection.modules['client'],
                "SERVER" : self.connection.modules['server']
            }

    def StartUp(self): pass

    def CleanUp(self): pass

    def _setup_mocks(self):
        # self.Connect()
        self.connections = {}
        for name in ["CLIENT", "SERVER"]:
            
            m = mock.Mock(name=name)
            m.__name__ = name
            self.connections.update( {
                name : m
            } )
    

