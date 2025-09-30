using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Text;
using System.Windows.Forms;


namespace IPTestUI
{
    public partial class Form1 : Form
    {

       private Client client_ = new Client();       


        public Form1()
        {
            InitializeComponent();
        }       

        //TCP Send
        private void sendFile_Click(object sender, EventArgs e)
        {
            client_.SendMessage(Client.MsgType.TCP_SEND_FILE);
        }

        //TCP Receive
        private void recieveFile_Click(object sender, EventArgs e)
        {
            client_.SendMessage(Client.MsgType.TCP_RECEIVE_FILE);
        }

        //UDP Send
        private void UDPSend_Click(object sender, EventArgs e)
        {
            client_.SendMessage(Client.MsgType.UDP_SEND);
        }

        private void SimpleTcpSend_Click(object sender, EventArgs e)
        {
            client_.SendMessage(Client.MsgType.SIMPLE_TCP_SEND);
        }
    }
}