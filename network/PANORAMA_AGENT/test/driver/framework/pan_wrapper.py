import json
import socket
import os
from time import sleep
import logging
import subprocess

class pan_wrapper:
    '''Wraps Panorama native process
    
    Abstract methods:
    __init__
    _send(self, data) - send given data
    '''             
    
    def sendDict(self,d):
        '''Send given dictionary as Native IF command'''
        self._send(json.dumps(d)+'\n')
        
    def echo(self, m):
        '''Sends echo message to Panorama process'''
        self.sendDict({'ECHO':m});
        
    def reboot(self, msg=None, auto_init=True):
        '''Sends reboot action 
        
        Params:
        msg - echoed in Pan's log
        auto_init - if True Panorama starts over with default init, else it waits
            for an explicit 'init' command
        '''
        sleep(0.5)
        if msg is not None:
            self.echo(msg)
        reboot_dict = {'REBOOT':{}}
        if auto_init == False:
            reboot_dict['REBOOT']['auto_init'] = False
        self.sendDict(reboot_dict);
        sleep(0.5)
        
    def init(self, acs_url=None):
        '''Sends init command
        
        acs_url - may be empty 
        '''
        init_dict={'INIT':{}}
        if acs_url is not None:
            init_dict['INIT']['cwmp/acs_url'] = acs_url
        self.sendDict(init_dict)
        
    def notifyValueChanged(self, param, newvalue):
        self.sendDict({"VAL_CHANGE":{param:newvalue}})

class remote_pan_wrapper(pan_wrapper):
    '''Panorama Wrapper that interacts with remote (independent) process'''
    def __init__(self, host, port):
        '''Connects to given host:port'''
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        connected=False
        remaining_attempts=6
        sleep_time=30
        while not connected:
            try:
                self.socket.connect((host, port))
                connected=True
            except:
                remaining_attempts=remaining_attempts-1
                if remaining_attempts<0:
                    raise Exception()
                sleep(sleep_time)
                sleep_time=sleep_time*2

    def _send(self, data):
        self.socket.send(data)
        
class subproc_pan_wrapper(pan_wrapper):
    def __init__(self, run_path):
        try:
            os.mkdir('test_logs')
        except:
            pass
        self.log_file=open('test_logs/panorama_log', 'w')
        self.pan_process=subprocess.Popen('run.sh json', shell=True, cwd=run_path, stdin=subprocess.PIPE, stdout=self.log_file)

    def _send(self, data):
        self.pan_process.stdin.write(data)

class default_pan_wrapper(pan_wrapper):
    def __init__(self):
        self.logger = logging.getLogger('d_pan_wrap') 

    def _send(self, data):
        self.logger.warning(data)

tcp_addr=os.environ.get('pan_tcp')
if tcp_addr is not None:
    host,port=tcp_addr.split(':')
    active_pan_wrapper=remote_pan_wrapper(host, int(port))
else:
    run_path=os.environ.get('run_path')
    if run_path is not None:
        active_pan_wrapper=subproc_pan_wrapper(run_path)
    else:
        active_pan_wrapper=default_pan_wrapper()
