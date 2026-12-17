# R15 故障学习冻结与安全降级核对

日期：2026-11-11  
对象：工作区 V10.6 candidate07 LCDM 与通用控制路径（板上仍为 V10.5）  
结论：**R15 未通过；有部分 LCDM coast 保护和学习样本筛选，但故障覆盖、冻结一致性及双路电气安全没有闭环验证。**

## 已完成源码核对

- **PWM 失联/输入超时**：LCDM 在样本不 fresh 时调用 `Servo_Adaptive_Update(..., false)` 重置自适应样本种子，并将 H 桥 coast；同一处理路径也应对边沿长期不更新。失联实板测试未重做。
- **ADC 量程异常**：raw ADC ≤30 或 ≥4065 时，LCDM 立即 coast 并返回。2026-11-11 的旧代码未显式清除学习样本种子；2026-11-13 已补清除并做离板检查，2026-11-14 又补故障帧，均尚未上板验证。
- **异常速度/样本**：自适应模块拒绝低速、速度方向不符、速度瞬变、duty 跳变及超过 4ms 的样本间隔；LCDM 观察器把估算速度裁剪在 ±512，但没有发现独立速度故障检测/降级状态。
- **堵转**：`servo_control.c` 通用路径实现 stall timer/coast；LCDM 现场路径并未调用这个通用控制器，LCDM 未见等效堵转检测与安全停机。
- **供电异常**：有 VREFINT/VDD 监控结构和遥测相关字段；本 LCDM 驱动路径未发现以电压异常冻结学习并切入已定义输出状态的完整门控。
- **周期超时**：调度器以 1ms 快环服务，积压四次后重置时间基准并放弃 backlog；没有单独把超周期标记为故障、冻结学习并执行输出降级的路径。
- **H 桥互锁/死区**：普通 LCDM 换向分支先 coast 并等待 dead-time；客户 fixed profile 绕过该 guard。当前源代码逻辑及 PWM 单方向输出不能代替目标板两路波形测量；`HBridge_Brake()` 是 coast。

## 未通过原因与所需协助

- 所列故障类别并非都在同一 LCDM 快环内得到检测、学习冻结和明确安全状态；ADC 异常样本种子已在候选源码中重置，堵转保护主要只存在于通用环路。
- 未进行输入掉线、ADC 越界/突跳、堵转、异常速度、VDD 跌落和控制周期迟滞的逐类注入，也未测两路 H 桥互锁和 dead-time。
- **需要用户协助**：DAPLink 接入并交给 Ubuntu；仿真板接舵机/电位器，可安全限制电流/供电；示波器或逻辑分析仪用于观察两路 H 桥。外部 PWM 信号源不是必需条件，内部 PWM 可触发。

R01–R14 未通过项留待后续统一复核，本轮未重跑。

## 2026-11-13 LCDM ADC 故障学习基准修正

- 修改 `src/app_entry.c`：LCDM ADC 越界早退现在 coast 后调用 `Servo_Adaptive_Update(now_ms, 0, 0, false)`，清除 adaptive learner 的前一速度/占空比/时间种子；同时清零 LCDM observer seed，避免恢复后跨越 ADC 故障两侧配对样本。
- 新增 `tools/verify_r15_adc_fault_reset.py` 源码分支检查 **4/4 通过**：ADC fault coasts、通知 learner sample invalid、重置 observer seed、早退闭环。生产 adaptive learner 既有有效/无效样本回归 **15/15 通过**。证据在 `firmware/evidence/r15_adc_fault_20261113/report.json` 与 `firmware/evidence/r15_adaptive_learner_regression_20261113/`。
- 包含该修正的最新 V10.6SIMB2 构建成功，BIN 18,164B，SHA256 `cfbc4e7abca46f95fe1a4d264aa0478182035b44ce863b33445a0725386107a0`，manifest `build/releases/V10.6SIMB2_R03_R15_20261113/manifest.json`；未下载。
- **R15 仍未通过**：仅补齐 LCDM ADC 越界时 learner seed reset；堵转检测、VDD fault gate、快环超时统一降级、异常速度故障分类、customer profile 换向 guard 及实体双路 H 桥互锁均未完成/未测。无需用户协助做本项离板检查；后续实板需要仿真板、限流电源和双路示波器/逻辑分析仪。

## 2026-11-14 故障遥测完善与离板检查

修改 `src/app_entry.c`：ADC 越界、PWM 失联及 PWM 越界释放早退前发布零 duty 状态帧，事件分别为19/20/21，ADC无效时清零速度；`tools/update_customer_logic_vsg_compare.py` 增加事件名称。ADC无效帧中的 feedback 字段为无效原始 ADC，用事件标记区分；输入失联帧中的 PWM 值可能是最后一次采样，不代表输入有效。

`tools/r01_host_sim/test_fault_telemetry.py` 抽取实际早退分支，检查低/高 ADC、6次故障计数、learner无效通知、零 duty、错误字段一致、PWM失联/恢复条件和越界释放，离板通过；曲线发布函数和物理波形未做故障注入。方向保护80/120/160µs各17场景、R01 HOLD窄场景、R08 slew 7项与轨迹17项回归通过。Ubuntu内部诊断构建 `build/releases/V10.6SIMB2P160F_FAULT_20261114/` 通过，BIN 19344B、SHA256 `f78511151c91397ace899553581e3ec5ca2957ca5d6ef6132eaf05833cc5b521`，源码manifest一致，保留1536B最小栈，未下载。R15仍缺各类实板故障和H桥波形，整项未通过。

## 2026-11-15 ADC故障路径复跑

- 当前生产LCDM ADC无效早退块再次通过 **4/4**：coast、learner seed失效、LCDM observer seed重置、闭环立即早退。报告/源码哈希见`firmware/evidence/r15_adc_fault_20261115_rerun/report.json`。
- 这是离板源码检查，不增加实体ADC注入或双路H桥波形证据。堵转、异常速度、VDD异常、快环超时的统一冻结降级仍未完成；需要限流电源和双路示波器/逻辑分析仪做板上验证，当前没有用户需执行的按键操作。

## 2026-11-16 TSSOP20 低 VDD 降级补充

- `ADC_Feedback_IsVddBelow()` 仅在VDD样本有效且不超过100ms时判断欠压；无效或过期样本不会误报为测得欠压。欠压保护现同时进入TSSOP20 LCDM诊断路径和正式`Servo_Control_Update1ms()`生产路径：清除learner样本种子、coast、清除HOLD计时、回报`SERVO_STATE_VDD_LOW`；TJC LCDM显示`VDD LOW`。SOP8路径不包含本改动。
- R02 ADC+VDD主机模拟42/42；扩展后的R15 LCDM/生产控制源码检查13/13。历史统一TSSOP20回归为526/526；新增5项生产路径/界面检查见`firmware/evidence/r15_adc_fault_20261116/report.json`，SHA256 `002cf46d1bb5d736e34ce88202974c9430cd17226f181f9a3e740642e968ad18`。
- Ubuntu TSSOP20正式LCDM全量构建已通过：`build/releases/V10.6_TSSOP20_R13_R15_20261116/`，BIN 16,104B，SHA256 `8271acf54e4e42937a91e45511a567ce0ed542c2e7d2f24fe5c6dadf4bdba0b9`；ELF 213,384B，构建产物未下载。
- 欠压阈值目前沿用参数`vdd_warn_drop_mv`，须在实际供电与负载条件下确认不会误停；R15仍未通过。后续实体验证需要仿真板、限流供电，并观察两路H桥输出。

## 2026-11-19 customer profile 换向保护复核

- LCDM customer profile 以固定阶段输出：驱动7ms、反向制动2ms、反向尾段3ms，之后coast。`customer_profile_direct`绕过通用8ms换向死区和slew guard；该路径是为保持参考波形而设计，直接套用8ms死区会吞掉/改变其2ms与3ms阶段，不能当作无影响的安全修补。
- 当前不修改该时序。离板可做的是抽取profile阶段和异常输入早退条件，核对其状态转移；要决定如何兼顾双路互锁与客户波形，仍需对应客户波形映射及目标板双路输出测量。R15整项仍未通过。

## 2026-11-19 Ubuntu force-coast 构建推进

- 首次链接暴露两个源码问题：非诊断配置误调用只在内部步进宏下定义的`lcdm_r01_stage_record()`，已加宏保护；force-coast版本标签被错误嵌套在内部步进条件中，已修正。`--disable-tjc-rx`诊断选项可裁掉不需要的触摸RX，产品默认配置不变。
- 无触摸RX版本已成功链接，BIN 19,416B，临时SHA256=`f80c4186a1fcf857ac33c13e909c553a673819ba322d70f699f9d53b933ae137`；静态RAM `_ebss=0x200005d8`，预留1,536B栈后余40B。该次构建因版本字符串门槛拒绝归档；修正标签后新构建待完成。板未下载、未动作，R15仍未通过。
- 标签调整后构建器本地校验因版本解析正则过窄再次退出；已改为允许`V10.x`后的字母数字诊断后缀。该次在连接Ubuntu前退出，无新构建产物、无板操作；需重新构建确认。
- 后续Ubuntu编译发现移动版本标签时漏闭合内部步进宏，导致LCDM runtime预处理块未闭合；现已补齐条件层级。该次没有下载或动作，修正待重新构建。

## 2026-11-19 调度丢周期即时冻结

- `src/app_entry.c`的LCDM runtime scheduler现于丢弃tick时coast、调用`Servo_Adaptive_Update(..., false)`使学习基准失效，并复位速度/轨迹观察基准、清除未完成的customer profile阶段。修正边界仅覆盖该runtime scheduler检测到的丢周期；未加入未经定义的超时阈值，也未宣称已覆盖所有快环入口。
- 本机尝试用隔离临时目录编译TSSOP20 force-coast + LCDM runtime配置，但本机缺少项目HAL SDK，未能完成编译；无测试运行、无固件下载、无动作验证。R15仍未通过，后续须先在项目Ubuntu工具链构建，再用force-coast板况检查遥测，最后才安排实物故障与双路互锁验证。
- Ubuntu项目构建已可达链接阶段；首次结果报告RAM超出16B、Flash超出244B，以及非诊断构建误引用`lcdm_r01_stage_record()`。现已修正该条件编译调用；新构建待执行，RAM/Flash余量是否仍超限尚未知。无测试、无下载、无动作，R15保持未通过。

## 2026-11-19 调度丢tick降级候选构建与现板检查

- 上述待构建状态已更新：项目Ubuntu工具链构建通过，产物`build/releases/V10.6_TSSOP20_R04_R15_OVERRUN_FORCE_COAST_20261119/`。BIN 19,420B，SHA256=`ff23b26b2851d64c27f85301f8732f1be4334c44be61306464483b52d997e6be`；force-coast开启、触摸RX关闭、无主动运动诊断；未下载。构建只证明源码可编译链接，不证明硬件降级行为。
- 新增故障处理仅针对LCDM runtime scheduler已丢弃tick：coast、学习样本失效、状态BAD并清理observer/trajectory/reverse/customer-profile阶段。尚未覆盖堵转、异常速度分类、所有调度入口或customer profile H桥波形；R15仍未通过。
- 现板只读识别为R25 force-coast，完整20,480B SHA256=`f7c62dd81d97687ff41a93ef1ca51383fbfd9665e8a6d81f09405296a3ac8fa3`，核心Running。与新候选不同，故未把候选写入板上。匹配R25 ELF只读监控52帧：feedback/raw ADC最高4095，四点样本范围分别为3500–4095、3824–4095、4095固定、4095固定；VDD估值3250–3267mV；duty始终0。此数据新增支持R02取值链路调查，不能单独证明同一时刻PA4电压或焊盘状态；详见R02记录及`firmware/evidence/r04_r15_force_coast_readonly_20261119/`。
- 新候选故障降级路径需在force-coast版本下载后才可板上验证；本轮无下载、无动作。后续要完整验收R15仍需按故障类别注入并核对双路H桥波形，需可控限流供电及示波器/逻辑分析仪；眼下没有需要用户按键或输入信号的事项。
- **后续板上状态**：force-coast候选已按under-reset下载并读回验证（20KB整片SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，应用匹配、尾384B保持、Running）。30秒只读窗口120帧、duty=0，scheduler丢tick计数28→28；没有触发新的overrun，因此新增的丢tick故障分支尚未实机覆盖。ADC_LOST状态持续，raw最高4095，不能把此静态结果算作R15通过。当前板force-coast诊断固件，电机动作仍被编译时禁用。
- 后续受控RAM注入：`tools/trigger_r04_dropped_tick_swd.py`只回拨scheduler RAM时间戳20ms；要求force-coast标签、目标Running和初始duty=0，不复位/不写Flash。板上scheduler丢tick由28增至53，单次最大25，overrun上下文由51增至4147；注入后再采5秒/20帧，计数稳定53、duty恒0、核心Running。该项覆盖R04超时分支的执行和零duty软件状态，不证明其他故障路径，也不等于R15整体通过。证据同R04目录。

## 2026-12-15 R04长间隔降级复核

- R04调度器改为最多执行一帧；elapsed>4ms时立即coast、调用`Servo_Adaptive_Update(..., false)`使学习器丢弃跨故障样本基准，并复位LCDM速度/轨迹观察、换向等待和customer阶段状态。其余1–4ms间隔按实际elapsed只执行一次。
- R04纯scheduler回归5/5通过，force-coast/UI压力构建通过；合并R07限幅修复后的候选BIN 18,936B、SHA256=`3c197e010bc66edaf2ee1dd1b80e1de749038c4932b1f337b9a774f904f1865f`，未下载。详见`docs/r04_validation_20261110.md`。
- 这只补强runtime scheduler长间隔分支的学习冻结和coast；堵转、异常速度、VDD阈值现场有效性、customer profile双桥互锁及实体故障注入仍缺。当前板R413C idle/coast，R15仍未通过。

## 2026-12-15 故障遥测回归修复与复跑

- `tools/r01_host_sim/test_fault_telemetry.py`此前提取生产早退分支时，测试桩的`lcdm_servo_customer_profile_clear`仍为无参数定义；生产函数现要求`uint8_t reason`，导致测试编译失败。已修正测试桩签名并重跑：ADC低/高越界、失联、PWM范围释放的故障遥测回归通过。
- TSSOP20 ADC/VDD故障路径源码检查再次13/13通过，覆盖ADC/VDD异常coast、learner seed失效、错误状态/事件发布和立即早退。结果见`firmware/evidence/r15_review_20261215/`；修改后测试脚本SHA256=`02f009d9312ad800227da539fad67d194e48d60c7c4e25356f5cb6d55638ed38`。
- 这次修复只恢复测试桩与现行接口的一致性，不改固件。未构建、下载或进行动作。R15仍缺堵转/异常速度/周期故障的统一降级、欠压实板注入和双路桥互锁/死区波形，整项未通过。

## 2026-12-16 离板复跑

- TSSOP20 LCDM与正式generic路径ADC/VDD故障源码检查13/13通过；fault telemetry检查通过。汇总见`firmware/evidence/host_recheck_20261216/report.json`。欠压注入、堵转和实际桥脚安全时序仍需硬件验证。

## 2026-12-16 production阶段器欠压取消回归

- 扩展正式`servo_control.c`阶段器host harness，使用`BOARD_TSSOP20_DEBUG_PINS=1`编译真实VDD-low早退分支，并加入`ADC_Feedback_IsVddBelow()`注入桩。已活动的production motion phase遇到VDD-low时报告`SERVO_STATE_VDD_LOW`并立即coast；VDD恢复后不会接续先前阶段，必须出现新的有效命令边沿才重新布防。
- C99、C11、C99+UBSan、C11+UBSan各28/28，共112/112；原默认宏关闭速度回归仍20/20。报告与结果见`firmware/evidence/r15_production_phase_vdd_guard_20261216/`。该结果是源码注入回归，不是实体电压下降或桥脚波形。
- 本轮没有改生产固件源码、没有新构建或下载；R495B仍是默认关闭的未下载候选，仿真器已拆。R15仍未通过：堵转/异常速度统一故障路径和所有桥臂互锁实体波形未验；须设备恢复后进行欠压及双路桥脚实测。

## 2026-12-17 production换向死区host补测

- 在同一正式控制函数回归中加入`reverse_pause_ms=8`场景：阶段器请求反向制动时，输出先保持0；死区结束后才允许counter-drive。C99/C11及UBSan各30/30，共120/120，覆盖既有阶段器、VDD-low取消及换向软件等待；报告见`firmware/evidence/r10_r15_r16_phase_deadtime_20261217/`。
- 这是控制状态/注入反馈回归，不测MCU引脚和H桥芯片的电气不重叠、死区实际宽度或故障下桥臂态。未构建、下载或动作；R15整项未通过。

## 2026-12-17 阶段超时学习器冻结与候选构建

- `src/servo_control.c`阶段器800ms超时分支现调用`Servo_Adaptive_Update(..., false)`清除跨故障样本基准，复位速度观察种子和HOLD计时，并把故障状态帧目标归到当前反馈、误差归零；H桥保持coast、状态为`STALL_PROTECT`。新增回归断言覆盖学习样本无效及遥测清理。
- production phase综合注入回归132/132（C99、C11及各自UBSan各33/33）；默认宏关闭速度回归20/20；production LCDM opt-in Ubuntu构建R495C通过。BIN 18,548B，SHA256=`1be000b4c9ab39dd13ea14efd31bbce8139dfc6f465da783df78cb41babc1ac5`，应用Flash余1,548B，text/data/BSS=18,424/124/2,308B。证据在`firmware/evidence/r10_r15_r16_phase_timeout_20261217/`及构建目录`build/releases/V10.6_R495C_PRODUCTION_PHASE_TIMEOUT_GUARD_20261217/`。
- 候选未下载，默认功能仍关闭。该回归覆盖软件超时降级，不等于堵转/异常速度全分类、真实欠压/ADC故障注入或实体双桥互锁；R15仍未通过。
- 单独的默认配置production LCDM交叉构建R495D也通过，确认`production_feedback_phase=false`：BIN 17,484B，SHA256=`d5f2bbcb31d76ccd688ad957fa47a46b8ad557727489359c65011fa94746d779`，未下载。构建日志与manifest见`firmware/evidence/r15_default_phase_off_build_20261217/`。

## 2026-12-17 生产ADC贴轨/过期守卫

- 新增`inc/servo_adc_rail_guard.h`并接入TSSOP20 `Servo_Control_Update1ms()`：raw ADC连续3个不同采样批次≤4或≥4091，或样本年龄>4ms，锁存`SERVO_STATE_ADC_FAULT`，coast、令adaptive learner样本无效、清除phase/HOLD状态并把遥测target归当前feedback/error=0。清故障需8个连续有效且非贴轨的新样本，恢复当帧仍coast。普通已记录机械反馈276–3835，未触及上述软件贴轨窗；真实板范围仍须复测。
- 生产反馈注入回归184/184：C99、C11及各自UBSan各46/46；覆盖高/低贴轨三样本触发、样本过期即时触发、学习器冻结、coast、遥测和8样本恢复。默认宏关闭速度回归20/20。证据`firmware/evidence/r15_adc_rail_guard_20261217/`。
- 两种Ubuntu生产构建通过且均未下载：R496A opt-in阶段器BIN 18,748B，SHA256=`9ca8b0aa719d6d4106bb5d730975a42f6a4030764c9d5d42d5fa076bfbf6ef9b`；R496B默认phase关闭BIN 17,764B，SHA256=`29caff3aaf31dbf0c9c2fc7a53195026ce4ea8f8ecea3bf27dd4d0e01ecbcc7a`。证据含manifest/build log。
- R15仍未通过：这是软件注入；无实体传感器开路/短路/贴轨、ADC采样延迟、阈值边界、真实桥脚互锁或电机运动验证。仿真器已拆。

## 2026-12-17 R496C force-coast板上静态核验

- 用户确认仿真器/板从本轮开始即已接通。下载前整片备份`build/board_readback/20261217_pre_r496a/before.bin`：20,480B，SHA256=`0c0a50c8a203741439a68b1fc19f94f2aa4081c2f2985f36021f90664f1e51d1`，识别为`P50 V10.6SIMB2C` force-coast。R496C构建配置`SERVO_HBRIDGE_FORCE_COAST=1`、`production_feedback_phase=false`，BIN 17,672B，SHA256=`3092a6f76530a8a5d0e58b50f11089f8a809455b0c947da57e824b92a09a71ff`；2MHz under-reset下载，未触发运动。
- 写后整片读回`build/board_readback/20261217_r496c_after/before.bin`：20,480B，SHA256=`dec52804c26d7212e6e7113107eb8e8f176cb5633d074413ee510a5500fb549b`；候选应用逐字节匹配，末尾384B与下载前备份一致，SP=`0x20000c00`、PC=`0x080041ed`、core Running。只读SWD 20次静态观测：raw/filtered ADC均为2289，VDD估值3327mV，`s_duty=0`、状态0、core Running，输入无效且无边沿；仅确认force-coast镜像运行和正常静态遥测。
- 可复核报告`firmware/evidence/r15_adc_rail_guard_20261217/board_r496c_static_readback.json`。本次没有注入ADC≤4/≥4091、样本过期或欠压，也没有测实体PA4电压及双路H桥焊盘；故障触发/恢复行为和实体桥臂互锁仍待验证，R15未通过。外部PWM按用户要求留到其他项目结束后。

## 2026-12-17 当前板况更新（R497G受限生产阶段测试后）

- R496C已被R497F（无动作）及R497G固定反馈原点诊断镜像覆盖。当前板R497G整片20,480B SHA256=`9083ddb37e7262aebd1ad87c133ed6e3d0a7dc546757d7c56598bef244a3885f`，应用14,484B匹配、尾384B保持，core Running。受限单次测试已结束：active=0、arm=2、signed duty=0，raw约2306、filtered约2305。测试按raw位移锁存后仍有coast超量；详细过程见R10/R16报告。
- ADC仍为正常量程，未做贴轨/过期/欠压注入；R496C force-coast静态测试不能沿用为当前镜像状态，也不能作为实体故障降级通过。R15未通过；双路实际桥脚波形/互锁仍未测，外部PWM仍留最后。

## 2026-12-17 后续板况（R498C覆盖R497G）

- R498C under-reset写后整片SHA256=`d340de1ef6ff64236fd2f7dcfd317df97d17bc943a9eb86b6186b72c4f88c98d`，14,484B应用匹配、间隙和尾384B保持、core Running；一次受限动作后active=0、duty=0。动作期未发生ADC贴轨或过期事件，未测试R15故障注入；不得据R498C正常量程运行宣称R15通过。真实H桥故障互锁仍待验证，外部PWM留最后。

## 2026-12-17 后续板况（R498D覆盖R498C）

- R498D under-reset写后整片SHA256=`423a76d7de1eff216fbbf47141bf7e09f17ca7029d60fc096f01189aa914b9f3`，应用匹配、尾384B保持、core Running；R01受限步进已结束，active=0、duty=0。没有发生贴轨/过期注入，故R15仍未通过，外部PWM继续最后。

## 2026-12-17 R499B生产ADC故障SWD注入

- 为实测正式`Servo_Control_Update1ms()` ADC贴轨/样本过期守卫，新增仅在`SERVO_R15_ADC_FAULT_INJECTION=1`构建时存在的RAM覆盖键和值/年龄变量；覆盖仅影响ADC读数，未改变生产故障判定逻辑。`tools/build_v10_ubuntu.py`新增受限构建参数，要求LCDM production + force-coast；`Makefile`拒绝在非production或非force-coast配置启用注入。涉及`Makefile`、`inc/adc_feedback.h`、`src/adc_feedback.c`、`tools/build_v10_ubuntu.py`、`tools/trigger_r15_adc_guard_swd.py`。
- 首次构建因Makefile未把新变量转成编译宏而被构建器拒绝归档；加入显式宏映射与安全配置检查后R499B构建通过。板上脚本首轮在写入注入键前因pyOCD拒绝未对齐32位读取退出；下轮发现ELF启用short-enum，脚本已改为按真实字节布局读取状态/桥状态及`motor_duty`。高轨失败分支会清除注入键。上述失败均未驱动电机；第二轮首个注入周期触发后保持强制coast。
- R499B BIN 17,712B，SHA256=`764c7fc42ddb5450633666a178c5a6375ca0007f31f4d806590092737e610d68`；ELF SHA256=`4fe24dcb762c6454538aa0a777e0036409927254af3b66384928e94f9617d583`。下载前板R498D全片20,480B SHA256=`423a76d7de1eff216fbbf47141bf7e09f17ca7029d60fc096f01189aa914b9f3`；2MHz under-reset后全片SHA256=`26422599ec81d4bd1eedfe7d2fc3ac04d76864f4981daf7b23afd702f860c71f`，17,712B应用逐字节匹配、余下2,768B与下载前相同，SP=`0x20000c00`、PC=`0x08004215`、core Running。manifest注明force-coast和注入宏，未启用运动诊断。
- SWD注入结果：初始raw=2328、NO_SIGNAL、bridge duty=0；raw=4095和raw=0分别触发`ADC_FAULT(5)`；raw=2000且样本年龄13ms仍保持故障；正常新样本后恢复至NO_SIGNAL。全部阶段motor duty=0、bridge duty=0、bridge state=COAST；结束raw=2329、注入键清零、core Running。主报告=`firmware/evidence/r15_adc_rail_guard_20261217/board_r499b_adc_injection_full.json`，SHA256=`bf69859d8c84dfd24f38ef165876c00e4fe8aa08deea94c6b447af5b60fe38a6`；先前高轨/过期/恢复报告仍保留为`board_r499b_adc_injection.json`。这是板上真实控制代码的SWD RAM数据注入，不是PA4电气开短路、实体欠压或阈值精度测量；force-coast构建也不能证明H桥焊盘互锁/死区波形。R15整项仍未通过；堵转/异常速度及电气桥臂实测待做，外部PWM留到最后。
- 同一force-coast R499B上追加无PWM输入静止观察：在raw/feedback约2327–2328、`input_valid=false`条件下连续16次SWD状态快照（约1.7s窗口）均为`NO_SIGNAL`、motor duty=0、bridge duty=0、bridge state=COAST；结束核心Running、注入键为0。脚本`tools/trigger_r15_adc_guard_swd.py`现记录短枚举真实字段布局，并确保正常及异常退出时均清注入键。最终回归报告=`firmware/evidence/r15_adc_rail_guard_20261217/board_r499b_fault_suite.json`，SHA256=`3595b1e5a198378d7d242c532c2d7cc47e56f1fe3412e5423d5120e1bf68ea82`。这是没有输入信号时的失联安全静止检查，不驱动或注入PWM，也不等同外部PWM输入功能验收；R15仍缺实体故障电气测试及桥脚波形。

## 2026-12-17 仿真器重连后的只读复核

- 用户确认仿真板已重新接通后，用已验证Ubuntu DAPLink attach路径只读整片Flash：20,480B SHA256仍为`26422599ec81d4bd1eedfe7d2fc3ac04d76864f4981daf7b23afd702f860c71f`，与R499B下载后读回完全一致。UID=`070000011a5a5cc500000000000c00b6a5a5a5a597969908`；日志/读回`build/board_readback/20261217_r499b_reconnect_read/`。
- 使用匹配R499B ELF做3帧只读RAM快照，跨1.412秒core始终`State.RUNNING`，反馈2328–2329、filtered 2328、VDD估值3333–3336mV、状态NO_SIGNAL、signed duty峰值0、桥导通计数无变化；未复位、未写Flash、未触发动作。原始帧=`firmware/evidence/r15_adc_rail_guard_20261217/r499b_reconnect_live_frames.jsonl`，SHA256=`6edeee7eef5d5b52d42ce5821d593fc3171737203bda2f29f230072119c28cda`；整片报告=`build/board_readback/20261217_r499b_reconnect_read/report.json`，SHA256=`014af72c3c636ad0a04e3421a5dd9f8cbdc283429c404fcbf793a0a38fe0dc3f`。该短窗只复核当前安全静止状态，不替代独立电压/角度或动态负载测量。

## 2026-12-17 后续板况（R500B覆盖R499B）

- R499B force-coast整片备份后已下载R500B production-loop显式布防镜像。当前整片20,480B SHA256=`467f00d7c2b3af7f24d8964db44e876d2481311048079656ede51dff5c8aa7cd`；应用匹配，core Running。R500B一次内部20µs步进后position lock停机，之后stop/coast复核active=0、duty=0。R499B的ADC故障注入及无输入静止结果仍是历史验证，但其force-coast镜像不再是当前板。新镜像记录见`docs/r01_validation_20261110.md`、`docs/r10_validation_20261111.md`及`build/board_readback/20261217_r500b_single20_after_flash/`。
