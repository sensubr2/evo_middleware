time		90000   100000
			   |       |
Live + A	   |-------|


Rec A is a recording on ch.1, from time 90000 to 100000. It requires 1,000,000 KB in order to complete,
i.e. E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB for rec A is 1,000,000.

Live is in on ch.1
Disk mode is warning, so that booking is successful.

The test starts in time 90,000 (start of A) by adding 3 past recordings to the DB and assigning them resources (only fixed disk):
rec100 is from 100 to 10100, with size 500,000 KB
rec101 is from 200 to 9200, with size 1,450,000 KB
rec102 is from 20000 to 40000, with size 600,000 KB
All events have the same primary priority, so priorities are according to start time:
rec102 > rec101 > rec100.

At time 90000 RCM is triggered with a resource update.
EPG is notified of the conflict and queries the sufficient set, which is the ordered set {rec102, rec101}.
The EPG cancels all recordings in the sufficient set and conflict is resolved.


