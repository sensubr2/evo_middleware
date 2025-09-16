The scenario tested is:

time     90 100       105         110            115             135      140          150        160         180
		  |  |         |           |              |               |        |            |          |           |

Live + A  |  |------- PPV ---------|              |               |        |            |          |           |

B		  |  |---------------------|              |               |        |            |          |           |

C         |  |         |---------- PPV -----------|               |        |            |          |           | 

D	      |  |         |                          |---------------|        |            |          |           | 

E	  	  |  |         |                          |               |        |----KEEP----|          |           | 

F		  |  |         |                          |               |        |-----------------------|           | 

G		  |  |-------------------------------------------------------------------------------------|           | 

H		  |----------------------------------------------------------------------------------------------------|

Rec A is a PPV on ch.1, from time 100 to 110.  Time units is in seconds.
Rec B is on ch.2, from time 100 to 110
Rec C is a PPV on ch.3, from time 105 to 115
Rec D is on ch.4, from time 115 to 135
Rec E is on ch.5, from time 140 to 150, marked as KEEP
Rec F is on ch.6, from time 140 to 160
Rec G is on ch.7, from time 100 to 160
Rec H is the booked recording, on ch.8, from time 90 to 180
Live is in on ch.1

The test starts at time 0, when A and B are in SGT and C is in PTT. 
All other recordings are in an undefined record state.
Live, A and B should have tuners assigned.

The test checks for disk booking conflict and verifies that it does not exist.
Then it checks for a tuner booking conflict, performs all possible queries and cancels the jobs in the basic query, 
verifying that canceling those jobs actually resolves the conflict.

