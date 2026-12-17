cmake_minimum_required(VERSION 3.4)

# 找到第三方的依赖
find_package(OpenCV REQUIRED)
if (OpenCV_VERSION VERSION_LESS 3.0)
	message(FATAL_ERROR "Error: OpenCV version requires at least 3.0")
endif()
find_package(CUDA REQUIRED)

# 找到自己写的 FindPackage.cmake 文件
get_filename_component(CMAKE_DIR "../cmake" ABSOLUTE)
set(CMAKE_MODULE_PATH "${CMAKE_DIR};${CMAKE_MODULE_PATH}")  # 注意在 cmake 中多个 path 使用分号分开（需要注意的是对于 unix 系统，系统和用户中的多个路径用冒号分开，这是不同的）
find_package(Evpp REQUIRED)
find_package(TensorRT REQUIRED)

# 编译时加入头文件
include_directories(${OpenCV_INCLUDE_DIRS})
include_directories(${Evpp_INCLUDE_DIR})
include_directories(${TensorRT_INCLUDE_DIRS})
include_directories(${CUDA_INCLUDE_DIRS})
include_directories(../include)

# 查找指定文件中的所有源文件并保存在文件中
aux_source_directory(. SOURCE_FILES)
# file(GLOB STEREOSRCS "../3rdparty/foo/lib/*")
list(FILTER SOURCE_FILES EXCLUDE REGEX "test*") # 从变量中删除某个文件
list(FILTER SOURCE_FILES EXCLUDE REGEX "main*")

# 生成可执行文件
add_executable(hololens_server main.cpp ${SOURCE_FILES} ${TensorRT_COMMON_SRCS})

# 将库文件连接到可执行文件上
set(VTK_LIB "/usr/lib/x86_64-linux-gnu/libopencv_viz.so")
target_link_libraries(hololens_server ${OpenCV_LIBS} ${Evpp_LIBS} ${CUDA_LIBRARIES} ${TensorRT_LIBRARIES} ${VTK_LIB})  # 链接

# copy resource dir
file(GLOB allCopyFiles  "../res/*")
file(COPY ${allCopyFiles} DESTINATION "${CMAKE_BINARY_DIR}/res")


# make install
