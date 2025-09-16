using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Text;
using System.Windows.Forms;

namespace SharePointUpdaterForm
{
    public partial class Form1 : Form
    {
        public Form1()
        {
            InitializeComponent();
        }

        private void m_updateButton_Click(object sender, EventArgs e)
        {
            if (SharePointUpdater.SharePointServices.UpdateGantt())
                MessageBox.Show("Update done");
            else
                MessageBox.Show("No update required");
        }

        private void m_getVersionButton_Click(object sender, EventArgs e)
        {            
            MessageBox.Show(SharePointUpdater.SharePointServices.GetVersion());
        }
    }
}