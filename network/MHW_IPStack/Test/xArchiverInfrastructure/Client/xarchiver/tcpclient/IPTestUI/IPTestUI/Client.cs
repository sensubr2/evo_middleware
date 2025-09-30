using System;
using System.Collections.Generic;
using System.Text;
using System.Net.Sockets;
using System.Windows.Forms;

namespace IPTestUI
{
    class Client
    {
        private Socket socket_;

        public enum MsgType
        {
            TCP_SEND_FILE = 0,
            TCP_RECEIVE_FILE = 1,
            UDP_SEND = 2,
            SIMPLE_TCP_SEND = 3
        }

        private bool Connect()
        {
            socket_ = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);

            //socket_.Connect("10.63.14.35", 1501);//client on PC
            socket_.Connect("10.63.15.205", 1501);//client on STB

            if (!socket_.Connected)
            {
                MessageBox.Show("Error connecting\n");
                return false;
            }
            
            return true;
        }

        public void SendMessage(MsgType msgType)
        {
            try
            {
                //Connect
                if (!Connect())
                    return;                                               

                //TBD: change to proper enum
                byte[] msg = new byte[1];
                switch (msgType)
                {
                    case MsgType.TCP_SEND_FILE :
                       msg = Encoding.UTF8.GetBytes("0");
                       break;
                    case MsgType.TCP_RECEIVE_FILE :
                       msg = Encoding.UTF8.GetBytes("1");
                       break;
                   case MsgType.UDP_SEND:
                       msg = Encoding.UTF8.GetBytes("2");
                       break;
                   case MsgType.SIMPLE_TCP_SEND:
                       msg = Encoding.UTF8.GetBytes("3");
                       break;
                }
                 
                //Send
                int bytesSent = socket_.Send(msg);
               
                //Close socket
                socket_.Close();

            }
            catch (Exception ex)
            {
                MessageBox.Show("Exception caught !!!\nSource : " + ex.Source + "\nMessage : " + ex.Message);
            }
        }
    }
}
