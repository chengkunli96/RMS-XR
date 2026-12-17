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
using Microsoft.MixedReality.Toolkit.UI.BoundsControl;

public class StatusSender : MonoBehaviour
{
    public int port = 48003;
    public string debug_ip;
    public List<GameObject> Tools = new List<GameObject>();
    public List<GameObject> ToolButtons = new List<GameObject>();
    public GameObject pointCloudElem;
    public GameObject keyboard;
    public BoundsController pointcloud_boundscontroller;
    public QRTracking.QRCodesVisualizer QRManager;
    public GameObject optbutton;
    //public GameObject ref_streocam;

    // socket client
    Thread socket_thread;
    TcpClient socket;
    string ip;
    bool bConnected;
    bool bReadyForNextStatus;

    byte toolAvailable;
    byte toolIndex;
    byte istracking;
    float[] position;
    float[] rotation;
    string txt;
    byte[] statusbuf;
    byte clientID;
    byte[] recv_status;

    bool is_object_manipulated;
    bool[] previous_tools_status;
    bool is_keyboard_used;
    bool is_tool_tracking_changed;
    bool is_ready_next_request;

    Assets.SyncQueue<byte[]> queue_buf;
    private GameObject stereoCamera;

    void Awake()
    {
        bConnected = false;
        bReadyForNextStatus = false;
        ip = null;

        stereoCamera = pointCloudElem.GetComponent<PointCloudRenderer>().stereoCamera;
    }

    void Start()
    {
        queue_buf = new Assets.SyncQueue<byte[]>(1);
        toolAvailable = 0;
        toolIndex = 255;
        istracking = 0;
        position = new float[3] { 0, 0, 0 };
        rotation = new float[3] { 0, 0, 0 };
        previous_tools_status = new bool[Tools.Count];
        for (int i = 0; i < Tools.Count; i++)
        {
            previous_tools_status[i] = false;
        }
        is_tool_tracking_changed = false;
        txt = "";
        clientID= 0x00;
        is_ready_next_request = true;
    }

    void Update()
    {
        if (bConnected)
        {
            if (ReceiveMessage())
            {
                SyncStatus();
            }

            if (IsStatusMessageChanged())
            {
                EncodeStatus(out statusbuf);
                queue_buf.Enqueue(statusbuf);
                Debug.Log("what are you doing now");
                is_ready_next_request = true;
            }
        }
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
                socket.GetStream().Write(tmpbuf, 0, tmpbuf.Length);
            }
        }
        catch (Exception e)
        {
            Debug.Log(e.Message);
        }

    }

    byte ReadByte()
    {
        byte[] buffer = new byte[1];
        int nRead = 0;
        while (nRead < 1)
            nRead += socket.GetStream().Read(buffer, nRead, 1 - nRead); // read into buffer
        return buffer[0];
    }

    int ReadInt()
    {
        byte[] buffer = new byte[4];
        int nRead = 0;
        while (nRead < 4)
            nRead += socket.GetStream().Read(buffer, nRead, 1 - nRead);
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

    bool ReceiveMessage()
    {
        int socket_buffer_len = socket.Available;
        if (socket_buffer_len != 0)
            return true;
        else
            return false;
    }

    void SyncStatus()
    {
        int socket_buffer_len = socket.Available;
        byte[] buffer = new byte[socket_buffer_len];
        int nRead = 0;
        while (nRead < socket_buffer_len)
            nRead += socket.GetStream().Read(buffer, nRead, socket_buffer_len - nRead);
        if (buffer[0] == 0x01) // initial connection configer
        {
            clientID = buffer[1];
        }
        if (buffer[0] == 0x02) // receive the status from others
        {
            Debug.Log("xxxxxxxxxxxxxxxxxxxx");
            recv_status = new byte[buffer.Length - 1]; // recv status
            System.Buffer.BlockCopy(buffer, 1, recv_status, 0, recv_status.Length * sizeof(byte));
            UpdateStatus(recv_status);
        }
    }

    public void EncodeStatus(out byte[] tmpbuf)
    {
        // status initial
        toolAvailable = 0;
        toolIndex = 255;
        istracking = 0;
        position = new float[3] { 0, 0, 0 };
        rotation = new float[3] { 0, 0, 0 };

        // status checking
        for (int i = 0; i < Tools.Count; i++)
        {
            if (Tools[i].activeSelf)
            {
                toolAvailable = 1;
                toolIndex = (byte)i;
                position = new float[3] { Tools[toolIndex].transform.localPosition.x - stereoCamera.transform.localPosition.x,
                    Tools[toolIndex].transform.localPosition.y - stereoCamera.transform.localPosition.y,
                    Tools[toolIndex].transform.localPosition.z - stereoCamera.transform.localPosition.z};

                rotation = new float[3] { Tools[toolIndex].transform.localEulerAngles.x - stereoCamera.transform.localEulerAngles.x,
                    Tools[toolIndex].transform.localEulerAngles.y - stereoCamera.transform.localEulerAngles.y,
                    Tools[toolIndex].transform.localEulerAngles.z - stereoCamera.transform.localEulerAngles.z};

                if (Tools[i].TryGetComponent<LineMark>(out var tmp_line))
                {
                    if (tmp_line.IsClean())
                    {
                        istracking = 2;
                    }
                    else
                    {
                        if (tmp_line.IsTracking())
                            istracking = 1;
                    }
                }
                else if (Tools[i].TryGetComponent<LabelMenu>(out var tmp_label))
                {
                    if (tmp_label.LabelAvailable())
                        istracking = 1;
                    txt = tmp_label.GetLabelText();
                }
                break;
            }
        }

        byte is_optbutton_pressed = 0x00;
        if (pointcloud_boundscontroller.gameObject.GetComponent<ObjectManipulator>().enabled)
        {
            is_optbutton_pressed = 0x01;
        }
        else
        {
            is_optbutton_pressed = 0x00;
        }

        // point cloud bounds controller
        float[] box_pos = new float[3] { pointcloud_boundscontroller.transform.localPosition.x,
                    pointcloud_boundscontroller.transform.localPosition.y,
                    pointcloud_boundscontroller.transform.localPosition.z};
        float[] box_rot = new float[3] { pointcloud_boundscontroller.transform.localEulerAngles.x,
                    pointcloud_boundscontroller.transform.localEulerAngles.y,
                    pointcloud_boundscontroller.transform.localEulerAngles.z};
        float[] box_sc = new float[3] { pointcloud_boundscontroller.transform.localScale.x,
                    pointcloud_boundscontroller.transform.localScale.y,
                    pointcloud_boundscontroller.transform.localScale.z};

        //float[] sterocam_pos = new float[3] { ref_streocam.transform.localPosition.x,
        //            ref_streocam.transform.localPosition.y,
        //            ref_streocam.transform.localPosition.z};
        //float[] sterocam_rot = new float[3] { ref_streocam.transform.localEulerAngles.x,
        //            ref_streocam.transform.localEulerAngles.y,
        //            ref_streocam.transform.localEulerAngles.z};


        // status encoding
        var txt_bytes = System.Text.Encoding.UTF8.GetBytes(txt);
        tmpbuf = new byte[4 + 1 + 15 * 4 + txt_bytes.Length];
        tmpbuf[0] = clientID;
        tmpbuf[1] = toolAvailable;
        tmpbuf[2] = toolIndex;
        tmpbuf[3] = istracking;
        Buffer.BlockCopy(position, 0, tmpbuf, 4, 3 * 4);
        Buffer.BlockCopy(rotation, 0, tmpbuf, 16, 3 * 4);

        tmpbuf[28] = is_optbutton_pressed;
        Buffer.BlockCopy(box_pos, 0, tmpbuf, 29, 3 * 4);
        Buffer.BlockCopy(box_rot, 0, tmpbuf, 41, 3 * 4);
        Buffer.BlockCopy(box_sc, 0, tmpbuf, 53, 3 * 4);

        Buffer.BlockCopy(txt_bytes, 0, tmpbuf, 65, txt_bytes.Length);

    }

    public void JudgeIsObjectManipulated(bool status)
    {
        is_object_manipulated = status;
    }

    bool IsToolsStatusChanged()
    {
        bool is_changed = false;
        for (int i = 0; i < Tools.Count; i++)
        {
            if (Tools[i].activeSelf != previous_tools_status[i])
            {
                previous_tools_status[i] = Tools[i].activeSelf;
                is_changed = true;
            }
        }
        return is_changed;
    }

    public void IsToolsTrackingStatusChanged()
    {
        // only be called when the traceble button which is on the hand memu is pressed
        is_tool_tracking_changed = true;
    }

    void JudgeIsKeyboardUsed()
    {
        is_keyboard_used = keyboard.GetComponent<LabelKeyboard>().IsKeyboardVisible();
    }

    bool IsStatusMessageChanged()
    {
        if (IsToolsStatusChanged() ||
            is_object_manipulated || is_keyboard_used || is_tool_tracking_changed ||
            pointcloud_boundscontroller.IsManipulated())
        {

            is_tool_tracking_changed = false;
            return true;
        }
        else
            return false;
    }

    public byte GetClientID()
    {
        return clientID;
    }

    public void UpdateStatus(byte[] arrStatusBuff)
    {
        Debug.Log("------------- "+ arrStatusBuff.Length);
        // decode the recived message
        byte client_id = arrStatusBuff[0];
        bool tool_active = arrStatusBuff[1] == 0x01 ? true : false;
        int tool_id = (int)arrStatusBuff[2];
        byte tool_tracking = arrStatusBuff[3];

        float[] tool_position = new float[3];
        float[] tool_rotation = new float[3];
        Buffer.BlockCopy(arrStatusBuff, 4, tool_position, 0, 3 * sizeof(float));
        Buffer.BlockCopy(arrStatusBuff, 4 + 3 * sizeof(float), tool_rotation, 0, 3 * sizeof(float));

        bool is_optbutton_pressed = arrStatusBuff[28] == 0x01 ? true : false; ;
        float[] box_position = new float[3];
        float[] box_rotation = new float[3];
        float[] box_scale = new float[3];
        Buffer.BlockCopy(arrStatusBuff, 4 + 1 + 6 * sizeof(float), box_position, 0, 3 * sizeof(float));
        Buffer.BlockCopy(arrStatusBuff, 4 + 1 + 9 * sizeof(float), box_rotation, 0, 3 * sizeof(float));
        Buffer.BlockCopy(arrStatusBuff, 4 + 1 + 12 * sizeof(float), box_scale, 0, 3 * sizeof(float));

        string txt = "";
        int txt_len = arrStatusBuff.Length - 4 - 1 - 15 * sizeof(float);

        if (txt_len > 0)
        {
            byte[] txt_bytes = new byte[txt_len];
            Buffer.BlockCopy(arrStatusBuff, 4 + 1 + 15 * sizeof(float), txt_bytes, 0, txt_len);
            txt = System.Text.Encoding.UTF8.GetString(txt_bytes);
        }
        Debug.Log("++++++" + client_id + "--------" + clientID);
        if (client_id != clientID)
        {

            if (tool_id >= 0 && tool_id < 3)
            {
                if (Tools[tool_id].activeSelf != tool_active)
                {
                    ToolButtons[tool_id].GetComponent<Interactable>().IsToggled = !ToolButtons[tool_id].GetComponent<Interactable>().IsToggled;
                    Tools[tool_id].SetActive(tool_active);
                }

                if (Tools[tool_id].activeSelf)
                {
                    Tools[tool_id].transform.localPosition = new Vector3(
                        stereoCamera.transform.localPosition.x + tool_position[0],
                        stereoCamera.transform.localPosition.y + tool_position[1],
                        stereoCamera.transform.localPosition.z + tool_position[2]);
                    Tools[tool_id].transform.localEulerAngles = new Vector3(
                        stereoCamera.transform.localEulerAngles.x + tool_rotation[0],
                        stereoCamera.transform.localEulerAngles.y + tool_rotation[1],
                        stereoCamera.transform.localEulerAngles.z + tool_rotation[2]);

                    if (Tools[tool_id].TryGetComponent<LineMark>(out var tmp_line))
                    {
                        if (tool_tracking == 2)
                        {
                            if (tmp_line.IsClean())
                                tmp_line.CleanMark();
                        }
                        else if (tool_tracking == 1)
                        {
                            if (!tmp_line.IsTracking())
                            {
                                tmp_line.StartMark();
                            }
                        }

                        else if (tool_tracking == 0)
                        {
                            if (tmp_line.IsTracking())
                            {
                                tmp_line.StartMark();
                            }
                        }
                    }
                    else if (Tools[tool_id].TryGetComponent<LabelMenu>(out var tmp_label))
                    {
                        if (tool_tracking == 1)
                        {
                            tmp_label.EnableLabel();
                        }

                        else if (tool_tracking == 0)
                        {
                            tmp_label.DisableLabel();
                        }
                        if (txt_len > 0)
                            tmp_label.SetLabelText(txt);
                    }
                }
            }

            // upgrade poindcloud boundary controlling box
            //if (QRManager.IsQRScanSucessful())
            if (true)
            {
                if (pointcloud_boundscontroller.gameObject.GetComponent<ObjectManipulator>().enabled != is_optbutton_pressed)
                {
                    optbutton.GetComponent<Interactable>().IsToggled = is_optbutton_pressed;
                    if (is_optbutton_pressed)
                    {
                        pointcloud_boundscontroller.OpenPointCloudBounds();
                    }
                    else
                    {
                        pointcloud_boundscontroller.ClosePointCloudBounds();
                    }
                }

                pointcloud_boundscontroller.transform.localPosition = new Vector3(box_position[0],
                    box_position[1], box_position[2]);
                pointcloud_boundscontroller.transform.localEulerAngles = new Vector3(box_rotation[0],
                    box_rotation[1], box_rotation[2]);
                pointcloud_boundscontroller.transform.localScale = new Vector3(box_scale[0],
                    box_scale[1], box_scale[2]);


            }

        }



    }

}
