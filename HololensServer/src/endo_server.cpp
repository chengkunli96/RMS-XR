#include <iostream>
#include <assert.h>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <pthread.h>

#include <opencv2/opencv.hpp>
#include <evpp/tcp_server.h>
#include <evpp/buffer.h>
#include <evpp/tcp_conn.h>

#include "endo_server.h"
#include "utils.h"

using namespace std;
using namespace cv;
using namespace myutils;

vector<SyncQueue<string>*> EndoServer::_encodedmsg_queue;
vector<float> EndoServer::_camera_paras;

EndoServer::EndoServer(string port, string ip) {
    this->_addr = ip + ":" + port;
    int thread_num = 4;
    this->_server = new evpp::TCPServer(&this->_loop, this->_addr, "TCPEcho", thread_num);
    this->_server->SetMessageCallback(&EndoServer::OnMessage);
    this->_server->SetConnectionCallback(&EndoServer::OnConnection);

}

EndoServer::~EndoServer() {
    this->_server->Stop();
    this->_server = nullptr;
}

void EndoServer::LoadFrame(Mat &color_img, Mat &disp_img) {
    string code = EndoServer::EncodeSendRGBDisp2Msg(color_img, disp_img);
    for (auto iter = EndoServer::_encodedmsg_queue.begin(); iter != EndoServer::_encodedmsg_queue.end(); iter++) {
        if ((*iter)->Full()) {
            string tmp;
            (*iter)->Pop(tmp);
        } else
            (*iter)->Push(code);
    }
}

void EndoServer::ConfigCameraParas(vector<float> &camera_paras) {
    EndoServer::_camera_paras.assign(camera_paras.begin(),camera_paras.end());
}

void EndoServer::OnConnection(const evpp::TCPConnPtr& conn) {
    if (conn->IsConnected()) {
        EndoServer::_encodedmsg_queue.push_back(new SyncQueue<std::string>(2));
        // LOG_INFO << "[Endo Socket] Accept a new connection from " << conn->remote_addr() << endl;
        cout << "[Endo Socket] Accept a new connection from " << conn->remote_addr() << endl;
    } else {
        // LOG_INFO << "[Endo Socket] Disconnected from " << conn->remote_addr();
        cout << "[Endo Socket] Disconnected from " << conn->remote_addr() << endl;
    }
}

void EndoServer::OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg) {
#ifdef DEBUG
    LOG_INFO << "[Endo Socket] Recieved Buffer Size: " << msg->size();
#endif
    char mode = msg->ReadByte();
    string s = msg->NextAllString();
    float rrt;
    memcpy(&rrt, &s[0], sizeof(float));
#ifdef DEBUG
    LOG_INFO << "[Endo Socket] "<< rrt;
#endif

    string code;
    switch (mode)
    {
    case 0x01:  // if get the hololens client request for camera parameters
#ifdef DEBUG
        LOG_INFO << "[Endo Socket] Send Parameters";
#endif
        code = EndoServer::EncodeSendEndoParas2Msg(EndoServer::_camera_paras);
        conn->Send(code);
        break;
    case 0x02:  // if get the hololens client request for the next frame
    {
        // request frames
#ifdef DEBUG
        LOG_INFO << "[Endo Socket] Send Frames";
#endif
        EndoServer::_encodedmsg_queue[conn->id()-1]->Pop(code);
        conn->Send(code);
    }
        break;
    default:
        LOG_INFO << "[Endo Socket] InValide message";
        break;
    }
    //conn->Send(s);
}

void EndoServer::Start() {
    this->_server->Init();
    this->_server->Start();
    this->_loop.Run();
}

string EndoServer::EncodeSendRGBDisp2Msg(Mat color_img, Mat disp_img) {
    assert(color_img.type() == CV_8UC3);
    assert(disp_img.type() == CV_8UC3);

    // prepare data
    vector<uchar> color_encode;
    vector<uchar> disp_encode;
    imencode(".jpg", color_img, color_encode);
    imencode(".jpg", disp_img, disp_encode);
    int color_len = color_encode.size();
    int disp_len = disp_encode.size();

    // data to buffer
    uchar flag = 2;
    int buf_len = sizeof(uchar) +  sizeof(int) + sizeof(int) + \
        disp_len * sizeof(uchar) + color_len * sizeof(uchar);
    Buf buf(buf_len);
    buf.add(&flag, sizeof(uchar));
    buf.add(&disp_len, sizeof(int));
    buf.add(&color_len, sizeof(int));
    buf.add(&disp_encode[0], disp_len * sizeof(uchar));
    buf.add(&color_encode[0], color_len * sizeof(uchar));

    return buf.toString();
}

string EndoServer::EncodeSendEndoParas2Msg(vector<float> &paras) {
    int paras_len = paras.size();
    uchar mode = 1;

    int buf_len = sizeof(uchar) + sizeof(int) + paras_len * sizeof(float);
    Buf buf(buf_len);
    buf.add(&mode, sizeof(uchar));
    buf.add(&paras_len, sizeof(int));
    buf.add(&paras[0], paras_len * sizeof(float));

    return buf.toString();
}
