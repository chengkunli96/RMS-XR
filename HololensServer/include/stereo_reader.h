#pragma once

#include <opencv2/opencv.hpp>

class StereoReader {
public:
	virtual void ReadFrames(cv::Mat &frame0, cv::Mat &frame1) = 0;  // camera calibried
	virtual void ReadOrgFrames(cv::Mat &frame0, cv::Mat &frame1);  // without camera calibried
	virtual void CalibrationConfig(std::string yaml_file) {};
	virtual std::vector<float> ReadCameraParas(std::string camera_yaml);
	virtual std::vector<float> ReadEndoscopeParas(std::string endoscope_yaml);
};
