using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace TestingGlee
{
    public partial class FormFindGraphJob : Form
    {
        public FormFindGraphJob()
        {
            InitializeComponent();
        }

        private void buttonAccept_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.OK;

        }

        private void buttonCancel_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.Cancel; 

        }

        internal string GetGraphExpression()
        {
            return textBoxGraph.Text; 
        }

        internal string GetJobExpression()
        {
            return textBoxJob.Text;
        }
    }
}
