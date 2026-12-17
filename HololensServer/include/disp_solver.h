#pragma

#include <tuple>
#include <opencv2/opencv.hpp>
#include "onnx_hitnet.h"
#include "syncqueue.h"


class DispSolver {
public:
    DispSolver(std::string onnx_model_path, std::string tensorrt_model_rename);
    ~DispSolver();

    bool Infer(cv::Mat &leftImg, cv::Mat &rightImg, cv::Mat &dispImg);
    void Start();
    void Stop();
    bool GetDisp(cv::Mat &dispImg);
    void LoadFrame(cv::Mat &leftImg, cv::Mat &rightImg);

private:
    typedef std::tuple<cv::Mat, cv::Mat> MatPair;

    SyncQueue<cv::Mat> *_out_queue;
    SyncQueue<MatPair> *_in_queue;
    OnnxHitnet* _engine;
    bool _isrun;


};
