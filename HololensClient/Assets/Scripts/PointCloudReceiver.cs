using UnityEngine;
using UnityEngine.UI;
using System;
using System.Collections;
using TMPro;
using System.Net.Sockets;
using System.Threading;


public class PointCloudReceiver : MonoBehaviour
{
    public int port = 48002;
    public PointCloudRenderer pointCloudRenderer;
    public string debug_ip;
    // public StatusSender statusUpdater;

    //socket thread
    Thread socket_thread;
    TcpClient socket;
    bool bConnected;
    string ip;
    byte[] send_buffer;
    byte recv_mode;
    byte[] recv_disp;
    byte[] recv_color;
    // byte[] recv_status;
    float[] recv_paras;
    float[] paras_cp;
    byte[] disp_cp;
    byte[] color_cp;
    // byte[] status_cp;
    private volatile object recv_buf_locker = new object();

    bool new_paras_received;
    bool new_frame_received;
    // bool new_frame_status_received;
    bool paras_received;
    bool frame_received;
    bool bReadyForNextFrame;
    // bool status_received;



    void Awake()
    {
        bConnected = false;
        ip = null;
        new_paras_received = false;
        new_frame_received = false;
        // new_frame_status_received = false;
        recv_disp = null;
        recv_color = null;
        recv_paras = null;
        bReadyForNextFrame = true;
        send_buffer = new byte[5];
        paras_received = false;
        frame_received = false;
        // status_received = false;
    }


    void Start()
    {
    }

    void Update()
    {
        // copy
        lock (recv_buf_locker)
        {
            if (new_paras_received)
            {
                paras_received = true;
                paras_cp = new float[recv_paras.Length];
                System.Buffer.BlockCopy(recv_paras, 0, paras_cp, 0, recv_paras.Length * sizeof(float));
                new_paras_received = false;
            }

            if (new_frame_received)
            {
                frame_received = true;
                disp_cp = new byte[recv_disp.Length];
                color_cp = new byte[recv_color.Length];
                System.Buffer.BlockCopy(recv_disp, 0, disp_cp, 0, recv_disp.Length * sizeof(byte));
                System.Buffer.BlockCopy(recv_color, 0, color_cp, 0, recv_color.Length * sizeof(byte));
                new_frame_received = false;
            }

            //if (new_frame_status_received)
            //{
            //    frame_received = true;
            //    status_received = true;
            //    disp_cp = new byte[recv_disp.Length];
            //    color_cp = new byte[recv_color.Length];
            //    status_cp = new byte[recv_status.Length];
            //    System.Buffer.BlockCopy(recv_disp, 0, disp_cp, 0, recv_disp.Length * sizeof(byte));
            //    System.Buffer.BlockCopy(recv_color, 0, color_cp, 0, recv_color.Length * sizeof(byte));
            //    System.Buffer.BlockCopy(recv_status, 0, status_cp, 0, recv_status.Length * sizeof(byte));
            //    new_frame_status_received = false;
            //}
        }

        if (paras_received)
        {
            // Debug.Log(paras_cp[0].ToString() + " " + paras_cp[1].ToString());
            pointCloudRenderer.InitialPointCloud(paras_cp);
            paras_received = false;
        }

        if (frame_received)
        {
            pointCloudRenderer.UpdatePointCLoud(disp_cp, color_cp);
            frame_received = false;
        }

        //if (status_received)
        //{
        //    statusUpdater.UpdateStatus(status_cp);
        //    status_received = false;
        //}
    }

    public void Connect(TextMeshPro IPObject)
    {
        ip = IPObject.text.Substring(7);
#if WINDOWS_UWP
#else
        ip = debug_ip;
#endif
        if (socket_thread != null)
        {
            if (socket_thread.IsAlive)
                socket_thread.Abort();
        }
        socket_thread = new Thread(new ThreadStart(SocketLoop));
        socket_thread.IsBackground = true;
        socket_thread.Start();
    }

    void SocketLoop()
    {
        bConnected = false;
        if (socket != null)
            socket.Close();
        try
        {
            socket = new TcpClient(ip, port);
            bConnected = socket.Connected;
            Debug.Log("Frame Socket Coonnected: " + bConnected.ToString());

            //Thread check_thread = new Thread(new ThreadStart(SocketIsConnected));
            //check_thread.IsBackground = true;
            //check_thread.Start();

            int count = 0;
            int rttnum = 5;
            DateTime beforDT = System.DateTime.Now;
            DateTime afterDT = System.DateTime.Now;

            // first, request paras
            if (bConnected)
            {
                SocketRequest("paras");
            }

            // later, request frame
            while (bConnected)
            {
                if (bReadyForNextFrame)
                {
                    //Thread.Sleep(1);
                    if (count == 0)
                    {
                        beforDT = System.DateTime.Now;
                    }

                    if (count == rttnum)
                    {
                        afterDT = System.DateTime.Now;
                        TimeSpan ts = afterDT.Subtract(beforDT);
                        float ms = ((float)ts.TotalMilliseconds) / rttnum;
                        SocketRequest("RGBd", ms);
                    }
                    else
                    {
                        SocketRequest("RGBd");
                    }

                    bReadyForNextFrame = false;
                }


                if (SocketReceive())
                {
                    bReadyForNextFrame = true;
                    count = count + 1;
                    if (count > rttnum)
                        count = 0;
                }
            }
        }
        catch (Exception e)
        {
            Debug.Log(e.Message);
        }

    }

    void SocketIsConnected()
    {
        while (bConnected)
        {
            //bConnected = !((socket.Client.Poll(5000, SelectMode.SelectRead)
            //    && (socket.Client.Available == 0)) || !socket.Client.Connected);

            bool part1 = socket.Client.Poll(1000, SelectMode.SelectRead);
            bool part2 = (socket.Client.Available == 0);
            if (part1 && part2)
                bConnected = false;
            else
                bConnected = true;

            Debug.Log(bConnected);
        }

    }

    void SocketRequest(string mode, float rrt = -1)
    {
        switch (mode)
        {
            case "paras":
                send_buffer[0] = 1;
                break;
            case "RGBd":
                send_buffer[0] = 2;
                System.Buffer.BlockCopy(BitConverter.GetBytes(rrt), 0, send_buffer, 1, 4);
                break;
            default:
                throw new ArgumentException("Parameters must be 'RGBd' or 'paras'");
                break;
        }
        socket.GetStream().Write(send_buffer, 0, 5);
    }
    byte SocketReadByte()
    {
        byte[] buffer = new byte[1];
        int nRead = 0;
        while (nRead < 1)
            nRead += socket.GetStream().Read(buffer, nRead, 1 - nRead); // read into buffer

        return buffer[0];
    }

    int SocketReadInt()
    {
        byte[] buffer = new byte[4]; // the npoints message is 4 bytes length in sockets
        int nRead = 0;
        while (nRead < 4)
            nRead += socket.GetStream().Read(buffer, nRead, 4 - nRead); // read into buffer

        return BitConverter.ToInt32(buffer, 0);
    }

    void SocketReadByteArray(out byte[] buf, int len)
    {
        int nBytesToRead = len;
        buf = new byte[nBytesToRead];
        int nBytesRead = 0;
        while (nBytesRead < nBytesToRead)
            nBytesRead += socket.GetStream().Read(buf, nBytesRead, Math.Min(nBytesToRead - nBytesRead, 64000));  // maximum UDP lenght is 64k
    }

    void SocketReadFloatArray(out float[] buf, int len)
    {
        buf = new float[len];
        int nBytesToRead = len * sizeof(float);
        byte[] byte_buf = new byte[nBytesToRead];
        int nBytesRead = 0;
        while (nBytesRead < nBytesToRead)
            nBytesRead += socket.GetStream().Read(byte_buf, nBytesRead, Math.Min(nBytesToRead - nBytesRead, 64000));  // maximum UDP lenght is 64k
        System.Buffer.BlockCopy(byte_buf, 0, buf, 0, nBytesToRead);
    }

    bool SocketReceive()
    {
        if (socket.Available != 0)
        {
            lock (recv_buf_locker)
            {
                recv_mode = SocketReadByte();
                switch (recv_mode)
                {
                    case 1:
                        int paras_len = SocketReadInt();
                        SocketReadFloatArray(out recv_paras, paras_len);
                        new_paras_received = true;
                        break;
                    case 2:
                        int disp_len = SocketReadInt();
                        int color_len = SocketReadInt();
                        SocketReadByteArray(out recv_disp, disp_len);
                        SocketReadByteArray(out recv_color, color_len);
                        new_frame_received = true;
                        break;
                    //case 3:
                    //    int disp_len_ = SocketReadInt();
                    //    int color_len_ = SocketReadInt();
                    //    SocketReadByteArray(out recv_disp, disp_len_);
                    //    SocketReadByteArray(out recv_color, color_len_);
                    //    int status_len = SocketReadInt();
                    //    SocketReadByteArray(out recv_status, status_len);
                    //    new_frame_status_received = true;
                    //    break;
                    default:
                        Debug.Log("Invalid socket.");
                        break;
                }
            }
            return true;
        }
        else
        {
            return false;
        }

    }
}
