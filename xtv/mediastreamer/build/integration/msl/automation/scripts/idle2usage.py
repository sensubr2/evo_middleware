import sys

#this file purpose is to convert ATA.post.idle.txt from displaying cpu idle values to cpu usage values
if len(sys.argv) != 5 or "-i" != sys.argv[1] or "-o" != sys.argv[3]:
	print "Error!! parameters are incorrect!"
	print "Usage: python idle2usage.py -i in_file -o out_file"
	sys.exit(1)

infile=sys.argv[2]
outfile=sys.argv[4]
oldfile = open(infile,'r')
oldfile_lines=oldfile.readlines()
newfile=open(outfile,'w')

#first line is headers, last 3 are histogram(not related)
for line in oldfile_lines[1:-3]:
	line = line.split()
	idle = float(line[1])
	usage = 100 - idle
	newfile.write(str(line[0])+' '+str(usage)+"\n")

oldfile.close()
newfile.close()
