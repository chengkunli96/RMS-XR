#pragma once

#include <iostream>
#include <pthread.h>
#include <tuple>

#include <opencv2/opencv.hpp>
#include <evpp/tcp_server.h>
#include <evpp/buffer.h>
#include <evpp/tcp_conn.h>

#include "syncqueue.h"


class Webcam2ClientServer {
public:
    Webcam2ClientServer(std::string port, std::string ip = "0.0.0.0");
    ~Webcam2ClientServer();

    void Start();
    void LoadWebcamFrame(cv::Mat &img);

private:
    std::string _addr;
    evpp::TCPServer *_server;
    evpp::EventLoop _loop;

    static std::vector<SyncQueue<std::string>*> _encodedmsg_queue;

    static void OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg);
    static void OnConnection(const evpp::TCPConnPtr& conn);
    static std::string EecodeWebcam(cv::Mat &img);
    static bool RecAllLongMsg(std::string msg);
};
