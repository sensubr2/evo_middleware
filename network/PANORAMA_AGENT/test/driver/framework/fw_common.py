import logging
import os

acs_logger = logging.getLogger('acs')
acs_io_logger = logging.getLogger('acs.io')
cpe_logger = logging.getLogger('cpe')
test_logger = logging.getLogger('test')
transport_logger = logging.getLogger('transport')

root_logger = logging.getLogger()
root_logger.setLevel(logging.DEBUG)

defaultFormatter = logging.Formatter('<%(asctime)s>:<%(name)s>:<%(lineno)d><%(levelname)s>:%(message)s')
_fileHandler = None

def setLogFile(filename):
    global _fileHandler #a global var is referenced from a function
    
    try:
        os.mkdir('test_logs')
    except:
        pass
    
    if _fileHandler is not None:
        root_logger.removeHandler(_fileHandler)
    _fileHandler = logging.FileHandler('test_logs/' + filename.replace(".","_") + ".txt", 'w')
    _fileHandler.setFormatter(defaultFormatter)
    _fileHandler.setLevel(logging.DEBUG)
    root_logger.addHandler(_fileHandler)

def closeLogFile():
	if _fileHandler is not None:
		root_logger.removeHandler(_fileHandler)
		_fileHandler.close()
    
fw_dbg=os.environ.get('DEBUGGER', False)


