using UnityEngine;
using UnityEngine.UI;
using System;
using System.Collections;
using TMPro;
using System.Net.Sockets;
using System.Threading;
using System.Collections.Generic;
using Microsoft.MixedReality.Toolkit.Examples.Demos;
using Microsoft.MixedReality.Toolkit.UI;
using System.IO;

public class WebcamSender : MonoBehaviour
{
    // socket client
    public int port = 48004;
    public string debug_ip;
    Thread socket_thread;
    TcpClient socket;
    string ip;
    bool bConnected;

    bool rec_nxt_frame_request;
    CamEvent webcam;
    byte[] webcambuf;
    bool is_sharecameraview;

    Assets.SyncQueue<byte[]> queue_buf;
    StatusSender status_server;



    void Awake()
    {
        var status_server_array = GameObject.FindObjectsOfType<StatusSender>();

        if (status_server_array.Length != 1)
        {
            throw new Exception("can not find StatusSender");
        }
        status_server = status_server_array[0];

        bConnected = false;
        rec_nxt_frame_request = false;
        ip = null;
        webcam = GameObject.FindObjectOfType<CamEvent>();
        is_sharecameraview = false;
    }

    void Start()
    {
        queue_buf = new Assets.SyncQueue<byte[]>(10);
    }

    void Update()
    {
        if (bConnected)
        {
            if (ReceiveMessage())
            {
                byte rectype = GetReceivedMsgType();
                if (rectype == 0x01)  // initial connection, receive server request about the camera view
                {
                    ClearSocketBuffer();
                }
                rec_nxt_frame_request = true;
            }

            if (rec_nxt_frame_request)
            {
                if (IsShareCameraView())
                {
                    var texture = GetWebcamFrame();
                    EncodeWebcamFrame2Bytes(out webcambuf, texture);
                    queue_buf.Enqueue(webcambuf);
                    rec_nxt_frame_request = false;
                }
            }
        }
    }

    public void ShareCameraView(bool flag)
    {
        is_sharecameraview = flag;
    }

    bool IsShareCameraView()
    {
        return is_sharecameraview;
    }

    public Texture2D GetWebcamFrame()
    {
        //var texture = webcam.meshRenderer.sharedMaterial.mainTexture as Texture2D;
        return webcam.GetImageTexture();
    }

    public void EncodeWebcamFrame2Bytes(out byte[] tmpbuf, Texture2D texture)
    {
        int width = texture.width;
        int height = texture.height;
        byte[] imgcode = texture.EncodeToJPG(50);
        Debug.Log("imgcode len: " + imgcode.Length);

        // client id + width + height + jpg
        int buflen = 1 + 2 * sizeof(int) + imgcode.Length;
        tmpbuf = new byte[ sizeof(int) + buflen];  // buflen + msg
        Buffer.BlockCopy(BitConverter.GetBytes(buflen), 0, tmpbuf, 0, sizeof(int));
        tmpbuf[sizeof(int)] = status_server.GetClientID();
        Buffer.BlockCopy(BitConverter.GetBytes(width), 0, tmpbuf, 1 + sizeof(int), sizeof(int));
        Buffer.BlockCopy(BitConverter.GetBytes(height), 0, tmpbuf, 1 + 2 * sizeof(int), sizeof(int));
        Buffer.BlockCopy(imgcode, 0, tmpbuf, 1 + 3 * sizeof(int), imgcode.Length);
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
            Debug.Log("Feedback Socket Coonnected: " + bConnected.ToString());

            while (bConnected)
            {
                byte[] tmpbuf = queue_buf.Dequeue();
                Debug.Log("web dequeue");
                socket.GetStream().Write(tmpbuf, 0, tmpbuf.Length);
            }
        }
        catch (Exception e)
        {
            Debug.Log(e.Message);
        }

    }

    byte SocketReadByte()
    {
        byte[] buffer = new byte[1];
        int nRead = 0;
        while (nRead < 1)
            nRead += socket.GetStream().Read(buffer, nRead, 1 - nRead); // read into buffer
        return buffer[0];
    }

    void SocketReadByteArray(out byte[] buf, int len)
    {
        int nBytesToRead = len;
        buf = new byte[nBytesToRead];
        int nBytesRead = 0;
        while (nBytesRead < nBytesToRead)
            nBytesRead += socket.GetStream().Read(buf, nBytesRead, Math.Min(nBytesToRead - nBytesRead, 64000));  // maximum UDP lenght is 64k
    }

    bool ReceiveMessage()
    {
        int socket_buffer_len = socket.Available;
        if (socket_buffer_len != 0)
            return true;
        else
            return false;
    }

    byte GetReceivedMsgType()
    {
        byte[] buffer = new byte[1];
        int inRead = socket.GetStream().Read(buffer, 0, 1);
        return buffer[0];
    }

    void ClearSocketBuffer()
    {
        int socket_buffer_len = socket.Available;
        byte[] buffer = new byte[socket_buffer_len];
        int nRead = 0;
        while (nRead < socket_buffer_len)
            nRead += socket.GetStream().Read(buffer, nRead, socket_buffer_len - nRead);
    }

    Texture2D DecodeWebcamMsg()
    {
        int msglen = SocketReadInt();
        byte msg_clientid = SocketReadByte();
        int msg_width = SocketReadInt();
        int msg_height = SocketReadInt();

        byte[] img_buf = new byte[msglen - 1 - 2 * sizeof(int)];
        Debug.Log("===0===" + msg_width + " ===0 === " + msg_height);
        SocketReadByteArray(out img_buf, img_buf.Length);
        var texture = new Texture2D(msg_width, msg_height);
        texture.LoadImage(img_buf);
        return texture;
    }

    int SocketReadInt()
    {
        byte[] buffer = new byte[4]; // the npoints message is 4 bytes length in sockets
        int nRead = 0;
        while (nRead < 4)
            nRead += socket.GetStream().Read(buffer, nRead, 4 - nRead); // read into buffer

        return BitConverter.ToInt32(buffer, 0);
    }

}
