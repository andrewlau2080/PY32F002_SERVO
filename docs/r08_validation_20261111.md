# R08 运动轨迹连续性核对

更新：2026-11-13  
对象：工作区 V10.6 LCDM 控制路径；板上仍为 V10.5  
结论：**连续参考轨迹已实现，离板边界测试与构建通过；R08 整体仍未通过，等待实机行程与波形验证。**

## 后续更新：普通输出时间归一

普通分支的输出上升变化率已按 fast loop 的实际 HAL tick 差计算；同 tick 不增加输出，延迟超过 4ms 时最多按 4ms 计算。减小同方向 duty 和故障停机仍立即执行。`tools/r08_host_sim/test_slew.py` 对实际函数的同 tick、1/4ms、双向换向及立即减小做 7 项检查通过；原轨迹 17/17 和 R01 HOLD 窄场景回归通过。此检查不覆盖完整调度器或物理波形。客户固定 profile 仍绕过普通 slew。Ubuntu 内部小步构建 `build/releases/V10.6_R08_SLEW_20261113/` 为 18,664B，BIN SHA256 `def2c18edc5dc74cff7590d129bef266014291e9a75758412e75c0c7b61f8fa3`，未下载。

## 源码核对

此前每周期重置轨迹位置/速度的问题已修复。`inc/lcdm_trajectory.h` 使用 HAL tick 差推进 Q4 位置和速度；速度受参数上限约束，速度变化受加速度参数和经过时间约束，超过 4ms 的调度间隔会从实际反馈重建基准。普通闭环速度环读取轨迹速度，位置修正读取轨迹位置误差。客户固定 profile 分支仍保留既有固定波形策略，不经过该普通轨迹规划器。

普通分支仍有最大 duty 限制、接近目标 duty 软上限、输出 slew 和反向 coast dead-time；slew 已按真实经过时间归一。客户固定 profile 分支仍以固定时长和 duty 执行 drive/brake/tail/coast，绕过普通分支的 duty slew。

## 2026-11-13 离板验证

- `tools/r08_host_sim/run_lcdm_trajectory_test.py`：17/17 通过。覆盖同 tick 不推进、1ms/4ms 加速度边界、最大速度、逐步到位时的加速度连续性、反向变化边界，以及超过 4ms 后按测量位置重建。
- Ubuntu 内部小步诊断构建成功，Flash BIN 18,704 B，SHA256 `d6b8ea05354b0d48e6bc1cffcbe7e149660320b531dc22e995ea38d310561a45`；manifest 标记 `built=true`、`flashed=false`。构建仍有上游 HAL 未使用参数 warning。
- 最终测试结果与源哈希见 `firmware/evidence/r08_trajectory_20261113_final/`；固件产物见 `build/releases/V10.6_R08_20261113/`。早期端点检查发现最后一步速度清零越过加速度限值，已修正离散制动裕量；早期失败结果保存在 `firmware/evidence/r08_trajectory_20261113_recheck/`。

## 未通过原因与限制

- 当前已有离板代码和构建证据，但没有实际马达、电位器闭环证据，不能证明各行程的运动质量。
- 普通 duty slew 已有局部时间归一检查；客户固定 profile 仍绕过普通轨迹和 slew，完整调度器和输出波形尚未验收。
- 板上仍为 V10.5，本次 V10.6 内部小步固件未下载；没有本版同步波形、起动/行程时间、短行程冲击或反向曲线。

## 后续需要的协助

- 当前没有需要用户立即操作的事项；方向沿用用户此前定论。R08实测需在同版固件下同步采集轨迹、输出和反馈，核验运动曲线。
- 后续板测需要 DAPLink 接入 Ubuntu、机构可观察且行程安全；采用此前确认的驱动/电位器方向映射。
- 安全门槛解除后用内部 PWM 覆盖低→中→高及短行程，同步采集命令、反馈、轨迹位置/速度、速度估计、signed duty、阶段和时间戳；记录起动/行程时间及反向输出。端点测试留到最后并逐步逼近。

## 2026-12-15 当前测试入口修正

- 当前生产轨迹 helper复跑**17/17通过**，证据`firmware/evidence/r08_review_20261215/trajectory/`。
- 旧`tools/r08_host_sim/test_slew.py`因从`app_entry.c`抽取`lcdm_servo_apply_slew()`而失效；该函数已迁移到`inc/lcdm_output_guard.h`。现将R08 slew检查改为直接编译调用生产输出guard helper，**7/7通过**。完整输出guard C99/C11 + UBSan各**9/9通过**，结果见`firmware/evidence/r08_review_20261215/output_guard/results.txt`。
- 本次只修测试入口，未改运动控制固件、未构建/下载、未驱动机构。R08仍缺当前固件下真实行程、反向运动、输出时序及物理PWM波形，因此整项不通过。

## 2026-12-16 离板复跑

- 生产轨迹helper17/17、output guard slew7/7通过；证据汇总`firmware/evidence/host_recheck_20261216/report.json`。不包含真实机械行程、反向连续性或PWM波形。
