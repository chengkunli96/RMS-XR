#pragma once

#include <iostream>
#include <pthread.h>
#include <tuple>

#include <opencv2/opencv.hpp>
#include <evpp/tcp_server.h>
#include <evpp/buffer.h>
#include <evpp/tcp_conn.h>

#include "syncqueue.h"

class EndoServer {
public:
    EndoServer(std::string port, std::string ip = "0.0.0.0");
    ~EndoServer();

    void Start();
    void LoadFrame(cv::Mat &color_img, cv::Mat &disp_img);
    static void ConfigCameraParas(std::vector<float> &camera_paras);

private:
    std::string _addr;
    evpp::TCPServer *_server;
    evpp::EventLoop _loop;

    static std::vector<float> _camera_paras;
    static std::vector<SyncQueue<std::string>*> _encodedmsg_queue;

    static void OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg);
    static void OnConnection(const evpp::TCPConnPtr& conn);

    static std::string EncodeSendRGBDisp2Msg(cv::Mat color_img, cv::Mat disp_img);
    static std::string EncodeSendEndoParas2Msg(std::vector<float> &paras);
};
