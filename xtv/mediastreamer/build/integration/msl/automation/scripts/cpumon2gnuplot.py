import sys

def get_smaller_size(a ,b):
	if len(a) <= len(b):return len(a)
	return len(b)

if len(sys.argv)!=3:
	print "Error with paramteres"
	sys.exit(1)

cpumon_file = open(sys.argv[1],'r') #CPUMON.csv
cpumon_lines = cpumon_file.readlines()
print "len(cpumon_lines)",len(cpumon_lines)

idle_file = open(sys.argv[2],'r') #ATA.post.usage.txt
idle_lines = idle_file.readlines()
print "len(idle_lines)",len(idle_lines)

newfile = open("cpumon4gnuplot.txt",'w')

s = get_smaller_size(cpumon_lines, idle_lines)

counter=0
for line in cpumon_lines[:s]:
	counter+=1000 #this is the step in cpumon file between measuring
	cpu_usage = line.split(',')[2] #the third field contains the actual cpu usage
	newfile.write(str(counter)+' '+cpu_usage+"\n")

cpumon_file.close()
newfile.close()
idle_file.close()
