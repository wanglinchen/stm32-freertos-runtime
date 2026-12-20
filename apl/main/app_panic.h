/**
 * @file    app_panic.h
 * @brief   panic 现场落盘（osl_panic_hook 的应用层实现）。
 *
 * 分层关系：osl/panic 只定义弱钩子，不知道 EEPROM 的存在；由 apl 覆盖它，
 * 调 bsl_panic 写记录。这样 osl 仍然是"可脱离业务单独编译"的公共底座。
 *
 * 复位策略（APP_PANIC_REBOOT）：
 *   1 = 记录写完后软复位（默认）。理由是 A/B 双槽 + btry 本来就是为
 *       "镜像起不来"设计的：崩 → 复位 → boot 打印现场（last panic）→
 *       累计 btry → 连续 3 次自动回滚到另一槽。留一个死循环在现场反而
 *       拿不到任何信息，还得靠人按复位。
 *   0 = 只记录、保持原来的关中断死循环（调试单个 panic 时用）。
 */
#ifndef APP_PANIC_H
#define APP_PANIC_H

#ifndef APP_PANIC_REBOOT
#define APP_PANIC_REBOOT 1
#endif

/**
 * @brief 把 panic 现场钩子接上（main 里调用一次即可）。
 *
 * 为什么必须显式调用一次：osl 侧给的是**弱符号**，而弱符号会让链接器认为
 * "已经有实现了"，于是 libapl 里的 app_panic.o 根本不会被拉进来——
 * 表现就是 panic 时 EEPROM 里什么都没有。这里提供一个被引用的入口，
 * 强制把本文件拉进链接，强符号才会覆盖弱符号。
 */
void app_panic_init(void);

#endif /* APP_PANIC_H */
