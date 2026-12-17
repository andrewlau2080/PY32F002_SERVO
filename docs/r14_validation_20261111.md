# R14 模型保存资格与掉电保护核对

更新：2026-11-20
对象：工作区 V10.6 Flash model-store 源码；板上已恢复 force-coast V10.6SIMB2C，保存函数未链接进当前固件
结论：**R14仍未通过；已修正保存函数无条件开启全局中断的问题，并扩展主机注入到26/26；安全资格仍只是API布尔值，生产调用、限频和实体掉电测试未完成。**

## 2026-11-19 离板继续核对

- 再次搜索完整TSSOP20源码，确认 `Servo_ModelStore_Save()` 仍没有生产调用；因此不能靠在现有主循环里“打开保存”完成R14。当前API的 `qualified_and_stationary` 是调用者布尔值，无法单独证明运动静稳、ADC/VDD/控制健康、模型置信度/变化资格或保存节流。
- 可安全推进的实现顺序已明确：先定义可信资格快照（健康状态、连续静止时间、候选模型质量/变化、保存间隔），由单一状态机发放一次性提交许可；只有调度器确认H桥coast且处于有界维护窗口时调用双槽写入。当前源码尚未把这些条件统一成可信输入，故本轮不接生产写入调用，避免引入未经回归的Flash擦写路径。
- 现有mock Flash 33/33可覆盖存储槽失败行为，但不覆盖该资格状态机；按项目规则本轮未新增或运行测试、未构建、未下载、未写仿真板Flash。实板掉电/时序仍须保留到实现及离板审查后。

## 2026-11-20 生产数据来源审计

- 全工程（不含历史候选/证据）检索确认：`ServoLearnedModel` 目前只在model-store中声明/读写，在host mock里构造；生产 `app_entry.c` / `servo_adaptive.c` 没有把在线学习状态组装成待保存模型的builder，也没有任何生产Save调用。因此不能只补一个“静止时保存”调用，否则会写入不完整或伪造的模型记录。
- 当前启动参数的`model_id`/`profile_id`默认均为0；生产上下文把电机供电传0以失败关闭。项目电机工作范围已按用户确认统一为4.8–8.4V；旧版参考图标称DC6V，MCU逻辑VDD为3.3V。运行时供电档案尚未接入model-store。自适应模块仍缺足够的成功行程计数、stop error/overshoot/settle统计和生产供电身份映射。
- 当前阶段无需连接仿真器：先设计并接通生产模型快照/统计来源，再实现可审计资格状态机、保存节流与HBridge coast维护窗口，之后做TSSOP20离板构建与回归。只有当这些完成且下载候选经审查后，才需要仿真器验证Flash写入/复位读取；真实断电时序仍需后续板测。
- 本次只做源码检索与记录更新；没有改固件、运行测试、构建、下载或写仿真板Flash。R14继续未通过。

## 已完成源码核对

- `Servo_ModelStore_Save(model, qualified_and_stationary)` 在资格参数为 false 或模型为空时拒绝写入。
- 保存时目标是非活动槽，擦除后写新模型并 CRC 回读验证；只有验证成功后才切换 RAM 中的活动槽指针，因此设计上保留旧槽。
- 全工程没有调用 `Servo_ModelStore_Save()`；目前没有由静止确认、安全指标、模型置信度、用户许可或保存间隔组成的资格判定器，也没有写入频率限制。
- Flash擦除/写入期间仍会关闭全局中断；源码现先保存PRIMASK，并在返回时仅恢复调用前已开启的中断状态，不会把原本关闭的中断提前打开。该修复不缩短Flash busy时段，也没有安排到安全维护窗口或确认马达输出为coast的调度逻辑。
- 未做真实板上断电/写入失败注入、擦写次数测试或 Flash 忙时控制时序测量。主机 HAL 注入不能证明真实掉电时序。

## 2026-11-13 离板故障注入

- 生产 `src/servo_model_store.c` 在 mock Flash HAL 上测试 26/26；资格 false 拒绝、工况身份匹配/拒绝、无上下文初始化失败关闭、页擦除/程序失败报告、失败后旧活动槽保留、CRC 损坏回退和 PRIMASK 状态恢复均通过。最终证据见 `firmware/evidence/r14_model_store_irq_state_20261115/`。
- 这是软件故障返回测试，不包含真实 Flash 中断时序、电源掉电、擦写次数寿命或控制任务阻塞测量。

## 2026-11-15 PRIMASK状态恢复修复

- `Servo_ModelStore_Save()`现在保存调用前PRIMASK，并在所有擦除/写入错误返回及正常返回时恢复原状态。主机mock增加“调用前中断已开/已关”两种情形，双槽模型store总回归26/26通过，报告和源码哈希见`firmware/evidence/r14_model_store_irq_state_20261115/`。
- Ubuntu TSSOP20 force-coast交叉构建通过，BIN 18,812B；未下载。由于生产代码当前没有调用Save，链接垃圾回收会剔除此保存函数，构建成功不代表板上调用链有效。

## 未通过原因与所需协助

- 任意调用者可传入 `true`，函数自身无法核实“模型稳定、静止、安全指标合格、明确允许”；这些条件尚未实现。
- 无保存间隔/变化门槛，无法证明不会高频擦写；host HAL 结果也不能代替实物掉电注入。
- 双槽保留旧记录仅有源码设计依据，尚无硬件故障注入和参数页读回证据。
- 没有生产资格状态机、最小保存间隔/变化阈值或coast安全窗口。当前函数仍接收调用者提供的`qualified_and_stationary`布尔值。
- **需要用户协助**：实板验证需 DAPLink 接入并连至 Ubuntu；我会先备份 Flash，再测试保存中断电/失败及旧槽恢复。无需用户提供额外信号源。

R01–R13 未通过项留待后续统一复核，本轮未重跑。

## 2026-11-16 保存API输入约束补充

- 保存函数除调用者`qualified_and_stationary`外，现在还拒绝model identity、calibration fingerprint、motor supply、confidence、学习样本和成功运动计数缺失的模型；这是记录自检，不代表完成了运行时资格状态机。
- 生产双槽mock Flash回归33/33；报告`firmware/evidence/r13_model_save_quality_20261116/report.json`。当前源码TSSOP20生产构建`build/releases/V10.6_TSSOP20_R13_R15_20261116/`通过，但Save仍无生产调用且被链接器裁掉。
- R14仍未通过：安全静止窗口、保存节流/变化门槛、生产调用和实体掉电注入尚未实现/验证。

## 2026-11-19 离板调用资格复核

- 生产启动上下文把预期电机供电传入0，且默认model/profile ID均为0；这会让旧模型加载保持fail-closed。当前VREFINT不能替代已确认的电机供电身份。
- `Servo_ModelStore_Save()`没有生产调用；仅传入布尔`qualified_and_stationary`并不足以形成可审计的资格证明。自动调用前还缺稳定静止时间、控制/ADC/VDD健康状态、模型置信度与变化门槛、最小保存间隔，以及有界的维护窗口。未启用自动保存，也未写Flash。
- 代码可继续实现fail-closed的资格状态机和节流逻辑；完成后仍需实板备份、写入/回读、复位及故障注入。Flash操作期间的真实控制时序不可由主机模拟替代。

## 2026-11-20 电源资料纠正

- 用户指出项目已有电路图。复核确认确有旧版控制板原理图及舵机参数表；此前将“无电机电源资料”表述成事实是错误的，已更正。旧版图明确区分DC6V电机/H桥电源与ME6209产生的3.3V逻辑VDD；项目统一电机工作范围现按用户确认记为4.8–8.4V。
- 这些资料给出了可靠的设计参考，不足以单独证明当前PY32 TSSOP20仿真板沿用同一电路版本/测点。R14/R21当前固件供电身份仍fail-closed为0；MCU VREFINT/VDD不可替代DC6V电机电源身份。需对照当前板号/走线确认适用关系后再落身份映射。此次仅更正文档，无构建、下载或板上操作。

## 2026-12-15 R14当前存储层回归复核

- 通过R13共用的当前生产双槽store mock Flash故障注入33/33；证据`firmware/evidence/r13_review_20261215/model_store/report.json`，SHA256=`bbef6da1690ed8ccaa6eeb6afcc1766815154d157727944a99d9c8dac4e98c67`。覆盖资格false、擦写失败、旧槽保留和PRIMASK恢复。
- 这不覆盖保存资格状态机、最小保存间隔、coast维护窗口、实体Flash忙时或掉电。全工程仍无`Servo_ModelStore_Save()`生产调用；本轮未写Flash、未构建或下载。R14未通过，禁止把API布尔值当作可信运行时资格。

## 2026-12-16 mock Flash复跑

- 共用双槽store mock Flash 33/33通过，覆盖资格拒绝、擦写失败保留旧槽与PRIMASK恢复；报告`firmware/evidence/host_recheck_20261216/report.json`。该结果不覆盖资格状态机、节流、coast维护窗口或实体Flash忙时/掉电。

## 2026-12-17 持久化生产上下文阻塞复核

- 当前源码仍将`Servo_Params_Init()`的`model_id`与`profile_id`初始化为0；`app_model_store_init_context()`把`expected_motor_supply_mv`固定传0。`src/servo_model_store.c::model_matches_context()`对上述任一零值拒绝加载，因此当前系统不会误用身份未知的旧模型。
- 生产在线学习结果也没有组装为完整`ServoLearnedModel`的builder或Save调用；保存API的调用者布尔值仍不能替代安全资格状态机。即使补上RAM静止计时，在未知设备身份/真实马达供电下也不能可靠建档或安全保存。
- 因而不虚构型号、profile或供电身份，也不添加自动Flash写入。R14/R21共用阻塞项是：为实际板型和负载定义可追溯身份、从可靠来源获得电机供电身份，再实现候选模型汇总、可信资格、变化门槛/节流和coast维护窗口。用户已确认DAPLink/仿真板当前接通；因此硬件连接不再是阻塞，但production Save调用和资格快照尚未实现，现阶段没有可安全执行的板上Flash保存/掉电测试。R14仍未通过。

## 2026-12-17 独立保存资格策略离板原型

- 新增`inc/servo_model_save_guard.h`，用连续有效输入/反馈/VDD、无fault、零signed-duty、桥已coast和maintenance window累计连续静止时间；采样间隔上限4ms、相邻反馈变化上限1ADC、静止1,000ms后还需一次新的显式许可边沿。候选需满足非零工况身份、置信度≥600、运动样本≥16、制动样本≥8、成功运动≥3及正反模型参数有效；每次启动最多发放一次保存许可，活动模型仅接受同身份且置信度/停车误差/过冲/settle有规定幅度改善的候选。
- 策略边界和tick回绕等主机回归27/27；C99/C11及UBSan共108/108，报告`firmware/evidence/r14_save_guard_policy_20261217/report.json`。
- **重要限制**：这是独立策略原型，尚未接入production `Servo_Control_Update1ms()`、可信模型快照builder或`Servo_ModelStore_Save()`；evidence flags目前需调用方提供。没有写Flash，没有验证资格值的实物来源，也没有实板掉电/维护窗口时序。因此R14仍未通过，不能启用自动保存。阈值是软件首版策略值，需在正式集成前结合实际模型数据审查。
