// 编译管线实现：.rp 输入解析后的对象构建/链接总入口（runModuleProgram）。
// 构建原语见 ObjectBuild.cpp，IR 生成见 Codegen.cpp。

#include "Pipeline.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Backend.h"
#include "Codegen.h"
#include "Module.h"
#include "ObjectBuild.h"

namespace rp::cli {

    int runModuleProgram(const Options& options) {
        namespace fs = std::filesystem;
        rp::modules::System system;
        // M6：优化级与目标三元组进配置/对象键（空目标取后端默认三元组，RP_TARGET 环境变量同效）；
        // 真实代码生成接入前目标只影响键，对象字节不变。
        system.configureKeyDimensions(options.level,
                                      options.target.empty() ? rp::backend::defaultTargetTriple() : options.target);
        system.addArgumentFile(options.input);
        for (const std::string& file : options.files) system.addArgumentFile(file);
        system.resolve();

        const std::vector<fs::path> order = system.linkOrder();
        const fs::path cache = rp::modules::cacheDirectory();
        std::error_code error;
        fs::create_directories(cache, error);
        std::vector<ObjectItem> items;
        for (const fs::path& path : order) {
            items.push_back({path, system.file(path).parsed.stem, cache / (system.cacheKey(path) + ".o"),
                             system.directDepPaths(path),
                             moduleIr(system, system.file(path), path == system.entryFile(),
                                        true)});
        }
        buildCachedObjects(items, resolveJobs(options), options.level);
        std::vector<fs::path> objects;
        for (const ObjectItem& item : items) objects.push_back(item.object);
        rp::backend::link(objects, options.output, options.libraries);
        return 0;
    }
}  // namespace rp::cli
