#pragma once

#include <iostream>
#include <pthread.h>
#include <tuple>

#include <opencv2/opencv.hpp>
#include <evpp/tcp_server.h>
#include <evpp/buffer.h>
#include <evpp/tcp_conn.h>

#include "syncqueue.h"

struct Status {
    uchar client_id = 0xff;
    uchar tool_active = 0x00;
    uchar tool_id = 0x00;
    uchar tool_tracking = 0x00;

    // bool status_valid = false;
    // int tool_idx = 0;
    // int is_tracking = 0;

    float position[3] = {0, 0, 0};
    float rotation[3] = {0, 0, 0};

    uchar box_button_status = 0x00;
    float box_pos[3] = {0};
    float box_rot[3] = {0};
    float box_sc[3] = {0};

    std::string txt = ""; // tool 2 txt

    std::string toString();
    int getLength();
    void toBytes(uchar *bytes);
    bool isToolActive();
    int getToolID();
    int getToolTrackingMode();
    std::string getLabelToolTxT();
    void getToolPosRot(float* pos, float* rot);
    void getPCBoxPosRotScale(float* pos, float* rot, float* scale);
};

class StatusServer {
public:
    StatusServer(std::string port, std::string ip = "0.0.0.0");
    ~StatusServer();

    void Start();
    bool GetStatus(Status &status);

private:
    std::string _addr;
    evpp::TCPServer *_server;
    evpp::EventLoop _loop;

    static std::vector<evpp::TCPConnPtr> _conns;
    static uchar clientid; // current client number as the id of remote client
    static SyncQueue<Status> *_out_queue;

    static void OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg);
    static void OnConnection(const evpp::TCPConnPtr& conn);
    static std::string EncodeRequest(Status status);
    static Status DecodeOnMsg2Status(std::string msg);
    static std::string EncodeSendStatus2Msg(Status &status);
};
