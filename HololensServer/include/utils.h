#ifndef __UTILS_H__
#define __UTILS_H__

#include <iostream>
#include <dirent.h>
#include <cstring>
#include <assert.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <opencv2/opencv.hpp>

using namespace std;

namespace myutils {

    void getFiles(string dirpath, vector<string>& files);
    void sortStrVec(vector<string>& files);
    void convertFC1Mat2UC3Mat(const cv::Mat &srcImg, cv::Mat &dstImg, int minMapVal, int maxMapVal);
    void convertFC1Mat2UC3Mat(const cv::Mat &srcImg, cv::Mat &dstImg);
    void convertUC3Mat2FC1Mat(const cv::Mat &srcImg, cv::Mat &dstImg);
    vector<string> split_str(const string& strs, const string& delim);
    void normalColHist(cv::Mat &srcImg, cv::Mat &dstImg);
    cv::Mat eulerAnglesToLeftHandRotationMatrix(cv::Vec3f theta);
    cv::Mat eulerAnglesToRightHandRotationMatrix(cv::Vec3f theta);
    string getCurrentExecutableFilePath();
    string getDirPthbyFilePth(string file_pth);
    // void convertIntToByte(int value, uchar* bytes);

    class Buf {
    public:
        Buf(int len);
        ~Buf();

        void clean();
        int size();
        void add(const void *ptr, int size);
        string toString();

        char *content;

    private:
        int _ptr;
        int _len;
        //char *content;
    };

}


#endif
