#pragma once

#include <cuda.h>
#include <cuda_runtime.h>
#include <opencv2/opencv.hpp>

using namespace std;

namespace disp {

    void disp2pc(const cv::Mat disp_mat, const std::vector<float> cam_paras);

}
