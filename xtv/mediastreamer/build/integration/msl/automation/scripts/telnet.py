#!/usr/bin/env python
#this script supports UPC and GPVR boxes
import sys, telnetlib, time

#===============================================================================
# CLASS Mytelnet
#===============================================================================
class Mytelnet(telnetlib.Telnet):
	def __init__(self, ip):
		telnetlib.Telnet.__init__(self, ip)
		self.PROMPT = self.set_prompt(ip)

	def set_prompt(self, ip):
		time.sleep(0.5)
		data = self.read_very_eager()
		if "login" in data:
			#print "An error occurred!! (this might not be a GPVR box)"
			#sys.exit(1)
		
			self.write("root\n")
			time.sleep(0.5)
		#print self.read_very_eager()
		self.write(r"PS1='PROMPT>'"+"\n")
		time.sleep(0.5)
		s = self.read_very_eager()
		PROMPT = s.split("\n")[-1].strip()
		return PROMPT
	
	def wait_for(self, str, hold=None):
		n=0 #times we encounter str
		while True:
			input = self.read_very_eager()
			if len(input)>0: #ignore '' (empty lines)
				print input, #comma(,) prevents the automatic \n of the 'print' command
				#first str appears with the command. we want to wait for the second one, when the command is done
				if str in input:
					n+=input.count(str)
					if n>=2 and not hold: 
						break
                    
	def send_command(self, command, hold=None):
		#adding "sleep 1;" is to let some time to the remote machine to respond
		self.write("sleep 1;\n"+command+"\n")
		self.wait_for(self.PROMPT, hold)
    
	def check_status(self):
		self.write(r"echo $? > status.txt"+"\n")
		time.sleep(1)
		self.close()
		
		#open a new recursive telnet connection to get the exit status and avoid stderr from the first tn
		tn2 = Mytelnet(STB_IP)
		tn2.write("\n")
		time.sleep(1)
		tn2.write(r"cat status.txt"+"\n")
		time.sleep(1)
		s = tn2.read_very_eager()
		s = s[s.find("cat status.txt")+len("cat status.txt"):s.rfind(self.PROMPT)]
		tn2.write("rm status.txt\n")
		time.sleep(0.5)
		exit_status=int(s)
		tn2.close()
		
		if exit_status != 0:
			print "\ntelnet.py Error: command has failed on the remote machine, exit status=",exit_status
		return exit_status

def telnet_call(STB_IP, COMMAND, CHECK_STATUS=False, HOLD_CONNECTION=False):
	print 'STB_IP =',STB_IP
	print 'COMMAND =',COMMAND
	print 'HOLD_CONNECTION =',HOLD_CONNECTION
	
	#create an instance of Mytelnet
	tn = Mytelnet(STB_IP)
	print "PROMPT =", tn.PROMPT
	
	#send COMMAND to remote machine
	tn.send_command(COMMAND, HOLD_CONNECTION)
	
	#check exit status in remote machine
	if CHECK_STATUS:
		exit_status = tn.check_status()
		return exit_status        
	return
	
def Usage():
	print """Usage: python telnet.py <IP> <COMMAND> [cs][hold]
	cs - check status: exit with the same exit status on the remote machine
	hold - hold connection: don't return after prompt appears again
	*In case your COMMAND has spaces in it, wrap it up with quotes like in the example
e.g: python telnet.py 10.20.30.40 "ls -l" cs
"""
	sys.exit(1)
		
if __name__=="__main__":
	OPTIONS = ["cs", "hold"] 	#[CheckStatus, HoldConnection]
	#print "Given args are",sys.argv	#debug
	if not (len(sys.argv)==3 or (4<=len(sys.argv)<=5 and len([x for x in sys.argv[3:] if x.lower() in OPTIONS])==len(sys.argv[3:]))):
		print "Error: Arguments count doesn't fit. "
		print 'It should be 3-5 if the last one is "hold"'
		Usage()
	if not sys.argv[1].replace(".",'').isdigit():
		print "bad IP address!"
		Usage()
		
	STB_IP=sys.argv[1]
	COMMAND=sys.argv[2]
	CHECK_STATUS = False
	HOLD_CONNECTION = False
	if "hold" in str(sys.argv[3:]).lower():
		HOLD_CONNECTION = True
	if "cs" in str(sys.argv[3:]).lower():
		CHECK_STATUS = True
	exit_status = telnet_call(STB_IP, COMMAND, CHECK_STATUS, HOLD_CONNECTION)
	sys.exit(exit_status)
