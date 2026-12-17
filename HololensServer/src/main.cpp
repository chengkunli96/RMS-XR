#include <iostream>
#include <pthread.h>
#include <fstream>
#include <stdexcept>
#include <csignal>
#include <stdio.h>
#include <chrono>
#include <future>
#include <string>
#include <getopt.h>
#include <unistd.h>
#include <opencv2/opencv.hpp>

// must include before other customed defined head files
#include "disp_solver.h"

#include "stereo_reader.h"
#include "stereo_sequence.h"
#include "stereo_camera.h"
#include "stereo_video.h"
#include "config.h"
#include "endo_server.h"
#include "status_server.h"
#include "webcam_server.h"
#include "webcam2client_server.h"
#include "utils.h"
#include "ar_overlay.h"

#include <gflags/gflags.h>

using namespace std;
using namespace cv;

int64_t __time = 0;
void ctem(string info) {
    int64_t duration = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count() - __time;
    cout << duration << ' ' << info << endl;
        __time = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count();
}

// endoscopic server thread
EndoServer *endo_server;
void *endo_server_thread(void *ptr) {
    endo_server->Start();  // this func will enter a event loop
    return NULL;
}

// status server thread
StatusServer *status_server;
void *status_server_thread(void *ptr) {
    status_server->Start();  // this func will enter a event loop
    return NULL;
}

// webcam server thread
WebcamServer *webcam_server;
void *webcam_server_thread(void *ptr) {
    webcam_server->Start();  // this func will enter a event loop
    return NULL;
}

// webcam2client server thread
Webcam2ClientServer *webcam2client_server;
void *webcam2client_server_thread(void *ptr) {
    webcam2client_server->Start();  // this func will enter a event loop
    return NULL;
}

// disp solver thread
DispSolver *disp_solver;
void *disp_solver_thread(void *ptr) {
    disp_solver->Start();
    return NULL;
}

AROverlay *overlay_left;
void *overlay_left_thread(void *ptr) {
    overlay_left->Start();
    return NULL;
}

AROverlay *overlay_right;
void *overlay_right_thread(void *ptr) {
    overlay_right->Start();
    return NULL;
}

AROverlay *overlay_test;
void *overlay_test_thread(void *ptr) {
    overlay_test->Start();
    return NULL;
}

// args
extern int optind, opterr, optopt;
extern char *optarg;
// define long arg
static struct option long_options[] = {
    {"camera", no_argument, NULL, 'c'},
    {"sequence", required_argument, NULL, 's'},
    {"video", required_argument, NULL, 'v'},
    {"reverse", no_argument, NULL, 'r'},
    {"disprange", no_argument, NULL, 'd'},
    {nullptr, 0, nullptr, 0}
};

Status ProcessStatusData(Status &status) {
    Status prostatus = status;
    prostatus.position[0] = prostatus.position[0] * 1000.0;  // meter to millimeter
    prostatus.position[1] = prostatus.position[1] * 1000.0;
    prostatus.position[2] = -prostatus.position[2] * 1000.0;

    for (int i = 0; i < 3; i ++) {
        if (prostatus.rotation[i] > M_PI) {prostatus.rotation[2] = prostatus.rotation[2] - 2 * M_PI;}
    }

    float rotate[3] = {prostatus.rotation[0], prostatus.rotation[1], prostatus.rotation[2]};
    prostatus.rotation[0] = rotate[0] / 180.0 * M_PI + M_PI;
    prostatus.rotation[1] = rotate[1] / 180.0 * M_PI;
    prostatus.rotation[2] = rotate[2] / 180.0 * M_PI + M_PI;

    return prostatus;
}

int main(int argc, char* argv[]) {
    // exe file pth
    string current_exe_pth = myutils::getCurrentExecutableFilePath();
    string workplace_pth = string(get_current_dir_name()) + '/';

    // global parameters
    string mode;
    int device0, device1;
    string sequence_dir_pth;
    string video_file_pth;
    int minDispVal = 0;
    int maxDispVal = 128;
    bool reverse = false;

    // receive args
    int index = 0;
    int c = 0;
    printf("--------------------------\n");
    while(EOF != (c = getopt_long(argc, argv, "cs:v:rd", long_options, &index))) {
        switch(c) {
            case 'c':
                if (optind + 1 >= argc) throw runtime_error("--camera needs two device IDs");
                printf("MODE: camera\n");
                mode = "camera";
                device0  = std::strtol(argv[optind], nullptr, 10);
                device1  = std::strtol(argv[optind + 1], nullptr, 10);
                break;
            case 's':
                mode = "sequence";
                sequence_dir_pth = optarg;
                if (sequence_dir_pth[0] == '.')
                    sequence_dir_pth = workplace_pth + sequence_dir_pth;
                cout << "MODE: sequence\nPARAS: " << sequence_dir_pth << endl;
                break;
            case 'v':
                mode =  "video";
                video_file_pth = optarg;
                if (video_file_pth[0] == '.')
                    video_file_pth = workplace_pth + video_file_pth;
                cout << "MODE: video\nPARAS: " << video_file_pth << endl;
                break;
            case 'r':
                printf("REVERSE: TRUE\n");
                reverse = true;
                break;
            case 'd':
                if (optind + 1 >= argc) throw runtime_error("--disprange needs two values");
                minDispVal = std::strtol(argv[optind], nullptr, 10);
                maxDispVal = std::strtol(argv[optind + 1], nullptr, 10);
                printf("DISPARITY RANGE: [%d, %d]\n", minDispVal, maxDispVal);
                break;
            case '?':
                printf("unknow option:%c\n", optopt);
                throw runtime_error("Invalide option");
                break;
            default:
                break;
        }
    }
    printf("--------------------------\n");

    if (mode.empty()) {
        cerr << "Usage: hololens_server --sequence DIR | --video FILE | --camera LEFT RIGHT" << endl;
        return 1;
    }

    // log info level for evpp
    google::InitGoogleLogging(argv[0]);
    vector<float> camera_parameters;
    google::SetStderrLogging(google::GLOG_WARNING);

    // stereo image of surgical scene reader
    StereoReader* stereo_reader;
    if (!mode.compare("camera")) {
        stereo_reader = new StereoCamera(device0, device1);
        stereo_reader->CalibrationConfig(current_exe_pth + "../res/camera/endoscope_calibration.yaml");
        camera_parameters = stereo_reader->ReadEndoscopeParas(current_exe_pth + "../res/camera/endoscope_calibration.yaml");
    }
    else if (!mode.compare("sequence")) {
        stereo_reader = new StereoSequence(sequence_dir_pth + "/left", sequence_dir_pth + "/right");
        camera_parameters = stereo_reader->ReadCameraParas(sequence_dir_pth + "/camera_parameters.yaml");
    }
    else if (!mode.compare("video")) {
        stereo_reader = new StereoVideo(video_file_pth);
        string dir_pth = myutils::getDirPthbyFilePth(video_file_pth) + "/";
        stereo_reader->CalibrationConfig(dir_pth + "./endoscope_calibration.yaml");
        camera_parameters = stereo_reader->ReadEndoscopeParas(current_exe_pth + "../res/camera/endoscope_calibration.yaml");
    }

    // // TODO: you can manually change the camera_parameters here
    // std::vector<float> customed_camera_paras = {640, 480, 0.0054993, 846.225, 320, 240};
    // camera_parameters.clear();
    // camera_parameters.insert(camera_parameters.end(), customed_camera_paras.begin(), \
    //     customed_camera_paras.end());

    camera_parameters.push_back(minDispVal);
    camera_parameters.push_back(maxDispVal);

    // for (int i = 0; i < camera_parameters.size(); i++)
    //     cout << camera_parameters[i] << ' ';
    // cout << endl;

    // start forward server thread
    endo_server = new EndoServer("48002");
    pthread_t endo_server_thread_handle;
    int ret = pthread_create(&endo_server_thread_handle, NULL, endo_server_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] hololens frame thread create error");

    endo_server->ConfigCameraParas(camera_parameters);

    // start feedback server thread
    status_server = new StatusServer("48003");
    pthread_t status_server_thread_handle;
    ret = pthread_create(&status_server_thread_handle, NULL, status_server_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] hololens frame thread create error");

    webcam_server = new WebcamServer("48004");
    pthread_t webcam_server_thread_handle;
    ret = pthread_create(&webcam_server_thread_handle, NULL, webcam_server_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] hololens frame thread create error");

    webcam2client_server = new Webcam2ClientServer("48005");
    pthread_t webcam2client_server_thread_handle;
    ret = pthread_create(&webcam2client_server_thread_handle, NULL, webcam2client_server_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] hololens frame thread create error");


    // disp solver thread
    disp_solver = new DispSolver(current_exe_pth + ONNX_MODEL, TRRT_MODEL_NAME);
    pthread_t disp_solver_thread_handle;
    ret = pthread_create(&disp_solver_thread_handle, NULL, disp_solver_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] disp solver thread error");

    // AR overlay thread
    overlay_left = new AROverlay(camera_parameters, "L");
    pthread_t overlay_left_thread_handle;
    ret = pthread_create(&overlay_left_thread_handle, NULL, overlay_left_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] overlay left thread error");
    overlay_left->LoadWidget(current_exe_pth + NEEDLE_MESH);

    overlay_right = new AROverlay(camera_parameters, "R");
    pthread_t overlay_right_thread_handle;
    ret = pthread_create(&overlay_right_thread_handle, NULL, overlay_right_thread, NULL);
    if (ret != 0)
        throw std::runtime_error("[ERROR] overlay right thread error");
    overlay_right->LoadWidget(current_exe_pth + NEEDLE_MESH);

    overlay_test = new AROverlay(camera_parameters, "T");


    std::cout << "[STATUS] Initialization finish .." << std::endl;

    // // DEBUG: logging status feedback
    // fstream fin("./log_status.txt", ifstream::out | ios_base::trunc);

    Status recv_status;
    Status overlay_status;
    cv::Mat webcam = cv::Mat::ones(cv::Size(640, 480), CV_8UC3);
    while (1) {
        Mat left_img, right_img, disp_img;
        stereo_reader->ReadFrames(right_img, left_img);
        //ctem("0");
        // cv::imshow("left_", left_img);
        // cv::imshow("right_", right_img);

        // to find which one is left or right
        Mat frame0, frame1;
        if (reverse) {
            frame0 = left_img;
            frame1 = right_img;
        } else {
            frame0 = right_img;
            frame1 = left_img;
        }
        imshow("original_l", frame0);
        imshow("original_r", frame1);



        // compute disparity map and send it to remote client
        disp_solver->LoadFrame(frame0, frame1);

        //cv::Mat depth_img_left = cv::Mat::zeros(480, 640, CV_32FC1);
        //cv::Mat depth_img_right = cv::Mat::zeros(480, 640, CV_32FC1);

        bool get_disp = false;
        if (disp_solver->GetDisp(disp_img)) {
            get_disp = true;
            // double minValue, maxValue;    // 最大值，最小值
            // cv::Point  minIdx, maxIdx;    // 最小值坐标，最大值坐标
            // cv::minMaxLoc(disp_img, &minValue, &maxValue, &minIdx, &maxIdx);
            // cout << minValue << '\t' << maxValue << '\t' << maxValue - minValue  << '\n' << endl;

            // cv::Mat disp_img_blured;
            // cv::bilateralFilter(disp_img, disp_img_blured, 5, 10, 10);

            Mat disp_img_3c;
            myutils::convertFC1Mat2UC3Mat(disp_img, disp_img_3c, minDispVal, maxDispVal);
            imshow("disp", disp_img_3c);

            //right disp

            //cv::Mat disp_img_right_3c;
            //myutils::convertFC1Mat2UC3Mat(disp_img_right, disp_img_right_3c, minDispVal, maxDispVal);
            //cv::imshow("disp_r", disp_img_right_3c);
            //cv::imshow("disp", disp_img_right);

            //cv::Mat depth_img_3c;
            //myutils::convertFC1Mat2UC3Mat(depth_img_right, depth_img_3c, 1, 300);
            //cv::imshow("depth", depth_img_3c);

            // send it by socket syncqueue
            endo_server->LoadFrame(frame0, disp_img_3c);
        }

        // recv status socket from remote client;
        if (status_server->GetStatus(recv_status)) {
            overlay_status = recv_status;
        }

        // recv webcam socket from remote client;
        if (webcam_server->GetWebcam(webcam)) {
            webcam2client_server->LoadWebcamFrame(webcam);
        }

        // overlay feedback status in viz func window

        Status prostatus = ProcessStatusData(overlay_status);

        if (get_disp) {

            if(overlay_left->CanInput() &&  overlay_right->CanInput()){
                overlay_left->Input(prostatus, frame0, disp_img);
                overlay_right->Input(prostatus, frame1, disp_img);

            }
        }

        Mat overlay_img_left, overlay_img_right, overlay_img_left1, overlay_img_right1;
        if(overlay_left->CanOutput() && overlay_right->CanOutput()){
            overlay_img_left = overlay_left->Output();
            overlay_img_right = overlay_right->Output();
            imshow("overlay_left", overlay_img_left);
            imshow("overlay_right", overlay_img_right);
            //resize(overlay_img_left, overlay_img_left1, cv::Size(1024, 768));
            //resize(overlay_img_right, overlay_img_right1, cv::Size(1024, 768));
            //imshow("Left", overlay_img_left1);
            //imshow("Right", overlay_img_right1);

            usleep(50000);
        }
        //

        cv::imshow("webcam", webcam);
        waitKey(1);
    }

    // fin.close();
    pthread_exit(NULL);
    return 0;

}
