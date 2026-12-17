#include "ar_overlay.h"

#include <iostream>
#include <fstream>
#include <vector>
#include <stdlib.h>
#include <chrono>
#include <future>
#include <queue>

#include <opencv2/viz.hpp>
#include <opencv2/opencv.hpp>

#include "utils.h"
#include "config.h"

using namespace std;
using namespace cv;

int TEMP = 0, TEMP1 = 0;
int64_t _time = 0;
int tp = 0;
void cte(string info) {
    int64_t duration = std::chrono::duration_cast<std::chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count() - _time;
    cout << duration << ' ' << info << endl;
        _time = std::chrono::duration_cast<std::chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count();
}

AROverlay::AROverlay(vector<float> camera_parameters, string name) {
    _point_line_index = 0;
    _point_list.clear();

    _cols = (int)camera_parameters[0];
    _rows = (int)camera_parameters[1];
    _fx = camera_parameters[2];
    _fy = camera_parameters[2];
    _b = camera_parameters[3];
    _cx = camera_parameters[4];
    _cy = camera_parameters[5];
    _name = name;

    if(_name == "L")
    {
        _offset = 0;
    }
    else
    {
        _offset = _b;
    }
    _myWindow = new viz::Viz3d(name);

    _myWindow->spinOnce(1, true);

    const viz::Camera myCAM(_fx, _fy, _cx, _cy, Size(_cols, _rows));
    _myWindow->setCamera(myCAM);

    Affine3d camera_pose = _myWindow->getViewerPose();
    camera_pose.matrix.val[3] = _offset;
    camera_pose.matrix.val[11] = 1;
    _myWindow->setViewerPose(camera_pose);
    //_myWindow->setBackgroundColor(viz::Color::white(), viz::Color::black());
    _myWindow->removeAllLights();
}

AROverlay::~AROverlay() {
    //_myWindow->spin();
    _running = false;
    delete this->_myWindow;
    delete this->_needle_widget;
    _myWindow = NULL;
    _needle_widget = NULL;
}


void AROverlay::LoadWidget(std::string widget_ohj_pth) {
    viz::Mesh needle_mesh = viz::Mesh::load(widget_ohj_pth, 2);
    _needle_widget = new viz::WMesh(needle_mesh);
}

void AROverlay::ShowBackground(const Mat &background) {
    _myWindow->setBackgroundTexture(background);
}

void AROverlay::ShowWidget(const float position[3], const float rotation[3]) {
    Matx33f transform_R = myutils::eulerAnglesToRightHandRotationMatrix(Vec3f(rotation[0], rotation[1], rotation[2]));
    Affine3f transform(transform_R, Vec3f(position[0], position[1], position[2]));

        float scale = 0.714285; //needle size
    for(int o=0;o<3;o++){
        for(int p=0;p<3;p++){

            transform.matrix.val[4*o+p] *= scale;
        }
    }
    _myWindow->showWidget("needle", *_needle_widget, transform);
}

void AROverlay::ShowTraj(const std::vector<Point3f>&trajpoint, const Scalar color, const float line_width) {
    _traj_line = new viz::WPolyLine(trajpoint);
    _traj_line->setColor(color);
    _traj_line->setRenderingProperty(viz::LINE_WIDTH, line_width);
    _myWindow->showWidget("traj_line", *_traj_line);
}

void AROverlay::ShowLabel(string text, Point3d start_point){

    viz::Color line_color = viz::Color::green();
    viz::Color text_color = viz::Color::white();
    viz::Color background_color = viz::Color::blue();
    viz::Color border_color = viz::Color::white();
    int baseline;
    Size text_size = getTextSize(text, FONT_HERSHEY_COMPLEX, 1, 2, &baseline);
    double text_width = (double)text_size.width / (double)23.55 + 0.1;

    Point3d turn_point(start_point.x + 6, start_point.y - 6, start_point.z + 60);
    Point3d end_point(turn_point.x + 1, turn_point.y, turn_point.z);
    Point3d text_pos(end_point.x + 0.2, end_point.y - 0.5, end_point.z);
    Point3d cube_vertex1(end_point.x + text_width + 0.55, end_point.y + 1.1, end_point.z - 0.04);
    Point3d cube_vertex2(end_point.x + 0, end_point.y - 1.1, end_point.z - 0.05);

    viz::WSphere wsphere(start_point, 0.2, 60, line_color);
    viz::WLine wline1(start_point, turn_point, line_color);
    viz::WLine wline2(turn_point, end_point, line_color);
    viz::WLine wline3(Point3d(cube_vertex2.x, cube_vertex2.y, end_point.z),
        Point3d(cube_vertex1.x, cube_vertex2.y, end_point.z), border_color);
    viz::WLine wline4(Point3d(cube_vertex2.x, cube_vertex2.y, end_point.z),
        Point3d(cube_vertex2.x, cube_vertex1.y, end_point.z), border_color);
    viz::WLine wline5(Point3d(cube_vertex1.x, cube_vertex1.y, end_point.z),
        Point3d(cube_vertex1.x, cube_vertex2.y, end_point.z), border_color);
    viz::WLine wline6(Point3d(cube_vertex1.x, cube_vertex1.y, end_point.z),
        Point3d(cube_vertex2.x, cube_vertex1.y, end_point.z), border_color);
    viz::WText3D wtext3d(text, text_pos, 1, false, text_color);
    viz::WCube wcube(cube_vertex1, cube_vertex2, false, background_color);

    _myWindow->showWidget("line1", wline1);
    _myWindow->showWidget("line2", wline2);
    _myWindow->showWidget("line3", wline3);
    _myWindow->showWidget("line4", wline4);
    _myWindow->showWidget("line5", wline5);
    _myWindow->showWidget("line6", wline6);
    _myWindow->showWidget("sphere", wsphere);
    _myWindow->showWidget("background", wcube);
    _myWindow->showWidget("text", wtext3d);
}

Mat AROverlay::getImage() {
    return _myWindow->getScreenshot();
}

void AROverlay::spinOnce() {
    _myWindow->spinOnce(1, true);
    _myWindow->removeAllWidgets();
}

Status AROverlay::ProcessStatusData(Status &status) {
    Status prostatus = status;
    prostatus.position[0] = prostatus.position[0] * 1000.0;  // meter to millimeter
    prostatus.position[1] = prostatus.position[1] * 1000.0;
    prostatus.position[2] = -prostatus.position[2] * 1000.0;

    for (int i = 0; i < 3; i ++) {
        if (prostatus.rotation[i] > M_PI) {prostatus.rotation[2] = prostatus.rotation[2] - 2 * M_PI;}
    }

    float rotate[3] = {prostatus.rotation[0], prostatus.rotation[1], prostatus.rotation[2]};
    prostatus.rotation[0] = rotate[0] / 180.0 * M_PI + M_PI;
    prostatus.rotation[1] = rotate[1] / 180.0 * M_PI;
    prostatus.rotation[2] = rotate[2] / 180.0 * M_PI + M_PI;

    return prostatus;
}

Mat AROverlay::OverlayFeedbackStatus(Status &status, const Mat background) {
    ShowBackground(background);

    if (status.isToolActive() && (status.getToolID()==0 || status.getToolID()==1)) {
        ShowWidget(status.position, status.rotation);
    }

    // is_tracking traj
    if (status.isToolActive() && status.txt == "") {
        Point3f current_point = Point3f(status.position[0], status.position[1], status.position[2]);
        if (status.getToolTrackingMode() == 2) {
            _point_line_index = 0;
            _point_list.clear();
        } else {
            if (status.getToolTrackingMode() == 1) {
                if (_point_line_index > 0) {
                    if (current_point != _point_list[-1]) {
                        _point_list.push_back(Point3f(status.position[0], status.position[1], status.position[2]));
                        _point_line_index += 1;
                    }

                }
                else {
                    _point_list.push_back(current_point);
                    _point_line_index += 1;
                }
            }
            ShowTraj(_point_list, Scalar(0,255,0), 5);
        }

    }

    // ShowTraj(_point_list, Scalar(0,255,0), 5);


    else if (status.getToolTrackingMode() == 2)
    {
        _point_line_index = 0;
        _point_list.clear();
        ShowTraj(_point_list, Scalar(0,255,0), 5);
    }

    Mat overlay_result_show = getImage();

    //overlay text
    if (status.isToolActive() && status.getToolID()==2) {
        int u_pix = int(-_fx * status.position[0] / status.position[2] + _cx);
        int v_pix = int(_fx * status.position[1] / status.position[2] + _cy);

        // cout << u_pix << " " << v_pix << " " << status.txt << endl;

        Point locate_point(u_pix, v_pix);
        Point start_point(u_pix + 20, v_pix - 10);

        circle(overlay_result_show, locate_point, 5, Scalar(118,184,167), -1);
        line(overlay_result_show, locate_point, start_point, Scalar(118,184,167), 3);


        int baseline;
        Size text_size = getTextSize(status.txt, FONT_HERSHEY_COMPLEX, 1, 2, &baseline);

        Point end_border_point(start_point.x + text_size.width, start_point.y - text_size.height - baseline);
        Point start_border_point(start_point.x, start_point.y + baseline);
        rectangle(overlay_result_show, start_border_point, end_border_point, Scalar(113, 50, 32), -1);
        putText(overlay_result_show, status.txt, start_point, FONT_HERSHEY_SIMPLEX, 1,Scalar(255,255,255), 2, LINE_AA);
    }

    return overlay_result_show;
}

Mat AROverlay::CombineFeedbackStatus(Status &status, const Mat background, Mat depth_img) {

    _myWindow->removeAllWidgets();

    if(_name != "T"){
        ShowBackground(background);
    }

    if (status.isToolActive() && (status.getToolID()==0 || status.getToolID()==1)) {
        ShowWidget(status.position, status.rotation);
    }

    //overlay pointcloud
    int point_num = depth_img.rows * depth_img.cols;

    Mat point_cloud_pos = Mat::zeros(1, point_num, CV_32FC3);
    Mat point_cloud_color = Mat::zeros(1, point_num, CV_8UC3);
    if(_offset == 0){
        //cout << tp << endl;
        for(int i = 0; i < depth_img.rows; i++){
            for(int j = 0; j < depth_img.cols; j++){
                float depth = depth_img.ptr<float>(i)[j];
                point_cloud_pos.ptr<Vec3f>(0)[i * depth_img.cols + j][2] = -depth;
                point_cloud_pos.ptr<Vec3f>(0)[i * depth_img.cols + j][0] = depth * (j - _cx) / _fx;
                point_cloud_pos.ptr<Vec3f>(0)[i * depth_img.cols + j][1] = depth * (_cy - i) / _fy;
                point_cloud_color.ptr<Vec3b>(0)[i * depth_img.cols + j] = background.ptr<Vec3b>(i)[j];
            }
        }
    }
    else{
        for(int i = 0; i < depth_img.rows; i++){
            for(int j = 0; j < depth_img.cols; j++){
                float depth = depth_img.ptr<float>(i)[j];
                point_cloud_pos.ptr<Vec3f>(0)[i * depth_img.cols + j][2] = -depth;
                point_cloud_pos.ptr<Vec3f>(0)[i * depth_img.cols + j][0] = depth * (j - _cx) / _fx + _b;
                point_cloud_pos.ptr<Vec3f>(0)[i * depth_img.cols + j][1] = depth * (_cy - i) / _fy;
                point_cloud_color.ptr<Vec3b>(0)[i * depth_img.cols + j] = background.ptr<Vec3b>(i)[j];
            }
        }
    }

    float p[3] = {20,-20,-120}, r[3] = {0,0,0}; // simulate widget
    viz::WCloud cloud(point_cloud_pos, point_cloud_color);
    //ShowWidget(p,r);
    _myWindow->showWidget("cloud", cloud);

    // is_tracking traj
    if (status.isToolActive() && status.txt == "") {
        Point3f current_point = Point3f(status.position[0], status.position[1], status.position[2]);
        if (status.getToolTrackingMode() == 2) {
            _point_line_index = 0;
            _point_list.clear();
        } else {
            if (status.getToolTrackingMode() == 1) {
                if (_point_line_index > 0) {
                    if (current_point != _point_list[-1]) {
                        _point_list.push_back(Point3f(status.position[0], status.position[1], status.position[2]));
                        _point_line_index += 1;
                    }

                }
                else {
                    _point_list.push_back(current_point);
                    _point_line_index += 1;
                }
            }
            ShowTraj(_point_list, Scalar(0,255,0), 5);
        }

    }

    // ShowTraj(_point_list, Scalar(0,255,0), 5);
    else if (status.getToolTrackingMode() == 2)
    {
        _point_line_index = 0;
        _point_list.clear();
        ShowTraj(_point_list, Scalar(0,255,0), 5);
    }

    //3dlabel test

    //ShowLabel("test", Point3d(0, 0, -110));


    if(status.isToolActive() && status.getToolID() == 2){
        ShowLabel(status.txt, Point3d(status.position[0], status.position[1], status.position[2]));
    }

    Mat overlay_result_show = getImage();

    //overlay text
    if (0 && status.isToolActive() && status.getToolID()==2) {
        int u_pix = int(-_fx * status.position[0] / status.position[2] + _cx);
        int v_pix = int(_fx * status.position[1] / status.position[2] + _cy);

        Point locate_point(u_pix, v_pix);
        Point start_point(u_pix + 20, v_pix - 10);

        circle(overlay_result_show, locate_point, 5, Scalar(118,184,167), -1);
        line(overlay_result_show, locate_point, start_point, Scalar(118,184,167), 3);

        int baseline;
        Size text_size = getTextSize(status.txt, FONT_HERSHEY_COMPLEX, 1, 2, &baseline);

        Point end_border_point(start_point.x + text_size.width, start_point.y - text_size.height - baseline);
        Point start_border_point(start_point.x, start_point.y + baseline);
        rectangle(overlay_result_show, start_border_point, end_border_point, Scalar(113, 50, 32), -1);
        putText(overlay_result_show, status.txt, start_point, FONT_HERSHEY_SIMPLEX, 1,Scalar(255,255,255), 2, LINE_AA);
    }

    // test text
    if (0) {
        int u_pix = int(-_fx * 0 / 1000 + _cx);
        int v_pix = int(_fx * 0 / 1000 + _cy);

        // cout << u_pix << " " << v_pix << " " << status.txt << endl;

        Point locate_point(u_pix, v_pix);
        Point start_point(u_pix + 20, v_pix - 100);

        circle(overlay_result_show, locate_point, 5, Scalar(118,184,167), -1);
        line(overlay_result_show, locate_point, start_point, Scalar(118,184,167), 3);


        int baseline;
        Size text_size = getTextSize("okok", FONT_HERSHEY_COMPLEX, 1, 2, &baseline);

        Point end_border_point(start_point.x + text_size.width, start_point.y - text_size.height - baseline);
        Point start_border_point(start_point.x, start_point.y + baseline);
        rectangle(overlay_result_show, start_border_point, end_border_point, Scalar(113, 50, 32), -1);
        putText(overlay_result_show, "okok", start_point, FONT_HERSHEY_SIMPLEX, 1,Scalar(255,255,255), 2, LINE_AA);
    }

    return overlay_result_show;
}

void AROverlay::Input(Status status, Mat bg_img, Mat disp_img){
    Mat depth_img = Mat::zeros(480, 640, CV_32FC1);
    if(_offset == 0){ //left
        for(int i = 0; i < _rows; i++){
            for(int j = 0; j < _cols; j++){
                depth_img.ptr<float>(i)[j] =  _fx * _b / disp_img.ptr<float>(i)[j];
            }
        }
    }
    else //right
    {
        Mat disp_img_right = Mat::zeros(480, 640, CV_32FC1);
        for(int i = 0; i < disp_img.rows; i++){
            for(int j = 0; j < disp_img.cols; j++){
                if((int)disp_img.ptr<float>(i)[j] <= j){
                    int right_pos = j - (int)disp_img.ptr<float>(i)[j];
                    disp_img_right.ptr<float>(i)[right_pos] = disp_img.ptr<float>(i)[j];
                }
            }
        }
        for(int i = 0; i < _rows; i++){
            for(int j = 0; j < _cols; j++){
                if(disp_img_right.ptr<float>(i)[j] != 0)
                    depth_img.ptr<float>(i)[j] =  _fx * _b / disp_img_right.ptr<float>(i)[j];
                else
                    depth_img.ptr<float>(i)[j] = -5;
            }
        }
    }
    input_status_q.push(status);
    input_bg_img_q.push(bg_img.clone());
    input_depth_img_q.push(depth_img.clone());

    // if(_name == "R")
    //     cte("");
}

bool AROverlay::CanInput(){
    return (input_status_q.size() <= MAX_QUEUE_SIZE);
}

Mat AROverlay::Output(){
    Mat output = output_q.front();
    output_q.pop();
    return output;
}

bool AROverlay::CanOutput(){
    return !output_q.empty();
}

void AROverlay::Start(){
    _running = true;
    while(_running){
        usleep(1000);
        if(input_status_q.size() == input_bg_img_q.size() && input_status_q.size() == input_depth_img_q.size() && !input_status_q.empty())
        {
            Status status = input_status_q.front();
            input_status_q.pop();
            Mat bg_img = input_bg_img_q.front();
            input_bg_img_q.pop();
            Mat depth_img = input_depth_img_q.front();
            input_depth_img_q.pop();
            Mat overlay_img = CombineFeedbackStatus(status, bg_img, depth_img);
            output_q.push(overlay_img);
        }
        else{
            //cout << "empty" << endl;
        }
    }
}
