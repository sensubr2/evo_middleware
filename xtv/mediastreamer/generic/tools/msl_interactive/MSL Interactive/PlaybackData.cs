using System;
using System.Collections.Generic;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    class PlaybackData
    {        
        public string Name;
        public string SetSpeed;
        public string SetPositionUnit;
        public string SetPositionOrigin;
        public string SetPositionOffset;        
        public bool IsStarted;
        public string LastGetSpeed; 
        public string LastGetPosition;
        public string LastGetPositionUnit;
        public string LastGetPositionOrigin;
        public bool IsPolling;
        public string PollInterval;
        public string LastEvent;
        public Timer Timer;
        

        public PlaybackData()
        {
            Name = "";
            SetSpeed = "1000";
            SetPositionUnit = "Vfile";
            SetPositionOrigin = "Begin";
            SetPositionOffset = "0";
            IsStarted = false;
            LastGetSpeed = "";
            LastGetPosition = "";
            LastGetPositionUnit = "Vfile";
            LastGetPositionOrigin = "Begin";
            IsPolling = false;
            PollInterval = "1000";
            LastEvent = "";
            Timer = new Timer();
        }
    }
}
