import re
import sys
import time

regex_txt = '''CPUMON:\sCPU.*?
usr:(?P<usr>.*?[^%])%,.*?
sys:(?P<sys>.*?[^%])%,.*?
nic:(?P<nic>.*?[^%])%,.*?
idle:(?P<idle>.*?[^%])%,.*?
io:(?P<io>.*?[^%])%,.*?
irq:(?P<irq>.*?[^%])%,.*?
sirq:(?P<sirq>.*?[^%])%
'''

test = '''
 F:display_cpus L:00619 > CPUMON: CPU usr:  3.5%, sys: 17.7%, nic:  0.0%, idle: 50.5%, io: 23.2%, irq:  3.6%, sirq:  1.2%
<01/04/2011 15:58:45:984> NDS: ^0978310944.817943 !INFO  -CPU_MON      < p:00000da4 t:08d28250 T:CPU_MON_THREAD P:MW M:cpu_mon.c F:display_header L:00652 > CPUMON:  Load average (1, 5, 15 min, runnable/total threads, last ran): 1.11 0.28 0.09 16/154 3570
F:display_cpus L:00619 > CPUMON: CPU usr:  3.5%, sys: 17.7%, nic:  0.0%, idle: 50.5%, io: 23.2%, irq:  3.6%, sirq:  1.2%
<01/04/2011 15:58:45:984> NDS: ^0978310944.817943 !INFO  -CPU_MON      < p:00000da4 t:08d28250 T:CPU_MON_THREAD P:MW M:cpu_mon.c F:display_header L:00652 > CPUMON:  Load average (1, 5, 15 min, runnable/total threads, last ran): 1.11 0.28 0.09 16/154 3570

F:display_cpus L:00619 > CPUMON: CPU usr:  3.5%, sys: 17.7%, nic:  0.0%, idle: 50.5%, io: 23.2%, irq:  3.6%, sirq:  1.2%
<01/04/2011 15:58:45:984> NDS: ^0978310944.817943 !INFO  -CPU_MON      < p:00000da4 t:08d28250 T:CPU_MON_THREAD P:MW M:cpu_mon.c F:display_header L:00652 > CPUMON:  Load average (1, 5, 15 min, runnable/total threads, last ran): 1.11 0.28 0.09 16/154 3570

F:display_cpus L:00619 > CPUMON: CPU usr:  3.5%, sys: 17.7%, nic:  0.0%, idle: 50.5%, io: 23.2%, irq:  3.6%, sirq:  1.2%
<01/04/2011 15:58:45:984> NDS: ^0978310944.817943 !INFO  -CPU_MON      < p:00000da4 t:08d28250 T:CPU_MON_THREAD P:MW M:cpu_mon.c F:display_header L:00652 > CPUMON:  Load average (1, 5, 15 min, runnable/total threads, last ran): 1.11 0.28 0.09 16/154 3570


'''

regex_txt_2='''MSLtimeMilestone:(?P<type>.*?[^,]),.*?
con_handle\s\[(?P<conn>.*?[^\]])\].*?
time_millisec\[(?P<mili>.*?[^\]])\].*?
'''

test2 = '''
<03/23/2011 10:12:18:312> NDS: ^0946685079.560424 !WARN  -MSL_SRV      < p:00000e21 t:7728cb70 T:no name P:MW M:msl_srv_conn_play.c F:MSL_SRV_CONN_PLAY_SetSpeed L:01117 > MSLtimeMilestone: setSpeed, con_handle [2] at time_millisec[1792274440]

<03/23/2011 10:12:18:312> NDS: ^0946685079.560424 !WARN  -MSL_SRV      < p:00000e21 t:7728cb70 T:no name P:MW M:msl_srv_conn_play.c F:MSL_SRV_CONN_PLAY_SetPosition L:01198 > MSLtimeMilestone: setPosition, con_handle [2] at time_millisec[1792274440]


'''
def parseCPUMON(filename):
	print "CPU_MON parser started..."
	results = []
	lines = open(filename, 'r').read()
	output = open('CPUMON.csv', 'w')
	
	regex = re.compile(regex_txt, re.VERBOSE | re.MULTILINE | re.DOTALL)
	res = regex.finditer(lines)
	if (res != None):
		for match in res:
			results.append( dict(idle=match.group('idle'),
							usr=match.group('usr'),
							sys=match.group('sys'),
							nic=match.group('nic'),
							io=match.group('io'),
							irq=match.group('irq'),
							sirq=match.group('sirq'))
						)
			
	counter = 0
	# make csv data
	for entry in results:
		counter+=1
		if entry['idle'] != "  100%   0.0":
			out_str = "%.2f" % ( 100.0 - (float(entry['idle'])+float(entry['io'])) )
			out_str += ",%.2f" % ( float(entry['io']) )
			out_str += ",%.2f" % ( 100.0 - (float(entry['idle'])) )
			out_str += ",%.2f" % ((float(entry['sys'])) )
			out_str += ",%.2f" % ((float(entry['irq'])) )
			#print out_str
			output.write( out_str + '\n' )

	output.close()
	#print counter
	print "CPU_MON parser finished."

def parseMSLMilestones(filename):
	print "Milestone parser started..."
	#lines =  test2
	t1 = time.time()
	lines = open(filename, 'r').read()
	output_times = open('MSL_TIMES.csv', 'w')
	t2 = time.time()
	#print "took %f" % (t2-t1)
	meusument = [ 
	("Create->Running", "Create", "running"), 
	#("Stop->Stopped", "stopped", "Stop"),
	("Stop->Stopped", "Stop", "stopped"),
	#("Prepere->Prepared", "Prepare", "prepared"),
	#("Prepere->running", "Prepare", "Running"),
	#("Change Speed ", "setSpeed", "Speed"),
	#("Change Position ", "setPosition", "Position"),
	]
	results = []
	
	regex = re.compile(regex_txt_2, re.VERBOSE | re.MULTILINE | re.DOTALL)
	res = regex.finditer(lines)
	t1 = time.time()
	if not res is None:
		for match in res:
			results.append( \
				(	match.group('type'), 
					match.group('conn'),  
					match.group('mili') 
				) 
			)
	t2 = time.time()
	#print "took %f" % (t2-t1)
	#print for debug
	for r in results:
		pass
		#print r
	#print "****diff times:****"
	#TODO: loop
	title_outs = []
	
	for title, fromFlag, toFlag in meusument:
		index = 0
		while True:
			fromTime = toTime = None
			next_index = 0
			curr_conn = None
			for i, (type, conn, mili) in enumerate(results[index:]):
				next_index=i
				if type.strip().lower() == fromFlag.lower(): 
					fromTime = mili
					curr_conn = conn
					break
			
			for x, (type, conn, mili) in enumerate(results[next_index:]):
				index = next_index + x
				if type.strip().lower() == toFlag.lower() and conn == curr_conn: 
					toTime = mili
					break
			if 	index >= len(results) - 1: break
			
			if 	fromTime and toTime:
				title_outs.append( ( "%s MCON %s %d" % ( title , curr_conn ,int(toTime) - int(fromTime)) , index)) 
				title_outs_file = "%s " % ( title )
				title_outs_file += ",MCON %s " % ( curr_conn )
				title_outs_file += ",%d" % ( int(toTime) - int(fromTime) )
				#print title_outs_file
				output_times.write( title_outs_file + '\n' )
				
	title_outs.sort(key=lambda x: x[1])	
	for x in title_outs: 
		pass
		#print x[0]	
	print "Milestone parser finished."



parseMSLMilestones(sys.argv[1])
parseCPUMON(sys.argv[1])
