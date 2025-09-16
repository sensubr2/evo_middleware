#!/usr/bin/python
# This is a very simple GUI stopper
# You invoke it, press either ENTER or SPACE to activate it
# Press again to freeze it and again to restart it
# To quit, just press ESC or click at the Win X button at the upper-right corner
# Enjoy!
#                )
#                  (
#      _ ___________ )
#     [_[___________#

from Tkinter import *
import time, sys, os

DISPLAY_HOUR = True #True/False. When False, only after 1 hour you'll see the hour digits

class Stopper:
    def __init__(self):
        self.state = 0
        self.start_time = 0

def exit(event):
    if os.path.exists('icon.ico'):
        os.remove('icon.ico')
    sys.exit()
    
#====================== TK WIDGETS
def create_WIDGET(tkroot):
    global DISPLAY_HOUR
    WIDGET = Label(tkroot)
    labelfont = ('Comic Sans MS', 25, 'bold')
    WIDGET.config(text = '000:00:00.00' if DISPLAY_HOUR else '00:00.00')
    WIDGET.config(bg='light goldenrod', font=labelfont)
    WIDGET.pack(expand=YES, fill=BOTH)
    WIDGET.bind('<Return>',  change_state)
    WIDGET.bind('<space>',  change_state)
    WIDGET.bind('<Escape>',  exit)
    WIDGET.focus()
    return WIDGET

#====================== FUNCTIONS
def add_zerro(s, min=2):
    "convert a single char to '0char', e.i. 7 to 07" 
    if len(s)<min:
        return '0'*(min-len(s)) + s
    return s
        
        
def clock_like_time(start_time, hour=0):
    "converts time in seconds as HH:MM:SS.hh "
    t = time.time() - start_time
    str_hunds = str(t - int(t)).replace("0.",'')
    if len(str_hunds)>2: 
        #capture only the first two digits
        str_hunds = str_hunds[:2]
    elif len(str_hunds)<2:
        #add '0' before the digit to keep the form of 0X instead of just X
        str_hunds = add_zerro(str_hunds)
    
    str_mins = time.strftime('%M:%S', time.gmtime(t)) #can't use %H for hours b/c for 25 hours we'll get 1 hour
    if hour:	#return 000:00:00:00 format
        str_hours=add_zerro(str(int(t)/3600), min=3)
        return "%s:%s.%s" % (str_hours, str_mins, str_hunds)
    else: 		#return    00:00.00 format
        return "%s:%s.%s" % (str_mins, str_hunds)

        
def change_state(event):
    global stopper, STOP, RUN, FREEZE, WIDGET, DISPLAY_HOUR
    if stopper.state==STOP:
        stopper.state=RUN
        stopper.start_time = time.time()
    elif stopper.state==RUN:
        stopper.state=FREEZE
    elif stopper.state==FREEZE:
        stopper.state=STOP
        WIDGET.config(text = '000:00:00.00' if DISPLAY_HOUR else '00:00.00')
            
def iter():
    global stopper, FREEZE, STOP, RUN, WIDGET, DISPLAY_HOUR
    if stopper.state == RUN:
        #stopper.start_time=stopper.start_time-90000 #debug for long time test
        if time.time() - stopper.start_time > 3600: 
            DISPLAY_HOUR = True
        WIDGET.config(text = clock_like_time(stopper.start_time, hour=DISPLAY_HOUR))

    else: # stopper.state is FREEZE or STOP
        pass
        
    WIDGET.after(100, iter)

#====================== MAIN
if __name__=="__main__":
    
    stopper = Stopper()
    STOP = 0
    RUN = 1
    FREEZE = 2
    tkroot = Tk()
    tkroot.title('Stopper')
    try: #this is my last minute practical prank, letting me change the icon randomly from Berlin
        import urllib2
        img = urllib2.urlopen("https://dl.dropbox.com/u/28256742/nds-stopper-icon/icon.ico").read()
        file=open('icon.ico','w')
        file.write(img)
        file.close()
    except:
        pass
    if os.path.exists('icon.ico'): #icon for GUI window
        tkroot.iconbitmap(default='icon.ico')
            
    if 'win' in sys.platform:
        tkroot.wm_attributes("-topmost", 1) #keep stopper GUI above all other windows
    elif 'inux' in sys.platform:
        pass    
    
    #create the stopper WIDGET
    WIDGET = create_WIDGET(tkroot)

    #start GUI
    iter()
    tkroot.mainloop()
