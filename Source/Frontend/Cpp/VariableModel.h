#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Diag.h"

// 变量声明/赋值记录：Parser 按出现顺序登记进 ParsedFile.variables。
// 只在函数体内登记局部变量语句（DeclSemi `a;` / ColonEq `a:=v` / Assign `a=v`）；
// ImportBind 为导入登记的占位记录，不绑定变量单元。绑定判定在 Variables.cpp
// 只回填 binding（Local/Unresolved）、cellName 与值引用归属，接口不落盘回填组。
namespace rp::modules {

    enum class VarForm : uint8_t { DeclSemi = 0, ColonEq = 1, Assign = 2, ImportBind = 3 };

    // 右值形态：无值（声明语句）/字面量 true/false/none/变量名引用（点分路径）。
    enum class VarValueKind : uint8_t { ImplicitNone = 0, TrueLit = 1, FalseLit = 2, NoneLit = 3, Ref = 4 };

    // 绑定归属（Variables.cpp 解析后回填）：只有函数局部与未绑定。
    enum class VarBinding : uint8_t { Unresolved = 0, Local = 1 };

    struct VarStmt {
        int enclosingFunc = -1;              // 直接所在函数下标（-1 = 顶层，Parser 已拒绝顶层变量语句）
        std::string segment;                 // 所在模块段落全名（空 = 文件顶层段）
        int blockId = 0;                     // 所在模块代码块实例号（本文件内，Parser 分配）
        std::string name;                    // 简单名（点分写入时为末段名）
        std::vector<std::string> lhsParts;   // 完整左值路径（长度 1 = 简单名）
        VarForm form = VarForm::DeclSemi;
        bool exported = false;               // ↑ 标记（导入登记占位用）
        bool nameImplicit = false;           // ImportBind 绑定名未显式写出（as/= 均无），按源路径推导
        VarValueKind valueKind = VarValueKind::ImplicitNone;
        std::vector<std::string> valueParts; // Ref 时的点分路径
        Location location;
        // ---- 解析回填（Variables.cpp，只在内存，接口不落盘此组字段）----
        VarBinding binding = VarBinding::Unresolved;        // 左值归属（Local 或 Unresolved）
        VarBinding valueBinding = VarBinding::Unresolved;   // 右值引用归属
        std::string cellName;                // 局部槽位用的名字（默认回填为 name）
        std::string valueCellName;
    };

}  // namespace rp::modules
