# CACHE BOOL "docstring" FORCE 表明这个变量是缓存变量第二次使用的时候会被覆盖（缓存变量指的是在整个 cmake 过程中作用域是全局的），docstring 表示对这个变量的说明
set(Evpp_FOUND FALSE CACHE BOOL "docstring" FORCE)

# 试图在指定路径下查找 names 的路径
find_path(Evpp_INCLUDE_DIR  # 这个参数表示设置的变量名称
        NAMES evpp  # 要搜索能找到这个文件的目录
        PATHS ${PROJECT_SOURCE_DIR}/3rdparty/evpp/
        PATH_SUFFIXES "" "include"  #
        NO_DEFAULT_PATH )  # NO_DEFAULT_PATH 表示不添加其他的搜索路径

find_path(Evpp_LIBRARY_DIR  # 这个参数表示设置的变量名称
        NAMES evpp.so libevpp.so  # 要搜索能找到这个文件的目录
        PATHS ${PROJECT_SOURCE_DIR}/3rdparty/evpp/
        PATH_SUFFIXES "" "lib"  #
        NO_DEFAULT_PATH )  # NO_DEFAULT_PATH 表示不添加其他的搜索路径

find_library(Evpp_LIBRARY
        NAMES evpp_static # find_library 会按照这个名字查找相关的 .a .so or .lib .dll 文件，并自动加上 lib 前缀， 在该例子中会查找 libfoo.a、 liblibfoo 或者 libfoo.so、liblibfoo.so，并且只会返回第一个找到的那个
        PATHS ${PROJECT_SOURCE_DIR}/3rdparty/evpp/
        PATH_SUFFIXES "" "lib"
        NO_DEFAULT_PATH )

set(DEPENDENT_LIBRARIES event glog pthread)
set(Evpp_LIBS ${Evpp_LIBRARY} ${DEPENDENT_LIBRARIES})

# 这个include作用是找到 FindPackageHandleStandardArgs.cmake 文件(这个文件在CMake中的Modules文件夹)，使得find_package_handle_standard_args（）该函数可用。
include(FindPackageHandleStandardArgs)
# 此命令处理 find_package() 的 REQUIRED，QUIET 和版本相关的参数。它还用于改变 <PackageName>_FOUND 变量的值
find_package_handle_standard_args(Evpp DEFAULT_MSG Evpp_LIBRARY)

message(STATUS "(Evpp_FOUND : ${Evpp_FOUND} include: ${Evpp_INCLUDE_DIR}, lib: ${Evpp_LIBS}, libdir: ${Evpp_LIBRARY_DIR})")

# 标记变量为高级，除非打开了 show advanced 选项，否则高级变量将不会在任何 cmake GUI 中显示。如果是脚本使用 cmake，这句话没啥卵用
mark_as_advanced(Evpp_INCLUDE_DIR Evpp_LIBRARY Evpp_LIBS DEPENDENT_LIBRARIES Evpp_LIBRARY_DIR)

if(Evpp_FOUND)
    set(Evpp_FOUND TRUE CACHE BOOL "" FORCE)
    set(Evpp_LIBRARIES ${Evpp_LIBRARY})
    set(Evpp_INCLUDE_DIRS ${Evpp_INCLUDE_DIR})
endif()
