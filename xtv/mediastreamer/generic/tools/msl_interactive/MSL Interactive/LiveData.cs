using System;
using System.Collections.Generic;
using System.Text;

namespace MslInteractive
{
    class LiveData
    {        
        public string ChannelName;        
        public bool IsStarted;

        /*
         * Create data object for live with default values
         */
        public LiveData()
        {
            ChannelName = "<Select>";
            IsStarted = false;
        }   
    }
}
