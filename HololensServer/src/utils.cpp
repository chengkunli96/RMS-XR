#include "utils.h"
#include <unistd.h>

namespace myutils {

    void getFiles(string dirpath, vector<string>& files) {
        DIR *dir;
        struct dirent *ptr;
        if ((dir = opendir(dirpath.c_str())) == NULL) {
            perror("Open dir error...");
            return;
        };

        while ((ptr = readdir(dir)) != NULL) {
            if (strcmp(ptr->d_name, ".") == 0 || strcmp(ptr->d_name, "..") == 0) {    ///current dir OR parrent dir
                continue;
            } else if (ptr->d_type == 8) {
                std::string strFile;
                // strFile = dirpath;
                // strFile += "/";
                strFile = ptr->d_name;
                files.push_back(strFile);
            } else {
                continue;
            }
        }
        closedir(dir);
    };

    void sortStrVec(vector<string>& files) {
        sort(files.begin(), files.end(), [](string a, string b ) {return a < b;});
    };

    void convertFC1Mat2UC3Mat(const cv::Mat &srcImg, cv::Mat &dstImg, int minMapVal, int maxMapVal) {
        cv::Mat srcTmp;
        cv::subtract(srcImg, cv::Scalar(minMapVal), srcTmp);
        srcTmp.setTo(0, srcTmp < 0);
        srcTmp.setTo(0, srcTmp > maxMapVal);
        srcTmp.convertTo(srcTmp, CV_8U, 255.0 / (maxMapVal - minMapVal));

        vector<cv::Mat> channels = {srcTmp, srcTmp, srcTmp};

        dstImg = cv::Mat::zeros(srcImg.rows, srcImg.cols, CV_8UC3);
        cv::merge(channels, dstImg);
    }


    void convertUC3Mat2FC1Mat(const cv::Mat &srcImg, cv::Mat &dstImg) {
        vector<cv::Mat> channels;
	    cv::split(srcImg, channels);

        cv::Mat dstInt, dstDec;
        channels[0].convertTo(dstInt, CV_32F);
        channels[1].convertTo(dstDec, CV_32F);

        dstImg = dstInt + dstDec / 100.0;
    }

    void normalColHist(cv::Mat &srcImg, cv::Mat &dstImg) {
        cv::Mat ycrcb;
        cv::cvtColor(srcImg, ycrcb, cv::COLOR_BGR2YCrCb);
        vector<cv::Mat> channels;
        cv::split(ycrcb, channels);
        for(int i; i < channels.size(); i++)
            cv::equalizeHist(channels[i], channels[i]);
        cv::merge(channels, ycrcb);
        cv::cvtColor(ycrcb, dstImg, cv::COLOR_YCrCb2BGR);
    }

    Buf::Buf(int len) {
        this->_ptr = 0;
        this->_len = len;
        content = new char[this->_len]();
    };

    Buf::~Buf() {
        delete[] this->content;
        this->content = nullptr;
    };

    void myutils::Buf::clean() {
        delete[] this->content;
        this->_ptr = 0;
        this->_len = 0;

    };

    int Buf::size() {
        return this->_len;
    };

    void Buf::add(const void *ptr, int size) {
        memcpy(&this->content[this->_ptr], ptr, size);
        this->_ptr += size;
        assert(this->_ptr <= this->_len);
    };

    string Buf::toString() {
        string str(this->content, this->_len);
        return str;
    };

    vector<string> split_str(const string& strs, const string& delim) {
        vector<string> res;
        if (strs == "") return res;
        char* str = new char[strs.size() + 1];
        strcpy(str, strs.c_str());
        char* d = new char[delim.size() + 1];
        strcpy(d, delim.c_str());
        char* p = strtok(str, d);
        while (p) {
            string temp = p;
            res.push_back(temp);
            p = strtok(NULL, d);
        }
        delete[]str;
        delete[]d;
        return res;
    }

    // Calculates rotation matrix given euler angles.
    cv::Mat eulerAnglesToLeftHandRotationMatrix(cv::Vec3f theta) {
        // Calculate rotation about x axis
        cv::Mat R_x = (cv::Mat_<double>(3,3) <<
                        1,       0,              0,
                        0,       cos(theta[0]),   -sin(theta[0]),
                        0,       sin(theta[0]),   cos(theta[0])
        );
        // Calculate rotation about y axis
        cv::Mat R_y = (cv::Mat_<double>(3,3) <<
                        cos(theta[1]),    0,      sin(theta[1]),
                        0,               1,      0,
                        -sin(theta[1]),   0,      cos(theta[1])
        );
        // Calculate rotation about z axis
        cv::Mat R_z = (cv::Mat_<double>(3,3) <<
                        cos(theta[2]),    -sin(theta[2]),      0,
                        sin(theta[2]),    cos(theta[2]),       0,
                        0,               0,                  1
        );
        // Combined rotation matrix
        cv::Mat R = R_y * R_x * R_z;
        return R;
    }


    cv::Mat eulerAnglesToRightHandRotationMatrix(cv::Vec3f theta) {
        // Calculate rotation about x axis
        cv::Mat R_x = (cv::Mat_<double>(3,3) <<
                        1,       0,              0,
                        0,       cos(theta[0]),   sin(theta[0]),
                        0,       -sin(theta[0]),  cos(theta[0])
        );
        // Calculate rotation about y axis
        cv::Mat R_y = (cv::Mat_<double>(3,3) <<
                        cos(theta[1]),   0,      -sin(theta[1]),
                        0,               1,      0,
                        sin(theta[1]),   0,      cos(theta[1])
        );
        // Calculate rotation about z axis
        cv::Mat R_z = (cv::Mat_<double>(3,3) <<
                        cos(theta[2]),    sin(theta[2]),      0,
                        -sin(theta[2]),    cos(theta[2]),       0,
                        0,               0,                  1
        );
        // Combined rotation matrix
        cv::Mat R = R_y * R_x * R_z;
        return R;
    }

    string getCurrentExecutableFilePath() {
        char abs_path[1024];
        int cnt = readlink("/proc/self/exe", abs_path, 1024);//获取可执行程序的绝对路径
        if(cnt < 0|| cnt >= 1024)
            return NULL;

        //最后一个'/' 后面是可执行程序名，去掉devel/lib/m100/exe，只保留前面部分路径
        for(int i = cnt; i >= 0; --i) {
            if(abs_path[i]=='/') {
                abs_path[i + 1]='\0';
                break;
            }
        }

        string path(abs_path);
        return path;
    }

    string getDirPthbyFilePth(string file_pth) {
        string::size_type idx = file_pth.find_last_of('/');
        string dir_pth = file_pth.substr(0, idx);
        return dir_pth;
    }

    // void convertIntToByte(int value, uchar* bytes) {
    //     size_t length = sizeof(int);
    //     memset(bytes, 0, sizeof(uchar) * length);
    //     bytes[0] = (uchar)(0xff & value);
    //     bytes[1] = (uchar)((0xff00 & value) >> 8);
    //     bytes[2] = (uchar)((0xff0000 & value) >> 16);
    //     bytes[3] = (uchar)((0xff000000 & value) >> 24);
    // }

};
