#pragma once
// 版本号单一来源：CMakeLists.txt 的 project(DawTools VERSION x.y.z) 通过 DAWTOOLS_VERSION 编译宏注入；
// 未注入时（例如被其他目标单独包含）回退为开发占位。界面版本标签、getApplicationVersion()、studioVersion 都读这里。
#ifndef DAWTOOLS_VERSION
#define DAWTOOLS_VERSION "0.0.0-dev"
#endif
inline constexpr const char* kAppVersion = DAWTOOLS_VERSION;