# R04 快速环响应与 HOLD 监测验证记录

日期：2026-11-10；续记：2026-11-15  
对象：V10.5历史实板稀疏HOLD轨迹及V10.6 R04 force-coast scheduler诊断候选  
结论：**R04 未通过。** 现有记录只证明长时间平均发布约 1 kHz；命令到占空比延迟、逐周期时序和 UI 压力影响尚无证据。

## 已完成的核对

- 重跑 `tools/analyze_r04_hold_trace.py` 分析 V10.5 现场轨迹：430 个帧序号和误差一致、采样时为 HOLD 的帧；429 个相邻区间内推算发布 49,904 次，覆盖 49,904 ms，平均 **1000.0 次/秒**。复核报告：`firmware/evidence/r04_current_recheck_20261110/report.json`。
- 稀疏采样帧间距 **82–307 ms**（中位数 103 ms），不能推断这些区间内每个控制周期的抖动、漏周期或中间状态。采集时无受控指令跳变，不能测命令到 duty 延迟。原始轨迹及首轮分析见 `firmware/releases/v10.5/r01_validation_20261110/field03/trace.csv` 和 `firmware/evidence/r04_hold_20261110/`。
- 源码中 `lcdm_runtime_service_motor_control()` 以 1 ms 为调度条件调用 fast loop；它在 UI 主循环和带控制的等待函数中被调用。若积压达到 4 次，会把调度基准重置为当前 tick，丢弃更多积压；因此不能仅凭源码声称阻塞期间每周期无遗漏。TJC UART 发送与 UI 重绘的占用影响仍需实测。
- `Servo_Adaptive_Update()` 位于 fast loop 内同步运行；源码核对未显示其中有等待或 Flash 擦写，但这不能证明它、ADC 采样和显示通信在目标板上的最坏执行时间。

## 未通过原因与所需协助

- **未通过原因**：没有逐周期 GPIO/时间戳波形，没有受控命令变化，也没有 UI 更新压力下的命令到 duty 轨迹；已有 SWD 采样间隔过稀。
- **我已完成**：重新核对当前调度源码并复算既有 HOLD 轨迹。无需外部 PWM 发生器，P50 `INTPWM` 可自动触发 1000/2000 µs 变化。
- **当前无需用户立即操作**：DAPLink现已可用，Ubuntu读写链路已验证。本次R04用force-coast固件完成板上观察，不需要用户转动机构。若后续要完成UI压力验收，需要开发板LCDM屏保持连接并可接受连续触摸/翻页；高分辨率逐周期时序还需逻辑分析仪或可读的硬件时序引脚。
- **下一步**：探针可见后读取备份并运行选定 V10.x 固件；用板上高速事件记录或 GPIO 时序标记记录每次控制开始、命令更新时间和 duty 首变时刻，在 HOLD 期间同时记录反馈/模型状态；重复无 UI 操作与连续 LCDM 页面重绘两种工况，分别比较周期、漏周期和最大命令到输出延迟。没有逐周期证据前 R04 保持未通过。

## 2026-11-15 调度积压诊断遥测（离板）

- LCDM runtime UI诊断配置新增 `g_r04_scheduler_overrun_count`、`g_r04_scheduler_dropped_tick_count` 和 `g_r04_scheduler_max_dropped_ticks`。单次服务补跑4周期后若仍有积压，累计记录被跳过的tick；超限次数与最大值饱和于16位，累计丢失tick为32位。调度/控制行为未改变，遥测仅在 `SERVO_ENABLE_LCDM_RUNTIME_UI_TEST` 启用，并接入 `tools/monitor_r01_swd.py` CSV。
- Ubuntu TSSOP20 `--internal-step-test --force-coast` 构建通过，BIN 18,884B，SHA256=`d32efb7846ac982475dcd94ac6a6c593f1402fc1e23af326b198425cfc4b8bf4`；map确认 `_ebss=0x20000600`，恰好保留1536B栈余量；未下载，未触发控制动作。监控脚本 `py_compile` 通过。
- 实板force-coast采集161样本/40.065秒，PWM 1503→1506→回中同步检查通过。首次/末次SWD样本的 scheduler 计数均为 overrun=8、dropped_ticks=30、max_dropped=10，采集窗口未增加；但无法确定此前8次何时发生。序号一致153/161，误差字段一致83/161，实际SWD轮询远慢于请求20ms，因此不是逐周期证据。力桥强制coast，软件请求峰值40不代表实体输出。常规LCDM诊断页150ms刷新运行，未施加连续触摸重绘负载。证据 `firmware/evidence/r04_scheduler_telemetry_20261115/`。
- 代码、构建和这一窗口数据只证明积压可以被观察、该窗口内计数稳定；连续UI重绘对照、准确高分辨率逐周期时序和命令到输出延迟仍缺。**R04仍未通过。**实测后已恢复R5 force-coast，整片20KB回读与下载前一致，SHA256=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`。

## 2026-11-15 连续重绘根因与修复

- 新增自动每250ms重绘P50诊断页的force-coast压力构建。修复前40.078秒/159样本中PWM始终为1503µs，1503→1506→回中序列没有发生；控制帧仍在发布。源码追到 `lcdm_draw_p50()` 每次页面重绘都会调用 `lcdm_reset_pwm_live_cache()`，该函数重置控制状态和内部PWM测试起始tick，导致连续重绘反复重置扫动计时器。
- 修复将 `lcdm_reset_pwm_live_cache()` 移到runtime UI初始化，只在启动和显式切换PWM源时重置；普通页面绘制不再修改控制状态。相同250ms自动重绘压力下，R6 force-coast构建40.127秒/161样本，1503→1506→回中同步检查通过；scheduler上下文/丢失计数在采集窗未增长。此前R3/R5采集定位到累计事件来自等待/UART调用，正常压力窗口期间未继续增长。
- R6 app读回与18,904B BIN逐字节匹配，整片SHA=`89600fe63b3212efd5eaaf69503f06b06012296aae36e3cceef357b343098826`，尾384B保持FF，核心Running。随后R5 force-coast恢复并读回：整片SHA=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`。读回、失败复现和修复后采集见`firmware/evidence/r04_ui_redraw_reset_fix_20261115/`及相邻R3/R5对照目录。
- 这解决了连续页面重绘重置控制状态这一R04源码缺陷，并通过命令更新压力对照；R04仍未整体通过，因为SWD没有逐周期分辨率，也未取得真实PWM命令到H桥引脚输出延迟。

## 2026-11-15 SysTick时序遥测诊断（R8，未通过）

- 为缩小逐周期时序证据缺口，增加仅用于force-coast压力固件的SysTick微秒时间戳、8档循环起始间隔直方图、最大间隔、最大fast-loop执行时间和>1000µs执行计数。额外RAM令日志环从9条减为6条；Ubuntu构建通过，BIN 19,220B，SHA256=`241a84a8588189c59d27ad488721334e4c5936d02c3c3dbe034981fb06b4f7a1`，保留栈断言通过。该计时方式依赖SysTick相位换算，尚未用示波器校准，数据暂作诊断线索。
- R8通过under-reset下载；整片Flash读回SHA256=`92780a0c0826ace603e7bddccccdf91919a41c3c324e8256ee789af5f69ce3f6`，核心Running。40.242秒SWD观察142样本；内部PWM同步校验失败：全部观测帧仍为1503µs，没有观察到上行或回中。计时器累计89,187个间隔样本，直方图最终计数依次为30,246/7,446/5,808/35,055/10,543/108/1/2，最大间隔13,121µs；最大单次fast-loop时间566µs，>1000µs为0，丢失tick累计31。采集CSV/JSON在`firmware/evidence/r04_timing_trace_redraw_fix_20261115/`。
- 这次采集不能用于R04通过结论：PWM扫动未触发，计时直方图显示间隔分布离散且尚未校准，SWD帧也不足以说明每个周期。需继续查清内部PWM启动计时基准/重置来源，并用逻辑分析仪或可读硬件标记校准周期和fast-loop时间。
- 之后使用under-reset恢复已验证的R6 force-coast构建并读回；恢复后整片SHA256=`89600fe63b3212efd5eaaf69503f06b06012296aae36e3cceef357b343098826`，核心Running。当前板上是R6 force-coast，不是R5；没有触发马达输出。

## 2026-11-15 同步触发R04时序采集（R9）

- R8同步失败根因已确认：中心扫动计时从复位启动，先等待30秒；R8监控连接时扫动已经结束，因此帧保持1503µs。R9新增仅限R04 timing-trace诊断的 `g_r04_sweep_start_request`，监控先attach，再写请求；固件以请求时刻重置扫动基准。新Ubuntu force-coast BIN 19,240B，SHA256=`8d8b964cfcea9395154a28803b6d96d207d765cd1fc859b269ee0fe2d1d62c62`，栈断言通过。
- R9 under-reset下载、整片20KB读回通过，读回SHA256=`051b393ea2f30027079df861611dd3d55fc89c60892bb4530f8d90450af1368e`，核心Running。监控器启动触发后采40.037秒/141样本；PWM同步`1503→1504→1505→1506→1505→1504→1503`通过。中心动作软件duty请求峰值40/1000；因为force-coast，不能视为电机实际输出。
- 用窗口起止计数差分：快环计数+39,687，HAL tick +39,688，scheduler丢tick +0，最大单次执行计数从513µs升至578µs，>1000µs执行增量为0。说明这段250ms自动重绘窗口内平均快环约999.97Hz，未观察到累计漏tick；SWD只采141次，不能证明每一个周期的间隔或命令到引脚延迟。
- 子毫秒间隔直方图窗口差分为`<500, 500–899, 900–1100, 1101–1500, 1501–2000, 2001–4000, 4001–10000, >10000µs`：`13674/3464/1664/16435/4424/28/0/0`。分布与预期1ms周期不符，SysTick相位换算尚未校准；最大间隔字段是启动以来最大值，不能归属于本采集窗口。直方图和最大时间不作为验收证据。
- 监控同步命令变化后采到duty 40，PWM变化与下一次250ms SWD抽样间隔不足以精确测延迟；R04仍部分通过而非整体通过。CSV/JSON：`firmware/evidence/r04_timing_trace_armed_20261115/`。采后under-reset恢复R6 force-coast，20KB读回SHA256=`89600fe63b3212efd5eaaf69503f06b06012296aae36e3cceef357b343098826`，核心Running。
- 下一步时序方法：停止依赖未经校准的SysTick子毫秒估算；以PWM硬件更新事件或可读GPIO作示波器/逻辑分析仪基准，或者用独立硬件定时器捕获。当前无须用户即时操作；后续若要测真实H桥输出，必须先完成R01方向/同步安全门槛。

## 2026-11-19 丢周期即时降级源码修正

- LCDM runtime scheduler在4次补跑后若仍丢弃tick，现立即`HBridge_Coast()`，并以无效样本通知adaptive learner；同时清零当前占空比/速度、observer基准和轨迹速度，取消未完成的customer profile阶段，状态置为BAD。该修正只在检测到实际丢弃tick时执行，不改正常周期或客户profile的7/2/3ms波形参数。
- 修改范围是`SERVO_ENABLE_LCDM_RUNTIME_UI_TEST`调度路径；它处理“发现丢周期后的即时安全降级”，不代表已完成所有生产控制路径的超时状态机，也不证明硬件输出波形或时序。
- 本机临时构建因缺少`/opt/py32/PY32F0xx_Firmware` HAL头文件，在编译`src/app_entry.c`时失败；未运行测试、未下载、未触发动作。需在项目规定的Ubuntu工具链环境重建后才能确认编译，再进行force-coast板上诊断。R04仍未通过。
- **Ubuntu构建续记**：使用项目脚本的首次force-coast构建到达链接阶段，报告RAM超出16B、Flash超出244B，并发现`lcdm_r01_stage_record()`在非内部步进配置下仍被无条件调用、而定义受内部步进宏保护。现已将该调用纳入同一宏保护。此修正尚未重建；首次构建结果仅代表修正前源码，新的Ubuntu构建待继续。板未下载、未动作。
- 为当前只读R04诊断新增`tools/build_v10_ubuntu.py --disable-tjc-rx`选项，以移除触摸UART接收及其RAM/Flash占用；默认LCDM和产品构建不变。R04监控由SWD读取，不需要触屏输入。该选项尚待force-coast构建确认，非产品固件配置。
- 加上该选项后Ubuntu已成功完成编译/链接：`text=18,720B, data=696B, bss=2,336B`（linker map显示静态RAM`_ebss=0x200005d8`、栈保留1,536B，剩余40B）；BIN 19,416B，距保留384B后的Flash上限20,096B余680B，临时产物SHA256=`f80c4186a1fcf857ac33c13e909c553a673819ba322d70f699f9d53b933ae137`。但构建脚本的版本字符串门槛未通过：runtime UI页面实际显示`P50 V10.6`，与预期SIMB2C不符。排查发现force-coast标签误被嵌套在`SERVO_ENABLE_INTERNAL_STEP_TEST`内，现已移出该条件；本轮修改后需重新构建、生成完整manifest和哈希。未下载、未运行板上诊断。
- 标签修正后，本机预构建检查再次拒绝运行：构建器版本解析正则只接受裸`V10.6`，不接受诊断后缀。`tools/build_v10_ubuntu.py`已改为提取版本主体并允许后缀；该工具修正及LCDM标签调整需重新构建确认。此失败发生在SSH/Ubuntu步骤之前，没有创建新构建目录或访问仿真板。
- 随后的Ubuntu预处理检查报告LCDM runtime区块未闭合；根因是移动force-coast标签分支时未先闭合内部步进/方向诊断条件。现已补齐`#endif`层级；这项条件边界修正尚待下一次force-coast构建确认。

## 2026-11-19 丢tick故障降级候选与现板只读检查

- `src/app_entry.c`：runtime LCDM调度器发现丢弃tick后立即coast，将状态置BAD，清除自适应学习样本种子、速度/轨迹基准、换向等待和customer profile状态，避免丢时后沿用陈旧控制阶段。`tools/build_v10_ubuntu.py`新增仅诊断可选项`--disable-tjc-rx`，移除触摸接收以满足TSSOP20 RAM/Flash余量；默认产品配置不变。非内部步进构建的stage-record调用也已正确受宏保护。
- Ubuntu工具链force-coast构建成功，标记`P50 V10.6SIMB2C`，未下载：`build/releases/V10.6_TSSOP20_R04_R15_OVERRUN_FORCE_COAST_20261119/`。配置含`SERVO_HBRIDGE_FORCE_COAST=1`、`SERVO_TJC_RX_ENABLE=0`、runtime UI诊断开启；无内部动作序列。BIN 19,420B，SHA256=`ff23b26b2851d64c27f85301f8732f1be4334c44be61306464483b52d997e6be`；ELF SHA256=`996e43f81f9f0ae567945b38312ded9ea0df0e1821f597175455e54489a3b7f9`。Flash保留区384B；构建脚本报告built=true、flashed=false。
- 2026-11-19先做现板全片只读备份，20,480B SHA256=`f7c62dd81d97687ff41a93ef1ca51383fbfd9665e8a6d81f09405296a3ac8fa3`，应用精确匹配`V10.6_TSSOP20_R01_R02_DIAG_FORCE_COAST_20261117_R25` BIN（19,032B，SHA256=`8a2f1154d1313921ff7f04615c5b1630cf41f59c05b6d5780fd68e6a5f1edc6d`），核心Running。使用匹配ELF只读采集20秒，52帧；状态保持Running，duty全为0，PWM维持1503µs，scheduler累计丢tick=31且最大单次=11，首末值不变，说明该20秒窗口未新增丢tick。无触发、无下载、无电机动作。证据及原始CSV/JSON：`firmware/evidence/r04_r15_force_coast_readonly_20261119/`；读回文件见`build/board_readback/20261119_force_coast_diagnostic_read/`。
- 新候选尚未运行时，板仍是R25旧镜像；当时已完成下载前备份，候选的丢tick降级行为需在新镜像运行后验证。子毫秒时序精度、真实H桥引脚延迟仍未测，R04未通过。
- **后续状态更新**：按项目under-reset流程已将该force-coast候选下载。整片读回20,480B，应用19,420B逐字节匹配BIN，384B参数尾区与下载前一致且为全`FF`，整片SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，核心Running。精确ELF attach只读采集30秒/120帧：无触发；PWM恒1500µs、duty恒0；scheduler丢tick累计28、最大单次10，采集窗口首末值不变；核心始终Running。当前帧显示ADC_LOST，raw 3914–4095，错误约−2039…−1964，故这次窗口没有实际制造新的丢tick故障，不能据此验收新降级分支。证据`firmware/evidence/r04_r15_force_coast_readonly_20261119/capture_after.csv[,.json]`，下载读回见`build/board_readback/20261119_overrun_force_coast_after/`。R04仍未通过：逐周期抖动和真实H桥响应未测。
- 为直接覆盖新分支，新增`tools/trigger_r04_dropped_tick_swd.py`（SHA256=`4ab50dc4b16a5b54c0d3c0eafa6d041b4df157c700bab066d09a23fe0ef3fd73`）：只接受`V10.6SIMB2C`精确ELF，在目标Running且软件duty=0时，将scheduler上次时间戳在RAM中回拨20ms；不复位、不写Flash。工具语法/帮助检查通过。板上注入前计数28、最大丢tick 10；注入后计数53、最大丢tick 25、overrun上下文字节由51变4147；说明强制coast候选在该受控条件下进入了丢周期处理分支。注入前后Running且软件duty=0；随后5秒/20帧计数保持53、最大25、duty仍0、状态ADC_LOST。该RAM注入证明分支被执行和桥输出软件请求维持为零，但不校准真实周期，也不替代真实UI负载诱发的时序测试。证据`firmware/evidence/r04_r15_force_coast_readonly_20261119/fault_injection.json`及`capture_after_injection.csv[,.json]`。

## 2026-11-15 窗口计数器清零后的复测（R10）

- 为避免把启动后历史最大值混入本次窗口，R10在监控器arm时清零R04计时直方图、最大值、超时计数和scheduler丢tick统计。TSSOP20 force-coast BIN 19,148B，SHA256=`322ea25a8e3588dd67515fa55ac75583e64d2f6bb38364debbc5ac00f0a7b2302`；Ubuntu构建、栈保护通过。
- R10 under-reset下载和整片20KB读回成功，读回SHA256=`b68f3e82cd67f2bd2e035b9fa3cd69f8d1faccc3ac6da3d51d4da266c8e3af36`，核心Running。attach后arm采集40.231秒/129样本，中心PWM同步1503→1506→回中通过。
- 以首末SWD样本差分：快环间隔计数增加39,907、HAL tick增加39,904；scheduler丢失tick=0，最大执行时间574µs，>1000µs执行=0。快环计数与HAL tick仅差3，支持本窗口约1kHz运行且无累计漏tick。计数器在arm写入后、首个SWD行形成前已运行约250次，因此不把绝对计数直接当作CSV窗口长度。
- 子毫秒直方图仍不可信：窗口档位计数`<500/500–899/900–1100/1101–1500/1501–2000/2001–4000/>4000µs`约为`13889/2843/1845/16815/4480/35/0`，其形状与1ms主循环不一致；最大测得间隔2,519µs也未经独立时间基准校准。不能以此验收逐周期抖动。H桥处于force-coast，实际引脚输出及命令到引脚延迟未测。
- 采后under-reset恢复R6 force-coast并整片读回：SHA256=`89600fe63b3212efd5eaaf69503f06b06012296aae36e3cceef357b343098826`，核心Running。R10 CSV/JSON在`firmware/evidence/r04_timing_trace_window_20261115/`；R04继续保持部分通过。

## 2026-12-15 单帧调度审查及force-coast候选

- 源码审查发现旧runtime调度器在落后1–3ms时会连续补调fast loop；fast loop内部读取的是当前`HAL_GetTick()`，因此连续补调可能共享同一真实tick，形成瞬时输出更新串，而不是按实际时间运行。`src/app_entry.c`现改为每次服务最多调用一次fast loop：1–4ms间隔只按当前真实时间计算一帧；间隔超过4ms则不补播陈旧帧，立即coast并重置速度、轨迹、反向等待和customer-profile状态。新增`inc/lcdm_runtime_scheduler.h`承载无符号elapsed消费逻辑。
- 新增host边界回归：同tick不调度、单tick调度一帧、2/3ms迟到只消费一次并保留实际elapsed、>4ms由调用方触发安全恢复，以及32bit tick回绕；5/5通过。证据`firmware/evidence/r04_review_20261215/scheduler/`。这只覆盖纯时间门控，不是目标板调度/硬件验证。
- force-coast构建首次被版本字符串错误拒绝：`SERVO_ENABLE_INTERNAL_STEP_TEST`分支遮住`SERVO_HBRIDGE_FORCE_COAST`标签。已调整`LCDM_SERVO_FW_TAG`优先级；本次最终Ubuntu build通过，配置含R04 250ms UI redraw stress、R04 timing trace、RX关闭、force-coast；BIN18,932B SHA256=`5261736158025653b6a1a52c18d4692fd912fd5400ae859f8db481b07232d6a1`，manifest `build/releases/V10.6_R04_SINGLE_FRAME_SCHEDULER_B_20261215/manifest.json`，`flashed=false`。第一次构建未生成可验收候选；更正后版本字符串和编译宏均通过构建器核验。
- **R04仍未通过**：未下载候选，未采集实体周期/命令到桥脚延迟；SysTick子毫秒直方图仍未校准。当前板R413C，不是本R04候选；core Running、active0、duty0。下一步需在force-coast候选上核对调度/屏幕压力，再用独立时间基准或逻辑分析仪验证逐周期时序；真实桥输出延迟需在受限驱动条件下单独验收。
# 2026-12-15 R07限幅修复并入后的force-coast重建

- R04候选在R07 `Servo_Adaptive_GetFeedForwardDuty()` fallback限幅修正后重建，避免R04压力候选与当前源码不同步。路径：`build/releases/V10.6_R04_SINGLE_FRAME_SCHEDULER_R07_CLAMP_20261215/`；BIN 18,936B，SHA256=`3c197e010bc66edaf2ee1dd1b80e1de749038c4932b1f337b9a774f904f1865f`。
- manifest确认R04 timing trace、250ms UI redraw stress、`SERVO_HBRIDGE_FORCE_COAST=1`、`built=true`、`flashed=false`。编译通过；未下载、未驱动。当前板仍R413C idle/coast。
- 本次不增加R04板上时基证据；仍需独立时基/逻辑分析仪核验实际服务节奏，压力候选不能代表已完成硬件验收。

## 2026-12-16 板上250ms UI重绘压力复测（R484A，未通过）

- 候选`V10.6_R484A_R04_FC_20261216/`由当前源码构建，BIN 18,936B SHA256=`3c197e010bc66edaf2ee1dd1b80e1de749038c4932b1f337b9a774f904f1865f`；manifest源码哈希与当前源码一致，启用250ms整页重绘压力、R04计时trace、关闭TJC RX及`SERVO_HBRIDGE_FORCE_COAST=1`。下载前整片备份SHA256=`941333cf7f90ae59b9033fe9791974ff80686d0890d542919756c8d632cb441a`；under-reset下载后读回SHA256=`ec1cd95a69385bf17442ab53fdacb7172ca427728783e253d38da5b19ab5f887`，18,936B应用与BIN逐字节匹配，末384B参数区与下载前一致，核心Running。当前板运行R484A force-coast诊断固件。
- attach后触发内部1503→1506→1503µs命令扫描，40.233秒采107个SWD样本，首末核心Running，无SWD读重试/错误；PWM命令扫描同步通过。`control_duty`恒0；诊断软件请求计数增加1,586、请求峰值40，但force-coast表示这不是实桥输出证据。
- UI重绘压力窗口内R04 timing samples=32,226，累计丢tick=7,865，最大单次执行611µs，>1000µs执行=0，最大观测环间隔2,001µs；计数显示此压力下调度明显积压，故R04未通过。实际时基尚未用独立仪器校准；需优化LCD整页重绘占用或建立非阻塞刷新后重测，并用逻辑分析仪核对周期及输出延迟。
- 证据CSV SHA256=`bb4c4aba1218f9e7c9a389f6dcd8413c5d9cf9ebf81dc724440c5123a60f4e65`、JSON SHA256=`bbce76b3e7125efb4904a850b121f99fb5beb3bac938ed267a542da065be8595`，存于`firmware/evidence/r04_ui_stress_20261216/`。本次没有实际H桥动作；未验证实体PWM引脚。
- 随后对同一精确ELF进行一次5ms scheduler lag RAM注入（不复位、不写Flash），运行核心保持Running、control duty=0、force-coast=true；注入后max dropped ticks从1增至11，累计从37,608增至37,637，fault-observed=true。该结果证明超时分支遥测/降级在此镜像下被触发；因UI重绘已造成高基线积压，不把它当作健康时序验收。JSON：`firmware/evidence/r04_ui_stress_20261216/r04_drop_injection_20261216.json`。

## 2026-12-16 常规UI负载对照（R485A，force-coast）

- 为隔离周期整页重绘的成本，构建R485A基线：保持LCDM内部1503→1506→1503扫描、TJC RX关闭及force-coast，关闭`SERVO_R04_UI_REDRAW_STRESS`。BIN 18,624B SHA256=`a23cc8974e726821f8f01406f7343b13773c45d89dbba2fd9d66a6e63ac213c7`。下载前为R484A（整片SHA256=`ec1cd95a69385bf17442ab53fdacb7172ca427728783e253d38da5b19ab5f887`）；under-reset写入R485A后整片SHA256=`a965c12a3d216777f76322f4014e8b2781f928946141fec8ddb5010bb22676c3`，应用匹配BIN、末384B参数区保持、core Running。当前板为R485A force-coast。
- 精确ELF attach采集40.208秒/133样本，首末PWM帧1503µs、扫描峰值1506µs并回中，命令同步通过；SWD读错误0。scheduler丢tick计数由830增至1,280（窗口新增450，约11.2/s），最大单次值为12（窗口起点已经为12），control duty保持0。
- 与R484A每250ms整页重绘窗口新增7,865 tick（约195.5/s）相比，关闭周期重绘后新增丢tick减少约94%。这支持全页绘制/UART阻塞是主要压力来源，但基线仍有积压，且SWD轮询本身及计时器精度未排除。实桥PWM和命令至引脚延迟未测，R04仍未通过。对照CSV SHA256=`b0f0445d2409a730c24a7aab7c5a173c833e64fa0fa97aca66153d29f6b06546`、JSON SHA256=`e1a47bef5681476832f44dc14fe76fc02d3d0a4b39c489ebdaaa0c4c0227149e`，位于`firmware/evidence/r04_ui_baseline_20261216/`。

## 2026-12-16 离板复跑

- elapsed-time scheduler gate主机检查5/5通过；证据`firmware/evidence/host_recheck_20261216/report.json`。这不包含独立硬件时基、真实UI/UART负载或输出延迟测量。

## 2026-12-16 LCD等待调度修复及同条件压力复测（R486A/R488A）

- 根因：LCD等待 helper 在每次fast-loop后又固定忙等1ms；fast-loop执行时间也叠加到调度周期，整页重绘期间因此重复漏tick。`src/app_entry.c`现改为按HAL tick目标等待，并用WFI等下一次中断；LCD启动延时沿用同一策略。进一步把HAL UART发送块从16字节缩至4字节，限制单次串口阻塞时间，命令内容/顺序不变。
- R486A使用tick-aware wait，R488A再加入4字节TX块。R488A host scheduler回归5/5；force-coast构建`V10.6_R488A_R04_TX4_FC_20261216/`通过，BIN 18,920B SHA256=`00053ca336a84122c87ab558e67e56cf0f371492c45757323ac21775066c87ab`；当前`src/app_entry.c` SHA256=`9d9ed44eadd93f6d25d37a34e12f06618eac38fb6e6d244944869843b8c40d9a`。独立量产配置也构建通过，仍为17,424B/SHA256=`71b15562d3a9703639d48b272ca7ea802b10a45df174700cd050cf485a9fe058`；诊断修复未进入产品镜像。
- R485A下载前整片SHA256=`a965c12a3d216777f76322f4014e8b2781f928946141fec8ddb5010bb22676c3`。R488A under-reset下载后整片SHA256=`e36fdde143759e23a966c507700e335ad39b3956b22530942e334e09db08484b`，18,920B应用匹配BIN、末384B保留、核心运行；当前板R488A force-coast。
- R488A同样触发内部1503→1506→1503µs命令扫描，40.342秒/106样本，帧同步通过、SWD错误0、control duty恒0。scheduler丢tick从0增至0，最大丢tick保持0；timing samples=40,236，最大间隔1,203µs，最大fast-loop执行574µs，>1000µs执行0。监控结束时恰处WFI睡眠态，随后只读SWD status确认核心Running。相较R484A压力窗口7,865个新增丢tick，R488A本轮为0，UI压力下调度漏tick问题已修复并通过本镜像实测。
- 数据CSV SHA256=`694d7822538d7b1301e7a7ad0eb0f66949fc6f0462573e694c6501e7029b9ce7`、JSON SHA256=`5c087a431a4a3411869c58e02681a554ef1e511266bbbd99e5496cfc104b86db`，位于`firmware/evidence/r04_ui_stress_r488a_20261216/`。R04剩余独立时基校准和实体桥脚/命令至输出延迟；force-coast不产生实际H桥PWM，电气项仍待验证。

## 2026-12-16 受限内部动作与MCU引脚读回（R489F）

- 为直接观察软件PWM请求到MCU引脚的间隔，在`src/hbridge.c`增加仅motion-phase诊断编译的tick差和首次活动槽GPIO IDR匹配标记；`tools/read_r01_symbols_swd.py`接入相应符号。中间候选因Flash分别超限172B、40B、16B和12B，均未下载；缩小计数宽度并复用已有pad-mismatch字段后，候选`V10.6_R489F_R04_PAD_LATENCY_20261216/`构建通过，BIN 20,044B SHA256=`79dfb178ac4f97ad829dfd75f6e8365e8244bcd8a198d04fd799bc8b2a723b1a`，距离保留尾区上限仅52B。源码SHA256：`src/hbridge.c`=`f36c31d335c05995bf8ea6b984e4405eede279889ca219347c34a6834073186b`；读取工具`tools/read_r01_symbols_swd.py`=`2980fa6ff48fe573e4b832dc95d6ed859c6e3148574722fe1856e9a4b292e772`。
- 下载前R489B整片备份SHA256=`fdc00fa56c73d0d9121fae5e119007b0e32023ab83c6dc5578834494d506503f`。R489F按2MHz under-reset下载并整片回读，20,480B SHA256=`1a79c1f9b180178368882f3d3e19b84856fbdd083d44dacba3a682bb949064be`；20,044B应用逐字节匹配BIN、末384B与下载前一致、核心Running。当前板R489F，不是force-coast。
- 显式arm一次60ms内部PWM运动相位测试：配置180‰上限、10µs命令步、8-count行程保护；起始raw/filtered约2267–2268，目标2286。峰值反馈2276（相对锚点最多+9 count），60ms后结束，exit duty=0、active=0；之后复读core Running、duty=0。首次输出活动槽的请求延迟为1×20µs tick；正向PA6/PB0 pad mismatch标记=0，表示该次MCU IDR读回符合预期电平。PWM活动tick正向370、反向56。该结果量化的是20µs粒度的内部ISR请求到GPIO IDR读回，不是外部仪器测得的边沿时间或驱动器/马达端波形；没有实桥示波器/逻辑分析仪，因此电气边沿仍未验。
- 本窗口scheduler累计35个历史丢tick、最大单次4ms；后续空闲只读复查计数未增加，计数在arm前未清零，故不能归因于这次60ms动作。此前R488A同条件整页UI压力窗口丢tick为0。`src/hbridge.c` SHA256=`f36c31d335c05995bf8ea6b984e4405eede279889ca219347c34a6834073186b`；`tools/read_r01_symbols_swd.py` SHA256=`2980fa6ff48fe573e4b832dc95d6ed859c6e3148574722fe1856e9a4b292e772`。R04仍未整体通过：独立时间基准逐周期校准及实际桥脚波形缺失。证据`firmware/evidence/r04_pad_latency_r489f_20261216/readback.jsonl`和`summary.json`；下载前后读回`build/board_readback/20261216_pre_r489f/`、`post_r489f/`。

## 2026-12-16 SysTick微秒时间戳重复测量（R491A）

- R490C把请求时间和活动槽时间相减后只保留一个值；后续控制阶段的再次输出会覆盖它，出现19.8ms读数，与1000Hz软件PWM周期不符，判为诊断记录歧义，不作为R04结果。R491A改为分别保留请求时刻和首次活动槽时刻的32bit `Board_Micros()` 时间戳，离板按无符号差复算；维持首次输出GPIO IDR mismatch标记。读取工具同时读取`SystemCoreClock`，读回24MHz。
- `V10.6_R491A_R04_TIMESTAMP_20261216/`构建通过，BIN 20,088B SHA256=`c09bc997de9ecab01c122c99e15c7e255265738161d56dce41387797ca072994`，保留区前余8B。`src/hbridge.c` SHA256=`a69638f4c658a43456ddf0128e9f416753f03168cb2b47e979fd25ea0a51852a`；`tools/read_r01_symbols_swd.py` SHA256=`dca4b649331f8d7a50a26d9407e6ed4ae0e0c6709ccbda524faffe3b5eac85cc`。
- 下载前R490C整片SHA256=`988bcb699b6b58a85662c2d8163af424d6c4cc207eaea83d96370f737921f437`。R491A under-reset下载后20,480B整片SHA256=`4949edecf8d0d9a7defe3a57f4d639231073436b1675bf0550eb3115cce0ae32`；20,088B应用匹配BIN、尾384B保留、core Running。当前板R491A。
- 两次同方向受限step的请求→首个HBridge PWM活动槽时间差分别939µs、914µs；PA6/PB0 MCU IDR mismatch均为0。第一轮60ms退出，起点2279、峰值2282、active/duty归零；第二轮49ms进入COAST，起点2285、反馈区间2284–2287、active/duty归零。两次动作均在诊断8-count保护范围内，未触及端点。证据`firmware/evidence/r04_timestamp_r491a_20261216/`（含两次raw JSONL和摘要）。
- 这是两个内部PWM正向受限样本，计时来自MCU的SysTick微秒读数；读数重复性相差25µs。它仍不是独立校准时基，也不显示实际驱动器端电压边沿或完整占空波形。R04保持部分完成，需独立逻辑分析仪/示波器确认SysTick时间误差、双向桥脚与电气输出延迟；R488A的UI重绘压力结果仍为0新增丢tick，当前R491A窗口历史丢tick=35未增长。

## 2026-12-16 反向受限输出读回（R492A）

- 在R491A基线整片SHA256=`4949edecf8d0d9a7defe3a57f4d639231073436b1675bf0550eb3115cce0ae32`上，构建反向内部PWM候选`V10.6_R492A_R04_REVERSE_TIMESTAMP_20261216/`。配置为1500→1490µs、60ms硬截止、180‰上限、8ADC位置保护；BIN 20,088B SHA256=`b5e05daae6db69a3d3df131f5cfe742bbd474c549372d2366de6e4c23694afaa`。`src/hbridge.c`=`a69638f4c658a43456ddf0128e9f416753f03168cb2b47e979fd25ea0a51852a`；微秒读回工具沿用R491A哈希`dca4b649331f8d7a50a26d9407e6ed4ae0e0c6709ccbda524faffe3b5eac85cc`。
- 下载前重新整片备份SHA256=`4949edecf8d0d9a7defe3a57f4d639231073436b1675bf0550eb3115cce0ae32`。2MHz under-reset下载后整片SHA256=`8eb45f9b080c1f5eb59f1e39494c6926a729c317bca3c86851e3303712c95c38`，应用与BIN逐字节匹配、尾384B保持、core Running。当前板R492A。
- 单次显式反向测试以反馈2285ADC为起点、目标2265ADC。首3ms请求duty −180‰，输出guard后最终duty由−80‰升至−180‰；请求到首次活动槽为871µs，反向PA1/PA2首次GPIO IDR mismatch=0。60ms硬截止时反馈2285ADC，测试期间反馈2284–2287ADC；exit active=0、duty=0、core Running，无位置保护锁。此轮只确认MCU IDR与软件反向方向一致，不能证明驱动器端电压、桥死区或负载电流。
- 证据在`firmware/evidence/r04_timestamp_r492a_20261216/`（启用内部命令源、arm事件、汇总及原始符号读回）；写前/写后整片读回见`build/board_readback/20261216_pre_r492a/`和`build/board_readback/20261216_r492a_flash/`。R04仍未整体通过：独立时基校准和实体双向桥脚波形缺失；外部PWM输入仍留最后。

## 2026-12-16 SysTick pending-wrap时间戳修复（R493A候选，未下载）

- 源码检查发现`Board_Micros()`/`Board_MicrosQ4()`读取`HAL_GetTick()`与SysTick递减计数器时，若计数器已重装而SysTick中断尚未执行`HAL_IncTick()`，原实现会漏掉一个毫秒，产生接近1ms的时间戳回退。新增`inc/board_time.h`纯转换helper；快照读取增加SysTick pending位和前后计数器比较，检测pending/wrap后暂时将毫秒基数加一。此修复处理读数一致性，不校准HSI绝对频率。
- `tools/r04_host_sim/test_runtime_scheduler.c`补5个边界用例（pending重装、跨边界单调性、Q4、HAL tick回绕、无效分频）；首轮10项中9项通过，暴露无效分频分支漏计pending毫秒，已修复后10/10通过。日志`firmware/evidence/r04_systick_pending_20261216/`，`git diff --check`通过。
- 涉及源码哈希：`inc/board_time.h`=`23c3e4248df1b657a796aa59e9bfd81d3e09cd56f3719ddab382c37690cad252`；`src/board.c`=`4021ce4ba231d5e7e450dcdf64dc98a59374778d39de6ebf56ba72013e588458`；测试`tools/r04_host_sim/test_runtime_scheduler.c`=`c0d85de94051df6c57826a13f99420c7eb728660bb9772659f7a52c826205111`。Ubuntu force-coast R04 UI压力构建`V10.6_R493A_R04_SYSTICK_PENDING_20261216/`通过，BIN 18,980B，SHA256=`fb0ee60659ac31d9f1edf90f92b5bb840c06c6d66387fe492b012fd0c7182fb2`；manifest标记`built=true, flashed=false`。
- 当前板仍是R492A，整片SHA256=`8eb45f9b080c1f5eb59f1e39494c6926a729c317bca3c86851e3303712c95c38`；R493A尚未下载。R04仍未通过：这只能修复软件快照边界，不能替代独立时基校准、真实驱动器端双向桥脚波形和边沿延迟测量。外部PWM输入验证继续留到最后。

## 2026-12-16 R493A/R494A时间戳复核与force-coast板测

- R493A按2MHz under-reset下载后，20,480B整片读回SHA256=`b05a01fadad558ebac15fce8dfb59be86c68c86f5941d05994d72d978d2e48c6`；18,980B应用与BIN逐字节匹配，尾384B保持，核心Running。R493A后由R494A覆盖。
- 继续源码追踪发现R04 histogram仍使用私有简化`lcdm_r04_time_us()`，绕开`Board_Micros()` pending-wrap修复。现该函数统一调用`Board_Micros()`；`tools/read_r01_symbols_swd.py`新增只读`--r04-timing`，采集scheduler丢tick、执行直方图及最大执行时间。源码哈希：`src/app_entry.c`=`ce1495b21e6d652ca5deb65ab8674cb9b62a80e7e0b3ebd564f23272d12216c1`；`tools/read_r01_symbols_swd.py`=`4109501615f9e3b8f8d9740349ee906e95240ea5f23bb9f55a8fc9b9dbe5d6ae`。R04 host边界/调度回归10/10通过，测试报告含本轮源文件哈希。
- R494A force-coast UI压力候选构建通过，BIN 19,060B，SHA256=`0fc41f5f260e0213b7d096319148f35214371595b0dd2ff783dc2807b5f575ed`。下载前R493A全片SHA256=`b05a01fadad558ebac15fce8dfb59be86c68c86f5941d05994d72d978d2e48c6`；2MHz under-reset写后整片SHA256=`0c0a50c8a203741439a68b1fc19f94f2aa4081c2f2985f36021f90664f1e51d1`，应用匹配BIN、尾384B不变、core Running。当前板R494A，force-coast打开，没有马达输出，未启用外部PWM输入。
- 短间隔只读采样3帧/4.307s：诊断采样计数150,018→154,319（998.51/s），scheduler累计丢tick=38且最大单次4ms在窗口内未增加；最大fast-loop执行616µs、>1000µs次数0。最大loop间隔8946µs及直方图为启动以来累计值，900–1100µs桶已饱和，不能作为本窗口最大抖动证据。首轮20s间隔采样期间出现SWD断开错误且字段不一致（丢tick读成16,777,217）；已排除为验收数据，并以短间隔复采替代。原始数据和摘要见`firmware/evidence/r04_systick_pending_20261216/r494a_live_readonly.jsonl`、`r494a_summary.json`。
- **R04仍未通过**：板测支持窗口内无新增scheduler丢tick、快环执行小于1ms，但计时仍源于MCU SysTick，没有独立频率/逐周期边沿校准；无驱动器端双向H桥波形。当前整片=`0c0a50c8a203741439a68b1fc19f94f2aa4081c2f2985f36021f90664f1e51d1`。外部PWM输入验证继续放最后。
- **独立主机时钟交叉核对（R494A，force-coast）**：只读工具新增`--r04-clock`，每帧只读`uwTick`和`SystemCoreClock`，并在SWD读取前后记录Ubuntu `time.monotonic()`，用两者中点减少读延迟偏差。31帧/31.013s内`uwTick`增加31,003；线性拟合999.6077Hz，约−392ppm；单次SWD读取28.343–33.044ms。核心状态为Running/Sleeping（均非异常），SystemCoreClock读回24MHz。原始记录`firmware/evidence/r04_systick_pending_20261216/r494a_clock_bracketed.jsonl`，摘要`r494a_clock_summary.json`。读取器哈希`tools/read_r01_symbols_swd.py`=`bac3d9c1ba5327d1e2d019847231cec46ddf422edbaade817c4b49e860401d61`；`--r04-clock`与arm/write选项组合拒绝检查通过。该交叉核对支持长期平均频率接近1kHz，但Ubuntu时钟并非可溯源校准器，约1秒采样间隔也不能证明单个SysTick周期抖动。
- 更新后R04状态：长期平均tick频率已有主机独立交叉核对，R494A短窗未新增scheduler丢tick、最大快环执行616µs；仍缺可溯源绝对频率校准、单周期边沿抖动实测及驱动器端双向H桥波形。因此R04继续标为部分通过，外部PWM输入验证继续留最后。

## 2026-12-17 R499B只读SysTick/主机时钟对照

- 用R499B force-coast匹配ELF仅读`uwTick`和`SystemCoreClock`，32帧覆盖32.061s；核心始终Running，24MHz系统时钟读回稳定。Ubuntu monotonic读前/读后中点线性拟合`uwTick`为998.759Hz（约−1241ppm），每次SWD读取27.916–33.021ms。原始逐帧记录`firmware/evidence/r04_systick_pending_20261217/r499b_clock_frames.jsonl` SHA256=`4493163d9cfa931d5d1b10c7f8c9716702c3cee497159231e4fdc90cdc00ebb7`；摘要`r499b_clock_summary.json` SHA256=`bdf3a16279f643a1656b987a86d68e26a4c191b9344c19d728eca9a5131e94e7`。
- 同一MCU/SysTick机制下，较R494A历史观测999.608Hz有小幅差异；该交叉核对只估计长期平均，Ubuntu monotonic并非可溯源校准，不能据此确认绝对误差、单周期抖动或驱动器端延迟。force-coast无电气PWM输出；R04仍未通过以上门槛，外部PWM输入继续最后。
