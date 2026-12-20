/**
 * @file    osl_log.h
 * @brief   OSL 层日志接口：复用 HAL 的等级与写口，只补自己的二级标签。
 *
 * 分层约定（与 hal_log.h 一致）：
 *   - 等级只有一份，存放在 hal 层（hal_log_level()），osl 直接查；
 *   - 写口由 bsl 在串口就绪后注册（hal_log_set_writer），未注册前静默；
 *   - 二级标签等于文件所在的二级目录：core / panic / vendor。
 */
#ifndef OSL_LOG_H
#define OSL_LOG_H

#include "hal_log.h"

#define OSL_LOG_SUB_CORE   "core"
#define OSL_LOG_SUB_PANIC  "panic"
#define OSL_LOG_SUB_VENDOR "vendor"

#define OSL_LOG_CRITICAL(mod, msg) HAL_LOG_CRITICAL(mod, msg)
#define OSL_LOG_ERROR(mod, msg)    HAL_LOG_ERROR(mod, msg)
#define OSL_LOG_WARN(mod, msg)     HAL_LOG_WARN(mod, msg)
#define OSL_LOG_INFO(mod, msg)     HAL_LOG_INFO(mod, msg)
#define OSL_LOG_DEBUG(mod, msg)    HAL_LOG_DEBUG(mod, msg)

#endif /* OSL_LOG_H */
