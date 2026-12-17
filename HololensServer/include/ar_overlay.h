#pragma once

#include <iostream>
#include <vector>
#include <opencv2/viz.hpp>
#include <opencv2/opencv.hpp>
#include <queue>

#include "status_server.h"

using namespace std;
using namespace cv;

struct Input_para {
	Status status;
	Mat bg_img;
	Mat depth_img;
};

class AROverlay {
public:
	AROverlay(vector<float> camera_parameters, string name);
	~AROverlay();

	void LoadWidget(string widget_ohj_pth);
	void ShowBackground(const Mat &background);
	void ShowWidget(const float position[3], const float rotation[3]);
	void ShowTraj(const vector<Point3f>&trajpoint, const Scalar color, const float line_width);
	void ShowLabel(string text, Point3d start_point);
	void ShowPointCloud();
	Mat getImage();
	void spinOnce();
	void Start();
	void Input(Status status, Mat bg_img, Mat disp_img);
	bool CanInput();
	Mat Output();
	bool CanOutput();

	Status ProcessStatusData(Status &status);
	Mat OverlayFeedbackStatus(Status &status, const Mat background);
	Mat CombineFeedbackStatus(Status &status, const Mat background, Mat depth_img);

private:
	int _cols;
	int _rows;
	float _fx;
	float _fy;
	float _b;
	float _cx;
	float _cy;
	float _offset;
	string _name;

	int _point_line_index;
    vector<Point3f> _point_list;

	viz::Viz3d* _myWindow;
	viz::WMesh* _needle_widget;
	viz::WPolyLine* _traj_line;

	queue<Status> input_status_q;
	queue<Mat> input_bg_img_q;
	queue<Mat> input_depth_img_q;
	queue<Mat> output_q;

	bool _running;
};
