#ifndef __STEREO_SEQUENCE_H__
#define __STEREO_SEQUENCE_H__

#include <opencv2/opencv.hpp>
#include "stereo_reader.h"

using namespace std;

class StereoSequence : public StereoReader {
public:
	StereoSequence(string dirpth0, string dirpth1);
	~StereoSequence();

	void ReadFrames(cv::Mat &rgbimg0, cv::Mat &rgbimg1);

private:
    string _dirpth0;
    string _dirpth1;
    vector<string> _files;
    int _count;

    void rewind();
};

#endif
