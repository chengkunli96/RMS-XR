#include "webcam_server.h"
#include "config.h"
#include "utils.h"

using namespace std;
using namespace myutils;
using namespace cv;

// static variables
vector<evpp::TCPConnPtr> WebcamServer::_conns;
SyncQueue<Mat> *WebcamServer::_out_queue;
vector<uchar> WebcamServer::_long_msg;
int WebcamServer::_long_msg_len;

WebcamServer::WebcamServer(string port, string ip) {
    this->_addr = ip + ":" + port;
    int thread_num = 4;
    this->_server = new evpp::TCPServer(&this->_loop, this->_addr, "TCPEcho", thread_num);
    this->_server->SetMessageCallback(&WebcamServer::OnMessage);
    this->_server->SetConnectionCallback(&WebcamServer::OnConnection);

    WebcamServer::_out_queue = new SyncQueue<Mat>(2);
    _long_msg.clear();
    _long_msg_len = 0;
}

WebcamServer::~WebcamServer() {
    this->_server->Stop();
    this->_server = nullptr;
}

void WebcamServer::OnConnection(const evpp::TCPConnPtr& conn) {
    if (conn->IsConnected()) {
        WebcamServer::_conns.push_back(conn);
        // First connection will sent every hololens client an ID
        // LOG_INFO << "[Status Socket] Accept a new connection from " << conn->remote_addr();
        cout << "[Webcam Socket] Accept a new connection from " << conn->remote_addr() << endl;
        // the first byte 0x01 means the client will received their assigned ID (this value can not be 0x00, otherwise error will happen)
        char request[2] = {0x01, 0x01};
        conn->Send(request);
    } else {
        // LOG_INFO << "[Status Socket] Disconnected from " << conn->remote_addr();
        cout << "[Webcam Socket] Disconnected from " << conn->remote_addr() << endl;

    }
}

void WebcamServer::OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg) {
#ifdef DEBUG
    LOG_INFO << "[Webcam Socket] Recieved Buffer Size: " << msg->size();
    cout << "[Webcam Socket] Recieved Buffer Size: " << msg->size() << endl;
#endif
    string s = msg->NextAllString();
    if (WebcamServer::RecAllLongMsg(s)) {
        // vector to string and empty vector for next
        string webcammsg(_long_msg.begin(), _long_msg.end());

        // string msg to mat
        Mat webcam_frame = WebcamServer::DecodeOnMsg2CvMat(webcammsg);
        if (WebcamServer::_out_queue->Full()) {
            Mat tmp;
            WebcamServer::_out_queue->Pop(tmp);
        } else {
            WebcamServer::_out_queue->Push(webcam_frame);
        }

        // send rec_msg to current client
        char request[2] = {0x01, 0x01};
        conn->Send(request);

        // empty vector for next
        _long_msg.clear();
        _long_msg_len = 0;

        // send this frame to others
        // char send_flag_tmp = 0x02;
        // string send_flag(1, send_flag_tmp);
        // string send_msg = send_flag + webcammsg;
        // for (auto iter = WebcamServer::_conns.begin(); iter != WebcamServer::_conns.end(); iter++) {
        //     if ((*iter)->id() != conn->id() && (*iter)->IsConnected()) {

        //         (*iter)->Send(send_msg);
        //         cout << send_msg.length() << endl;
        //     }
        // }
    }
}

bool WebcamServer::GetWebcam(cv::Mat &img) {
    if (WebcamServer::_out_queue->Empty())
        return false;
    WebcamServer::_out_queue->Pop(img);
    return true;
}

void WebcamServer::Start() {
    this->_server->Init();
    this->_server->Start();
    this->_loop.Run();
}

bool WebcamServer::RecAllLongMsg(std::string msg) {
    //cout << "---- "<< (int)msg[0] << " ++++" << endl;
    if (_long_msg_len == 0)// is ready for long msg ?
        memcpy(&_long_msg_len, &msg[0], sizeof(int));

    _long_msg.insert(_long_msg.end(), &msg[0], &msg[0] + msg.length());
    if (_long_msg.size() == _long_msg_len + 4)
        return true;
    else
        return false;
}

Mat WebcamServer::DecodeOnMsg2CvMat(const string msg) {
    // check rev is valid or not
    int msg_len = 0;
    memcpy(&msg_len, &msg[0], sizeof(int));

    uchar client_id = msg[4];
    int width = 0;
    int height = 0;
    memcpy(&width, &msg[5], sizeof(int));
    memcpy(&height, &msg[5 + sizeof(int)], sizeof(int));

    int imgcode_len = msg.length() - 13;
    uchar *imgcode = new uchar[imgcode_len];
    memcpy(imgcode, &msg[1 + 3 * sizeof(int)], imgcode_len);

    vector<uchar> imgcode_vec(imgcode, imgcode+imgcode_len);
    Mat img = imdecode(imgcode_vec, IMREAD_COLOR);
    flip(img, img, 0);
    return img;
}
