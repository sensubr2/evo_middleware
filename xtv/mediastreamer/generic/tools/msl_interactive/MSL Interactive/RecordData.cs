using System;
using System.Collections.Generic;
using System.Text;

namespace MslInteractive
{
    class RecordData
    {
        public string Name;
        public string ChannelName;
        public bool IsAppend;
        public bool IsStarted;

        /*
         * Create data object for recording with default values
         */
        public RecordData()
        {
            Name = "<Enter recording name>";
            ChannelName = "<Select>";
            IsAppend = false;
            IsStarted = false;
        }   
    }
}
