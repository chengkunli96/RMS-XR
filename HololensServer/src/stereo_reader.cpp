#include "stereo_reader.h"

using namespace std;

vector<float> StereoReader::ReadCameraParas(std::string camera_yaml) {
    // read a yaml file
    cv::FileStorage fs_read(camera_yaml, cv::FileStorage::READ);
    std::vector<float> camera_parameters;
    camera_parameters.resize(6);

    fs_read["image_w"] >> camera_parameters[0];
    fs_read["image_h"] >> camera_parameters[1];
    fs_read["camera_f"] >> camera_parameters[2];
    fs_read["camera_b"] >> camera_parameters[3];
    fs_read["camera_cx"] >> camera_parameters[4];
    fs_read["camera_cy"] >> camera_parameters[5];

    fs_read.release();

    return camera_parameters;
}

void StereoReader::ReadOrgFrames(cv::Mat &frame0, cv::Mat &frame1) {
    frame0 = cv::Mat::ones(480, 640, CV_8UC3);
    frame1 = cv::Mat::ones(480, 640, CV_8UC3);
}

vector<float> StereoReader::ReadEndoscopeParas(std::string endoscope_yaml) {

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

    // read a yaml file
    cv::FileStorage _fs;
    _fs.open(endoscope_yaml, cv::FileStorage::READ);

    _fs["Rot"] >> stereo_R;
    _fs["Trans"] >> stereo_T;

    stereo_T = stereo_T.t();

    _fs["M1"] >> stereo_M1;
    _fs["D1"] >> stereo_D1;
    stereo_D1 = stereo_D1.t();

    _fs["M2"] >> stereo_M2;
    _fs["D2"] >> stereo_D2;
    stereo_D2 = stereo_D2.t();

    _fs.release();

    stereo_R.convertTo(stereo_R, CV_64F);
    stereo_T.convertTo(stereo_T, CV_64F);
    stereo_M1.convertTo(stereo_M1, CV_64F);
    stereo_D1.convertTo(stereo_D1, CV_64F);
    stereo_M2.convertTo(stereo_M2, CV_64F);
    stereo_D2.convertTo(stereo_D2, CV_64F);

    cv::Mat frame0, frame1;
    ReadOrgFrames(frame0, frame1);

    int height = frame0.rows;
    int width = frame0.cols;
    int channel = frame0.channels();

    cv::stereoRectify(stereo_M1, stereo_D1, stereo_M2, stereo_D2, cv::Size(width, height), stereo_R, stereo_T, \
        R1, R2, P1, P2, Q, cv::CALIB_ZERO_DISPARITY, 0);

    std::vector<float> camera_parameters;
    camera_parameters.resize(6);

    camera_parameters[0] = width;
    camera_parameters[1] = height;
    camera_parameters[2] = Q.at<double>(2, 3);
    camera_parameters[3] = 1.0f / Q.at<double>(3, 2);
    camera_parameters[4] = -Q.at<double>(0, 3);
    camera_parameters[5] = -Q.at<double>(1, 3);

    // // camera_parameters = Q.at();
    // for (int i=0; i<camera_parameters.size(); i++)
    //     cout << camera_parameters[i] << "\t";
    // cout << endl;

    return camera_parameters;
}
