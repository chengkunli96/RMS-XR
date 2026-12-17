#include "stereo_video.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <stdlib.h>
#include <stdexcept>
#include <opencv2/opencv.hpp>
#include "config.h"

using namespace std;

StereoVideo::StereoVideo(string filepth) {
    _filepth = filepth;
    _cap = new cv::VideoCapture();
    _cap->open(_filepth);
    if (!_cap->isOpened())
        throw runtime_error("Cannot open this video!");
}

StereoVideo::~StereoVideo() {
    _cap->release();
    delete this->_cap;
    _cap = NULL;
}

void StereoVideo::CalibrationConfig(string yaml_file) {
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

    cv::Mat frame0, frame1;
    ReadOrgFrames(frame0, frame1);

    cv::stereoRectify(stereo_M1, stereo_D1, stereo_M2, stereo_D2, cv::Size(width, height), stereo_R, stereo_T, \
        R1, R2, P1, P2, Q, cv::CALIB_ZERO_DISPARITY, 0);


    cv::initUndistortRectifyMap(stereo_M1, stereo_D1, R1, P1, cv::Size(width, height), CV_32F, leftMapX, leftMapY);
    cv::initUndistortRectifyMap(stereo_M2, stereo_D2, R2, P2, cv::Size(width, height), CV_32F, rightMapX, rightMapY);
}


void StereoVideo::ReadOrgFrames(cv::Mat &rgbimg0, cv::Mat &rgbimg1) {
    cv::Mat frame;
    _cap->read(frame);

    // TODO: remove black margin
    // cout << frame.cols << frame.rows << endl;
    cv::Rect rect_left(58, 0, 844, 1080);
    cv::Rect rect_right(1018, 0, 844, 1080);
    // cv::Rect rect_left(2,  158, 956, 766);
    // cv::Rect rect_right(962, 158, 956, 766);

    rgbimg0 = frame(rect_right);
    rgbimg1 = frame(rect_left);

    // cv::rotate(rgbimg0, rgbimg0, cv::ROTATE_90_COUNTERCLOCKWISE);
    // cv::rotate(rgbimg1, rgbimg1, cv::ROTATE_90_COUNTERCLOCKWISE);

    // TODO： resize
    cv::resize(rgbimg0, rgbimg0, cv::Size(640, 480));
    cv::resize(rgbimg1, rgbimg1, cv::Size(640, 480));

    // TODO： crop
    // cv::Rect rect(0, 0, 640, 480);
    // rgbimg0 = rgbimg0(rect);
    // rgbimg1 = rgbimg1(rect);
}


void StereoVideo::ReadFrames(cv::Mat &rgbimg0, cv::Mat &rgbimg1) {
    cv::Mat frame0_cap, frame1_cap;
    ReadOrgFrames(frame1_cap, frame0_cap);

    cv::Mat left_rectified;
    cv::remap(frame0_cap, left_rectified, leftMapX, leftMapY, cv::INTER_LINEAR, cv::BORDER_CONSTANT);
    cv::Mat left_rectified_8u;
    left_rectified.convertTo(rgbimg0, CV_8UC3);

    cv::Mat right_rectified;
    cv::remap(frame1_cap, right_rectified, rightMapX, rightMapY, cv::INTER_LINEAR, cv::BORDER_CONSTANT);
    cv::Mat right_rectified_8u;
    right_rectified.convertTo(rgbimg1, CV_8UC3);

    // cv::resize(rgbimg0, rgbimg0, cv::Size(640, 480));
    // cv::resize(rgbimg1, rgbimg1, cv::Size(640, 480));
}
