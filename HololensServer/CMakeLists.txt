cmake_minimum_required(VERSION 3.12)  # 限定 cmake 的使用版本
project(hololens_server VERSION 0.1.0)  # 会生自动产生一些变量，比较有用的就是 PROJECT_NAME，PROJECT_SOURCE_DIR 变量


# option(ENABLE_TESTS "Test library" OFF) 自定义可以选择的 CMAKE 一个变量

# Check platforms
if (CMAKE_HOST_WIN32)
    set(WINDOWS 1)
    message("The enviriment is in windows.")  # 在控制台打印
    message(FATAL_ERROR "The compiler platform is not suitable")  # 利用这种方式推出 cmake
elseif(CMAKE_HOST_APPLE)
    set(MACOS 1)
    message("The enviriment is in macos.")
    message(FATAL_ERROR "The compiler platform is not suitable")
elseif(CMAKE_HOST_UNIX)
    set(LINUX 1)
    message("The enviriment is in linux.")
endif()



# 设置编译参数
# set(CMAKE_BUILD_TYPE Debug)
if (NOT CMAKE_BUILD_TYPE)  # 如果这个参数没有被设置或者定义过
    set(CMAKE_BUILD_TYPE Release)
    set(CMAKE_CXX_FLAGS_RELEASE "$ENV{CXXFLAGS} -O3 -Wall -w")  # CMAKE_CXX_FLAGS_RELEASE： 编译 Release 版本的时候采用的编译选项，默认值为 -O3 -DNDEBUG，-O3 表示优化等级 3 级为最高优化，-DNDEBUG 表示在命令行中启用宏定义（就不需要在cpp 中宏定义了，个人认为没啥卵用），-Wall 表示发现编译过程中的错误警告
    # 此外 $ENV{CXXFLAGS} 表示引用系统变量中 CXXFLAGS 的值，如果系统中没有这个变量则为空。不加 ENV 的话表示用的是 CMAKE 中的变量。
elseif (CMAKE_BUILD_TYPE STREQUAL "Debug")  # STREQUAL 字符串变量等于
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS} -O0 -Wall -g -ggdb -w") # CMAKE_CXX_FLAGS_DEBUG 默认值为 -g，-g 表示 包含调试信息，-ggdb 表示在调试信息尽可能提供 GDB 使用的调试信息
    # Analyze performance，使用 gprof 分析程序运行性能，基本不可能用到的
    # 运行之后会生成一个 gmon.out 文件，运行 gprof -b ./<可执行文件>  gmon.out | ./gprof2dot.py | dot -Tpng -o result.png 生成一个可视化视图显示了各个函数的运行时间
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pg")  # CMAKE_CXX_FLAGS 默认值为空
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pg")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -pg")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -pg")
endif()
message("[INFO] Build type: " ${CMAKE_BUILD_TYPE})

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)  # 指定 c++ 编译标准
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # 是否使用 c++ 标准库
set(CMAKE_CXX_EXTENSIONS OFF)  # 是否使用 c++ 扩展
set(CMAKE_MACOSX_RPATH OFF)  # 是否使用 rpth，会将动态连接的库文件的搜索路径写入目标文件的 DT_RPATH 字段，如果禁用了则导致全靠系统 的LD_LIBRARY_PATH 的环境变量作用，这个了解以下就行了

add_subdirectory(src)  # 子文件夹也进行 build

# if(ENABLE_TESTS)
# 	add_subdirectory(test)
# endif()
