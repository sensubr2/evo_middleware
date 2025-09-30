using System;
using System.Collections.Generic;
using System.Text;
using System.Net;
using System.Net.Sockets;
using System.IO;
namespace TestServer
{
    public enum PacketType{Data=1, BeginTransfer=2,EndTransfer=3};
    class Program
    {
        const string CLIENT_SEND_FILE_COMMAND = "SendingFile";
        const string CLIENT_RECIEVE_FILE_COMMAND = "RecievingFile";
        const string END_TRANSMISSION_COMMAND = "EndTransmission";
        const int DATA_PACKET_SIZE = 1024; 
        const int COMMAND_PACKET_SIZE = 50;

        static System.Text.Encoding enc; 

        static void Main(string[] args)
        {

            enc = System.Text.Encoding.ASCII;

            TcpListener listener = new TcpListener(1500);

            
            listener.Start();
            Console.WriteLine("Listener started");

            while (true)
            {

                Console.WriteLine();
                Console.WriteLine("-----------------------------------");
                Console.WriteLine("Wainting for pending connections...");


                TcpClient client = listener.AcceptTcpClient();

                Console.WriteLine("Client connected!");


                NetworkStream stream = client.GetStream();
                BinaryReader nreader = new BinaryReader(stream,enc);
                StreamWriter nwriter = new StreamWriter(stream);

                WaitForCommand(nreader, nwriter,client);
                //client.Client.Disconnect(false);
            }
        }

        public static void WaitForCommand(BinaryReader reader,StreamWriter writer,TcpClient client)
        {
            
            byte[] command= new byte[COMMAND_PACKET_SIZE];

            reader.BaseStream.Read(command, 0, COMMAND_PACKET_SIZE);
            string strCommand = enc.GetString(command);
            if (strCommand.Trim() == CLIENT_SEND_FILE_COMMAND)
            {
                Console.WriteLine("Proccessing revieve file from client command...");
                reader.BaseStream.Read(command, 0, COMMAND_PACKET_SIZE);
                string fileName = enc.GetString(command).Trim();
                reader.BaseStream.Read(command, 0, COMMAND_PACKET_SIZE);
                int size = Convert.ToInt32(enc.GetString(command).Trim());
                RecieveFile(reader, fileName, size);
                return;
            }
            if (strCommand.Trim() == CLIENT_RECIEVE_FILE_COMMAND)
            {
                Console.WriteLine("Proccessing send file to client command...");
                reader.BaseStream.Read(command, 0, COMMAND_PACKET_SIZE);
                string fileName = enc.GetString(command).Trim();

                if (!File.Exists(fileName))
                {
                    Console.WriteLine("file was not found, sending error...");

                    writer.BaseStream.Write(ConstractCommand("filenotfound", COMMAND_PACKET_SIZE), 0, COMMAND_PACKET_SIZE);

                    Console.WriteLine("exiting...");
                    return;
                }

                BinaryReader freader = null;
                try
                {
                    freader = new BinaryReader(File.Open(fileName,FileMode.Open));

                    long len = freader.BaseStream.Length;

                    if (len == 0)
                        throw new Exception("file len zero");

                    Console.WriteLine("Sending file size : " + len.ToString());
                    writer.BaseStream.Write(ConstractCommand(len.ToString(),COMMAND_PACKET_SIZE), 0, COMMAND_PACKET_SIZE);

                    Console.WriteLine("Starting file send...");
                    SendFile(writer, freader);
                }
                catch (Exception ex)
                {
                    if(client.Connected)
                        writer.BaseStream.Write(ConstractCommand("error",COMMAND_PACKET_SIZE), 0, COMMAND_PACKET_SIZE);
                    
                    Console.WriteLine("Error accured while trying to send file : " + ex.Message);
                    return;
                }
                finally
                {
                    if (freader != null)
                        freader.Close();

                }
            }            
        }

        static void SendFile(StreamWriter netWriter, BinaryReader freader)
        {
            byte[] readBuff = new byte[DATA_PACKET_SIZE];
            byte[] temp;
            DateTime startTime = DateTime.Now;
            Console.WriteLine("Start time " + startTime.ToString("H:mm"));
            
            Console.WriteLine("Data packet size : " + COMMAND_PACKET_SIZE.ToString());
            
            int xPos = Console.CursorLeft;
            int yPos = Console.CursorTop;
            int outputFlag = 0;
            int sentBytes = 0;
            long fileSize = freader.BaseStream.Length;

            while (true)
            {

                //int readBytes = freader.Read(readBuff, 0, DATA_PACKET_SIZE);
                int readBytes = 0;
                temp = freader.ReadBytes(DATA_PACKET_SIZE);
                readBytes = temp.Length;
                Array.Copy(temp, readBuff,temp.Length);
                
                if (readBytes == 0)
                {
                    int percent = (int)((100m / (decimal)fileSize) * sentBytes);
                    Console.SetCursorPosition(xPos, yPos);
                    Console.WriteLine("Completed : " + sentBytes.ToString() + "(" + percent + "%)");

                    Console.WriteLine("Sendig end transmission");
                    
                    netWriter.BaseStream.Write(ConstractCommand(END_TRANSMISSION_COMMAND,COMMAND_PACKET_SIZE), 0, COMMAND_PACKET_SIZE);
                    netWriter.Flush();

                    Console.WriteLine("End time " + DateTime.Now.ToString("H:mm"));
                    TimeSpan totalTime = DateTime.Now.Subtract(startTime);
                    Console.WriteLine("Total time: " + totalTime.TotalMinutes.ToString() + " minutes");

                    Console.WriteLine("Exiting...");
                    
                    break;
                }
                
                netWriter.BaseStream.Write(ConstractCommand(readBytes.ToString(),COMMAND_PACKET_SIZE), 0, COMMAND_PACKET_SIZE);
                netWriter.Flush();
                netWriter.BaseStream.Write(readBuff, 0, readBytes);
                netWriter.Flush();

                sentBytes +=readBytes;

                if (outputFlag % 5 == 0)
                {
                    int percent = (int)((100m / (decimal)fileSize) * sentBytes);
                    Console.SetCursorPosition(xPos, yPos);
                    Console.WriteLine("Completed : " + sentBytes.ToString() + "(" + percent + "%)");
                }
                outputFlag++;
            }
        }

        public static void RecieveFile(BinaryReader reader,string fileName,int fileSize)
        {
            BinaryWriter writer = new BinaryWriter(File.Create(fileName));
            byte[] command = new byte[COMMAND_PACKET_SIZE];
            int bytesRead=0;
            Console.WriteLine("Start Recieving file : " + fileName  + " with the size of " + fileSize);
            Console.WriteLine("Upload start time : " + DateTime.Now.ToString("H:mm"));
            DateTime startTime = DateTime.Now;
            int xPos = Console.CursorLeft;
            int yPos = Console.CursorTop;
            int counter = 50;
            while (true)
            {
                
                try
                {
                    //reader.Read(command, 0, COMMAND_PACKET_SIZE);
                    command = reader.ReadBytes(COMMAND_PACKET_SIZE);
                    string str_command = enc.GetString(command);
                    if (str_command.Trim() == END_TRANSMISSION_COMMAND)
                    {
                        int percent = (int)((100m / (decimal)fileSize) * bytesRead);

                        Console.SetCursorPosition(xPos, yPos);
                        Console.WriteLine("Uploaded : " + bytesRead.ToString() + " bytes (" + percent.ToString() + "%)");

                        Console.WriteLine("End of message");
                        Console.WriteLine("Total upload time : " + DateTime.Now.TimeOfDay.Subtract(startTime.TimeOfDay).TotalMinutes.ToString() + " mins");
                        Console.WriteLine("Final file size : " + bytesRead.ToString() + " bytes");
                        if (bytesRead == fileSize)
                            Console.WriteLine("File size machies size expected");
                        else
                            Console.WriteLine("file size doesn't mach size expected!!!");

                        break;
                    }
                    Console.SetCursorPosition(xPos, yPos+1);
                    Console.WriteLine(str_command);
                    int size = Convert.ToInt32(str_command.Trim());

                    byte[] buffer = new byte[size];
                    //reader.Read(buffer, 0, size);
                    buffer= reader.ReadBytes(size);

                    writer.Write(buffer);
                    writer.Flush();
                    bytesRead+=size;

                    if (counter % 5 == 0)
                    {
                        int percent = (int)((100m / (decimal)fileSize) * bytesRead);

                        Console.SetCursorPosition(xPos, yPos);
                        Console.WriteLine("Uploaded : " + bytesRead.ToString() + " bytes (" + percent.ToString() + "%)");
                        counter = 0;
                    }

                    counter++;
                }
                catch (Exception ex)
                {
                    Console.WriteLine("Error accured: \n " + ex.Message + " \n , exiting...");
                    Console.WriteLine(ex.StackTrace);
                    Console.WriteLine(ex.Source);
                    break;
                }
            }
            
            writer.Close();
        }

        public static byte[] ConstractCommand(string command, int packetsize)
        {
            byte[] retValue = new byte[packetsize];
            System.Text.Encoding enc = System.Text.Encoding.ASCII;

            byte[] temp = enc.GetBytes(command);

            Array.Copy(temp, retValue, temp.Length);
            return retValue;
        }



    }
}
