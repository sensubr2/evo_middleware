using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Text;
using System.Windows.Forms;

namespace MslInteractive
{
    public partial class EnterIPForm : Form
    {
        public EnterIPForm(string ip, string port)
        {
            InitializeComponent();
            string cur_ip = ip;
            m_ip32.Text = cur_ip.Substring(0, cur_ip.IndexOf("."));
            cur_ip = cur_ip.Substring(cur_ip.IndexOf(".")+1);
            m_ip24.Text = cur_ip.Substring(0, cur_ip.IndexOf("."));
            cur_ip = cur_ip.Substring(cur_ip.IndexOf(".") + 1);
            m_ip16.Text = cur_ip.Substring(0, cur_ip.IndexOf("."));
            cur_ip = cur_ip.Substring(cur_ip.IndexOf(".") + 1);
            m_ip8.Text = cur_ip;
            m_port.Text = port;
        }

        private void m_cancelButton_Click(object sender, EventArgs e)
        {
            this.DialogResult = DialogResult.Cancel;
        }

        private void m_okButton_Click(object sender, EventArgs e)
        {
            this.DialogResult = DialogResult.OK;
        }
     
        public string IP
        {
            get { return m_ip32.Text + "." + m_ip24.Text + "." + m_ip16.Text + "." + m_ip8.Text; }
        }

        public string Port
        {
            get { return m_port.Text; }
        }

        private void m_ip_32_TextChanged(object sender, EventArgs e)
        {
            if (m_ip32.Text.Contains("."))
            {
                m_ip32.Text = m_ip32.Text.Replace(".", "");
                m_ip24.Select();
            }
        }

        private void m_ip24_TextChanged(object sender, EventArgs e)
        {
            if (m_ip24.Text.Contains("."))
            {
                m_ip24.Text = m_ip24.Text.Replace(".", "");
                m_ip16.Select();
            }
        }

        private void m_ip16_TextChanged(object sender, EventArgs e)
        {
            if (m_ip16.Text.Contains("."))
            {
                m_ip16.Text = m_ip16.Text.Replace(".", "");
                m_ip8.Select();
            }
        }

        private void m_ip8_TextChanged(object sender, EventArgs e)
        {
            if (m_ip8.Text.Contains("."))
            {
                m_ip8.Text = m_ip8.Text.Replace(".", "");
                m_okButton.Select();
            }
        }

    }
}