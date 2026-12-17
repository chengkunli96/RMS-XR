#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <iostream>
#include <string>

const int MAX_QUEUE_SIZE = 100;

const std::string ONNX_MODEL = "../res/hitnet/onnx/middlebury_d400/saved_model_480x640/model_float32_opt.onnx";
const std::string TRRT_MODEL_NAME = "middlebury_opt_480_640";

// const std::string ONNX_MODEL = "../res/hitnet/onnx/eth3d/saved_model_480x640/model_float32.onnx";
// const std::string TRRT_MODEL_NAME = "eth3d_opt_480_640";

const std::string NEEDLE_MESH = "../res/needle/needle_28mm.obj";

#endif
