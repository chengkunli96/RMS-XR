#include "webcam2client_server.h"
#include "config.h"
#include "utils.h"

using namespace std;
using namespace myutils;
using namespace cv;

// static variables
vector<SyncQueue<string>*> Webcam2ClientServer::_encodedmsg_queue;

void Webcam2ClientServer::LoadWebcamFrame(cv::Mat &img) {
    string code = Webcam2ClientServer::EecodeWebcam(img);
    for (auto iter = Webcam2ClientServer::_encodedmsg_queue.begin(); iter != Webcam2ClientServer::_encodedmsg_queue.end(); iter++) {
        if ((*iter)->Full()) {
            string tmp;
            (*iter)->Pop(tmp);
        } else
            (*iter)->Push(code);
    }
}


Webcam2ClientServer::Webcam2ClientServer(string port, string ip) {
    this->_addr = ip + ":" + port;
    int thread_num = 4;
    this->_server = new evpp::TCPServer(&this->_loop, this->_addr, "TCPEcho", thread_num);
    this->_server->SetMessageCallback(&Webcam2ClientServer::OnMessage);
    this->_server->SetConnectionCallback(&Webcam2ClientServer::OnConnection);
}

Webcam2ClientServer::~Webcam2ClientServer() {
    this->_server->Stop();
    this->_server = nullptr;
}

void Webcam2ClientServer::OnConnection(const evpp::TCPConnPtr& conn) {
    if (conn->IsConnected()) {
        Webcam2ClientServer::_encodedmsg_queue.push_back(new SyncQueue<std::string>(2));
        // First connection will sent every hololens client an ID
        // LOG_INFO << "[Status Socket] Accept a new connection from " << conn->remote_addr();
        cout << "[Client Socket] Accept a new connection from " << conn->remote_addr() << endl;
        // the first byte 0x01 means the client will received their assigned ID (this value can not be 0x00, otherwise error will happen)
        char request[2] = {0x01, 0x01};
        conn->Send(request);
    } else {
        // LOG_INFO << "[Status Socket] Disconnected from " << conn->remote_addr();
        cout << "[Client Socket] Disconnected from " << conn->remote_addr() << endl;

    }
}

void Webcam2ClientServer::OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg) {
#ifdef DEBUG
    LOG_INFO << "[Webcam Socket] Recieved Buffer Size: " << msg->size();
    cout << "[Webcam Socket] Recieved Buffer Size: " << msg->size() << endl;
#endif
    string s = msg->NextAllString();
    if (s[0] == 0x02) {
        string code;
        Webcam2ClientServer::_encodedmsg_queue[conn->id()-1]->Pop(code);
        conn->Send(code);
    }
}


void Webcam2ClientServer::Start() {
    this->_server->Init();
    this->_server->Start();
    this->_loop.Run();
}

string Webcam2ClientServer::EecodeWebcam(cv::Mat &img) {
    // prepare data
    vector<uchar> img_encode;
    imencode(".jpg", img, img_encode);
    int img_len = img_encode.size();
    int img_width = img.cols;
    int img_height = img.rows;

    // data to buffer
    uchar flag = 0x02;
    uchar clientid = 0x01;
    int buf_len = 1 + sizeof(int) + 1 + sizeof(int) + sizeof(int) + \
        img_len * sizeof(uchar);
    int msg_len = 1 + sizeof(int) + sizeof(int) + img_len * sizeof(uchar);
    Buf buf(buf_len);

    buf.add(&flag, sizeof(uchar));
    buf.add(&msg_len, sizeof(int));
    buf.add(&clientid, sizeof(uchar));
    buf.add(&img_width, sizeof(int));
    buf.add(&img_height, sizeof(int));
    buf.add(&img_encode[0], img_len * sizeof(uchar));

    return buf.toString();
}
