# R01–R22 验收进度表

更新日期：2026-12-17

## 当前通过情况

- **整项最终通过：0/22。** 现有证据都还缺各自需求要求的整机、工况或发布闭环，不能把离板回归或固件构建算作整项通过。
- **用户临时放行：R01 内部脉冲两阶段。** R413C从共同反馈原点先同向消隙，下一+1µs灵敏度连续两轮通过；同起点单次+100µs与累计+1µs×100的反馈位移分别约151/147 ADC，差4 ADC。按用户决定，内部阶段一、二暂时放行；外部PWM输入仍未验，因此不升级为完整产品验收。
- **本轮新增离板结果：** R07控制模块24/24、R05学习质量15/15、R06合成对象响应10/10、R04 scheduler边界5/5。它们分别只覆盖软件子项。
- **2026-12-17 R10/R16阶段控制续验：** R497G内部20µs单步失败，raw guard在+9ADC锁存后惯性滑至+23ADC，未观察到反向bridge tick；板已coast。停速带从8降为2 Q4/ms、未训练回退制动距离从32增至48 ADC；新增0.5 ADC/ms与40-count早刹断言。production阶段回归192/192，R18确定性简化plant六段6/6（误差−3至+3ADC、峰值占空≤300‰）。R498B受限候选构建14,484B，SHA256=`8bd191a69f54290282579d2c0fb6d7feb7a38939434e3e1b17bc91e4626164fb`，未下载。报告在`firmware/evidence/r10_r16_motion_phase_20261217/phase_guarded_r498b/`与`firmware/evidence/r18_production_phase_six_20261217/phase_guarded_r498b/`。R10/R16仍未通过。
- **2026-12-17最新板况（R498D）**：R498C的20µs步进raw+9ADC触发保护、反桥42 tick但惯性峰值+16ADC；R498D的10µs步进仍触发保护，锁点+13ADC、raw峰值+26ADC、无反桥tick。R498D写后整片SHA256=`423a76d7de1eff216fbbf47141bf7e09f17ca7029d60fc096f01189aa914b9f3`，应用匹配、尾384B保持、core Running，停后active=0、duty=0。R10/R16未通过；R01临时放行口径不变；外部PWM未用并仍排最后。详情见R10/R01/R15记录。
- **2026-12-17 R15板上故障注入（R499B，覆盖R498D）**：raw=4095高轨、raw=0低轨和样本年龄13ms均进入ADC_FAULT；恢复有效样本后退出。无输入信号静止观察16帧约1.7s，NO_SIGNAL/input_valid=false且motor/bridge duty持续为0。全过程force-coast有效，最终注入键清零、core Running。R499B整片SHA256=`26422599ec81d4bd1eedfe7d2fc3ac04d76864f4981daf7b23afd702f860c71f`，17,712B应用匹配、下载前后其余2,768B一致。只证明生产ADC守卫RAM注入及无输入静止软件状态，不证明传感器电气故障或H桥焊盘互锁；R15仍未整项通过。完整报告`firmware/evidence/r15_adc_rail_guard_20261217/board_r499b_fault_suite.json`。
- **2026-12-17当前板况（R500B覆盖R499B）**：R499B已备份后切换为R500B受限单步候选。整片写后SHA256=`467f00d7c2b3af7f24d8964db44e876d2481311048079656ede51dff5c8aa7cd`，14,676B应用匹配、尾区保持、core Running。单次20µs/220‰内部步进后raw峰值偏移+9ADC、filtered峰+5ADC，position lock触发；stop/coast复读active=0、duty=0。该轮不通过±8ADC窗，且R01诊断没有走production raw-velocity vote。R10/R16仍未通过；外部PWM未动并仍排最后。完整记录见R01/R10验证文档。
- **2026-12-17 R16/R17客户逻辑文件复核**：仓库已有三份8通道CSV；新增可复现片段统计脚本/JSON。三个导出均只有Channel 6发生切换，周期中位约62.5µs；1000→1500与1500→2000重复约94.6ms长段，2000→1000约175.7ms。通道物理映射、有效极性、驱动/制动/滑行阶段仍未知，不能用这些数字波形直接改参数。证据见`docs/r16_validation_20261111.md`、`docs/r17_validation_20261111.md`及`firmware/evidence/r17_customer_trace_analysis_20261217/report.json`。

状态说明：✅ 为最终通过；🟨 为部分完成/临时放行，仍有整项门槛；⬜ 为尚无足够通过证据。只有完成需求自身的整机验收并记录证据，才把状态改为✅。

## 本轮验证顺序（按用户指示）

先完成除外部PWM以外的工作与验证，外部PWM输入/台架测试留到最后。此前R481A只读捕获显示PA3/TIM1 CC1已配置，但采集期间edge_count=pulse_count=0、input_valid=0；此结果只记录为待办，不阻塞当前源码审查、构建审计和其他项目推进，也不算输入通过。

- R483A阶段控制接入尝试失败：改动只进入runtime UI诊断分支，生产BIN与R482A相同（17,424B，SHA256=`71b15562d3a9703639d48b272ca7ea802b10a45df174700cd050cf485a9fe058`）；未下载，代码已撤回。正式控制入口已确认为`Servo_Control_Update1ms()`；客户阶段规划仍未进入正式命令闭环。R10/R16问题与下一步边界见`docs/r10_validation_20261111.md`。
- **2026-12-16 离板批量复跑**：R01映射29/29、修复后的HOLD源码检查5/5；R02 ADC development/SOP8各59/59；R03速度20、adaptive时间19、LCDM observer19、RX ring171（共229）；R04调度5；R05对象响应10+质量15；R07控制24；R08轨迹17+slew7；R09停车预测10；R10 brake helper12；R11稳定计时48+合成HOLD6；R13/R14双槽mock Flash33；R15故障源码13+telemetry通过；R16阶段器/guard/USBee边界/plant各在C99、C11、UBSan四配置通过；R17解析6/6。唯一初次失败为R01 HOLD检查器过度依赖条件顺序，修正后5/5。汇总报告`firmware/evidence/host_recheck_20261216/report.json` SHA256=`b3f96475785f7eb3925a4d220c52272cdb0e1e921959a43cb10071cfd4ac6fc7`。这些是源码/host子项；实体供电、桥脚、负载、机构行程仍未验证。未下载、未触发马达、未运行外部PWM输入捕获。

| 项目 | 当前状态 | 已通过/完成的子项 | 尚未完成的验收 |
|---|---|---|---|
| R01 输入范围与灵敏度 | 🟨 内部两阶段临时放行 | R413C内部两阶段临时放行；R500B受限20µs内部单步触发raw位置保护，峰值raw偏移9ADC、filtered偏移5ADC，随后active=0/duty=0。该路径未调用production raw-velocity vote，不覆盖既有R01内部结论。 | 外部源边沿/脉宽/边界/失联恢复实测留到其他事项完成后最后执行。既有R481A edge_count=0、valid=0，不算输入通过。详情见R01/R10记录。 |
| R02 反馈采样与滤波 | 🟨 部分支持 | 手动转动时反馈ADC随位置变化；生产ADC回归TSSOP20 59/59；R499B静态只读72帧/9.87s，raw 2327–2330、VDD估值3320–3338mV、PA4 analog/no-pull，core Running；旧版C8051图确认电机DC6V与逻辑3.3V分域，但不代表当前TSSOP20接线 | PA4相对地及VDDA同刻可溯源电压、有效角度校准、负载下供电影响。SWD串行时间戳含读取延迟，静止值不能替代电压/负载证据。 |
| R03 速度时间基准 | 🟨 离板通过 | 通用速度主回归20/20；raw velocity guard改动后兼容复跑31/31；adaptive时间归一19/19；LCDM observer19/19；RX ring171/171。当前外部捕获快照未见PWM边沿。 | LCDM实板加减速/制动同步速度采样、独立速度基准及UART实际突发压力；外部PWM周期/脉宽实板输入验证列为最后阶段。 |
| R04 快环调度 | 🟨 部分通过 | R488A UI压力实测零新增丢tick；R499B只读32.061s主机时钟对照998.759Hz、SystemCoreClock 24MHz、core Running | 可溯源绝对校准、单周期抖动、真实输出延迟与双向H桥波形。 |
| R05 在线对象辨识 | 🟨 离板通过 | 学习样本质量15/15；模型/无效样本拒学边界通过 | 实际两路桥输出、反馈、负载和学习量同步采样；真实对象参数辨识。 |
| R06 负载/对象变化适配 | 🟨 合成对象通过 | 等效对象响应测试10/10 | 实际供电、负载、齿轮箱变化及适配效果。 |
| R07 自适应控制参数 | 🟨 离板通过 | 控制边界/变化率回归24/24；fallback duty不越过max duty；R05/R06受影响回归复跑通过 | 真实增益、置信度、最终duty与反馈同步验证；customer profile集成策略和板上效果。 |
| R08 连续轨迹 | 🟨 离板通过 | 轨迹边界17/17；旧slew测试入口已改为调用生产helper，7/7；输出guard C99/C11 + UBSan各9/9 | 当前板版本的真实行程、反向与波形连续性。 |
| R09 制动距离预测 | 🟨 离板通过 | 停车距离算法含极值输入边界10/10、候选构建 | 实测速度/减速度、预测刹车点与实际停点对照。 |
| R10 反向制动 | 🟨 部分完成 | R479A/R481A反向100µs尾误差+3/0ADC；R480A正向重复尾误差−8/−1ADC；R498C已观察反桥软件ticks。新增fresh raw速度守卫后production路径回归252/252。R500B已在实板布防一次，raw位置守卫触发但production raw-velocity vote路径未覆盖；测试后active=0/duty=0，当前板R500B。 | R498C raw峰16ADC、R500B raw峰9ADC，均超±8。还缺production planner内新raw guard实板行为、重复合格停点、客户完整轨迹、H桥真实波形及5–8V带载。 |
| R11 到位与HOLD | 🟨 部分完成 | 稳定计时器UBSan回归48/48（提交`ae58f38`）；两控制路径已有离板结果 | 实板长时静稳、外力偏移后释放恢复、HOLD桥输出及稳定时间。 |
| R12 性能指标 | 🟨 规格已明确 | 角度/回中规格来源已核对并写入记录 | 同版实体角度误差、过冲、静态抖动和稳定时间测量。 |
| R13 学习模型持久化 | 🟨 部分实现 | 当前双槽store mock Flash回归33/33；CRC/身份筛选和记录自检 | 生产模型快照与保存调用、运行资格、掉电/复位与漂移验证。 |
| R14 保存资格与掉电保护 | 🟨 部分实现 | mock Flash回归33/33；PRIMASK恢复、旧槽回退；独立资格策略108/108。DAPLink已连接。 | 生产快照/builder与Save调用、可信供电/模型身份、资格接入和节流/coast维护窗口；随后做实体Flash掉电验证。 |
| R15 故障降级 | 🟨 部分实现 | ADC/VDD源码路径及生产阶段回归184/184；R499B force-coast实板SWD RAM注入高轨/低轨、13ms过期及恢复均进入预期状态，桥duty始终0、core Running | 堵转/异常速度与统一降级；实体传感器/欠压验证；真实桥脚互锁/死区波形。R499B不是电气传感器故障测试，R15未整项通过。 |
| R16 客户曲线适配 | 🟨 部分完成 | production opt-in阶段器回归252/252（含raw速度守卫）；三份全通道数字CSV提取出仅Channel 6变化及周期/长段统计；R500B单步实板结果显示其R01诊断路径不覆盖production raw-velocity vote。 | 仍需独立受限production phase实板、客户完整曲线、物理桥映射和真实双路电气对照。R500B动作raw峰9ADC，未通过±8窗。 |
| R17 波形对照 | 🟨 工具可用 | VCD/CSV解析器回归6/6；三份USBee CSV页面和分段统计报告已生成 | 客户通道映射/Analog1与我方同步双路PWM/反馈尚缺；页面仍非同步比较。 |
| R18 六段往返 | 🟨 模型通过 | raw velocity guard接入后production opt-in阶段器确定性简化plant六段6/6，误差−3至+3ADC、峰值占空≤300‰；旧通用控制器稳定门槛6/6（20–26ms）。 | LCDM目标板同机构重复六段往返、双向反馈和物理波形记录。 |
| R19 版本与构建身份 | 🟨 部分完成 | 当前工作树 production LCDM+phase 构建BIN 19,140B；48/48工作树/归档输入及4项产物哈希匹配；未下载 | provenance仍为V9.6重建、并非原始C源码字节恢复；最终产品候选、放行清单和唯一板镜像身份闭环。 |
| R20 下载与验收流程 | 🟨 流程有记录 | R500B下载前全片备份、under-reset写入及写后整片读回通过；R498B/C/D和R499B历史诊断镜像也有记录。 | 当前为R500B测试镜像，不是产品候选；产品放行及R01–R22非外部PWM整机清单未完成。 |
| R21 工况模型适配 | 🟨 部分实现 | model/profile/fingerprint/supply继续fail-closed；当前双槽store回归33/33 | 配置真实profile/供电身份、首台档案和跨工况适配验证。 |
| R22 校准与实体量程 | 🟨 文档完成 | R499B历史静态raw/VDD快照已记录，PA4 analog/no-pull；R500B停机反馈稳定性复核6帧，VDD估值3331–3333mV；规格/名义映射表已整理 | 独立PA4/VDDA电压、实体角度、行程和PWM映射校准。 |

## 同步规则

每完成一项离板回归、构建或实板验证，立即更新本表和对应Rxx验证记录，注明证据路径、结果、构建/镜像哈希、板况及剩余缺口；仅在对应整项验收门槛全部满足时标记✅。每个完成节点单独提交并推送GitHub，推送结果记录在本文件末尾。

## GitHub同步记录

| 日期 | 完成内容 | Git提交 | 推送结果 |
|---|---|---|---|
| 2026-12-15 | 进度表、R07 fallback限幅修正及R04 force-coast/UI压力候选记录 | `3f619e3`（跟踪记录提交；主体`c94035d`） | 已推送到`origin/v9.6r1-from-v9.5`；候选未下载 |
| 2026-12-15 | R01 R413C内部两阶段临时放行及四份实测日志 | `de7400d` | 已推送到`origin/v9.6r1-from-v9.5`；外部PWM仍待验 |
| 2026-12-15 | R02 ADC回归59/59及R413C静止只读复核 | `86a657d` | 已推送到`origin/v9.6r1-from-v9.5`；R02保留部分完成 |
| 2026-12-15 | R08测试入口修复及轨迹/输出保护回归 | `7afe701` | 已推送到`origin/v9.6r1-from-v9.5`；R08仍缺实体行程 |
| 2026-12-15 | R09停车距离边界回归10/10 | `5d217b5` | 已推送到`origin/v9.6r1-from-v9.5`；R09仍缺实机停车对照 |
| 2026-12-15 | R10客户制动复核12/12、阶段器+guard联合18/18 | `9feb81d` | 已推送至`origin/v9.6r1-from-v9.5`；R10仍未通过 |
| 2026-12-15 | R11稳定计时器边界复跑48/48（C11+UBSan） | `ae58f38` | 已推送至`origin/v9.6r1-from-v9.5`；R11仍需实板验证 |
| 2026-12-15 | R13/R14双槽model store当前源码回归33/33 | `4ed3ad6` | 已推送至`origin/v9.6r1-from-v9.5`；无生产Save调用 |
| 2026-12-15 | R15故障遥测测试桩修复，ADC/VDD源码13/13与遥测回归通过 | `7e05c72` | 已推送至`origin/v9.6r1-from-v9.5`；R15仍缺堵转/速度故障与桥臂波形 |
| 2026-12-15 | R16阶段器边界、换向保护和客户制动边界复跑 | `22b431e` | 已推送至`origin/v9.6r1-from-v9.5`；仅离板回归 |
| 2026-12-15 | R17 VCD/CSV解析测试新增6/6；实际客户文件渲染复核 | `fb481b4` | 已推送至`origin/v9.6r1-from-v9.5`；客户与我方数据非同步实测 |
| 2026-12-15 | R18通用六段仿真和R11稳定门槛当前源码复跑6/6 | `d1c98d2` | 已推送至`origin/v9.6r1-from-v9.5`；仅合成对象 |
| 2026-12-15 | R19 R413C manifest、归档源、产物及板读回交叉核验 | `d67cb5c` | 已推送至`origin/v9.6r1-from-v9.5`；诊断镜像非产品候选 |
| 2026-12-15 | R20更新R413C诊断下载和读回身份；产品放行缺口重核 | `f06623a` | 已推送至`origin/v9.6r1-from-v9.5`；产品候选与全项放行仍未完成 |
| 2026-12-15 | R21/R22现状补录：模型身份fail-closed；R413C无角度校准的静态快照 | `beb3790` | 已推送至`origin/v9.6r1-from-v9.5`；R21/R22均未通过整项验收 |
| 2026-12-15 | R10/R16受限内部100µs双向复核、诊断残差修正与完整轨迹改进；R01固定原点单次/分段差值复核 | `22fd548`（含前序`20a4dd5`至`e66fed4`实测节点） | 已推送至`origin/v9.6r1-from-v9.5`；R10/R16整项仍未放行 |
| 2026-12-15 | R10 R459A–R463A断电条件更正；R469F–R473A恢复供电正反向100µs与残差调节 | `87abbf1` | 已推送至`origin/v9.6r1-from-v9.5`；R469F反向端点两次达标；R470A–R472B失败；R473A端点达标但阶段循环未关闭 |
| 2026-12-16 | R04反向内部PWM时间戳/MCU IDR受限复核；R19当前生产LCDM候选43/43输入身份审计；更正R20顺序记录 | `209ad3b` | 已推送至`origin/v9.6r1-from-v9.5`；R04/R19仅子项完成，R20未通过 |
| 2026-12-16 | R04 guarded请求到GPIO IDR时间戳源码及读取工具归档 | `b1ad22f` | 已推送至`origin/v9.6r1-from-v9.5`；源码对应R491A/R492A诊断manifest |
| 2026-12-16 | R01–R17非外部PWM离板回归归档；R10/R16受限动作记录及R17比较页面归档 | `af19396` | 已推送至`origin/v9.6r1-from-v9.5`；host回归通过，整机物理验收仍未关闭 |
| 2026-12-16 | R02/R22 R492A静止RAW/VDD只读采样补录 | `9bef6c6` | 已推送；raw 2289–2292、VDD 3324–3331mV；PA4/VDDA独立电压和实体角度仍缺 |
| 2026-12-16 | R12运动轨迹指标工具、边界用例及R481A稀疏轨迹示例 | `ab2f2e8` | 已推送；指标工具通过3/3测试，R12整项仍缺密集实测和角度校准 |
| 2026-12-16 | R04 SysTick pending-wrap时间戳修复、host 10/10与R493A force-coast构建归档 | `32205e8` | 已推送至`origin/v9.6r1-from-v9.5`；R493A未下载，R04仍缺独立时基校准和实体桥脚波形 |
| 2026-12-16 | R04统计统一到pending-aware时间戳；R494A force-coast写后读回和短窗压力数据 | `70e2927` | 已推送至`origin/v9.6r1-from-v9.5`；R494A运行中，短窗无新增scheduler丢tick；R04仍缺独立时基和实体桥脚波形 |
| 2026-12-16 | R04 R494A最新板况与同步结果记录 | `a062c65` | 已推送至`origin/v9.6r1-from-v9.5`；下个非外部PWM节点继续推进R10/R16生产阶段控制 |
| 2026-12-16 | R04 R494A主机时钟交叉核对及只读工具保护 | `edd7db4` | 已推送至`origin/v9.6r1-from-v9.5`；R04仍部分完成，继续处理R10/R16生产阶段控制 |
| 2026-12-16 | R10/R16正式闭环调用图及阶段控制保护边界复核 | `f00fa72` | 已推送至`origin/v9.6r1-from-v9.5`；已确认`Servo_Control_Update1ms()`生产入口，接续实现阶段状态机与生产函数host闭环回归 |
| 2026-12-16 | R10/R16 production反馈阶段器opt-in接入、100/100主机回归与R495B构建 | `fe78822` | 已推送至`origin/v9.6r1-from-v9.5`；未下载，仿真器已拆，实板及客户完整轨迹仍待设备恢复；外部PWM留最后 |
| 2026-12-16 | R15 production阶段器TSSOP20欠压取消回归112/112 | `9944cb8` | 已推送至`origin/v9.6r1-from-v9.5`；VDD-low立即coast、恢复后不续跑；仅离板注入，实体欠压/桥脚验证仍缺 |
| 2026-12-17 | R14/R21模型持久化身份来源复核 | `5ea7d25` | 已推送至`origin/v9.6r1-from-v9.5`；默认model/profile及生产供电身份仍为0，store安全拒绝加载；未猜填身份、未写Flash |
| 2026-12-17 | R18 R495B production phase六段简化对象回放6/6 | `fc9a03c` | 已推送至`origin/v9.6r1-from-v9.5`；终误差−3/+1/0/+3/−3/+3 ADC；duty≤300‰；无实板/桥脚证据 |
| 2026-12-17 | R10/R15/R16 production阶段器反向暂停回归120/120 | `ca1b938` | 已推送至`origin/v9.6r1-from-v9.5`；请求反向制动后先coast 8ms，等待结束才counter-drive；硬件死区仍未测 |
| 2026-12-17 | R15阶段超时冻结学习修复、132/132回归及R495C opt-in构建 | `b414a34` | 已推送至`origin/v9.6r1-from-v9.5`；BIN 18,548B，SHA256=`1be000b4c9ab39dd13ea14efd31bbce8139dfc6f465da783df78cb41babc1ac5`；未下载，默认功能关闭 |
| 2026-12-17 | R15默认production LCDM R495D宏关闭构建 | `ba95d93` | 已推送至`origin/v9.6r1-from-v9.5`；BIN 17,484B，SHA256=`d5f2bbcb31d76ccd688ad957fa47a46b8ad557727489359c65011fa94746d779`；production_feedback_phase=false，未下载 |
| 2026-12-17 | R14独立model-save qualification策略原型及108/108离板回归 | `356a5ba` / `1b7ec0d` | 已推送；仅策略原型，仍未接production状态/快照/Save；未写Flash，R14不通过 |
| 2026-12-17 | R15 TSSOP20 ADC贴轨/过期安全降级、184/184回归及R496A/B构建 | `397846d` | 已推送；三批贴轨或样本年龄>4ms coast并冻结学习；8批正常恢复；均未下载，实体注入待仿真器 |
| 2026-12-17 | R10/R16生产阶段制动R498B-D小步调试、192/192 host、R18六段6/6及板上失败证据 | `7f72869` | 本轮已提交；R498D当前idle/coast，R10/R16未通过，外部PWM保留最后 |

## 2026-12-17 最新实板状态与后续（覆盖以下旧板况）

- 当前仿真器已接通。R499B force-coast覆盖R498D：整片SHA256=`26422599ec81d4bd1eedfe7d2fc3ac04d76864f4981daf7b23afd702f860c71f`，17,712B应用匹配、尾部2,768B与下载前一致、core Running；active=0、duty=0。R499B完成R15高/低ADC轨、过期样本RAM注入及恢复，以及R02静态ADC/VDD和R04只读时钟对照；未运行R10/R16运动、未写Flash、未触发外部PWM。证据见R15/R02/R04验证文档及对应`firmware/evidence/`目录。
- 2026-12-17仿真器重连后的第二次只读整片读回仍为R499B同一SHA256；3帧RAM快照core Running、NO_SIGNAL、duty=0、反馈2328–2329。原始帧SHA256=`6edeee7eef5d5b52d42ce5821d593fc3171737203bda2f29f230072119c28cda`；读回报告SHA256=`014af72c3c636ad0a04e3421a5dd9f8cbdc283429c404fcbf793a0a38fe0dc3f`。没有复位或写Flash。
- R10/R16新增raw速度守卫只经离板验证：C99/C11+UBSan四配置252/252，R500A force-coast目标构建BIN 19,032B SHA256=`65b956d51ebcd7b575dcc5097a62aa80c9853beb729bf25ac3314c47bb9ed4b0`未下载；同源码production phase候选BIN 19,140B SHA256=`c52afc6727b8f89af2bddf1b960400fd2fc9df75dafe294e93a315139397cb65`也未下载。下板前仍需先审查重复受限运动方案；当前板保持R499B force-coast。
- R498D边界回归后只读复查（切换至R499B前）整片哈希仍为`423a76d7de1eff216fbbf47141bf7e09f17ca7029d60fc096f01189aa914b9f3`、core Running；证据`build/board_readback/20261217_r498d_recheck/`。
- R10/R16阶段规划已进入正式`Servo_Control_Update1ms()` opt-in路径。当前停速带2 Q4/ms、无训练回退刹车距离48ADC；主机阶段回归200/200，确定性R18六段模型6/6。新增边界断言确认1500→1510µs不启动planner，累计到1520µs才启动。R498C的20µs命令满足门槛，出现42个反桥软件tick但raw超±8ADC；R498D的10µs命令低于门槛，未运行该planner，旧micro-step路径锁点+13ADC、峰值+26ADC、无反桥tick。证据`firmware/evidence/r10_r16_motion_phase_20261217/arm_boundary_r498d/`。应先补raw速度/输出仲裁离板审查再决定受限板测；不能将R498D当作production planner的10µs结果，也不能把软件GPIO计数当作波形证据。
- R01内部阶段一灵敏度及阶段二100µs路径等效按用户要求暂时放行：R413C两次同向消隙后+1µs响应通过；R410A单次与R412A分段+100µs差4ADC。外部输入PWM和完整产品验收仍未做。
- 先完成其余可独立软件/板测项目；PA3外部PWM输入、脉宽和失联恢复验证最后处理。R02/R04/R05/R06/R07/R08/R09/R11–R22剩余整机或工况证据按上表与各Rxx文档继续推进。

- 用户已确认R459A–R463A无位移是电机电源被拔掉造成；这些轮次不作为带电故障依据。R462A MCU脚逻辑检查仍可参考，不能证明H桥马达端输出。
- R468A暴露滑行后目标切回中立的问题；R469F反向两次达±4ADC；R470A–R472B发现并复测阶段循环/滑行偏移；R473A改善末端输出但仍有第二次反向制动，继续清理残差阶段循环。
- **2026-12-16 R04实板压力结果**：当前板由R414A更新为R484A force-coast UI压力镜像；20KB下载前后读回SHA256分别`941333cf7f90ae59b9033fe9791974ff80686d0890d542919756c8d632cb441a`、`ec1cd95a69385bf17442ab53fdacb7172ca427728783e253d38da5b19ab5f887`，18,936B应用匹配BIN、末384B参数区保留、核心Running。40.233秒整页重绘压力下PWM命令扫描同步通过；累计丢7,865 tick，最大fast-loop 611µs，force-coast下桥duty为0。R04未通过，详见`docs/r04_validation_20261110.md`和`firmware/evidence/r04_ui_stress_20261216/`。外部PWM验证仍留到所有非外部PWM事项之后。
- 同镜像的R04超时分支RAM注入也已完成：5ms合成积压触发fault-observed，max dropped从1升至11，core Running、duty=0、force-coast有效；无Flash写入/复位。此项只证明降级分支可触发，不代表UI压力健康或R04通过。JSON同目录。
- **R04常规UI对照**：R485A关闭250ms整页压力重绘，保留force-coast及内部命令扫描；40.208秒窗口新增丢tick 450（约11.2/s），较R484A压力窗口7,865（约195.5/s）少约94%。当前板R485A，整片SHA256=`a965c12a3d216777f76322f4014e8b2781f928946141fec8ddb5010bb22676c3`，应用匹配、尾384B保持、core Running。全页绘制/UART等待是主要负载线索，但基线仍有丢tick，R04仍未过；证据与候选哈希在`docs/r04_validation_20261110.md`。
- **R17客户参考页面增量**：三份现有USBee数字CSV已和历史我方VSG duty页分别生成可刷新HTML/SVG，路径`firmware/evidence/r17_customer_compare_20261216/`。数字参考与VSG仍非同步；缺Analog1和真实双路H桥/反馈捕获，R17未通过。详见`docs/r17_validation_20261111.md`。
- **R04修复与复测（R488A，覆盖前述未通过板况）**：`src/app_entry.c`等待改为HAL tick目标+WFI，UART发送块从16降至4字节。host scheduler回归5/5，force-coast UI压力候选构建通过；同条件40.342秒压力板测丢tick 0、最大执行574µs、最大测量间隔1,203µs、命令扫描同步通过、duty=0。当前板R488A force-coast，整片SHA256=`e36fdde143759e23a966c507700e335ad39b3956b22530942e334e09db08484b`，应用匹配、末384B保留、core Running。软件调度压力项已通过；R04仍缺独立时基校准和实际桥脚/输出延迟证据。详见`docs/r04_validation_20261110.md`。
- **R04当前板况（R489F，覆盖R488A）**：新增诊断请求到H桥ISR首次活动槽tick差及GPIO IDR读回；构建`V10.6_R489F_R04_PAD_LATENCY_20261216/`通过，BIN 20,044B SHA256=`79dfb178ac4f97ad829dfd75f6e8365e8244bcd8a198d04fd799bc8b2a723b1a`。2MHz under-reset下载后整片SHA256=`1a79c1f9b180178368882f3d3e19b84856fbdd083d44dacba3a682bb949064be`，应用匹配、尾384B保留、core Running。一次60ms/180‰/8-count guarded internal-PWM诊断测得请求至首次输出1×20µs tick、正向pad IDR匹配、峰值位移+9ADC；结束active=0、duty=0。独立时基与驱动器端波形未测，R04仍未通过；外部PWM仍留在最后。证据`firmware/evidence/r04_pad_latency_r489f_20261216/`。
- **当前板况更新（R491A，覆盖R489F；2026-12-16）**：微秒请求/首次活动槽分别记录32bit时间戳并重复两次受限正向内部PWM动作，差值939µs和914µs，PA6/PB0 MCU IDR mismatch=0。60/49ms后active=0、duty=0，反馈变化分别+3ADC及±2ADC。R491A BIN 20,088B SHA256=`c09bc997de9ecab01c122c99e15c7e255265738161d56dce41387797ca072994`；under-reset后整片SHA256=`4949edecf8d0d9a7defe3a57f4d639231073436b1675bf0550eb3115cce0ae32`，应用匹配、尾384B保留、core Running。证据`firmware/evidence/r04_timestamp_r491a_20261216/`。R04仍未整体通过：MCU SysTick尚无独立校准，缺驱动器端真实双向波形；外部PWM仍留最后。
- **当前板况更新（R492A，覆盖R491A；2026-12-16）**：反向候选`V10.6_R492A_R04_REVERSE_TIMESTAMP_20261216/` BIN 20,088B SHA256=`b5e05daae6db69a3d3df131f5cfe742bbd474c549372d2366de6e4c23694afaa`；写前备份整片SHA256=`4949edecf8d0d9a7defe3a57f4d639231073436b1675bf0550eb3115cce0ae32`，2MHz under-reset写后整片SHA256=`8eb45f9b080c1f5eb59f1e39494c6926a729c317bca3c86851e3303712c95c38`，应用匹配、尾384B保持、core Running。1500→1490µs、60ms/180‰/8ADC受限反向动作请求到首活动槽871µs，PA1/PA2 IDR mismatch=0；反馈2284–2287ADC，截止后active=0/duty=0。R04只新增MCU侧反向读回，真实H桥波形/独立时基未验。证据`firmware/evidence/r04_timestamp_r492a_20261216/`及`build/board_readback/20261216_{pre_r492a,r492a_flash}/`。
- **R19/R20生产输入身份复核（R493A，2026-12-16）**：基于当前工作树重建production LCDM候选`V10.6_R493A_PRODUCTION_IDENTITY_20261216/`，BIN 17,424B SHA256=`71b15562d3a9703639d48b272ca7ea802b10a45df174700cd050cf485a9fe058`。manifest源/配置输入43/43与当前工作树和source.tar.gz归档分别完全匹配；motion-phase诊断和外部PWM测试均关闭，`flashed=false`。生产构建身份子项复核通过，候选未下载，R19发布闭环与R20产品放行仍未通过。证据及输入复核见`docs/r19_validation_20261111.md`。
- **R02/R22当前板静止遥测（R492A，2026-12-16）**：只读SWD采10帧/6.456s，core Running、phase COAST、active=0、duty=0，raw ADC 2289–2292、VDD估值3324–3331mV；PWM输入无效，没有控制动作。冻结式ADC批采样因该ELF没有对应符号被安全拒绝，之后用普通只读帧完成采集。SHA256=`650e27189ba295f86cc8d4110a0205f4e14ae5b825f4cfcb7e5d0ab422bb31ac`，文件`firmware/evidence/r02_r22_readonly_r492a_20261216/live_samples.jsonl`。R02/R22仍缺同刻独立PA4/VDDA电压及角度校准。
- **R12轨迹指标离板工具**：新增`tools/analyze_r12_motion_trace.py`及3个测试；用R481A反向trace算出最大观察过冲0ADC、峰值速度19Q4/ms、末端误差0ADC。trace最大采样间隔454ms，稳定时间与峰峰抖动被工具判为数据不足，不报通过。示例`firmware/evidence/r12_metric_tool_20261216/r481a_metrics.json`。产品角度校准和稳定/抖动门槛仍缺。
- **R04 SysTick时间戳边界修复（2026-12-16）**：`Board_Micros()`及Q4版本现在识别SysTick pending/reload窗口，避免HAL毫秒tick尚未递增时漏掉重装的1ms；纯host边界/调度回归10/10通过。force-coast UI压力构建R493A BIN 18,980B、SHA256=`fb0ee60659ac31d9f1edf90f92b5bb840c06c6d66387fe492b012fd0c7182fb2`，未下载；证据`firmware/evidence/r04_systick_pending_20261216/`。当前板仍R492A（整片SHA256=`8eb45f9b080c1f5eb59f1e39494c6926a729c317bca3c86851e3303712c95c38`）。R04未通过：pending边界待板测，绝对时基校准及驱动器端双向桥波形缺失；外部PWM输入仍留最后。
- **R04当前板况（R494A，覆盖R493A；2026-12-16）**：R04直方图计时已统一复用pending-aware `Board_Micros()`，只读SWD工具支持`--r04-timing`和`--r04-clock`。R494A BIN 19,060B SHA256=`0fc41f5f260e0213b7d096319148f35214371595b0dd2ff783dc2807b5f575ed`；写前R493A整片=`b05a01fadad558ebac15fce8dfb59be86c68c86f5941d05994d72d978d2e48c6`，写后=`0c0a50c8a203741439a68b1fc19f94f2aa4081c2f2985f36021f90664f1e51d1`，应用匹配、尾384B保留。force-coast只读3帧/4.307s显示998.51/s、scheduler丢tick 38→38、最大执行616µs；另31帧/31.013s主机时钟对照得`uwTick` 999.6077Hz（−392ppm）。这些验证长期平均频率，不证明单周期抖动；R04仍缺可溯源绝对校准和真实H桥波形。外部PWM输入仍留最后。证据`firmware/evidence/r04_systick_pending_20261216/`。
