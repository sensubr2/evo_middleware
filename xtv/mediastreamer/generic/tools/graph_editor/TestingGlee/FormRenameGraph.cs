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
    public partial class FormRenameGraph : Form
    {
       

        public FormRenameGraph()
        {
            InitializeComponent();
        }

        public FormRenameGraph(ListBox.ObjectCollection objectCollection)
        {
            InitializeComponent();
            foreach (object j in objectCollection)
            {
                comboBoxNameToChange.Items.Add(j);
            }
        }

        private void buttonAccpet_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.OK;

        }

        private void ButtonCancel_Click(object sender, EventArgs e)
        {
            DialogResult = DialogResult.Cancel;
        }

        public string GetNameToChange()
        {
            return comboBoxNameToChange.SelectedItem.ToString(); 
        }
        public string GetNewName()
        {
            return textBoxNewName.Text;
        }

        private void comboBoxNameToChange_SelectedIndexChanged(object sender, EventArgs e)
        {
            if (textBoxNewName.TextLength > 0)
            {
                buttonAccpet.Enabled = true;
            }
        }

        private void textBoxNewName_TextChanged(object sender, EventArgs e)
        {
            if ((comboBoxNameToChange.SelectedIndex >= 0) && (textBoxNewName.TextLength > 0))
            {
                buttonAccpet.Enabled = true;
            }
            else
            {
                buttonAccpet.Enabled = false; 
            }

        }

    }
}
