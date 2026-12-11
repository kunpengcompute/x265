# x265安装指南

本文提供x265的安装指南，请按照以下步骤进行编译安装。

## 环境要求

**硬件环境**

| 项目 | 说明 |
| ---- | ---- |
| CPU | 鲲鹏920新型号 |

**操作系统要求**

| 项目  | 版本    |
| ------------ | ------------ |
| OS | openEuler 22.03 LTS SP4 |

**软件环境**

| 项目  | 版本    |
| ------------ | ------------ |
| 编译器 | GCC 10.3.1或之后的版本 |
| make | 4.3或之后的版本 |
| cmake | 3.10或之后的版本 |

## 编译安装x265

编译安装x265前需要获取相应代码，编译安装过程中使用的源代码目录、安装目录和编译目录均可自定义，本文中给出的目录仅为示例。

1. 下载dev-opt分支源码。

    ```shell
    cd /home
    git clone -b dev-opt https://gitcode.com/boostkit/x265.git
    ```

2. 创建编译目录、安装目录。

    ```shell
    mkdir -p /home/x265/x265_build
    mkdir -p /home/x265/x265_install
    ```

3. 配置编译参数。相关参数的解释说明如下表所示。

    ```shell
    cd /home/x265/x265_build
    cmake -S /home/x265/source/ -DCMAKE_BUILD_TYPE=Release -DENABLE_PIC=ON -DENABLE_ASSEMBLY=ON -DCMAKE_VERBOSE_MAKEFILE=ON -DCMAKE_C_FLAGS=" $CMAKE_C_FLAGS -O3  -march=armv8.2-a+sve+f64mm " -DCMAKE_CXX_FLAGS=" $CMAKE_CXX_FLAGS -O3  -march=armv8.2-a+sve+f64mm " -DHIGH_BIT_DEPTH=off -DMAIN12=off -DENABLE_TESTS=on -DENABLE_SHARED=on -DENABLE_LIBNUMA=off -DCMAKE_INSTALL_PREFIX=/home/x265/x265_install -DOPTIONAL_SVE_OPTIMIZE=on -DUSE_OPTIMAL_OPTIMIZE=on
    ```

    |参数|说明|
    |--|--|
    |-S /home/x265/src/source|指定源代码目录，即要进行构建的项目代码所在的目录。“/home/x265/src/source”仅为示例，可自定义。|
    |-DCMAKE_BUILD_TYPE=Release|指定构建类型为Release，便于编译优化。|
    |-DENABLE_PIC=ON|开启生成位置无关代码（Position Independent Code），便于动态链接。|
    |-DENABLE_ASSEMBLY=ON|开启汇编优化，允许使用汇编代码来优化性能。|
    |-DCMAKE_VERBOSE_MAKEFILE=ON|开启详细的Makefile输出。|
    |-DCMAKE_C_FLAGS=" $CMAKE_C_FLAGS -O3  -march=armv8.2-a+sve+f64mm "|指定C语言编译器的参数。**-O3**表示启用最高级别的优化。-march=armv8.2-a+sve+f64mm指定Arm架构版本，同时开启SVE支持和浮点64位数学操作。|
    |-DCMAKE_CXX_FLAGS=" $CMAKE_CXX_FLAGS -O3  -march=armv8.2-a+sve+f64mm "|指定C++语言编译器的参数，参数解释与-DCMAKE_C_FLAGS类似。|
    |-DHIGH_BIT_DEPTH=off|关闭高位深度支持，不使能10bit。|
    |-DMAIN12=off|关闭Main12支持，不使能12bit。|
    |-DENABLE_TESTS=on|开启测试构建，允许构建测试用例。|
    |-DENABLE_SHARED=on|开启共享库构建。|
    |-DENABLE_LIBNUMA=off|关闭NUMA支持库。|
    |-DCMAKE_INSTALL_PREFIX=/home/x265/x265_install|指定安装目录，即**make install**命令安装生成文件时要放置的位置。“/home/x265/x265_install/”仅为示例，可自定义。|
    |-DOPTIONAL_SVE_OPTIMIZE=on|开启SVE选项。表示禁用一些在鲲鹏处理器上性能表现不好的算子。|
    |-DUSE_OPTIMAL_OPTIMIZE=on|开启选择最优向量化优化实现。表示针对部分算子选择使用在鲲鹏处理器上性能最佳的向量化优化实现。|

    根据用户需要，可添加安全配置选项：

    | 选项  | 说明    |
    | ------------ | ------------ |
    | -fPIC | 生成位置无关代码 |
    | -fPIE | 生成位置无关可执行文件 |
    | -fstack-protector-strong |  启用栈溢出保护 |
    | -D_FORTIFY_SOURCE=2 | 开启编译&运行时缓冲区溢出检查 |
    | -ftrapv | 运行时错误检查 |
    | -Wl,-z,relro,-z,now,-s | 开启内存安全选项，避免代码注入等攻击|

4. 使用32个并行任务（线程）进行编译，可根据实际CPU核数选择。

    ```shell
    make -j 32
    ```

5. 将生成的二进制文件和库文件安装到指定的安装路径中。

    ```shell
    make install
    ```

## 编译安装FFmpeg

通过FFmpeg可以调用x265进行视频编码操作，因此需要安装FFmpeg。安装完成后通过查看FFmpeg版本检查是否安装成功。编译安装过程中使用的安装目录、源代码目录和编译目录均可自定义，本文中给出的目录仅为示例。

1. 获取FFmpeg压缩包并解压。

    ```shell
    cd /home
    wget https://ffmpeg.org/releases/ffmpeg-6.0.1.tar.gz
    tar -zxvf ffmpeg-6.0.1.tar.gz
    ```

2. 创建编译和安装目录。

    ```shell
    mkdir -p /home/ffmpeg-6.0.1/build
    mkdir -p /home/ffmpeg-6.0.1/install
    ```

3. 配置编译参数。相关参数的解释说明如下表所示。

    ```shell
    export PKG_CONFIG_PATH=/home/x265/x265_install/lib/pkgconfig/
    export LD_LIBRARY_PATH=/home/ffmpeg-6.0.1/install/lib/:/home/x265/x265_install/lib/:${LD_LIBRARY_PATH}
    cd /home/ffmpeg-6.0.1/build
    /home/ffmpeg-6.0.1/configure --enable-libx265 --enable-gpl --enable-pthreads --disable-autodetect --enable-static --extra-cflags="-I/home/x265/x265_install/include" --extra-ldflags="-L/home/x265/x265_install/lib -lm -lstdc++" --prefix=/home/ffmpeg-6.0.1/install
    ```

    |参数|说明|
    |--|--|
    |export PKG_CONFIG_PATH|设置环境变量，指定x265的安装位置，以便后续的编译过程可以找到x265的库文件。|
    |export LD_LIBRARY_PATH|设置环境变量，将FFmpeg和x265的库文件目录添加到动态链接库搜索路径中，以便后续的链接过程可以找到这些库文件。|
    |/home/ffmpeg-6.0.1/src/configure|指定FFmpeg源代码目录，并运行其中的configure脚本，用于配置编译选项。|
    |--enable-libx265|开启对libx265的支持，这将使FFmpeg能够编码和解码使用H.265/HEVC格式的视频。|
    |--enable-gpl|开启GPL（General Public License）许可的功能，允许FFmpeg使用一些受GPL许可管辖的库。|
    |--enable-pthreads|开启线程支持，以便在多核处理器上更好地利用并行性能。|
    |--disable-autodetect|关闭自动检测功能，需要手动指定依赖库的路径和选项。|
    |--enable-static|开启静态链接，这将在编译时将依赖的库静态链接到生成的可执行文件中（若开启动态链接则设置为   **--enable-shared**）。|
    |--extra-cflags="-I/home/x265/x265_install/include"|添加额外的C编译参数，指定x265库的头文件路径。|
    |--extra-ldflags="-L/home/x265/x265_install/lib -lm -lstdc++"|添加额外的链接器参数，指定x265库的链接库路径，并链接标准数学库和C++标准库。|
    |--prefix=/home/ffmpeg-6.0.1/install|指定安装目录的前缀，编译完成后将安装到指定目录下。|

4. 编译安装。

    ```shell
    make -j 32
    make install
    ```

5. 进入FFmpeg安装目录。

    ```shell
    cd /home/ffmpeg-6.0.1/install/bin
    ```

6. 查看FFmpeg版本。

    ```shell
    ./ffmpeg
    ```

    出现`ffmpeg version 6.0.1 Copyright (c) 2000-2023 the FFmpeg developers`则表示安装成功。
