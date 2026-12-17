#pragma once

#include <opencv2/opencv.hpp>

#include "NvInfer.h"
#include "buffers.h"
#include "engine.h"
#include "syncqueue.h"

class OnnxHitnet : public Engine {
public:
    OnnxHitnet(const Options& options):Engine(options) {};
    ~OnnxHitnet() {};
    bool runInference(const cv::Mat &leftImg, const cv::Mat &rightImg, cv::Mat &dispImg);
};
