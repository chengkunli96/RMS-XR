#pragma once

#include <iostream>
#include <pthread.h>
#include <tuple>

#include <opencv2/opencv.hpp>
#include <evpp/tcp_server.h>
#include <evpp/buffer.h>
#include <evpp/tcp_conn.h>

#include "syncqueue.h"


class WebcamServer {
public:
    WebcamServer(std::string port, std::string ip = "0.0.0.0");
    ~WebcamServer();

    void Start();
    bool GetWebcam(cv::Mat &img);

private:
    std::string _addr;
    evpp::TCPServer *_server;
    evpp::EventLoop _loop;

    static std::vector<uchar> _long_msg;
    static int _long_msg_len;

    static std::vector<evpp::TCPConnPtr> _conns;
    static SyncQueue<cv::Mat> *_out_queue;

    static void OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg);
    static void OnConnection(const evpp::TCPConnPtr& conn);
    static cv::Mat DecodeOnMsg2CvMat(std::string msg);
    static bool RecAllLongMsg(std::string msg);
};
