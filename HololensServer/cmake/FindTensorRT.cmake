set(TensorRT_FOUND FALSE CACHE BOOL "docstring" FORCE)

find_path(TensorRT_INCLUDE_DIR  # 这个参数表示设置的变量名称
        NAMES NvInfer.h  # 要搜索能找到这个文件的目录
        PATHS ${PROJECT_SOURCE_DIR}/3rdparty/tensorrt
        PATH_SUFFIXES "include"  #
        NO_DEFAULT_PATH)  # NO_DEFAULT_PATH 表示不添加其他的搜索路径

find_path(TensorRT_COMMON_INCLUDE_DIR  # 这个参数表示设置的变量名称
        NAMES common.h  # 要搜索能找到这个文件的目录
        PATHS ${PROJECT_SOURCE_DIR}/3rdparty/tensorrt
        PATH_SUFFIXES "" "common"#
        NO_DEFAULT_PATH)  # NO_DEFAULT_PATH 表示不添加其他的搜索路径

set(TensorRT_LIB_PATH "${PROJECT_SOURCE_DIR}/3rdparty/tensorrt/lib")
file(GLOB TensorRT_LIBRARIES "${TensorRT_LIB_PATH}/*.so")
file(GLOB TensorRT_COMMON_SRCS "${TensorRT_COMMON_INCLUDE_DIR}/*.cpp")

set(TensorRT_INCLUDE_DIRS ${TensorRT_INCLUDE_DIR} ${TensorRT_COMMON_INCLUDE_DIR})

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(TensorRT DEFAULT_MSG TensorRT_INCLUDE_DIR TensorRT_COMMON_INCLUDE_DIR TensorRT_LIBRARIES)
message(STATUS "(TensorRT_FOUND : ${TensorRT_FOUND} include: ${TensorRT_INCLUDE_DIRS}, lib: ${TensorRT_LIBRARIES})")

mark_as_advanced(TensorRT_INCLUDE_DIR TensorRT_COMMON_INCLUDE_DIR TensrRT_INCLUDE_DIRS
    TensorRT_LIBRARIES TensorRT_LIB_PATH
    TensorRT_COMMON_SRCS)
