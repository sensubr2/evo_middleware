namespace TestingGlee
{
    partial class FormHandleEdge
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(FormHandleEdge));
            this.buttonAcceptRemoveNode = new System.Windows.Forms.Button();
            this.buttonCancelRemoveNode = new System.Windows.Forms.Button();
            this.label1 = new System.Windows.Forms.Label();
            this.label2 = new System.Windows.Forms.Label();
            this.comboBoxFromNode = new System.Windows.Forms.ComboBox();
            this.comboBoxToNode = new System.Windows.Forms.ComboBox();
            this.label3 = new System.Windows.Forms.Label();
            this.label4 = new System.Windows.Forms.Label();
            this.label5 = new System.Windows.Forms.Label();
            this.SuspendLayout();
            // 
            // buttonAcceptRemoveNode
            // 
            this.buttonAcceptRemoveNode.Enabled = false;
            this.buttonAcceptRemoveNode.Location = new System.Drawing.Point(96, 206);
            this.buttonAcceptRemoveNode.Name = "buttonAcceptRemoveNode";
            this.buttonAcceptRemoveNode.Size = new System.Drawing.Size(75, 23);
            this.buttonAcceptRemoveNode.TabIndex = 4;
            this.buttonAcceptRemoveNode.Text = "Accept";
            this.buttonAcceptRemoveNode.UseVisualStyleBackColor = true;
            this.buttonAcceptRemoveNode.Click += new System.EventHandler(this.buttonAcceptRemoveNode_Click);
            // 
            // buttonCancelRemoveNode
            // 
            this.buttonCancelRemoveNode.Location = new System.Drawing.Point(317, 205);
            this.buttonCancelRemoveNode.Name = "buttonCancelRemoveNode";
            this.buttonCancelRemoveNode.Size = new System.Drawing.Size(75, 23);
            this.buttonCancelRemoveNode.TabIndex = 5;
            this.buttonCancelRemoveNode.Text = "Cancel";
            this.buttonCancelRemoveNode.UseVisualStyleBackColor = true;
            this.buttonCancelRemoveNode.Click += new System.EventHandler(this.buttonCancelRemoveNode_Click);
            // 
            // label1
            // 
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(251, 93);
            this.label1.Name = "label1";
            this.label1.Size = new System.Drawing.Size(59, 13);
            this.label1.TabIndex = 8;
            this.label1.Text = "From Node";
            // 
            // label2
            // 
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(253, 148);
            this.label2.Name = "label2";
            this.label2.Size = new System.Drawing.Size(49, 13);
            this.label2.TabIndex = 9;
            this.label2.Text = "To Node";
            // 
            // comboBoxFromNode
            // 
            this.comboBoxFromNode.FormattingEnabled = true;
            this.comboBoxFromNode.Location = new System.Drawing.Point(59, 118);
            this.comboBoxFromNode.Name = "comboBoxFromNode";
            this.comboBoxFromNode.Size = new System.Drawing.Size(449, 21);
            this.comboBoxFromNode.TabIndex = 10;
            this.comboBoxFromNode.SelectedIndexChanged += new System.EventHandler(this.comboBoxFromNode_SelectedIndexChanged);
            // 
            // comboBoxToNode
            // 
            this.comboBoxToNode.FormattingEnabled = true;
            this.comboBoxToNode.Location = new System.Drawing.Point(56, 172);
            this.comboBoxToNode.Name = "comboBoxToNode";
            this.comboBoxToNode.Size = new System.Drawing.Size(452, 21);
            this.comboBoxToNode.TabIndex = 11;
            this.comboBoxToNode.SelectedIndexChanged += new System.EventHandler(this.comboBoxToNode_SelectedIndexChanged);
            // 
            // label3
            // 
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(16, 9);
            this.label3.Name = "label3";
            this.label3.Size = new System.Drawing.Size(427, 13);
            this.label3.TabIndex = 12;
            this.label3.Text = "You can also add an edge on the graph view. In order to draw an edge, you have to" +
                " hold";
            // 
            // label4
            // 
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(19, 26);
            this.label4.Name = "label4";
            this.label4.Size = new System.Drawing.Size(372, 13);
            this.label4.TabIndex = 13;
            this.label4.Text = "the shift key down. While pressing the shift key, choose a job with the mouse.";
            // 
            // label5
            // 
            this.label5.AutoSize = true;
            this.label5.Location = new System.Drawing.Point(17, 43);
            this.label5.Name = "label5";
            this.label5.Size = new System.Drawing.Size(496, 13);
            this.label5.TabIndex = 14;
            this.label5.Text = "The job\'s color will turn to pink. While still pressing the shift key, choose the" +
                " other job, and you are done.";
            // 
            // FormHandleEdge
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(520, 266);
            this.Controls.Add(this.label5);
            this.Controls.Add(this.label4);
            this.Controls.Add(this.label3);
            this.Controls.Add(this.comboBoxToNode);
            this.Controls.Add(this.comboBoxFromNode);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.buttonCancelRemoveNode);
            this.Controls.Add(this.buttonAcceptRemoveNode);
            this.Icon = ((System.Drawing.Icon)(resources.GetObject("$this.Icon")));
            this.Name = "FormHandleEdge";
            this.Text = "Add Edge";
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.Button buttonAcceptRemoveNode;
        private System.Windows.Forms.Button buttonCancelRemoveNode;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.ComboBox comboBoxFromNode;
        private System.Windows.Forms.ComboBox comboBoxToNode;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.Label label5;
    }
}