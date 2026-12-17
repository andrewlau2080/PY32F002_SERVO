# R18 六段往返动作核对

日期：2026-11-11  
结论：**通用控制源码简化主机模型六段结果存在；当前 LCDM/候选版本板上重复往返未验，R18 未通过。**

## 已有证据

- `tools/servo_control_host_sim.c` 直接编译生产通用 `src/servo_control.c` / `src/servo_adaptive.c`，执行六段：1000→1500、1500→2000、2000→1500、1500→1000、1000→2000、2000→1000 µs。
- 每段模型结束均进入 HOLD，终点误差 +4、−1、+1、−4、+5、−5 ADC；模拟峰值 duty 278。CSV `build/servo_control_host_sim.csv` 记录通用模拟的命令、目标/反馈、误差、duty、state、confidence。
- 该模型是一阶惯性，未模拟 LCDM 快速环、真实舵机、齿隙/摩擦/电源波动、物理 H 桥载波或两路输出，也未证明同一机构反复动作统计。

## 未通过原因与所需协助

- 验收对象是当前选定 V10.x LCDM/仿真板路径；通用环路六段离板仿真不能证明这条路径完成同样动作。
- V10.5 板上只有短时静止 HOLD 采集；V10.6 candidate07 未下载且本轮无法获取 DAPLink，当前没有六段真实动作/正反向/长短行程成绩。
- **需要用户协助**：将 DAPLink 接入 Mac 并分配给 Ubuntu；仿真板连实际舵机/电位器并保证可观察转臂。无需外部 PWM 发生器，使用内部 PWM 执行六段和重复往返；采集反馈/两路 H 桥、state、误差、运动时间、过冲。

R01–R17 未通过项留待后续统一复核，本轮未重跑。


## 2026-11-19 通用六段当前源码复跑

- 用当前`src/servo_control.c`和`src/servo_adaptive.c`重新编译运行`tools/servo_control_host_sim.c`；六段输入模型全部进入HOLD，随后用R11 CSV门槛复核6/6段均满足稳定时间。CSV临时保存在`/tmp`并已清理。
- 这是通用闭环的一阶合成对象测试，不代表当前TSSOP20 LCDM程序或真实机构六段动作。R18仍未通过整机验收；板测需后续安全动作窗口和同步采集。

## 2026-12-15 通用六段模型复跑

- 使用当前`tools/servo_control_host_sim.c`、`src/servo_control.c`和`src/servo_adaptive.c`重编并运行六段。所有段进入HOLD，R11稳定门槛脚本再次6/6通过：稳定候选至HOLD分别26/26/26/20/26/20ms。
- CSV=`firmware/evidence/r18_review_20261215/servo_control_host_sim.csv`，SHA256=`fa86aacd84a3636535ab12012e0891f8fb89038988e37791ad3dfc047a9fca8e`；HOLD复核SHA256=`e916edf1d6c8a41037693dfab601bc1bad41677150810acca61f2bed55170913`。测试源SHA256=`91a6f82380b1a3343e4e63dd1d840be43f98290c8c723e408d6f6d959537393e`；控制器SHA256=`e371d1541a3fb00640576dddb767bc1b7bc9f1e6108cb6e366f22e8f8b825bd5`。
- 这是通用闭环与简化一阶对象的离板结果；不代表LCDM、当前机构或真实双路桥输出。未构建/下载或驱动；R18仍需目标板重复六段的实体反馈与波形验收。

## 2026-12-17 R495B生产阶段器六段简化对象回放

- 新增`tools/r18_host_sim/run_production_phase_six.py`：用opt-in宏直接编译生产`servo_control.c`/`servo_adaptive.c`和既有六段一阶对象主机模型，不下载固件。六段均进入HOLD，末端误差为−3、+1、0、+3、−3、+3 ADC；各段峰值绝对duty为286/286/286/300/300/300‰，没有超过300‰阶段上限。
- 可复跑脚本和完整CSV/报告/编译日志见`firmware/evidence/r18_production_phase_six_20261217_final/`。报告记录脚本、生产源码和phase header哈希。该简化对象没有真实齿隙、负载波动、电机电源、速度标定或H桥电气波形。
- **R18仍未通过**：这是production LCDM阶段器在合成对象上的离板推进，不替代仿真板同版固件重复六段、实体位置/过冲/静稳测量及双路桥脚波形。用户于2026-12-17确认DAPLink/仿真板从本轮开始即已接通；当前板已更新为R498D诊断镜像，且R10/R16单步已失败，不以当前小步诊断镜像执行六段动作。应先解决受限运动/制动路径，再构建经审查的六段候选。
- 12月17日阶段超时学习冻结修复后，用当前生产源码复跑同一六段，结果不变：6/6 HOLD，末误差−3/+1/0/+3/−3/+3 ADC，峰值duty≤300‰。R495C构建BIN SHA256=`1be000b4c9ab39dd13ea14efd31bbce8139dfc6f465da783df78cb41babc1ac5`，未下载。新一轮CSV/报告见`firmware/evidence/r18_production_phase_six_r495c_20261217/`。
- R496 ADC贴轨守卫合并后，当前production源码六段回放仍6/6 HOLD，末误差−3/+1/0/+3/−3/+3 ADC、峰值duty≤300‰。R496A opt-in BIN 18,748B、SHA256=`9ca8b0aa719d6d4106bb5d730975a42f6a4030764c9d5d42d5fa076bfbf6ef9b`，未下载；结果`firmware/evidence/r18_production_phase_six_r496a_final_20261217/`。仿真仍使用board-debug关闭的简化一阶对象，不验证实体ADC守卫和电气输出。

## 2026-12-17 raw velocity guard接入后的production六段复跑

- 第一次复跑发现`tools/servo_control_host_sim.c`缺少新增守卫所需的`ADC_Feedback_GetRaw()`和`ADC_Feedback_GetRawSampleMs()`桩函数，测试链接失败，未运行仿真。已补桩：raw反馈复用当前合成位置，样本时间使用host毫秒tick；无控制行为变化，生产阶段器算法不变。
- 修复后生产路径六段6/6进入HOLD，末误差−3/−3/+3/+3/−3/+3ADC，峰值duty 287/300/300/300/300/300‰。完整CSV/编译日志/报告见`firmware/evidence/r18_production_phase_six_20261217/raw_velocity_guard_r2/`；报告SHA256=`9fe10c534a9b9428766d800a561d5dfa44543013ee6f35d49398951ef0db8f37`，host mock SHA256=`a1a52428260ff003d7851ec16e493b9915544556c5e5ad8515e24b6b0920d2c3`。仅为一阶模型离板复跑，不替代实体六段、PA6/PB0双路波形或真实摩擦/齿隙验证；R18仍未通过。
