#pragma once

#include "Cli.h"

// 编译管线（rp::cli）：.rp 输入总入口——模块系统解析/求值后，逐模块建缓存对象再链接为可执行程序。
// 对象构建细节在 ObjectBuild.h，模块 IR 生成在 Codegen.h，后端编译/链接在 Backend.h。
namespace rp::cli {

    int runModuleProgram(const Options& options);

}  // namespace rp::cli
