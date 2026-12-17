#include <iostream>
#include <opencv2/opencv.hpp>

#include "stereo_sequence.h"
#include "utils.h"

using namespace std;
using namespace cv;

using namespace myutils;

StereoSequence::StereoSequence(string dirpth0, string dirpth1) {
    this->_dirpth0 = dirpth0;
    this->_dirpth1 = dirpth1;
    this->_count = 0;
    this->_files.clear();

    getFiles(this->_dirpth0, this->_files);
    sortStrVec(this->_files);
}

StereoSequence::~StereoSequence() {}

void StereoSequence::rewind() {
    this->_count += 1;
    if (this->_count >= (int)this->_files.size())
        this->_count = 0;
}

void StereoSequence::ReadFrames(Mat &rgbimg0, Mat &rgbimg1) {
    string pth0 = this->_dirpth0 + "/" + this->_files[this->_count];
    string pth1 = this->_dirpth1 + "/" + this->_files[this->_count];
    rgbimg0 = imread(pth0, IMREAD_COLOR);
    rgbimg1 = imread(pth1, IMREAD_COLOR);
    // cvtColor(rgbimg0, rgbimg0, COLOR_BGR2RGB);
    // cvtColor(rgbimg1, rgbimg1, COLOR_BGR2RGB);

    this->rewind();
}
