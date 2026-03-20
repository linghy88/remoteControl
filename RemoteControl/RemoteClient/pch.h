// pch.h 完整代码（清空原有内存检测宏，替换为以下内容）
#ifndef PCH_H
#define PCH_H

#include "framework.h"

// ========== 内存泄漏检测核心配置（仅 DEBUG 模式） ==========
#ifdef _DEBUG
    // 1. 映射 CRT 内存分配函数到调试版本（必须）
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>

// 2. 防止 MFC 自带 DEBUG_NEW 冲突（先取消 MFC 宏）
#ifdef new
#undef new
#endif

// 3. 定义 DEBUG_NEW（仅一次，避免重定义）
#ifndef DEBUG_NEW
#define DEBUG_NEW new(_NORMAL_BLOCK, __FILE__, __LINE__)
#endif
#endif

#endif //PCH_H