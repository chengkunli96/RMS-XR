#pragma once

#include <iostream>
#include <dirent.h>
#include <cstring>
#include <assert.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <opencv2/opencv.hpp>

using namespace std;

namespace ACE {

    cv::Mat stretchImage(cv::Mat src);
    cv::Mat getPara(int radius);
    cv::Mat NormalACE(cv::Mat src, int ratio, int radius);
    cv::Mat FastACE(cv::Mat src, int ratio, int radius);
    cv::Mat getACE(cv::Mat src, int ratio, int radius);
}
