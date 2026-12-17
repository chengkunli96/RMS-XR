#include "disp_solver.h"
#include "onnx_hitnet.h"
#include <ctime>

DispSolver::DispSolver(std::string onnx_model_path, std::string tensorrt_model_rename) {
    Options options;
    options.optBatchSizes = {1};
    options.maxBatchSize = 1;
    options.maxWorkspaceSize = 16000000000;
    options.modelName = tensorrt_model_rename;
    const std::string onnxModelpath = onnx_model_path;
    this->_engine = new OnnxHitnet(options);
    bool succ = this->_engine->build(onnxModelpath);
    if (!succ) {
        throw std::runtime_error("Unable to build TRT engine.");
    }
    succ = this->_engine->loadNetwork();
    if (!succ) {
        throw std::runtime_error("Unable to load TRT engine.");
    }

    this->_out_queue = new SyncQueue<cv::Mat>(2);
    this->_in_queue = new SyncQueue<MatPair>(2);
}

DispSolver::~DispSolver() {
    delete this->_out_queue;
    this->_out_queue = nullptr;

    delete this->_in_queue;
    this->_in_queue = nullptr;

    delete this->_engine;
    this->_engine = nullptr;

    if (this->_isrun)
        this->Stop();
}

bool DispSolver::Infer(cv::Mat &leftImg, cv::Mat &rightImg, cv::Mat &dispImg) {
    return this->_engine->runInference(leftImg, rightImg, dispImg);
}

void DispSolver::Start() {
    this->_isrun = true;
    while (this->_isrun)
    {
        MatPair tmp;
        this->_in_queue->Pop(tmp);

        cv::Mat left_img = std::get<0>(tmp);
        cv::Mat right_img = std::get<1>(tmp);
        cv::Mat disp_img;

        // computing the disp
        // clock_t start, end;
        // start = clock();
        this->Infer(left_img, right_img, disp_img);
        // end = clock();
        // printf("time elapsed = %ld ms \n", (end - start) / (CLOCKS_PER_SEC / 1000));


        if (this->_out_queue->Full()) {
            cv::Mat outTmp;
            this->_out_queue->Pop(outTmp);
        }
        this->_out_queue->Push(disp_img);
    }

}

void DispSolver::LoadFrame(cv::Mat &leftImg, cv::Mat &rightImg) {
    MatPair frame(leftImg, rightImg);
    if (this->_in_queue->Full()) {
        MatPair tmp;
        this->_in_queue->Pop(frame);
    } else
        this->_in_queue->Push(frame);
}

void DispSolver::Stop() {
    this->_isrun = false;
}

bool DispSolver::GetDisp(cv::Mat &dispImg) {
    if (this->_out_queue->Empty())
        return false;
    this->_out_queue->Pop(dispImg);
    return true;
}
