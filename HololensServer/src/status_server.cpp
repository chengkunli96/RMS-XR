#include "status_server.h"
#include "config.h"
#include "utils.h"

using namespace std;
using namespace myutils;

// static variables
vector<evpp::TCPConnPtr> StatusServer::_conns;
SyncQueue<Status> *StatusServer::_out_queue;
uchar StatusServer::clientid = 0;

string Status::toString() {
    bool status_valid = isToolActive();
    int tool_idx = getToolID();
    int is_tracking = getToolTrackingMode();

    string ret = to_string(status_valid) + ", " + to_string(tool_idx) + ", " + to_string(is_tracking) + ", ";
    for (int i = 0; i < 3; i ++) {
        ret = ret + to_string(this->position[i]) + ", ";
    }
    for (int i = 0; i < 3; i ++) {
        ret = ret + to_string(this->rotation[i]) + ", ";
    }
    ret = ret + this->txt;
    return ret;
}

bool Status::isToolActive() {
    return tool_active == 0x01 ? true : false;
}

int Status::getToolID() {
    return int(tool_id);
}

int Status::getToolTrackingMode() {
    return int(tool_tracking);
}

string Status::getLabelToolTxT() {
    return txt;
}

void Status::getToolPosRot(float* pos, float* rot) {
    for (int i = 0; i < 3; i ++) {
        pos[i] = position[i];
        rot[i] = rotation[i];
    }
}

void Status::getPCBoxPosRotScale(float* pos, float* rot, float* scale) {
    for (int i = 0; i < 3; i ++) {
        pos[i] = box_pos[i];
        rot[i] = box_rot[i];
        scale[i] = box_sc[i];
    }
}

int Status::getLength() {
    int bytes_len = 4 + 3 * sizeof(float) + 3 * sizeof(float) + \
        1 + 3 * sizeof(float) + 3 * sizeof(float)  + 3 * sizeof(float) + txt.length();
    return bytes_len;
}

void Status::toBytes(uchar *bytes) {
    bytes[0] = client_id;
    bytes[1] = tool_active;
    bytes[2] = tool_id;
    bytes[3] = tool_tracking;

    memcpy(bytes + 4, position, 3 * sizeof(float));
    memcpy(bytes + 4 + 3 * sizeof(float), rotation, 3 * sizeof(float));

    bytes[28] = box_button_status;
    memcpy(bytes + 4 + 1 + 6 * sizeof(float), box_pos, 3 * sizeof(float));
    memcpy(bytes + 4 + 1 + 9 * sizeof(float), box_rot, 3 * sizeof(float));
    memcpy(bytes + 4 + 1 + 12 * sizeof(float), box_sc, 3 * sizeof(float));

    memcpy(bytes + 4 + 1 + 15 * sizeof(float), txt.data(), txt.length());
}

StatusServer::StatusServer(string port, string ip) {
    this->_addr = ip + ":" + port;
    int thread_num = 4;
    this->_server = new evpp::TCPServer(&this->_loop, this->_addr, "TCPEcho", thread_num);
    this->_server->SetMessageCallback(&StatusServer::OnMessage);
    this->_server->SetConnectionCallback(&StatusServer::OnConnection);

    StatusServer::_out_queue = new SyncQueue<Status>(2);
}

StatusServer::~StatusServer() {
    this->_server->Stop();
    this->_server = nullptr;
}

bool StatusServer::GetStatus(Status &status) {
    if (StatusServer::_out_queue->Empty())
        return false;
    StatusServer::_out_queue->Pop(status);
    return true;
}

void StatusServer::OnConnection(const evpp::TCPConnPtr& conn) {
    if (conn->IsConnected()) {
        StatusServer::_conns.push_back(conn);
        // First connection will sent every hololens client an ID
        StatusServer::clientid += 1;
        // LOG_INFO << "[Status Socket] Accept a new connection from " << conn->remote_addr();
        cout << "[Status Socket] Assign ClinetID " << int(StatusServer::clientid) << " for IP " << conn->remote_addr() << endl;
        // the first byte 0x01 means the client will received their assigned ID (this value can not be 0x00, otherwise error will happen)
        char request[2] = {0x01, clientid};
        conn->Send(request);
    } else {
        // LOG_INFO << "[Status Socket] Disconnected from " << conn->remote_addr();
        cout << "[Status Socket] Disconnected from " << conn->remote_addr() << endl;

    }
}

void StatusServer::OnMessage(const evpp::TCPConnPtr& conn, evpp::Buffer* msg) {
#ifdef DEBUG
    LOG_INFO << "[Status Socket] Recieved Buffer Size: " << msg->size();
    cout << "[Status Socket] Recieved Buffer Size: " << msg->size() << endl;
#endif
    //cout << "xxxx" << endl;
    string s = msg->NextAllString();
    Status status = StatusServer::DecodeOnMsg2Status(s);
    if (StatusServer::_out_queue->Full()) {
        Status tmp;
        StatusServer::_out_queue->Pop(tmp);
    } else {
        StatusServer::_out_queue->Push(status);
    }
    // send the recived status to other clients
    string sendmsg = StatusServer::EncodeSendStatus2Msg(status);
    // conn->Send(sendmsg);
    for (auto iter = StatusServer::_conns.begin(); iter != StatusServer::_conns.end(); iter++) {
        if ((*iter)->id() != conn->id() && (*iter)->IsConnected()) {
            (*iter)->Send(sendmsg);
        }
    }
}

void StatusServer::Start() {
    this->_server->Init();
    this->_server->Start();
    this->_loop.Run();
}

Status StatusServer::DecodeOnMsg2Status(const string msg) {
    // check rev is valid or not
    Status ret = Status();
    if (msg.length() < 64) {
        throw range_error("Invalid feedback message, current message length = " \
            + std::to_string(msg.length()));
        LOG_INFO << "[Status Socket] Recieved Invalid Msg";
    }
    else {
        ret.client_id = msg[0];
        ret.tool_active = msg[1]; // ret.status_valid = ret.tool_active == 0x01 ? true : false;
        ret.tool_id = msg[2]; // ret.tool_idx = int(ret.tool_id);
        ret.tool_tracking = msg[3]; // ret.is_tracking = int(ret.tool_tracking);
        memcpy(ret.position, &msg[4], 3 * sizeof(float));
        memcpy(ret.rotation, &msg[4 + 3 * sizeof(float)], 3 * sizeof(float));
        ret.box_button_status = msg[28];
        memcpy(ret.box_pos, &msg[4 + 1 + 6 * sizeof(float)], 3 * sizeof(float));
        memcpy(ret.box_rot, &msg[4 + 1 + 9 * sizeof(float)], 3 * sizeof(float));
        memcpy(ret.box_sc, &msg[4 + 1 + 12 * sizeof(float)], 3 * sizeof(float));
        if (msg.length() > 65)
            ret.txt = msg.substr(4 + 1 + 15*sizeof(float));
    }
    return ret;
}

string StatusServer::EncodeSendStatus2Msg(Status &status) {
    int status_len = status.getLength();
    uchar *status_encode = new uchar[status_len]; //= new uchar[50];
    status.toBytes(status_encode);
    //cout << status_len << endl;

    // the first byte 0x02 means the client will received others status
    uchar flag = 0x02;
    int buf_len = 1 + status_len;
    Buf buf(buf_len);
    buf.add(&flag, sizeof(uchar));
    buf.add(&status_encode[0], status_len * sizeof(uchar));
    delete[] status_encode;
    status_encode = nullptr;

    return buf.toString();
}
