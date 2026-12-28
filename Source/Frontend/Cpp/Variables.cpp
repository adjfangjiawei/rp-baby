// 变量声明跨文件面：只绑定函数体内局部变量语句（DeclSemi/ColonEq/Assign），
// 回填 VarStmt 的 binding 组字段供 Codegen 生成局部槽存取。
// 全局域变量声明、global/shared/extern 形态与导入变量绑定已删除（Parser 拒绝）。
// 内容哈希混合（hashVariableRecords）供 CacheKey.cpp。
#include "ModuleInternal.h"

#include <unordered_map>
#include <unordered_set>

namespace rp::modules {

    uint64_t hashVariableRecords(uint64_t hash, const ParsedFile& parsed) {
        // 只混源形态字段（解析产物），不混绑定回填组（接口命中恢复后绑定重算，键须与解析路径一致）。
        std::string number;
        for (const VarStmt& stmt : parsed.variables) {
            hash = fnvMix(hash, "variable ");
            hash = fnvMix(hash, stmt.segment);
            hash = fnvMix(hash, " ");
            number.clear(); appendUint(number, (uint64_t)(stmt.enclosingFunc + 1)); hash = fnvMix(hash, number);
            hash = fnvMix(hash, ":");
            number.clear(); appendUint(number, (uint64_t)stmt.blockId); hash = fnvMix(hash, number);
            hash = fnvMix(hash, ":");
            number.clear(); appendUint(number, (uint64_t)(uint8_t)stmt.form); hash = fnvMix(hash, number);
            hash = fnvMix(hash, ":");
            number.clear(); appendUint(number, (uint64_t)(uint8_t)stmt.valueKind); hash = fnvMix(hash, number);
            hash = fnvMix(hash, stmt.exported ? ":1:" : ":0:");
            number.clear(); appendUint(number, (uint64_t)(stmt.nameImplicit ? 8u : 0u)); hash = fnvMix(hash, number);
            hash = fnvMix(hash, ":");
            hash = fnvMix(hash, ":");
            for (size_t pi = 0; pi < stmt.lhsParts.size(); ++pi) {  // 逐段混合与 joinParts 整串混合字节流逐字一致，免每语句两次拼串分配
                if (pi) hash = fnvMix(hash, ".");
                hash = fnvMix(hash, stmt.lhsParts[pi]);
            }
            hash = fnvMix(hash, ":");
            for (size_t pi = 0; pi < stmt.valueParts.size(); ++pi) {
                if (pi) hash = fnvMix(hash, ".");
                hash = fnvMix(hash, stmt.valueParts[pi]);
            }
            hash = fnvMix(hash, " ");
            number.clear(); appendUint(number, (uint64_t)stmt.location.line); hash = fnvMix(hash, number);
            hash = fnvMix(hash, ":");
            number.clear(); appendUint(number, (uint64_t)stmt.location.col); hash = fnvMix(hash, number);
            hash = fnvMix(hash, "\n");
        }
        return hash;
    }

    void System::resolveVariables() {
        size_t totalVars = 0;
        for (const auto& path : filePaths_) totalVars += resolvedFiles.at(path).parsed.variables.size();
        if (totalVars == 0) return;

        for (const auto& path : filePaths_) {
            ParsedFile& pf = resolvedFiles.at(path).parsed;
            // 本文件每函数的局部变量名集合（声明与赋值先写者均算已声明，槽位在 Codegen 按名分配）
            std::unordered_map<int, std::unordered_set<std::string>> declaredByFunc;
            for (const VarStmt& stmt : pf.variables) {
                if (stmt.form == VarForm::ImportBind || stmt.enclosingFunc < 0 || stmt.lhsParts.size() != 1) continue;
                declaredByFunc[stmt.enclosingFunc].insert(stmt.name);
            }
            for (VarStmt& stmt : pf.variables) {
                if (stmt.form == VarForm::ImportBind) {
                    stmt.binding = VarBinding::Unresolved;  // 导入登记占位，不绑变量单元
                    continue;
                }
                if (stmt.enclosingFunc < 0) throw Error(stmt.location, "全局域只能写定义，不能写变量声明");
                if (stmt.lhsParts.size() != 1) throw Error(stmt.location, "变量声明只能写简单变量名");
                stmt.binding = VarBinding::Local;
                stmt.cellName = stmt.name;
                if (stmt.valueKind == VarValueKind::Ref) {
                    const std::string& refName = stmt.valueParts.back();
                    const auto dit = declaredByFunc.find(stmt.enclosingFunc);
                    if (stmt.valueParts.size() != 1 || dit == declaredByFunc.end() || !dit->second.count(refName))
                        throw Error(stmt.location, "变量 '" + refName + "' 没有声明");
                    stmt.valueBinding = VarBinding::Local;
                    stmt.valueCellName = refName;
                }
            }
        }
    }

}  // namespace rp::modules
