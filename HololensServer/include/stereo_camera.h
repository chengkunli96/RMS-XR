#pragma once

#include <opencv2/opencv.hpp>
#include "stereo_reader.h"

class StereoCamera : public StereoReader {
public:
	StereoCamera(int device0, int device1);
	~StereoCamera();

	void CalibrationConfig(std::string yaml_file);
	void ReadFrames(cv::Mat &frame0, cv::Mat &frame1);

private:
	cv::Mat stereo_R;
	cv::Mat stereo_T;
	cv::Mat stereo_M1;
	cv::Mat stereo_D1;
	cv::Mat stereo_M2;
	cv::Mat stereo_D2;

	cv::Mat R1;
	cv::Mat R2;
	cv::Mat P1;
	cv::Mat P2;
	cv::Mat Q;

	cv::Mat leftMapX;
	cv::Mat leftMapY;

	cv::Mat rightMapX;
	cv::Mat rightMapY;

	cv::VideoCapture* _cap0;
	cv::VideoCapture* _cap1;

	int _cols;
	int _rows;
	int _device0;
	int _device1;

	void ReadOrgFrames(cv::Mat &frame0, cv::Mat &frame1);
};
