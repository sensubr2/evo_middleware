import telnetlib
import socket
import time
from _socket import timeout
from time import sleep
import os

class telnet:
    def __init__(self, host):
        self.host = host
        try:
            self.tn = telnetlib.Telnet(host)
        except socket.timeout:
            print"Telnet timed out"
            
    def login(self, user, passwd):
        try:
            self.tn.read_until("login: ")
            self.tn.write(user + "\n")
            #self.tn.read_until("Password: ",10)
        except Exception:
            print Exception
                                  

    def send_commands(self, commands_file, stb_type='local'):
        print "Starting flash command execution ..."
        try:
            with open(commands_file) as fp:
                for line in fp:
                    if (stb_type == 'ci') and ('mount -t nfs' in line):
                        line = 'mount -t nfs -o nolock ' + \
                                os.getenv('nfs_mount_path') + ' /NDS'
                        print "Mount location: " + str(line)
                        
                    self.tn.write(line + "\n")
#                     print "Command: " + line
                    sleep(1)
            print "End with flash commands ..."
            fp.close() 
        except Exception:
            print Exception

    
    def send_command(self, commands_str):
        try:
            self.tn.write(commands_str + "\n")
            print commands_str
        except Exception:
            print Exception
        time.sleep(1)

    def reboot(self):
        self.tn.write("reboot" + "\n")
        print "rebooting ..."
        time.sleep(1)
        
    def exit(self):
#         self.tn.read_until("# ", 120) 
        self.tn.write('\n')
        self.tn.write("exit\n")
        print self.tn.read_all()     
        
    def close(self):
#         self.tn.read_until("[SAMSUNG]/NDS/bin>", 30)
#         print "Closing Telnet session ..."
        self.tn.close()
