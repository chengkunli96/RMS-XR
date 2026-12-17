#include "stereo_camera.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <stdlib.h>

#include <opencv2/opencv.hpp>

using namespace std;

StereoCamera::StereoCamera(int device0, int device1) {
    _device0 = device0;
    _device1 = device1;

    _cap1 = new cv::VideoCapture(_device1);
    _cap0 = new cv::VideoCapture(_device0);

    _cap0->set(cv::CAP_PROP_FRAME_WIDTH, 800);
    _cap0->set(cv::CAP_PROP_FRAME_HEIGHT, 600);

    _cap1->set(cv::CAP_PROP_FRAME_WIDTH, 800);
    _cap1->set(cv::CAP_PROP_FRAME_HEIGHT, 600);
}

StereoCamera::~StereoCamera() {
    _cap0->release();
    delete this->_cap0;
    _cap0 = NULL;

    _cap1->release();
    delete this->_cap1;
    _cap1 = NULL;
}

void StereoCamera::CalibrationConfig(string yaml_file) {
    // =============================================
    cv::FileStorage _fs;
    _fs.open(yaml_file, cv::FileStorage::READ);

    _fs["Rot"] >> stereo_R;
    _fs["Trans"] >> stereo_T;

    stereo_T = stereo_T.t();

    _fs["M1"] >> stereo_M1;
    _fs["D1"] >> stereo_D1;
    stereo_D1 = stereo_D1.t();

    _fs["M2"] >> stereo_M2;
    _fs["D2"] >> stereo_D2;
    stereo_D2 = stereo_D2.t();

    int height = (int)_fs["height"];
    int width = (int)_fs["width"];

    _cols = width;
    _rows = height;

    _fs.release();

    stereo_R.convertTo(stereo_R, CV_64F);
    stereo_T.convertTo(stereo_T, CV_64F);
    stereo_M1.convertTo(stereo_M1, CV_64F);
    stereo_D1.convertTo(stereo_D1, CV_64F);
    stereo_M2.convertTo(stereo_M2, CV_64F);
    stereo_D2.convertTo(stereo_D2, CV_64F);

    cv::stereoRectify(stereo_M1, stereo_D1, stereo_M2, stereo_D2, cv::Size(width, height), stereo_R, stereo_T, \
        R1, R2, P1, P2, Q, cv::CALIB_ZERO_DISPARITY, 0);

    cv::initUndistortRectifyMap(stereo_M1, stereo_D1, R1, P1, cv::Size(width, height), CV_32F, leftMapX, leftMapY);
    cv::initUndistortRectifyMap(stereo_M2, stereo_D2, R2, P2, cv::Size(width, height), CV_32F, rightMapX, rightMapY);
}


void StereoCamera::ReadFrames(cv::Mat &frame0, cv::Mat &frame1) {
    cv::Mat frame0_cap, frame1_cap;
    ReadOrgFrames(frame0_cap, frame1_cap);

    cv::Mat left_rectified;
    cv::remap(frame0_cap, left_rectified, leftMapX, leftMapY, cv::INTER_LINEAR, cv::BORDER_CONSTANT);
    cv::Mat left_rectified_8u;
    left_rectified.convertTo(frame0, CV_8UC3);

    cv::Mat right_rectified;
    cv::remap(frame1_cap, right_rectified, rightMapX, rightMapY, cv::INTER_LINEAR, cv::BORDER_CONSTANT);
    cv::Mat right_rectified_8u;
    right_rectified.convertTo(frame1, CV_8UC3);
}

void StereoCamera::ReadOrgFrames(cv::Mat &frame0, cv::Mat &frame1) {
    bool tmp0 = _cap0->grab();
    bool tmp1 = _cap1->grab();

    tmp0 = _cap0->retrieve(frame0);
    tmp1 = _cap1->retrieve(frame1);

    cv::resize(frame0, frame0, cv::Size(640, 480));
    cv::resize(frame1, frame1, cv::Size(640, 480));

    // cv::Mat frame0_tmp, frame1_tmp;
    // tmp0 = _cap0->retrieve(frame0_tmp);
    // tmp1 = _cap1->retrieve(frame1_tmp);

    // frame0 = frame0_tmp(cv::Range(0, 1080), cv::Range(240, 1680));
    // frame1 = frame1_tmp(cv::Range(0, 1080), cv::Range(240, 1680));
}
