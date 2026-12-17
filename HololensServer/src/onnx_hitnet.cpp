#include "onnx_hitnet.h"

// #include <iostream>
// #include <fstream>

#include "engine.h"
#include "NvOnnxParser.h"

// #define ETH3D

bool OnnxHitnet::runInference(const cv::Mat &left_img, const cv::Mat &right_img, cv::Mat &dispImg) {
    auto dims_in = m_engine->getBindingDimensions(0);
    auto dims_out = m_engine->getBindingDimensions(1);

    size_t batchSize = 1;

    Dims4 inputDims = {batchSize, dims_in.d[1], dims_in.d[2], dims_in.d[3]};
    Dims3 outputDims = {batchSize, dims_out.d[1], dims_out.d[2]};

    // std::cout << m_engine->getNbBindings() << " x " << dims_in.d[2] << std::endl;
    // std::cout << dims_out.d[3] << std::endl;
    m_context->setBindingDimensions(0, inputDims);

    if (!m_context->allInputDimensionsSpecified()) {
        throw std::runtime_error("Error, not all input dimensions specified.");
    }


    // Only reallocate buffers if the batch size has changed
    if (m_prevBatchSize != batchSize) {

        m_inputBuff.hostBuffer.resize(inputDims);
        m_inputBuff.deviceBuffer.resize(inputDims);

        //Dims2 outputDims {batchSize, outputL};
        m_outputBuff.hostBuffer.resize(outputDims);
        m_outputBuff.deviceBuffer.resize(outputDims);

        m_prevBatchSize = batchSize;
    }

    auto* hostDataBuffer = static_cast<float*>(m_inputBuff.hostBuffer.data());

    // hwc to cwh
    for (size_t batch = 0; batch < batchSize; ++batch) {

        // Preprocess code, image range frome [0，255] to [0, +1]
        cv::Mat leftImg, rightImg;
        #ifdef ETH3D
            cv::cvtColor(left_img, leftImg, cv::COLOR_BGR2GRAY);
            cv::cvtColor(right_img, rightImg, cv::COLOR_BGR2GRAY);
            leftImg.convertTo(leftImg, CV_32FC1, 1.f / 255.f);
            rightImg.convertTo(rightImg, CV_32FC1, 1.f / 255.f);

            int offset = dims_in.d[1] * dims_in.d[2] * dims_in.d[3] * batch;
            memcpy(hostDataBuffer + offset, reinterpret_cast<float*>(leftImg.data), \
                dims_in.d[2] * dims_in.d[3] * sizeof(float));
            memcpy(hostDataBuffer + offset + dims_in.d[2]*dims_in.d[3], reinterpret_cast<float*>(rightImg.data), \
                dims_in.d[2] * dims_in.d[3] * sizeof(float));
        #else
            cv::cvtColor(left_img, leftImg, cv::COLOR_BGR2RGB);
            cv::cvtColor(right_img, rightImg, cv::COLOR_BGR2RGB);
            leftImg.convertTo(leftImg, CV_32FC3, 1.f / 255.f);
            rightImg.convertTo(rightImg, CV_32FC3, 1.f / 255.f);

            // NHWC to NCHW conversion
            // NHWC: For each pixel, its 3 colors are stored together in RGB order.
            // For a 3 channel image, say RGB, pixels of the R channel are stored first, then the G channel and finally the B channel.
            // https://user-images.githubusercontent.com/20233731/85104458-3928a100-b23b-11ea-9e7e-95da726fef92.png
            int offset = dims_in.d[1] * dims_in.d[2] * dims_in.d[3] * batch;
            std::vector<cv::Mat> left_channels(3), right_channels(3);
            cv::split(leftImg, left_channels);
            cv::split(rightImg, right_channels);

            for (size_t i = 0; i < left_channels.size(); i++) {
                memcpy(hostDataBuffer + offset + dims_in.d[2]*dims_in.d[3]*i, reinterpret_cast<float*>(left_channels[i].data), \
                    dims_in.d[2] * dims_in.d[3] * sizeof(float));
            }
            for (size_t i = 0; i < right_channels.size(); i++) {
                memcpy(hostDataBuffer + offset + dims_in.d[2]*dims_in.d[3]*(i+3), reinterpret_cast<float*>(right_channels[i].data), \
                    dims_in.d[2] * dims_in.d[3] * sizeof(float));
            }
        #endif
    }



    // Copy from CPU to GPU
    auto ret = cudaMemcpyAsync(m_inputBuff.deviceBuffer.data(), m_inputBuff.hostBuffer.data(), m_inputBuff.hostBuffer.nbBytes(), cudaMemcpyHostToDevice, m_cudaStream);
    if (ret != 0) {
        return false;
    }

    std::vector<void*> predicitonBindings = {m_inputBuff.deviceBuffer.data(), m_outputBuff.deviceBuffer.data()};

    // Run inference.
    bool status = m_context->enqueueV2(predicitonBindings.data(), m_cudaStream, nullptr);
    if (!status) {
        return false;
    }

    // Copy the results back to CPU memory
    ret = cudaMemcpyAsync(m_outputBuff.hostBuffer.data(), m_outputBuff.deviceBuffer.data(), m_outputBuff.deviceBuffer.nbBytes(), cudaMemcpyDeviceToHost, m_cudaStream);
    if (ret != 0) {
        std::cout << "Unable to copy buffer from GPU back to CPU" << std::endl;
        return false;
    }

    ret = cudaStreamSynchronize(m_cudaStream);
    if (ret != 0) {
        std::cout << "Unable to synchronize cuda stream" << std::endl;
        return false;
    }

    for (size_t batch = 0; batch < batchSize; ++batch) {
        dispImg.create(dims_out.d[1], dims_out.d[2], CV_32FC1);

        memcpy(reinterpret_cast<float*>(dispImg.data), reinterpret_cast<const float*>(m_outputBuff.hostBuffer.data()) + \
            batch*dims_out.d[1]*dims_out.d[2]*sizeof(float), dims_out.d[1] * dims_out.d[2] * sizeof(float));
    }
    return true;
}
