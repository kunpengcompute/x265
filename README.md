# 项目介绍

x265是一款符合高效率视频编码（HEVC/H.265）标准的开源自由软件及函数库。为了提高在Arm架构设备上的视频编码性能，本仓库x265利用了SVE（一种向量化指令集架构）对标准x265进行性能优化。SVE的特点是可以在不同向量长度的硬件上执行相同的指令，这使得x265可以更好地利用Arm架构的向量化运算能力，加速视频编码过程，提高编码质量和效率。

需要注意的是，SVE优化后的x265版本仅适用于支持Arm SVE指令集的设备，如果您的设备不支持SVE，您将无法使用该版本。如果您的设备是x86架构，可以考虑使用标准的x265版本进行视频编码。

## 特性介绍

采用SVE向量化指令对视频编码算子进行深度优化，充分利用鲲鹏平台向量化指令加速，提升视频编码效率。

## 目录结构

```text
├──build/                           # 构建目录
├──doc/                             # 开源x265文档目录
├──docs/                            # 项目文档目录
│   └── zh/                         # 中文文档目录
|        ├── installation_guide.md  # 安装指南
|        ├── quick_start.md         # 快速入门
|        └── faq.md                 # 常见问题
├──source/                          # 源码目录
├──COPYING                          # 许可证文件
├──README.md                        # 项目说明文档
└──265Version.txt                   # x265版本信息     
```

## 版本说明

| 开源x265版本 | 优化特性说明 |
| ---- |----|
| 3.5 | 提供x265编码SVE向量化优化 |

## 兼容性信息

SVE优化后的x265版本仅适用于支持ARM SVE指令集的设备，如果您的设备不支持SVE，您将无法使用该版本，可以考虑使用标准的x265版本进行视频编码。

## 环境部署

环境部署包括x265的环境配置、编译安装过程，具体请参见[x265安装指南](./docs/zh/installation_guide.md)。

## 快速入门

快速入门包括一个通过FFmpeg调用x265进行视频编码的用例，具体请参见[x265快速入门](./docs/zh/quick_start.md)。

## 常见问题

具体请参见[x265常见问题](./docs/zh/faq.md)。

## 学习文档

[x265官方文档](http://x265.readthedocs.org/en/master/)。

[x265开发者wiki](http://bitbucket.org/multicoreware/x265_git/wiki/)。

## 贡献声明

欢迎大家为社区做贡献，如果使用过程中有任何问题/建议，或者需要反馈特性需求和bug报告，可以提交[Issues](https://gitcode.com/boostkit/x265/issues)联系我们，具体贡献方法可参考[这里](https://gitcode.com/boostkit/community/blob/master/docs/contributor/contributing.md)。同时也欢迎大家在[讨论专区](https://gitcode.com/boostkit/community/discussions)展开讨论交流，感谢您的支持。

## License

本项目采用GPL v2许可证，详见[COPYING](./COPYING)文件。

本项目的文档适用CC-BY 4.0许可证，具体请参见[LICENSE](./docs/zh/LICENSE)文件。
