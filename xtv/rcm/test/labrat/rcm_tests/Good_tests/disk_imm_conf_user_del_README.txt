time		90000   100000
			   |       |
Live + A	   |-------|


Rec A is a recording on ch.1, from time 90000 to 100000
Live is in on ch.1
Disk mode is manual.

The test starts in time 90,000 (start of A) by adding 3 past recordings to the DB and assigning them resources (only fixed disk):
rec100 is from 100 to 10100, with size 500,000 KB
rec101 is from 200 to 9200, with size 1,450,000 KB
rec102 is from 20000 to 40000, with size 600,000 KB
All events have the same primary priority, so priorities are according to start time:
rec102 > rec101 > rec100.

At time 90000 RCM is triggered with a resource update.
EPG is notified of the conflict, and chooses to delete rec100.


