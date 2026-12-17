#ifndef __STEREO_VIDEO_H__
#define __STEREO_VIDEO_H__

#include <opencv2/opencv.hpp>
#include "stereo_reader.h"

using namespace std;

class StereoVideo : public StereoReader {
public:
	StereoVideo(string filepth);
	~StereoVideo();

	void CalibrationConfig(std::string yaml_file);
	void ReadFrames(cv::Mat &rgbimg0, cv::Mat &rgbimg1);
	void ReadOrgFrames(cv::Mat &rgbimg0, cv::Mat &rgbimg1);

private:
	cv::Mat stereo_R;
	cv::Mat stereo_T;
	cv::Mat stereo_M1;
	cv::Mat stereo_D1;
	cv::Mat stereo_M2;
	cv::Mat stereo_D2;

	cv::Mat leftMapX;
	cv::Mat leftMapY;

	cv::Mat rightMapX;
	cv::Mat rightMapY;

	cv::Mat R1;
	cv::Mat R2;
	cv::Mat P1;
	cv::Mat P2;
	cv::Mat Q;

	int _cols;
	int _rows;

    string _filepth;
    cv::VideoCapture* _cap;
};

#endif
