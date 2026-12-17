# R10 反向 PWM 与滑行/制动核对

日期：2026-11-11  
对象：工作区 V10.6 candidate07 LCDM/H 桥源码（板上仍为 V10.5）  
结论：**R10 未通过；当前反向片段是定时反向驱动，没有按实时速度误差收敛至零。**

## 源码核对

- `HBridge_SetSignedDuty()` 把 duty 符号直接映射到正/反方向；PWM 每个周期在相应方向输出和全脚关闭（coast）之间切换。`HBridge_Brake()` 直接调用 `HBridge_Coast()`，所以该 API 的“brake”实际是四脚关闭滑行，不是电气短路制动。
- 普通 LCDM 分支的预刹反向 duty 有 80–360 限幅，且按估算速度/误差生成；但没有统一基于实测制动模型和零速的连续归零控制。方向改变保护会先 coast 并等待 dead-time，但该安全保护不能证明反向 duty 是零速前的受限吸能。
- 客户波形 profile 固定 drive 7ms、反向 brake 2ms、反向 tail 3ms、随后 coast 24ms；对应反向 duty 固定 360/220，不依据实时速度变化，并绕过普通输出 slew/reverse guard。若转子在片段结束前降到零，余下反向输出可能成为反向驱动。

## 未通过原因与限制

- 客户固定时序不按速度误差降低反向 duty，也没有零速附近提前归零。
- `HBridge_Brake()` 等同 coast；当前 PWM 输出的关断段是 coast。没有示波器/逻辑分析仪同步观测两路实际 H 桥输入及电机速度，不能推断板外波形、能量回收或电气制动效果。
- 板上 V10.5 尚未用本候选行为采集；没有证据证明没有反向再加速。

## 需要用户协助

- 接入 DAPLink 并分配给 Ubuntu；仿真板接舵机/电位器并保证转臂可观察。内部 PWM 可触发，不需外部 PWM 信号源。
- 测量时同步记录两路 H 桥输入、位置/速度估计、signed duty、事件阶段和时间戳；重点捕捉 drive→reverse→coast、零速附近和反向速度是否再次增大。建议使用示波器/逻辑分析仪观察两路输出。

R01–R09 未通过项留待后续统一复核，本轮未重跑。

## 2026-12-15 R414A限时反向制动实板试验

- 沿用R413C已保存的板况，不重复整片基线读取。R414A采用内部1500→1550µs阶跃、220‰占空上限、8 ADC位移保护及500ms硬截止；Ubuntu构建通过，BIN SHA256=`ded66fba4297c282ff973eed117e554905610f5aafa838523efa96300d85da37`，2MHz under-reset下载成功，核心Running。
- 测试起点反馈3485ADC。驱动阶段请求+220‰；50ms进入反向制动，反向请求−220‰，实际限幅轨迹出现−80/−160‰，随后139ms进入coast。板内正向PWM tick 452、反向133；PA6/PB0读回计数相符、pad mismatch=0。反馈峰值3505ADC，退出反馈3504ADC，净位移+19ADC；绝对位移保护先触发（stop_flags=2），退出reason=15，H桥duty=0、core Running。
- **结论：R10/R16仍未通过。** 这轮证实软件阶段机进入了主动反向制动分支并按保护停机；但8-count位移窗内发生19-count净位移，说明当前起始增量/制动点组合超出保护窗。GPIO读回计数不是独立示波器波形，不能证明板外PA6/PB0电气波形，也没有客户曲线的零速捕获证据。原始轨迹见`firmware/evidence/r10_r16_motion_phase_20261215/r414a_motion_phase_result.json`。
- 同次监控读到R04 scheduler dropped tick count=824、最大连续丢弃=12。需区分目标调度延迟与SWD遥测干扰；此数据记录为下一轮同步时基核对线索，不据此宣称R04通过或失败。
- 当前板为R414A，测试结束active=0、duty=0。下一轮缩短命令步长以使实测位移落入保护窗，再检查反向制动后速度和位移；保持单次显式arm、限时和绝对位置保护。独立双路逻辑分析仪证据仍缺。

## 2026-12-15 R415A–R421A后续调试

- R415A/R416A：20µs命令、220‰上限、8-count位置保护，分别从反馈3502/3515ADC起步；均进入反向制动，峰值位移+14左右，最终+13/+14，保护触发后coast。说明5V实物下20µs阶跃能启动并出现减速阶段，但制动开始偏晚，未满足8-count窗。
- R417A：在预测停车距离上加12-count提前量后，正反阶段来回切换至500ms超时；此参数拒绝。R418B恢复零margin并给锁存位置保护加方向钳位，禁止保护后向目标继续加力；仍净移+19。
- R419A将预测提前量设为24 counts；反向制动持续至低速并coast，未出现符号来回抖动，峰值约+14、最终+11，仍超8-count窗。R420A将命令缩至10µs后输出仅32–44‰，无可确认机构位移，也未进入反向制动。R421A恢复20µs并把诊断位移窗放宽至24 counts以观察整段，反馈净移+24、峰值raw+29，但没有反向PWM tick，保护后coast。
- **结论仍未通过**：参数变化显示步长、位置窗和预测模型资格会改变阶段路径；尚无一套配置同时做到稳定起动、及时反向制动、8-count内停止。R418B新增方向钳位和R419A早刹参数为诊断固件改动，不作为产品默认值。MCU pad计数匹配仅是内部GPIO读回，不代替双路外部波形。
- R415A–R421A逐轮值、BIN SHA与结果见`firmware/evidence/r10_r16_motion_phase_20261215/r415_to_r421_summary.json`。当前板R421A，测试结束core Running、active=0、duty=0；下一步应先核明为什么20µs下预测分支未进REVERSE_BRAKE，再做一次同步短行程测试。同期scheduler dropped ticks仍数百至近千，R04时基需与SWD读遥测分离。

## 2026-12-15 R422A/R423A保护制动调试

- 将8-count保护触发点提前4 counts，并让保护层使用与阶段器一致的停速门槛。R422A在500ms内峰值仅+8、最终+2ADC，但−80‰输出一直维持到硬超时，仍不合格。
- R423A停速门槛修正后，正向20µs步进峰值+4ADC、最终−4ADC；169ms进入coast，正桥/反桥tick=55/17，未到500ms超时。说明该方向的受限制动停位落在±8 ADC内。
- 同一镜像反向20µs步进从3601ADC最低至3585ADC、最终3586ADC，净−15、峰值−16；反向tick 775、反向主动制动tick 266，138ms结束并coast，仍超过±8-count窗。当前制动效果方向不对称，**R10未通过**；不能将单方向成功外推到双向。
- 两次均结束active=0、duty=0、core Running。模型读回显示正/反向制动样本3/13，accel Q8为65/30；MCU pad mismatch=0。计数不是外部引脚波形。逐项证据及BIN SHA见`firmware/evidence/r10_r16_motion_phase_20261215/r422_to_r423_summary.json`。
- 当前板R423A，测试结束停机。下一步按方向降低反向运动的起始驱动或更早触发反向制动，并以相同8-count窗重测反向；保留正向成功参数作比较基线，不再重复正向测试。
- **R424A反向驱动限幅复测（2026-12-15）**：只把反向行程起始驱动从220降至180‰，制动上限仍220‰，其余参数不变。反馈从3587最低至3572、最终3575ADC（峰值−15、净−12）；反桥497tick、正向制动124tick，188ms退出coast。相对R423A的−16峰值仅改善1count，仍不在±8窗内。适配模型当前反向样本10、Q8减速度47。**R10仍未通过**；当前R424A已停机、active0/duty0。证据`firmware/evidence/r10_r16_motion_phase_20261215/r424a_reverse_drive180.json`。下一步不能重复相同限幅，需把反馈采样/制动触发延迟和每tick输出变化同时记录后再调触发条件。
- **R425A双向受限短行程（2026-12-15）**：反向限幅180‰、正向220‰、制动上限220‰，保护触发提前6 counts。反向20µs：起点3575、最低反馈3570、最终3572，峰值−5/净−3，70ms coast。正向20µs：起点3573、峰值3576、最终3573，峰值+3/净0，120ms coast。两次均未超±8窗、未到500ms超时，结束active0/duty0。**双向受限短行程子测通过**；R10整项仍未通过，客户整段曲线和外部PA6/PB0波形未验证。证据`firmware/evidence/r10_r16_motion_phase_20261215/r425a_bidirectional_short_step.json`；当前板R425A停机。

## 2026-11-16 客户反向制动按实测速度收敛（TSSOP20源码）

- 新增`inc/lcdm_customer_brake.h`，客户profile的2ms reverse-brake和3ms reverse-tail均按沿原运动方向的实测速度缩放。反馈速度进入`motion_hold_vel_q4`低速带后输出归零；若反馈速度已经变成反方向，也立即归零，避免固定尾段继续反向驱动。最大反向占空仍受既有profile duty和`loop_max_duty`双重限制。
- `src/app_entry.c`仅在customer reverse阶段调用缩放函数；前段drive时序、H桥映射及`HBridge_Brake()==coast`行为未改。TSSOP20方向符号沿用已有结论。
- 新增主机边界测试：低速归零、比例缩放、最大占空封顶、正反方向符号、已反转归零、无效输入及完整32位速度极值共 **12/12** 通过。报告与结果见`firmware/evidence/r10_customer_brake_20261116/`；报告SHA256=`1b5c00cefa50ac06e1184d081ce91ec9e91a3bfad3d37490586c6b6779e6198b`。
- **R10仍未通过**：主机测试只验证算术边界，不代表真实速度符号或两路H桥引脚波形。2026-11-16同一源码已纳入TSSOP20正式LCDM构建`build/releases/V10.6_R15_VDD_GUARD_20261116/`（BIN 16,108B，未下载）；需上板同步采集速度、signed duty、事件和双路H桥实际波形，确认零速切断时机及没有反向再加速。

### 2026-12-15 R426A +50µs正向受限阶跃

- 目标：确认比20µs更大的单次阶跃能否在保护窗内完成反向制动。使用内部1500→1550µs命令，驱动上限220‰、位置保护8ADC、500ms硬截止、预刹提前6ADC；候选BIN SHA256=`857174d921b08360d9ba95e2ea225a0a01fa9060fc76a9f15dd808f5086b31ce`。
- 遥测：起点反馈3574ADC，峰值3585（+11），最终3584（+10）；正向/反向PWM计数394/18，位置保护触发，141ms进入COAST，active=0、HBridge duty=0、核心Running。未到500ms超时。
- 结论：反向制动确实发生，但峰值和终点均越过±8ADC目标窗，**R10/R16未通过**。固件计数及pad mismatch=0不等同于外部PA6/PB0波形测量。完整记录：`firmware/evidence/r10_r16_motion_phase_20261215/r426a_step50_result.json`。
- 下一步：结合轨迹提前预刹触发，再做同样的受限单方向阶跃；若不能压进8ADC窗，继续调整前先定位制动启动延迟与反向占空实际波形。当前板R426A已停机，active=0、duty=0。

### R427A源码调整（待构建/上板）

- R426A在SWD轨迹采样中从+2ADC预触发阈值到反桥输出可见的遥测间隔较长，最终越过8ADC硬保护。只将诊断软触发提前量由6提高到7ADC（8ADC上限下阈值由2降到1）；驱动、反向制动限幅、500ms截止及其它算法保持不变。
- 涉及`src/app_entry.c`，SHA256=`c46b86c45b3cf3780e034f891f6c8ce3efdfa0b4cf906102d753070b46ec8f24`。R427A构建通过，BIN 18,288B，SHA256=`c20951a787403c629debb720274862031c59e92115ae9cdf31ab7980467c0b0c`；manifest在`build/releases/V10.6_R427A_STEP50_GUARDLEAD7_20261215/manifest.json`。尚未下载或触发动作；下一步只做一次内部1500→1550µs受限阶跃并读取阶段轨迹。

### R427A实板结果

- R427A已2MHz under-reset下载运行，未做整片Flash回读。内部1500→1550µs单次阶跃；起点3584ADC、峰值/终点3585（+1），正向PWM计数4、反向0；21ms因1ADC软触发进入COAST，active0/duty0、core Running。
- 结论：**无有效位移，R10/R16未通过**。把提前量从6改到7导致8-count窗内阈值降为1ADC，动作刚开始即被锁住。证据`firmware/evidence/r10_r16_motion_phase_20261215/r427a_step50_result.json`。当前板R427A已停机。
- 下一轮恢复6ADC提前量，采用20µs内部阶跃、48ADC硬位移限额及500ms截止，确认阶段器能否完成有意义的短目标动作；不会重复+50µs/8ADC组合。

### R428A构建准备

- 源码恢复R425A/R426A使用的6ADC提前量，并把单次内部阶跃降至20µs；位置硬限额扩至48ADC（当前反馈约3585，用户报告高端约3835，仍保留约200ADC余量），驱动上限220‰、500ms硬截止不变。目的是让目标本身落在保护窗内，验证完整短步到位与制动，而不是只测保护触发。
- 涉及`src/app_entry.c` SHA256=`1d97c3982018c42102e7548665938351f04d8cbdc2cc31901ba26394fac8b60a`。R428A Ubuntu构建通过，BIN 18,332B SHA256=`eaa623823fe074838969de5e50c5417e3f50076784bdda9b013a011774addd0c`；manifest=`build/releases/V10.6_R428A_STEP20_GUARD48_20261215/manifest.json`。下一步under-reset下载，仅运行一轮内部阶跃；动作后只读遥测。当前板仍R427A停机，active0/duty0。

### R428A实板结果

- R428A under-reset下载后核心Running。内部1500→1520µs目标阶跃，起点反馈3584ADC、目标3622ADC；峰值反馈3634（+50），402ms退出COAST时反馈3633（+49），终点比目标高11ADC。正向/反向PWM tick计数1188/96；阶段包括DRIVE、SETTLE、REVERSE_BRAKE，position guard和correction标志均置位，active0/duty0，VDD估值3313mV。
- **R10/R16未通过**：峰值越过48ADC硬限额2ADC，最终相对目标超11ADC。trace在REVERSE_BRAKE阶段出现+220‰请求，显示阶段内存在反向后重新正向加力，需要先审查`app_entry.c`的soft-brake/correction覆盖顺序和方向锁存，再决定下轮动作。证据`firmware/evidence/r10_r16_motion_phase_20261215/r428a_step20_guard48_result.json`。当前板R428A已停机，active0/duty0。

### R429A纠偏限幅修复（待构建）

- R428A源码检查发现，`s_lcdm_motion_phase_corrected`分支把DRIVE和SETTLE请求都直接赋值为220‰。这会将SETTLE原本较小的请求（例如80‰）反向放大。修改为仅在请求绝对值超过上限时削顶，保留较低SETTLE duty与请求方向。
- 只改`src/app_entry.c`该限幅语义；文件SHA256=`12be671d88d65e66388a510f26ad6ea5217bd718cb4811b2b3663dcbc38053f2`。R429A Ubuntu构建通过，BIN 18,344B SHA256=`5882ff4da3a41134d598bcc5bf32b5f4cb000aa00f82c7c89dba11b9e89e38ca`；manifest=`build/releases/V10.6_R429A_STEP20_CLAMP48_20261215/manifest.json`。沿用20µs阶跃、48ADC硬限额、220‰总上限及500ms截止。待under-reset下载及同条件单步复验；当前板R428A已停机，active0/duty0。

### R429A实板结果

- R429A under-reset下载运行后执行内部1500→1520µs阶跃。起点3636ADC、目标3674；峰值3669（+33）、193ms退出COAST反馈3665（+29），目标差9ADC。正向/反向PWM tick计数762/7；经过DRIVE、SETTLE、REVERSE_BRAKE、COAST，未触发48ADC硬保护或500ms超时，active0/duty0、core Running。
- 纠偏限幅修复后未见SETTLE duty被放大，R428A的+50ADC过冲没有重现；但终点误差9ADC，比±8要求多1ADC，**只能记作明显改善，R10/R16仍未通过**。软件tick与pad mismatch不是外部引脚波形。证据`firmware/evidence/r10_r16_motion_phase_20261215/r429a_step20_clamp48_result.json`；当前板R429A停机。
- 同镜像第二次20µs动作作为重复性检查，从3666ADC向3704ADC移动；峰值3689（+23）、500ms截止反馈3687，仍差目标17ADC。正向tick2151、反向7，stop flags=0，末段SETTLE请求仅29–41‰且几乎不再推进；退出后active0/duty0、core Running。此次超时，不能把首轮结果视为可重复通过。证据`firmware/evidence/r10_r16_motion_phase_20261215/r429a_repeat20_timeout.json`。下一步处理低速SETTLE输出不足/静摩擦，先做受限的最低驱动门槛验证。

### R430A SETTLE低速门槛调整（待构建）

- R429A第二轮的SETTLE duty降至29–41‰后停滞并触发500ms超时。诊断路径增加55‰最低SETTLE请求，仅在反馈误差仍大于停止带、且阶段为SETTLE时生效；按当前最大220‰封顶。驱动、制动阶段、48ADC硬限额和500ms截止不变。
- 涉及`src/app_entry.c`，SHA256=`d588e173b9a207c237472fc8120542576dacdd05023a2846fed1289a2fd19fd7`。R430A_R2 Ubuntu构建通过，BIN 18,436B SHA256=`d9e2b06e5dac7ca32e279dff7e5c594d1f8261d10d97bda82654f1cd6d3cc8d0`；manifest=`build/releases/V10.6_R430A_STEP20_SETTLE55_20261215_R2/manifest.json`。
- 实板：起点3688ADC、目标3726，峰值3715（+27），500ms停机前反馈3712，差目标14ADC；正向/反向ticks=1957/0，未进入反向制动，超时后active0/duty0、core Running。55‰输出虽推动一段，但无法完成目标，**R10/R16仍未通过**。证据`firmware/evidence/r10_r16_motion_phase_20261215/r430a_settle55_result.json`，当前板R430A停机。
- 下一步把诊断SETTLE最低输出从55提高到80‰（仍受220‰总限幅与48ADC/500ms保护），验证剩余误差是否能完成纠偏；本轮失败构建`build/releases/V10.6_R430A_STEP20_SETTLE55_20261215/`和`..._R1/`未下载，仅R2构建已上板。
- R431A仅将上述诊断SETTLE下限从55改为80‰。`src/app_entry.c` SHA256=`b7e1e98d3587d0983aff8bd8829057325a6ecdb69945d0b234acd1777125e288`；Ubuntu构建通过，BIN 18,436B SHA256=`2528a98027e36e606cd9a3f03420bbac87ad51c2b61b590d3e6b4ee08c1237e5`，manifest=`build/releases/V10.6_R431A_STEP20_SETTLE80_20261215/manifest.json`。当前板仍R430A已停机，接下来under-reset下载并进行一次受限20µs阶跃。
- R431A实测：起点3711ADC、目标3749，峰值3738（+27），500ms退出时反馈3732（+21），目标差17ADC；正/反向ticks=921/184，stop flags=1，未触发48ADC硬保护，超时后active0/duty0、core Running。80‰比55‰产生更多动作并进入反向制动，但仍停在目标前，**R10/R16未通过**。证据`firmware/evidence/r10_r16_motion_phase_20261215/r431a_settle80_timeout.json`；当前板R431A停机。
- 下一步基于“SETTLE剩余17ADC、低速停滞”的观测，增加受限breakaway补偿前先比较同向输出是否达到真实起动阈值；当前证据只说明80‰不足，不能继续直接放大到无上限。
- R432A实测：起点3734ADC、目标3772；峰值3767（+33），326ms退出COAST反馈3764（+30），最终目标差8ADC。正/反向tick=1069/40，stop flag=1，未到48ADC硬保护或500ms截止，退出active0/duty0、core Running。**正向20µs受限子测通过（终点刚好在±8边界）**；R10/R16整项未通过。证据`firmware/evidence/r10_r16_motion_phase_20261215/r432a_settle100_pass.json`。当前板R432A停机，反馈约3764，距客户报告高端3835约71ADC；本轮后不再向正方向试动。
- 为从当前靠近高端的位置安全测试反方向，`tools/build_v10_ubuntu.py`新增`--motion-phase-direction reverse`，源码`src/app_entry.c`据此生成base-step内部命令，并按方向验证500–2500µs合法范围。首次候选被manifest前检查拒绝：Makefile没有把新方向宏传给编译器；未生成可下载版本、未上板，板况不变。已在Makefile增加该宏映射，重建使用新输出目录。预定1520→1500µs、20µs阶跃，保护参数不变。
- R433A_R2构建通过：BIN 18,436B SHA256=`d4ac7a3cac4a44b94b46d53cb02a9256977202f00fa4363e5aadbd8f67ef8add`；`src/app_entry.c` SHA256=`071cac58e99143e50eacf26d5f85b7ac1e360d4c6a729dcf1dd18cb62ada7b16`，`Makefile` SHA256=`74ded125aedab435f36b9905c41b9522d59a667e34daa67f6f5f61bcf6221608`，builder SHA256=`a506105668ae5cdb2391a540feb826abcadb760bf2e5fc6c24eb6d10fd946486`。manifest=`build/releases/V10.6_R433A_REVERSE20_SETTLE100_20261215_R2/manifest.json`。已under-reset下载；该版本反向试验已结束。
- R433A_R2已下载运行并单次触发1520→1500µs。起点3763ADC，目标3725；反馈区间3761–3768（相对起点−2至+5），反向PWM tick4485、正向0，500ms超时后active0/duty0、core Running。**没有可确认的机构位移，反向子测未通过**。证据`firmware/evidence/r10_r16_motion_phase_20261215/r433a_reverse20_no_motion.json`。当前板R433A停机。
- R434A仅移除反向drive专用180‰限幅，正反向均受220‰上限约束；保留100‰SETTLE下限、48ADC保护和500ms截止。`src/app_entry.c` SHA256=`d023824c917a64011612fad1b73f32262d57f45e223020a6e7bf44563cce08a4`；BIN 18,420B SHA256=`3ede2a3d24e56d313da7ef25b2a4e756de902e687659a372cc29728a43047e2c`，manifest=`build/releases/V10.6_R434A_REVERSE20_DRIVE220_20261215/manifest.json`。已under-reset下载并完成测试。
- R434A在相同1520→1500µs阶跃下允许反向drive到220‰：起点3764ADC、目标3726，最低/终点3729，偏差3ADC；350ms coast，反向/正向tick=1171/42，stop flag=1，未触发48ADC保护或500ms截止，active0/duty0、core Running。**反向20µs短步子测通过**；与R433A 180‰无位移形成明确对照。R10/R16整项仍未通过。证据`firmware/evidence/r10_r16_motion_phase_20261215/r434a_reverse20_drive220_pass.json`；当前板R434A停机，反馈约3729，继续反向远离高端。
- R435A构建通过：1550→1500µs反向50µs阶跃，位置限额112ADC、220‰上限、500ms截止；BIN 18,424B SHA256=`82e94fbac695ee4ed959552ddfb745d86b0c524ce9e9d3eac0ca10062205c3b5`，`app_entry.c` SHA256=`d023824c917a64011612fad1b73f32262d57f45e223020a6e7bf44563cce08a4`；manifest=`build/releases/V10.6_R435A_REVERSE50_GUARD112_20261215/manifest.json`。已下载并完成单次动作。
- R435A实测：起点3732ADC、目标3636，最低反馈3624、停机反馈3625，最大位移108ADC；最终越过目标11ADC。反向/正向tick=1731/134，248ms进入COAST，保护标志置位，active0/duty0、core Running；未到500ms超时，绝对位移未超过112ADC。**大段可驱动并制动，但终点误差超±8窗3ADC，R10/R16仍未通过**。证据`firmware/evidence/r10_r16_motion_phase_20261215/r435a_reverse50_guard112.json`；当前板R435A停机，位置继续远离高端。
- 下一步只增加预测制动提前余量8ADC（24→32），同样−50µs/112ADC/500ms复测停车误差；驱动和SETTLE参数保持不变。
- R436A源码只将motion-phase预测制动余量24提高到32ADC；其余沿用反向50µs、220‰驱动、100‰SETTLE下限、112ADC硬保护和500ms截止。`src/app_entry.c` SHA256=`758c13a654eb78dec3f7a003695dc346a47075008ba482e7abab1222870552fb`；Ubuntu构建通过，BIN 18,424B SHA256=`fc3c90c2686079eb29bd90acddb7c539d2fc7312fd6fd505abbb27cf59e0e129`；manifest=`build/releases/V10.6_R436A_REVERSE50_MARGIN32_20261215/manifest.json`。已下载并完成一次复测。
- R436A实测：起点3625ADC、目标3529，最低/退出反馈3534，目标差−5ADC；峰值位移91ADC。反向/正向tick=1806/167，266ms进入COAST，未触发112ADC保护或500ms截止，active=0、软件servo duty=0、core Running。**反向50µs受限子测通过，终点在±8ADC窗内**。profile-clear记录到的HBridge duty −100是在后续stop-publish coast之前读取；未测外部PA6/PB0电气波形。证据`firmware/evidence/r10_r16_motion_phase_20261215/r436a_reverse50_margin32_pass.json`；当前板R436A停机，反馈约3534ADC。
- 下一步验证反向100µs内部命令：1600→1500µs，驱动220‰、位置限额240ADC、500ms硬截止；方向继续远离高端，动作后读取目标误差/保护/阶段数据。
- R437A构建通过：反向100µs（1600→1500µs）、32ADC预测制动余量、240ADC硬位移限额、220‰drive、100‰SETTLE和500ms截止。`src/app_entry.c` SHA256=`758c13a654eb78dec3f7a003695dc346a47075008ba482e7abab1222870552fb`；BIN 18,420B SHA256=`4c74a24a4c5547da9bed2253b198f41b52c659e465b521e8f2883251e6f2c204`；manifest=`build/releases/V10.6_R437A_REVERSE100_GUARD240_20261215/manifest.json`。已下载并完成一次内部动作。
- R437A已under-reset下载并完成测试：起点3535ADC、目标3342，最低/停稳反馈3350，误差8ADC；位移峰值186ADC，反向/正向tick2728/181，375ms进入COAST，未触发240ADC保护或500ms截止，active0/duty0、core Running。**反向100µs受限子测通过（终点在±8边界）**；R10/R16整项未通过，外部桥脚波形未测。证据`firmware/evidence/r10_r16_motion_phase_20261215/r437a_reverse100_guard240_pass.json`；当前板R437A停机，反馈约3350ADC。
- R434A源码只移除反向drive专用180‰限幅；反向与正向都受220‰配置上限约束。保留反向制动设置、20µs反向步、48ADC位置保护和500ms截止。`src/app_entry.c` SHA256=`d023824c917a64011612fad1b73f32262d57f45e223020a6e7bf44563cce08a4`；Ubuntu构建通过，BIN 18,420B SHA256=`3ede2a3d24e56d313da7ef25b2a4e756de902e687659a372cc29728a43047e2c`，manifest=`build/releases/V10.6_R434A_REVERSE20_DRIVE220_20261215/manifest.json`。当前板R433A停机，待under-reset下载及单次反向阶跃。
- R432A将诊断SETTLE最低输出由80提高至100‰，其它设置不变（20µs阶跃、220‰总上限、48ADC位移保护、500ms截止）。`src/app_entry.c` SHA256=`3401f1563766352a75d480202c9f8b73827d855e6fc02a456c0b5de6258a1e1f`；Ubuntu构建通过，BIN 18,436B SHA256=`322fcbbf10f440d4d56a29f60e1b4b5b5a72ad356f7a8f47ebe46b81604bafba`；manifest=`build/releases/V10.6_R432A_STEP20_SETTLE100_20261215/manifest.json`。R432A已under-reset下载运行并完成一轮单步；当前已停机。
- 首次构建失败：在快环中引用了不存在的`abs_error_q4`局部变量。已改用该函数现有的`abs_error`换算Q4比较；失败构建未下载，板况不变。重建产物使用独立R430A_R2目录，保留失败日志便于追查。

## 2026-11-25 离板进展

- 新增的`inc/lcdm_motion_phase.h`把反向制动开始/结束从customer profile固定阶段时间改为决策接口：由signed位置误差、反馈速度、qualified stopping distance/保守回退距离选择阶段，并在速度进入停止带前锁住BRAKE阶段；硬超时独立coast。该层尚未接入生产路径。
- 阶段决策器边界向量现为C99/C11及UBSan **25/25通过**，覆盖反号撤刹、BRAKE_COAST、距离相关驱动斜坡和残差按误差收敛。先前固定驱动版本压力扫掠7/13收敛；增加两级斜坡后同一13组固定合成工况13/13收敛，参数仅用于该合成模型，不是产品默认值；详见`docs/r16_validation_20261111.md`。
- **R10仍未通过**：离板决策器及合成对象子测试通过，但算法尚未接入生产路径，也没有本候选构建/下载、实体双路桥脚波形和真实零速附近速度证据。下一步先完成客户波形回放边界与生产接入审查，再安排受限实板验证；不是重新怀疑已确认的H桥硬件方向。

### 2026-11-25 输出路径安全门复核

- `src/app_entry.c`中customer-active分支设`customer_profile_direct=true`，因此跳过普通输出分支的`LCDM_SERVO_REVERSE_DEAD_MS=8`换向空档、`lcdm_servo_apply_slew()`和方向报警检查。它直接用定时profile换向，不适合作为新反馈决策器的接入点。
- 新决策器若进入板测，必须走普通输出guard；反向dead-time期间要继续保留BRAKE阶段状态，但不得把这段零输出等待计入主动制动持续时间。接入前需有主机测试覆盖FWD→deadtime→REV、REV→deadtime→FWD、超时/无效反馈coast及duty限幅。
- 这轮未修改生产`app_entry.c`、未构建或下载。USBee四个归一化制动边界向量8/8通过，见`docs/r16_validation_20261111.md`；这只验证决策阈值及正反方向符号，不验证物理空档。

## 2026-11-25 输出guard抽取与Ubuntu构建

- 新增`inc/lcdm_output_guard.h`，把原普通LCDM路径的方向空档、tick回绕和同向duty slew抽为生产/主机共用helper；`src/app_entry.c`普通输出路径改用该helper。实际行为沿用原规则：大于等于180‰的反向请求先coast 8ms，小请求沿原有slew规则降至0；customer直驱分支仍未改，也未接入新motion phase planner。
- `tools/r10_host_sim/test_lcdm_output_guard.c`以C99/C11、`-Wall -Wextra -Werror -fsanitize=undefined`分别运行，**9/9通过**：正反换向、deadtime等待/到期、tick回绕、slew斜率、低幅换向及大elapsed饱和。
- Ubuntu TSSOP20生产LCDM构建通过：`build/releases/V10.6_R10_OUTPUT_GUARD_20261125_R1/`；BIN 16,360B，SHA256=`a9541b7b7011d9e01156d68f443145b356e1a951e1698ef334f909211adde1b0`。manifest逐文件记录SDK、flags和源码哈希；`flashed=false`。这次只构建，没有下载或动作。
- helper SHA256=`38afa26bc22e398222fe1b3060d7a89542ce0084f8de77cf75a71c33ce9a28d4`；测试SHA256=`de1d5286d8e9537a69eba7907fff9976283a6ec84277c295f911a29f8497a5c0`；`src/app_entry.c` SHA256=`a8b2587abce0faab1c2837cd87cb8985b3785f93637aabd909c492781b4bc1cc`。
- **R10仍未通过**：输出guard生产构建和离板测试通过，但customer profile仍绕过该guard；新反馈阶段planner尚未接入，实体双路桥脚/速度、零速切断和无反向再加速还未测。下一步为新planner建立受保护的生产入口并构建显式候选；之后才适合首个中段低能量板测。

### 2026-11-25 快环接入检查与镜像容量

- `src/app_entry.c`增加默认关闭的`SERVO_ENABLE_LCDM_MOTION_PHASE_TEST`路径：复用反馈速度、已学习的制动样本/停车距离，阶段输出走普通方向换向空档、duty slew和方向报警；使用500ms绝对H桥截止。未训练模型时驱动请求为0。试验占空配置200‰/制动200‰/收敛80‰，仅用于受限候选构建，不是标定参数或产品默认值。
- `Makefile`增加特性开关并要求LCDM运行快环；`tools/build_v10_ubuntu.py`增加独立构建选项、关闭本试验不需要的触摸RX，并校验编译日志中的运行快环与阶段器宏。曾误用`--production-lcdm`构建，结果不包含位置控制快环且BIN与普通镜像相同；已识别并修正，不能把该次构建当成阶段器验证。
- 首次快环镜像超Flash 628字节。随后为阶段测试关闭触摸菜单/接收路径、保留只读诊断页并重建，得到可链接候选：`build/releases/V10.6_R10_R16_MOTION_PHASE_CANDIDATE_20261125_R10/`，BIN 17,452B，SHA256=`04b773f82bb6c8ef3e73dd415e21c50f34eab952fa110e55f05d4a9fc753ddef`，manifest=`flashed:false`。构建日志确认快环和阶段器宏均实际进入编译；代码区余量2,644B。镜像通过SWD写`g_lcdm_motion_phase_arm_request=0x50484153`单次arm，等待≥400µs命令变化后运行；200‰占空上限、8 ADC count位移锁存和500ms绝对截止。LCD页显示PWM/目标/反馈/误差/duty/阶段/arm状态。未下载。
- LCDM初始化与每次整页绘制落实固定顺序：切`page 0`并等待，`ref_stop`，`vis 255,0`，`tsw 255,0`，`sendxy=1`，自绘，`ref_star`后立即`ref_stop`；试验页按字段变化更新，避免高频重绘。R54既有触屏防花屏确认仍适用。
- 离板检查：客户制动算术12/12；阶段器C99/C11 + UBSan各25/25；输出guard C99/C11 + UBSan各9/9；阶段器+guard联合C99/C11 + UBSan各6/6；USBee切换边界8/8；合成对象13/13。均不构成R10实机通过。
- 联合用例覆盖反馈方向需反刹、反向前8ms coast、到期后允许反向输出、500ms截止和反馈无效零输出；源文件`tools/r16_host_sim/test_lcdm_motion_phase_guard.c`。
- 本轮输入哈希：`src/app_entry.c`=`6225fa6cbad1480e6af0012ae2b94eb2ef1e37a5591032ac50c60e793fb83408`；`Makefile`=`c505e7a81734ec5f999dab05d38e8908863c229ed9d6cd64bcc7f7f4eb15fd6c`；`tools/build_v10_ubuntu.py`=`54dc29bc8b1a52312ee6612128f62a374791322ac9d7749572d9410f92af049c`；联合测试=`e0ce34711df355526d4062d46c8d4d877fd7fb2ec2762e026afa22e3ccefde1a`；最终候选BIN=`04b773f82bb6c8ef3e73dd415e21c50f34eab952fa110e55f05d4a9fc753ddef`。
- **R10未通过**：候选已能构建，但仍未下载；还缺板上目标—反馈—速度—signed duty与双桥脚同步证据，以及零速归零/不反向再加速核验。无需用户操作；下一步先只读识别并备份板上整片，再选择这份候选做单次中段受限动作。

### 2026-11-25 R10候选下载与只读状态

- 下载前板为R66：20,480B整片SHA256=`e7c4147165c6b115c2fd735a0994c04fe61f86d25b39b3d626633f090cb80429`；应用与R66 BIN逐字节匹配，末384B与此前归档一致。备份`build/board_readback/20261125_motion_phase_preflash/before.bin`。
- R10候选按2MHz under-reset下载；读回20,480B整片SHA256=`971f9f28554dde101284d6bd2f2e9d59c66c692ae36d7552d8ee807d98570995`，前17,452B与R10 BIN逐字节匹配，末384B保持一致，版本`P50 V10.6R10R16P`，SP=`0x20000c00`、PC=`0x08004165`、核心Running。读回和报告在`build/board_readback/20261125_motion_phase_postflash/`。
- SWD只读3帧显示：phase=COAST、arm request=0、armed=0、customer active=0、signed duty=0、反馈约2390 ADC、VDD约3176–3182mV。没有触发马达；输入命令脉宽仍为无效初值65535，确认这版缺内部测试源，无法自行生成命令。这也是换成R11自生1500/1550µs源的原因。
- R10板上图像尚无用户目视确认；R10没有执行任何运动。此后R11候选增加SWD可控的内部命令源和一次性arm，输出仍限制200‰/8 ADC/500ms。

### 2026-11-25 R11动作复盘与R12候选

- R11内部源确有1500→1550µs切换，目标ADC约2048→2144；当前反馈约2392ADC，未观察到输出duty或位置响应。静态映射中心偏差约344ADC，导致该次动作不能用于判断H桥或阶段算法是否工作。
- R12在首次有效中立样本把1500µs目标锚定到当前反馈，并增加阶段signed-duty请求、最终HBridge duty、误差和反馈有效标志。候选BIN 17,476B SHA256=`e9b517d74e7060d3b5c63bd57f5dc742f0d87a4e0b27598a1c6be577dff188d6`，Ubuntu构建通过；默认内部源关闭、arm=0。
- R12以2MHz under-reset下载；20,480B整片SHA256=`791138f224a68a555c95aacefbcbe09bc77a0d9ebb3c4c1e62465aab989513d0`，17,476B应用与BIN匹配，尾384B与R11相同，核心Running，PC=`0x08004229`。只读快照确认arm=0、内部PWM=0、active=0、signed duty=0，反馈约2392ADC。当前板为R12 idle，尚未在R12运行动作。
- 先核实R12的中立锚定与新遥测字段后，再决定同一小幅限幅动作。不得直接放大PWM或位置范围。R10实板验收仍未通过；桥脚波形需要示波器/逻辑分析仪实测。

### 2026-11-25 R13–R16分级驱动结果（当前板R16）

- R13–R16均使用1500/1550µs内部命令、live反馈锚定、8 ADC count位移保护、500ms硬截止；只逐级调整启动占空请求下限40→160→200‰，上限始终200‰。每轮仅一次arm，结束后HBridge `s_duty=0`、state=COAST、核心Running。
- R14（请求峰值137‰）：501个有效阶段周期，阶段DRIVE→TIMEOUT，误差93–99 ADC；raw反馈2390–2394。正向PWM ISR计数增加3490、反向0。
- R15（请求峰值184‰）：501个有效周期，误差93–97 ADC；raw反馈2390–2394。正向PWM ISR计数增加4982、反向0。
- R16（请求峰值200‰）：501个有效周期，阶段位图含DRIVE与TIMEOUT，误差95–100 ADC；raw反馈2390–2395（动作监控raw总范围2389–2396）；正向PWM ISR计数增加4982、反向0。VDD约3158–3207mV。反馈变化仍落在原始静态波动范围内，不能确认位置改变。ISR计数证明固件执行了正向输出函数，不等价于示波器确认PA6/PB0电气波形。
- R16 BIN 17,772B SHA256=`d681df196f8ee06b0db11f1d309264cfb53940cd5c0f39afe611b98b79f83c0e`；下载后全片SHA256=`14c3f78c67b3f2afb346fe3c0b326603cd09743957baf41f8e6eeecae2a11fc6`，应用逐字节匹配、末384B与R15一致，核心Running。当前板R16，内部源仍启用但一次性arm已消费，active=0、实际HBridge duty=0/state=coast。
- **R01/R10未通过**：三档小范围正向请求都未获得可区分于静止噪声的ADC位移；反向制动、速度过零、真实H桥针脚波形和客户曲线仍未验证。先核对PA6/PB0波形或电机端PWM/电流，并确认机构实际响应；不继续盲目加大PWM。

### 2026-11-25 R17/R18 MCU焊盘回读与短时占空递增

- 用户授权由我自动按受限小步执行，不要求用户观察示波器。R17新增正向PWM导通时PA6/PB0 GPIO IDR读取；一次200‰/500ms动作中两脚各高4,982个ISR样本、错配0，核心正常。该证据到MCU焊盘为止，不能证明芯片桥输出/电机端电气量。
- R18把试验占空由200‰调至220‰，总硬截止收紧至60ms、位置锁存仍8 count、单次arm。构建17,976B，BIN SHA256=`88e3152efb915e75b0fa974f2238580e8b13c49abc06de575266417d2dcbb40b`；实际编译宏核实220‰/60ms。under-reset下载后整片SHA256=`e057ce65716f63a9882f153efc55b7dd77ec5661195deb5f6e6e26098dbc3686`，应用匹配、最后384B不变、核心Running。
- R18实测61个有效快环周期，正向请求峰值220‰、PA6/PB0 IDR高采样639/639、错配0、反向0；raw ADC 2,389–2,394，锚点2,390，无可确认机械位移。TIMEOUT后active=0、duty=0/coast。R10仍未验证实际双路H桥输出、反馈速度过零、主动制动及无反向再加速；当前板为R18安全空闲。

### 2026-11-25 R19板测

- R19构建配置240‰占空、60ms绝对截止；8-count位置锁存及单次触发保留。BIN SHA256=`19d3c48a4486d80d15c66202a3b2203b5ddc16f355759d9a2fe108c5e28a24b5`，under-reset下载后整片SHA256=`9acd64b9a4a7f911976d934c3dea8c24dc55259b9c923c6661999c428a78cc65`，应用匹配、最后384B保持、核心Running。
- 动作61个有效周期后TIMEOUT；PA6/PB0 MCU焊盘高电平采样702/702、错配0，桥反向0；raw ADC 2,390–2,393，锚点2,391。没有可确认位移，结束后coast。R10仍未通过，板当前R19 idle。

### 2026-11-25 R20受限上限复测

- 构建器加入受限试验参数：占空100–250‰，硬截止60–500ms；R20使用250‰、60ms，8-count锁存和单次arm。BIN SHA256=`eec0462e725bedaff43581c65e91c8543d45ed86b47c389f58c6bfc338b2ffb9`，under-reset下载后整片SHA256=`6b33d765ecdef4ca0fc6af60bb3ea757e8dc2b67825f628ab77e8fecb6697ba0`，应用匹配、最后384B保持、核心Running。
- 一次动作61有效周期后TIMEOUT；PA6/PB0焊盘回读752/752、不匹配0、反向0；raw ADC 2,390–2,394、锚点2,392，没有可确认机械响应，结束coast。R10未通过；当前板R20安全空闲，试验占空达到本轮上限，不继续增大。

### 2026-11-25 R21小步试机

- R21配置275‰上限、60ms绝对截止和8-count位置锁存；BIN SHA256=`b13c9770e1e9a46cbceecadfa1cb1ac78ac0711d6044acde83352d3087cbe93c`。under-reset下载后整片SHA256=`4bd6f6abcc6b86f82abf547e6c185fb683ed95fd93b85a57d66bdef292beb3a0`，应用匹配、最后384B保留、核心Running。
- 一次动作61有效周期后TIMEOUT；PA6/PB0焊盘高回读808/808、错配0，反向0；反馈raw 2,390–2,395、锚点2,392，无可确认位移，结束coast。R10未通过，当前板R21 idle。

### 2026-11-25 R22受限300‰复测

- 构建参数范围调整至诊断占空100–300‰、硬截止60–500ms；R22采用300‰/60ms、8-count锁存、单次arm。BIN SHA256=`88c54d0fa5031567cc10c8d084e565788bfaae24a913000ea6b4618b696669b4`；under-reset下载后整片SHA256=`5f4feccb5f547d50ec57cca011ab9b59f6c01ab23df72ed8f5e4a1f12825ef94`，应用匹配、尾384B保持、核心Running。
- 动作61有效周期后TIMEOUT；正向PWM tick与PA6/PB0焊盘高回读均864，错配0、反向0；raw ADC 2,390–2,393、锚点2,391，没有可确认机械位移。结束后active=0、duty=0/coast。当前R22 idle；R10仍未通过。

### 2026-12-15 R10回归复核

- 重新运行客户制动速度缩放测试：12/12通过，报告`firmware/evidence/r10_review_20261215/customer_brake/report.json`，SHA256=`b414f64f19790e46277c0e05c69bd85f3325e3079929a285096e4839ec96e47e`。覆盖方向、低速和反向速度归零、速度比例缩放、占空上限及32位极值；只证明纯函数算术。
- 重新编译并运行阶段器+输出guard联合测试（C11、UBSan）：18/18通过，输出`firmware/evidence/r10_review_20261215/motion_phase_guard`，SHA256=`a1fa654951763d1bebdd0c017a5462f5264cbabcb6a54857fb7ea0cc0cb20b46`。覆盖换向前8ms coast、空档后反向输出、无效反馈/硬超时零输出、位置保护刹车及速度过零后撤掉反向转矩。
- 源码复核：`SERVO_ENABLE_LCDM_MOTION_PHASE_TEST`候选分支可把规划器接进快环，并经过普通输出guard、slew、方向报警和500ms硬截止；它并非默认产品路径。默认customer固定时序分支仍直接驱动并绕过普通guard，且仍按固定时间切换阶段。
- 本轮未构建、下载或驱动电机。没有与该候选匹配的板上速度、signed duty、阶段及双桥脚同步波形；零速附近切断时刻和反向再加速仍未验。R10保持未通过。

### 2026-12-15 R438A正向100µs受限子测

- 目标：从上一轮反向100µs停点附近执行正向100µs内部脉冲，确认大步在受限条件下可完成，并记录相对位移与停车误差。候选R438A配置驱动上限220‰、SETTLE下限100‰、制动余量32ADC、240ADC绝对位移保护和500ms硬截止。Ubuntu构建通过；BIN 18,420B，SHA256=`7d8f25f49196f5ffe3270209672cb9b6f771b751411dee23da7b4d0578cf8f4f`；`src/app_entry.c` SHA256=`758c13a654eb78dec3f7a003695dc346a47075008ba482e7abab1222870552fb`。manifest：`build/releases/V10.6_R438A_FORWARD100_GUARD240_20261215/manifest.json`。
- 下载前只读快照确认核心Running、反馈约3350ADC、active=0、bridge duty=0；R438A使用2MHz under-reset下载。启用内部PWM后，从1500µs锚定起点执行单次1500→1600µs阶跃，无外部PWM输入。
- 结果：起点反馈3351ADC，目标3544ADC；峰值反馈3552ADC（相对起点+201），最终反馈3549ADC，目标误差−5ADC。动作431ms结束，未触发240ADC位置保护或500ms超时；正/反向PWM计数3145/195，PA6/PB0 MCU焊盘读回3145/3145，不匹配0；active=0、HBridge duty=0、核心Running，VDD遥测约3311mV。证据`firmware/evidence/r10_r16_motion_phase_20261215/r438a_forward100_posttest_telemetry.json`。
- **正向100µs受限子测通过；R10/R16整项仍未通过。** MCU焊盘计数不是独立电气波形；客户整段曲线、多段重复性、零速附近真实桥脚同步波形及回程尾部对照尚缺。当前板R438A已停机，单次arm已消费。下一步优先完成同条件短段/长段对照或受保护的反向方向复核，并保留至少约240ADC位移保护；不触碰机构端点。

### 2026-12-15 R439A配对反向100µs复测

- R439A使用与R437A相同BIN（18,420B，SHA256=`4c74a24a4c5547da9bed2253b198f41b52c659e465b521e8f2883251e6f2c204`）：1600→1500µs反向100µs，220‰上限、100‰SETTLE下限、32ADC制动余量、240ADC保护、500ms截止。构建清单在`build/releases/V10.6_R439A_REVERSE100_GUARD240_20261215/manifest.json`；2MHz under-reset下载，动作前反馈约3549ADC、active=0、duty=0。
- 配对结果：起点3552ADC、目标3359ADC、最低3353ADC、终点3357ADC，目标误差+2ADC、峰值位移199ADC；395ms结束coast，无位置保护或超时。反/正向PWM计数2949/201，PA6/PB0 pad mismatch=0；active=0、HBridge duty=0、核心Running，VDD约3313mV。原始快照`firmware/evidence/r10_r16_motion_phase_20261215/r439a_reverse100_posttest_telemetry.json`，摘要`r439a_reverse100_guard240_pass.json`。
- **反向100µs配对子测通过**：与R438A正向100µs终点约3549ADC相比，本轮回到3357ADC，距R438A原始起点3351ADC约6ADC。该往返只验证内部命令下的单次短段位置响应和软件停机，不代表外部桥脚波形或客户完整曲线通过。当前板R439A idle/coast。下一步用同样正向100µs再重复一轮，评估往返重复性；保持240ADC保护和500ms截止。

### 2026-12-15 R440A正向100µs重复性

- R440A使用与R438A相同镜像（BIN SHA256=`7d8f25f49196f5ffe3270209672cb9b6f771b751411dee23da7b4d0578cf8f4f`），正向1500→1600µs，220‰上限、240ADC位移保护和500ms截止。构建manifest：`build/releases/V10.6_R440A_FORWARD100_REPEAT_GUARD240_20261215/manifest.json`；2MHz under-reset下载，动作前反馈3357ADC、active=0、duty=0。
- 遥测：起点3356ADC，目标3549ADC，峰值3554ADC、终点3552ADC，终点误差−3ADC，峰值位移198ADC；406ms结束coast，未触发位置保护或超时。正/反向PWM计数3331/388，PA6/PB0 pad mismatch=0；active=0、HBridge duty=0、核心Running，VDD约3311mV。原始快照`firmware/evidence/r10_r16_motion_phase_20261215/r440a_forward100_posttest_telemetry.json`，摘要`r440a_forward100_guard240_repeat_pass.json`。
- 与R438A首测相比，峰值位移差3ADC、终点目标误差差2ADC；两次正向100µs受限动作在当前板和供电下表现接近。该小样本重复性仅支持此诊断工况，不代表全曲线/全电压重复性。当前板R440A idle/coast；R10/R16仍未通过完整客户波形验收。

### 2026-12-15 R441A反向100µs重复性

- R441A与R439A使用同一镜像，BIN SHA256=`4c74a24a4c5547da9bed2253b198f41b52c659e465b521e8f2883251e6f2c204`；反向1600→1500µs，220‰上限、240ADC位移保护、500ms截止。manifest：`build/releases/V10.6_R441A_REVERSE100_REPEAT_GUARD240_20261215/manifest.json`；under-reset下载后核心Running，动作前反馈约3553ADC、active=0、duty=0。
- 结果：起点3555ADC、目标3362ADC、最低和终点均3364ADC，终点误差−2ADC，峰值位移191ADC；356ms结束coast，无位置保护或超时。反/正向计数2727/282，PA6/PB0 pad mismatch=0；active=0、HBridge duty=0、核心Running，VDD约3315mV。原始证据`firmware/evidence/r10_r16_motion_phase_20261215/r441a_reverse100_posttest_telemetry.json`及`r441a_reverse100_guard240_repeat_pass.json`。
- 与R439A反向100µs首测相比，峰值位移差8ADC、目标误差差4ADC；反向重复动作也停入±8ADC目标窗。当前板R441A idle/coast。此两次样本不覆盖供电变化、负载变化或完整客户曲线，R10/R16仍未通过。

### 2026-12-15 R442A缩短固定制动保持后回归

- 源码修改：`src/app_entry.c` motion-phase诊断分支把反向输出最低保持由`换向空档8ms+16ms`缩至`8ms+4ms`，希望更早交回速度决策器；默认customer profile未改。源码SHA256=`0f103aec161bae8e48611818dc3e7081b84d05b78c685b0552776a48b6bfcc73`。Ubuntu构建通过，BIN18,420B SHA256=`441ba77194a06d9aded50af05fe851b57dd53ead4a4fa985a5ab63f4e1142244`，manifest=`build/releases/V10.6_R442A_FORWARD100_BRAKEHOLD12_GUARD240_20261215/manifest.json`；2MHz under-reset下载成功。
- 在当前反馈3364ADC处单次正向1500→1600µs；起点3364、目标3557、峰值3571、终点3568ADC，目标误差+11ADC，峰值位移207ADC。379ms后coast；未触发240ADC保护或500ms超时；正/反向PWM计数3049/80，pad mismatch=0；结束active=0、duty=0、core Running，VDD约3309mV。
- **该制动保持缩短方案失败并拒绝作为通过配置**：终点误差超出±8ADC窗；反向输出计数80，低于原24ms保持R438A/R440A的195/388，伴随过冲增大。证据`firmware/evidence/r10_r16_motion_phase_20261215/r442a_forward100_brakehold12_overshoot.json`及原始遥测。当前板R442A停机；不再向高端动作。下一步先回到更长保持配置或在安全方向尝试中间值，逐一比较反向制动量和终点误差，保留240ADC/500ms保护。

### 2026-12-15 R443A中间保持反向100µs

- 源码将固定反向保持改为`换向空档8ms+12ms最低输出`，之后交由反馈制动决策器继续判断。`src/app_entry.c` SHA256=`d95a96e2127bae47c4a922bcf7517c47dddaeb48a7ce67f90d3446218a58b135`；Ubuntu构建通过，BIN18,420B SHA256=`ea9d24a92454a5467a260df17d649db8b38f0109ac47bc803207dac6708320b`；manifest=`build/releases/V10.6_R443A_REVERSE100_BRAKEHOLD20_GUARD240_20261215/manifest.json`。2MHz under-reset下载前反馈约3571ADC、active=0、duty=0。
- 单次反向1600→1500µs：起点3571、目标3378、最低3373、终点3375ADC，峰值位移198ADC、目标误差+3ADC；339ms后coast，未触发240ADC保护或500ms超时。反/正向PWM计数2782/232，PA6/PB0 mismatch=0；active=0、HBridge duty=0、核心Running，VDD约3313mV。证据`firmware/evidence/r10_r16_motion_phase_20261215/r443a_reverse100_brakehold20_pass.json`及raw遥测。
- **20ms保持下反向100µs子测通过**；12ms配置的失败结果仍有效，20ms尚需正向复核后才可用于双向参数候选。当前板R443A idle/coast；R10/R16全曲线和外部波形仍未验。

### 2026-12-15 R444A中间保持正向复核失败

- R444A沿用R443A源码和20ms总固定保持（换向空档8ms+12ms最低输出）；BIN SHA256=`ce0f4c24704f4f7b8b3207d7fa04adfee30cf700ed1b95be6b508211948e389a`，manifest=`build/releases/V10.6_R444A_FORWARD100_BRAKEHOLD20_GUARD240_20261215/manifest.json`。2MHz under-reset下载；动作前反馈约3377ADC、active=0、duty=0。
- 单次正向1500→1600µs：起点3377、目标3570、峰值3593、终点3592ADC，峰值位移216ADC，终点误差−22ADC；395ms结束coast，未触发240ADC保护或500ms超时。正/反向PWM计数3203/255，PA6/PB0 mismatch=0；active=0、duty=0、core Running，VDD约3313mV。证据`firmware/evidence/r10_r16_motion_phase_20261215/r444a_forward100_brakehold20_overshoot.json`及raw遥测。
- **20ms总保持呈方向不对称**：R443A反向+3ADC，本轮正向−22ADC，故不放行为通用设置。当前板R444A idle/coast，反馈约3592ADC，接近已报告高端方向；停止向高端测试。下一步恢复有正反向证据的24ms设置，并只向低端方向验证。

### 2026-12-15 R445A恢复24ms保持

- `src/app_entry.c`已恢复`LCDM_SERVO_REVERSE_DEAD_MS+16ms`（总24ms）设置，源码SHA256=`758c13a654eb78dec3f7a003695dc346a47075008ba482e7abab1222870552fb`，与R437/R439基线源码一致。R445A BIN18,420B SHA256=`4c74a24a4c5547da9bed2253b198f41b52c659e465b521e8f2883251e6f2c204`，manifest=`build/releases/V10.6_R445A_REVERSE100_RESTORE_BRAKEHOLD24_GUARD240_20261215/manifest.json`；under-reset下载成功。
- 从反馈3592ADC执行反向100µs，目标3399、最低3404、终点3405ADC，峰值位移188ADC、终点误差−6ADC；376ms coast，未触发240ADC硬位移保护或500ms超时。反/正向PWM计数2681/221，pad mismatch=0；stop_flags=1（残差修正标志），active=0、HBridge duty=0、core Running，VDD约3313mV。摘要和raw遥测见`firmware/evidence/r10_r16_motion_phase_20261215/r445a_reverse100_restore24_pass.json`及对应telemetry文件。
- **24ms基线反向100µs子测通过**。R442/R444的12/20ms缩短配置分别出现+11/−22ADC失败，因此本诊断候选保留24ms；R10/R16完整客户曲线、供电跨度和外部桥脚仍未验。当前板R445A停机，反馈约3405ADC，远离报告高端，active=0、duty=0。

### 2026-12-15 R446A正向50µs短段

- R446A使用恢复的24ms保持基线，源码SHA256=`758c13a654eb78dec3f7a003695dc346a47075008ba482e7abab1222870552fb`；BIN18,240B SHA256=`c8324b610f73138f19e801c9c760141d7a382457ce0faa65191abddba15325b9`；manifest=`build/releases/V10.6_R446A_FORWARD50_BRAKEHOLD24_GUARD240_20261215/manifest.json`。下载先因本机DAPLink中转延迟未确认完成，随后确认无活动SWD进程、只读检查板处于core Running/active0/duty0后重跑under-reset成功；未并行访问DAPLink。
- 单次1500→1550µs：起点3406ADC、目标3502、峰值3506、终点3504ADC；位移100ADC、目标误差−2ADC。325ms后coast；未触发240ADC位置保护或500ms截止。正/反向PWM计数2269/216，PA6/PB0 mismatch=0；active=0、HBridge duty=0、core Running，VDD约3315mV。证据`firmware/evidence/r10_r16_motion_phase_20261215/r446a_forward50_guard240_pass.json`及raw遥测。
- **正向50µs受限子测通过**；与R436A反向50µs误差+5ADC同属±8ADC窗口，但两轮保护窗和起点不同，不能当成严格成对误差统计。当前板R446A停机、反馈约3504ADC。R10/R16全曲线及外部电气波形仍未验。

### 2026-12-15 R447A反向50µs配对子测

- R447A与R446A使用同一24ms保持基线和源码（`src/app_entry.c` SHA256=`758c13a654eb78dec3f7a003695dc346a47075008ba482e7abab1222870552fb`），BIN18,420B SHA256=`18d62b6cccc70442fefe3bcf34467b69f19eafa58ae59892584e082dd30a7f58`；manifest=`build/releases/V10.6_R447A_REVERSE50_BRAKEHOLD24_GUARD240_20261215/manifest.json`。DAPLink在2MHz首次连接重试时日志报`index out of range`，随后自动降到1MHz under-reset下载并恢复，核心Running。
- 单次反向1600→1550µs：起点3503、目标3406、最低3400、终点3402ADC，峰值位移103ADC，目标误差+4ADC；223ms结束coast，无240ADC保护或500ms超时。反/正向PWM计数1657/84，PA6/PB0 mismatch=0；active=0、HBridge duty=0、core Running，VDD约3302mV。证据`firmware/evidence/r10_r16_motion_phase_20261215/r447a_reverse50_guard240_pass.json`及raw遥测。
- **正反50µs受限配对子测通过**：R446A正向误差−2ADC，R447A反向误差+4ADC，两次均在±8ADC窗内并结束coast。当前板R447A停机、反馈约3402ADC。仍是内部PWM、单次短段；R10/R16完整客户曲线与外部双桥波形未验。

### 2026-12-15 R448A正向100µs完整轨迹采样复核

- 诊断采样只改记录节奏：前3项保持1ms采样，后续改为20ms，24项缓冲区覆盖约423ms；运动控制参数保持220‰、24ms反向保持、240ADC位移保护、500ms硬截止。源码SHA256=`64f514c167453069964002b8deaafc955b2e1114477bd9ea5c054c62f81f3f85`，Ubuntu构建通过；BIN18,420B SHA256=`7e70272e1f06de8a09e3682754228bb0fc6b2ccaefcfdb7dd1405e34e2bbdfcc`，manifest=`build/releases/V10.6_R448A_FORWARD100_TRACE20MS_GUARD240_20261215/manifest.json`。2MHz under-reset下载后读回核心Running、active=0、duty=0，内部脉冲源启用。
- 单次1500→1600µs：起点3403ADC、目标3596；轨迹最高/退出反馈3625ADC，即超过目标29ADC，位移222ADC，仍在240ADC绝对位移保护内。454ms后退出到COAST（exit reason 15=10+COAST phase），未触发500ms超时；正/反向PWM tick3317/284，PA6/PB0 pad计数错配0，结束active=0、duty=0、core Running，VDD约3311mV。轨迹记录覆盖0–423ms，完整24项，见`firmware/evidence/r10_r16_motion_phase_20261215/r448a_forward100_trace20ms_posttest_telemetry.json`。
- **本次正向100µs子测失败（目标窗±8ADC）**。轨迹在约162ms先进入反向制动，约182ms又回到正向驱动；约362ms才再次反向制动，表明低速过零后重新驱动和停车时机仍需分析。不得把此前R438A通过当作稳定复现；同方向两次100µs终点误差分别−5和−29ADC。当前板R448A停机、反馈约3625ADC，远离报告低端方向；保留当前镜像，不再向高端动作。R10/R16未放行。

### 2026-12-15 R449A反向100µs配对回程

- R449A保留R448A完整轨迹采样（前3项1ms、之后20ms），控制配置为220‰、24ms反向保持、240ADC位移保护和500ms硬截止；反向内部阶跃1600→1500µs。源码SHA256=`64f514c167453069964002b8deaafc955b2e1114477bd9ea5c054c62f81f3f85`，BIN18,420B SHA256=`de43456d652b288377fbfc6bb072dd701a8c519255f3ec307bbb8c5ad1d052ca`；manifest=`build/releases/V10.6_R449A_REVERSE100_TRACE20MS_GUARD240_20261215/manifest.json`。2MHz under-reset下载，动作前反馈3624ADC、active=0、duty=0、core Running。
- 单次反向100µs：目标3431ADC，最低3436、最终3437ADC，目标误差−6ADC；峰值位移188ADC。442ms进入COAST，未触发位置保护或500ms截止；反/正向PWM tick3000/178，PA6/PB0 pad mismatch=0，最终active=0、duty=0、core Running，VDD约3311mV。完整24项轨迹见`firmware/evidence/r10_r16_motion_phase_20261215/r449a_reverse100_trace20ms_posttest_telemetry.json`。
- **反向100µs配对子测通过（±8ADC）**，但R448A正向100µs误差−29ADC未通过，显示同幅脉冲当前呈方向不对称，不能据此放行R10/R16。R448A正向起点3403、终点3625；R449A反向从3624回到3437ADC。当前板R449A停机、反馈约3437ADC，位于更低反馈方向；未验证独立PA6/PB0电气波形和客户完整运动曲线。

### 2026-12-15 R450A双向残差修正入口复核

- 源码根因修正：此前诊断控制仅在`remaining_along > 5`（尚未越过目标）时启动COAST后的残差修正；现改为目标绝对误差大于5ADC即可触发，并在误差回到±5ADC前继续让阶段器按有符号误差决定方向。仅影响SWD单次运动诊断分支；240ADC行程保护和500ms硬截止不变。源码SHA256=`8ccf9f17486f37e0301a8cfe501b7c379c865226655f8e135fd2e0baaaafa9bf`。Ubuntu构建通过，BIN18,392B SHA256=`0d4617d221afc6fca5fcd478964ce8c84d043237b7b955f0594253f8e939089a`，manifest=`build/releases/V10.6_R450A_FORWARD100_BIDIRECTIONAL_CORRECTION_GUARD240_20261215/manifest.json`；2MHz under-reset下载。
- 从起点3438ADC执行正向1500→1600µs，目标3631；轨迹最高3654，退出3651ADC，目标误差−20ADC，位移峰值216ADC。500ms TIMEOUT退出，未触发240ADC位移保护；stop_flags=1证明过目标后启动了残差修正，但后段目标方向输出约−100‰，反馈从约3644缓慢到3651，没有进入±8ADC。正/反向PWM tick2946/952，pad mismatch0；active=0、duty=0、core Running，VDD约3311mV。原始轨迹`firmware/evidence/r10_r16_motion_phase_20261215/r450a_forward100_bidirectional_correction_posttest_telemetry.json`。
- **双向修正入口有效，但100‰残差驱动未克服机构空隙/负载，本次子测失败。**当前板R450A停机、反馈约3651ADC。此结果支持下一步只提高诊断残差修正的最小输出，不改产品默认值；测试方向须朝低反馈方向，避开报告高端。

### 2026-12-15 R451A反向100µs强残差候选回程

- 仅当诊断残差修正已启动时，将SETTLE最小输出提高到当前220‰上限；普通SETTLE仍为100‰。源码SHA256=`5c47c1486f3b0931b383535f694de36f2bdf11242ff2f0fe37d981bf50c634e6`，Ubuntu构建通过，BIN18,416B SHA256=`2dfbd518c6230d0c4705ada97ecede68841ae6c1fb98c19e3b228e3b16d44426`，manifest=`build/releases/V10.6_R451A_REVERSE100_STRONG_RESIDUAL_GUARD240_20261215/manifest.json`。板上2MHz under-reset写入后Running。
- 反向1600→1500µs：起点3651、目标3458、最低/终点3461ADC，目标误差−3ADC，位移峰值190ADC；327ms coast，未触发240ADC位移保护或500ms截止；反/正PWM tick2649/305，pad mismatch0，stop_flags=0（本次未进入残差修正），active=0、duty=0、core Running。遥测`firmware/evidence/r10_r16_motion_phase_20261215/r451a_reverse100_strong_residual_posttest_telemetry.json`。
- **反向100µs回程子测通过±8ADC**，但不能作为强残差设置的验证，因为stop_flags=0。当前板R451A停机、反馈约3461ADC；下一步在安全反馈方向复测正向100µs，让较强残差分支实际接受验证。

### 2026-12-15 R452A正向100µs强残差复测

- 使用R451A相同源码和220‰残差SETTLE下限，方向改为正向1500→1600µs。BIN18,416B SHA256=`6ac9f20219823512a4e4baccb2de124bb16741002d5b0de5eb67febf41a50a48`，manifest=`build/releases/V10.6_R452A_FORWARD100_STRONG_RESIDUAL_GUARD240_20261215/manifest.json`；2MHz under-reset下载，动作前反馈3463ADC、active=0、duty=0、core Running。
- 起点3462ADC、目标3655，峰值3672，最终3653ADC、目标误差+2ADC；位移峰值210ADC，未触发240ADC位移保护。stop_flags=1，残差校正启动后将反馈拉回目标附近，但500ms硬截止到时仍未COAST，exit reason16=10+TIMEOUT，故**不能判通过**。正/反向PWM tick2772/1067，pad mismatch0；结束active=0、duty=0、core Running。完整轨迹见`firmware/evidence/r10_r16_motion_phase_20261215/r452a_forward100_strong_residual_posttest_telemetry.json`。
- 本轮表明220‰校正将先前−20ADC终点误差改善到+2ADC，但需要超过500ms才能完成静稳判定。当前板R452A停机、反馈约3653ADC。下一步先回到低反馈区，再以相同占空/行程保护只延长硬截止，检查是否能稳定COAST；不能把TIMEOUT下的位置接近目标计为通过。

### 2026-12-15 诊断截止扩展及R453A回程

- `tools/build_v10_ubuntu.py`将仅用于LCDM motion-phase诊断的最大硬截止从500ms扩到800ms（默认仍500ms），便于区分近目标但尚未静稳与真正位置失败；源码SHA256=`ea95f139563840e098c6f4c9b681e5fb342100c0e16e1ddcb3af95d9dd7c3e88`。不改变产品控制配置。R453A使用800ms、220‰、240ADC保护、反向100µs；BIN18,420B SHA256=`79e043d3c4d6ef90ae2f6b1b07ea88b9ecd41f83561524bfd8ddc59637a691b9`，manifest=`build/releases/V10.6_R453A_REVERSE100_STRONG_RESIDUAL_T800_GUARD240_20261215/manifest.json`，2MHz under-reset下载。
- 起点3639ADC、目标3446，最低3459、最终3461ADC，目标误差−15ADC；位移峰值180ADC。约389ms起SETTLE持续输出−100‰但反馈停留在3459–3461，直到800ms TIMEOUT；stop_flags=0，未触发残差修正或240ADC保护；反/正向PWM tick5067/332、pad mismatch0，最终active=0、duty=0、core Running。完整轨迹`firmware/evidence/r10_r16_motion_phase_20261215/r453a_reverse100_strong_residual_t800_posttest_telemetry.json`。
- **延长截止仍失败**：末段100‰输出未克服机械空隙/负载，增加静止等待时间不能代替breakaway输出。当前板R453A停机、反馈约3461ADC；下一候选只提高诊断SETTLE最低输出，硬位移保护仍为240ADC。

### 2026-12-15 R454A正向100µs高SETTLE复测

- 诊断motion-phase所有SETTLE最低输出提高至220‰，其它产品路径不变；使用800ms硬截止、240ADC位移保护和前向1500→1600µs阶跃。源码SHA256=`eef4e06c2ed250588e565fa23f6ceb8a0dccddcedc6fbecad270fafdddf3ecce`；Ubuntu构建通过，BIN18,392B SHA256=`0d46304946469cc3681efad011b3c0bc4e0745d8912679a9535c3c9c19250ab9`，manifest=`build/releases/V10.6_R454A_FORWARD100_SETTLE220_T800_GUARD240_20261215/manifest.json`；2MHz under-reset下载。
- 正向100µs从3462ADC到目标3655，峰值3665、终点3660ADC，终点误差−5ADC；590ms进入COAST，stop_flags=1（残差修正），未触发240ADC位移保护或800ms截止。正/反PWM tick3507/1611，PA6/PB0 pad mismatch0；active=0、duty=0、core Running，VDD约3313mV。原始遥测`firmware/evidence/r10_r16_motion_phase_20261215/r454a_forward100_settle220_t800_posttest_telemetry.json`。
- **正向100µs受限子测通过±8ADC**，目前已有R438A误差−5和R454A误差−5两次通过，R448A同方向误差−29失败；重复性尚不稳定，R10/R16整项仍未放行。当前板R454A停机、反馈约3660ADC；本次24点trace仅覆盖至459ms，未捕获590ms最终COAST后的尾段；下一构建把记录间隔放宽到39ms以覆盖800ms窗口，再朝低反馈方向做配对回程。

### 2026-12-15 R455A反向100µs配对与完整尾段采样

- 轨迹采样从每20ms改为每39ms（前3项仍1ms），24项可覆盖约800ms。源码SHA256=`baeefb71feb2ab9f2826d6785a291c2bfc25291c3f45f35444c88042249d2b22`；Ubuntu构建通过，BIN18,392B SHA256=`af3d22e445d42702dcfafd98c625fab0529e5c26ac70102de5c4d2243d3e94ab`，manifest=`build/releases/V10.6_R455A_REVERSE100_SETTLE220_TRACE39_T800_GUARD240_20261215/manifest.json`；2MHz under-reset下载。SWD首次发arm时DAPLink返回`IndexError`且未发送arm事件，单次重试成功。
- 反向100µs从3644ADC到目标3451，最低/最终3454ADC，误差−3ADC、位移峰值190ADC；298ms进入COAST，stop_flags=1；未触发240ADC位移保护或800ms截止。反/正PWM tick2351/190，PA6/PB0 pad mismatch0；active=0、duty=0、core Running。24项trace实际记录14项至469ms，覆盖完整动作和COAST尾段；原始证据`firmware/evidence/r10_r16_motion_phase_20261215/r455a_reverse100_settle220_trace39_t800_posttest_telemetry.json`。
- **与R454A正向100µs子测形成受限双向配对通过**：正向终点误差−5ADC，反向−3ADC，均进入COAST且在±8ADC窗内。此结果支持当前220‰诊断SETTLE设置下的局部双向100µs响应；仍非产品默认路径，R448A正向重复曾失败，完整客户曲线、跨5–8V表现和独立PA6/PB0电气波形未通过。当前板R455A停机、反馈约3454ADC。

### 2026-12-15 R456A正向100µs重复性

- 与R455A使用相同控制和记录源码（SHA256=`baeefb71feb2ab9f2826d6785a291c2bfc25291c3f45f35444c88042249d2b22`），正向1500→1600µs、220‰ SETTLE下限、800ms截止、240ADC保护。BIN18,392B SHA256=`216cc2c9d32d5c6dc54a2412d274b99f5ec438d2ece9c7a96d099bc309479a20`，manifest=`build/releases/V10.6_R456A_FORWARD100_REPEAT_SETTLE220_TRACE39_T800_GUARD240_20261215/manifest.json`；2MHz under-reset下载。
- 起点3457ADC、目标3650，峰值3661、终点3655，误差−5ADC；570ms COAST，stop_flags=1，未触发240ADC位移保护或800ms截止；正/反PWM tick3240/1561，pad mismatch0，active=0、duty=0、core Running。原始快照`firmware/evidence/r10_r16_motion_phase_20261215/r456a_forward100_repeat_settle220_trace39_t800_posttest_telemetry.json`。
- **正向100µs再次通过±8ADC**，与R454A误差同为−5ADC，显示这两次同工况响应一致；R448A先前仍有−29ADC失败，故还需扩大重复样本。采样器硬截止仍是480ms，当前24项trace只到471ms，没记录最后99ms；下一修改把trace有效时间扩至800ms，并用2位高时钟位恢复完整elapsed值。R10/R16整项仍未放行；当前板R456A停机、反馈约3655ADC。

### 2026-12-15 R457A反向100µs完整轨迹回程

- 诊断轨迹有效时长从480ms扩至800ms，elapsed使用phase字节高2位记录256ms页数；读取器同步解析到0–1023ms。采样节奏前3项1ms，后续38ms。固件源码SHA256=`daf6747013ec6a462235e8eae14464f216d6fb43cf6fef4a366663c70c1bfb7b`；`tools/read_r01_symbols_swd.py` SHA256=`f28557306026e89349fb124e44fce3c982753b6a1c1fc80cb6e9aef6fd8c54f3`。Ubuntu构建通过，BIN18,392B SHA256=`d3d1a7f09f5d6f41fce906fd477c70372a6239df74fdc74d5056ce297e176569`，manifest=`build/releases/V10.6_R457A_REVERSE100_TRACE38_ELAPSED800_T800_GUARD240_20261215/manifest.json`；2MHz under-reset下载。
- 反向1600→1500µs：起点3638ADC、目标3445、最低3432、终点3440，目标误差+5ADC；612ms进入COAST、stop_flags=1，未触发240ADC位移保护或800ms截止。反/正PWM tick3790/1759，pad mismatch0，active=0、duty=0、core Running。读取器得到23项trace，时间戳0、1、2、40…766ms，高字节页正确，完整覆盖动作和最终COAST；证据`firmware/evidence/r10_r16_motion_phase_20261215/r457a_reverse100_trace38_elapsed800_posttest_telemetry.json`。
- **反向100µs在本轮通过±8ADC，且完整停车尾段已采集**。当前板R457A停机、反馈约3440ADC。R454/R456正向误差均−5，R455/R457反向误差−3/+5；R448正向−29仍是异值，双向重复性与产品客户完整轨迹仍需继续验收，R10/R16未整体放行。

### 2026-12-15 R458A正向100µs完整轨迹重复

- 与R457A相同运动源码（SHA256=`daf6747013ec6a462235e8eae14464f216d6fb43cf6fef4a366663c70c1bfb7b`）和220‰ SETTLE、800ms截止、240ADC保护、38ms后段trace。BIN18,392B SHA256=`68e4fee6bd9effd5866fdf62a11d42dc2898091cd11be5d830323c12649865ef`，manifest=`build/releases/V10.6_R458A_FORWARD100_REPEAT_TRACE38_ELAPSED800_T800_GUARD240_20261215/manifest.json`；2MHz under-reset下载。
- 正向1500→1600µs：起点3462ADC、目标3655、峰值3688、终点3660，目标误差−5ADC，峰值位移226ADC；636ms进入COAST，stop_flags=1，未触发240ADC保护或800ms截止。正/反PWM tick3598/1977、pad mismatch0，结束active=0、duty=0、core Running。23项trace覆盖至785ms，包含动作和完整COAST尾段；证据`firmware/evidence/r10_r16_motion_phase_20261215/r458a_forward100_repeat_trace38_elapsed800_posttest_telemetry.json`。
- **正向100µs受限子测再通过±8ADC**。R454/R456/R458三轮终点误差均−5ADC，R455/R457反向误差−3/+5ADC；R448的−29ADC来自旧100‰ SETTLE且有残差修正单向门槛的组合，已定位并修复到当前诊断候选。此组仍只验证内部命令的100µs短步，不代表R10/R16完整客户曲线、5–8V范围或独立PA6/PB0波形通过。当前板R458A停机、反馈约3660ADC。

### 2026-12-15 R459A反向100µs方向相位复测失败

- 使用与R457A相同控制源码（SHA256=`daf6747013ec6a462235e8eae14464f216d6fb43cf6fef4a366663c70c1bfb7b`），BIN 18,392B SHA256=`d3d1a7f09f5d6f41fce906fd477c70372a6239df74fdc74d5056ce297e176569`；manifest=`build/releases/V10.6_R459A_REVERSE100_REPEAT_TRACE38_ELAPSED800_T800_GUARD240_20261215/manifest.json`。2MHz under-reset下载。初次arm落在错误PWM相位，目标为+193ADC；800ms后自动active=0、duty=0。随后等待1600µs平台再arm，使下一沿为1600→1500µs，方向得到确认。
- 相位对齐复测起点3641ADC、目标3448ADC；−220‰请求持续到800ms硬截止，反馈仅在3638–3644ADC间波动，最终3640ADC，目标误差−192ADC；未触发240ADC行程锁存。结束active=0、duty=0、core Running，VDD约3322mV。轨迹见`firmware/evidence/r10_r16_motion_phase_20261215/r459a_reverse100_phasealigned_timeout.jsonl`。BIN SHA256=`d3d1a7f09f5d6f41fce906fd477c70372a6239df74fdc74d5056ce297e176569`；固件与读取器源码哈希见release manifest和证据文件。
- **反向复测失败，不能只归因于arm相位**：R457A曾在近似起点用同一源码移动约198ADC；R459A相位正确且−220‰请求仍无可确认机械位移。当前板R459A停机、反馈约3640ADC。R10/R16不放行。下一步先比对成功/失败轮次的桥输出与供电证据，查明同档位动作不重复的原因；不直接提高占空。

### 2026-12-15 R460A/R461A反向起动门槛仍未通过

- 在相位同步条件下逐档提高诊断上限，维持1600→1500µs、240ADC位置锁存和800ms硬截止。R460A为260‰：起点3640、目标3447、反馈范围3636–3643、结束3639ADC；反向PWM tick=10374，800ms TIMEOUT，active=0/duty=0、core Running，VDD约3327mV。BIN SHA256=`33ab6a152c16af60d0f0e76af68ecbf085b9e459dc8a1531fe39fc1f89763514`。
- R461A为300‰：起点3640、目标3447、反馈范围3638–3642、结束3640ADC；反向PWM tick=11968，800ms TIMEOUT，active=0/duty=0、core Running，VDD约3322mV。BIN SHA256=`dd5389237ea000d48dc1995ecadd5f72cf4c30e27ad0206bc62dd810aca2576a`。两档都没有达到位置锁存门槛，也没有可确认位移。原始SWD输出记录在本轮日志，后续候选将反向脚电平采样纳入证据。
- **300‰上限仍不动**，因此不再单纯加大PWM；需确认外部电机电源和H桥负载输出，或排查机械卡滞。此前资料没有独立电机端电压/电流计量，MCU的VDD读数不能代替。

### 2026-12-15 R462A反向脚电平遥测补强

- 诊断H桥原先只在正向导通窗口读取PA6/PB0的GPIO IDR，反向仅累计软件PWM tick，无法证明反向输出脚状态。`src/hbridge.c`现对反向导通窗口采样PA1/PA2高电平，并统计PA1/PA2未高或PA6/PB0意外为高的互锁不匹配；`tools/read_r01_symbols_swd.py`新增对应遥测字段。H桥方向输出实现未改。
- R462A构建通过并以2MHz under-reset下载，BIN SHA256=`83525f35cc971c35e341593ca4cfa36c55b2f6d1398b03cd93948a6ae31ff73d`；`src/hbridge.c` SHA256=`456f58b539f3d40e9a5b93f5d65b00188b59949a3c5fd71cd7ab92d340e86a6b`；读取器SHA256=`ed112003fa29d9d762e7c2dd337b0c94d758e480d87459ba748ee132996048de`。
- 反向100µs、300‰复测起点3641、目标3448，反馈3638–3643、结束3640ADC；11965个反向PWM导通样本中PA1/PA2都为高，PA6/PB0互锁不匹配为0。800ms TIMEOUT自动关断，active=0/duty=0、core Running，VDD约3324mV；未触发240ADC位置保护。证据`firmware/evidence/r10_r16_motion_phase_20261215/r462a_reverse100_duty300_padcheck.jsonl`。
- 这证明MCU反向GPIO焊盘逻辑采样与请求一致，但不证明H桥MOSFET/马达端有电压或电流。**R10/R16仍未通过**；当前板R462A停机、反馈约3640ADC。下一步核对外部电机供电、H桥输出和机械传动状态，再继续客户曲线闭环。

### 2026-12-15 R469F供电恢复后的反向100µs复测与目标锁存修正

- 用户确认R459A–R463A“无位移”轮次是在电机电源被拔掉时发生，之后电源已恢复。因此这些无位移轮次不能作为带电条件下的电机/固件失败证据；R462A的MCU脚位IDR结论仍只说明芯片脚逻辑。R464A起重新按有电机电源的测试记录判断。
- R468A发现运动相位器首次报告COAST后，如果内部PWM命令回到中立平台，普通位置环会改追中立位置，目标锁存缺失。R469F在诊断COAST后的保持窗口继续运行普通位置环，固定使用本次阶段器目标；该窗口仍受原始800ms绝对截止和300‰输出上限约束。为适配Flash，移除motion-phase测试中的连续GPIO IDR计数（此前R462A脚位采样已单独完成）；PWM tick、相位轨迹、位置保护均保留。默认customer profile未改变。
- R469F Ubuntu构建通过；BIN 20,028B SHA256=`0034188b452b4c4bb3e6e4116da56c36c808a92db833430bb3920fbb5923c8d7`，源码`src/app_entry.c` SHA256=`e269a04231d02889bde9b9166a58b1bb100022e7ee6bf60875696320bc935834`，`src/hbridge.c` SHA256=`7f2d659ebb9f24e106223a5e60f70d86fe56a15c19f3f35fce55f6f3a6f732ba`。2MHz under-reset下载后整片20,480B SHA256=`500829b3ee0f9d48e7d0e82cf38e9035adc558b4bf2bbc143f3ea342c36cf5ea`，应用逐字节匹配BIN、尾384B未变，core Running。
- 在同向反向设置、300‰、100µs阶跃、240ADC行程保护、800ms截止下做两次内部PWM单步。第1次3436→目标3243ADC，COAST于276ms，反馈3245（误差−2），之后约9秒反馈3245–3248，active=0/duty=0。第2次3245→目标3052ADC，COAST于216ms，反馈3048（误差+4），800ms轨迹末反馈3048，未触发位置保护/超时，active=0/duty=0。轨迹摘要见`firmware/evidence/r10_r16_motion_phase_20261215/r469f_postcoast_target_latch_summary.json`。
- **这两次带电的反向100µs局部动作均达到±8ADC并COAST，支持目标锁存/滑行后保持修正。R10/R16仍不通过**：尚无R469F正向配对、持续100µs与一次100µs角度等效验证、默认customer完整曲线接入或外部双桥端电气波形；5–8V范围也未验证。R469F只移除GPIO采样计数，故本版读取到的pad计数为零且不代表脚位电气状态。当前板R469F idle/coast，最后反馈约3048ADC。

### 2026-12-15 R470A正向100µs配对及阶段切换失败

- R470A沿用R469F目标锁存、300‰上限、240ADC位移保护和800ms截止，仅将内部测试方向改为1500→1600µs。BIN20,028B SHA256=`046cc4693fdeade793cb1527e1e088d912281a7c0510613143f4e6b6fab92863`；2MHz under-reset下载并读回，整片SHA256=`9dbf0f67f2c2cbbc7d59b8f7e5d444b0c662a3d1f38ccd9d3dda1ad1f645ad61`，应用匹配、尾384B未变，core Running。
- 从3048ADC起步，目标3242ADC，峰值3243，310ms进入COAST，退出反馈3238、误差+4ADC；运动区间3046–3243ADC，未触发240ADC保护或800ms截止，结束active=0、duty=0。正/反向PWM tick=2454/697。轨迹证据`firmware/evidence/r10_r16_motion_phase_20261215/r470a_forward100_phase_chatter.json`。
- **正向端点进入±8ADC，但本轮不通过R10阶段行为**：轨迹在78ms进入反向制动，116ms又正向驱动，154ms再次反向制动，192ms再次正向驱动，268ms又反向制动，最后310ms COAST。这个驱动/制动来回切换违反客户要求的阶段顺序，不能仅凭终点误差放行。下一步把一次反向制动后的再加速/相位抖动作为独立缺陷修复，再以240ADC/800ms保护复测；不提高占空或靠近端点。当前板R470A coast，反馈约3238ADC。

### 2026-12-15 R471B–R473A正向残差调节

- R471B首次制动后锁存软刹路径，但残差阶段仍摆动：起点3238、目标3431、637ms退出反馈3436，之后读到3402，峰值3458；失败。R472B将SETTLE下限降至220‰：起点3403、目标3596、峰值3607；486ms退出误差+4，但800ms反馈3575（误差−21），仍失败。
- R473A把残差驱动和SETTLE上限降至180‰。起点3576、目标3769、活动峰值3772；533ms COAST时反馈3770（误差+1），约4.5秒后反馈3777（误差+8），active=0/duty=0。局部终点进入±8ADC，但仍有残差驱动后的第二次反向制动，**R10仍未通过**。各轮哈希和数据见`firmware/evidence/r10_r16_motion_phase_20261215/r471b_r473a_forward_tuning_summary.json`。
- R471B/R472B/R473A应用逐字节匹配、尾384B未变、core Running。为节省Flash，本组候选移除了motion-phase GPIO IDR计数，零值不作为脚位电气证据。当前板R473A idle/coast，反馈约3777ADC，靠近已报告高端；后续仅朝低反馈方向继续。

### 2026-12-16 当前板况核对（R476A镜像；反馈变化待查）

- 只读under-reset整片备份位于`build/board_readback/20261216_r476a_preflash/`。20,480B整片SHA256=`01cfa1ad56f2c5b2d4c112a3c0197b95747a4bc7a1a0ab7864af00e0989b5c1f`；前20,060B与`V10.6_R476A_REVERSE100_RESIDUAL300_20261215/py32f002_servo.bin`逐字节一致（BIN SHA256=`7891ef4ec571127fce4a122df98c5273a779c3948323b9d167630f1900ebd9e8`），剩余420B SHA256=`b449e6715cd9f24c641fd6d991ae5c12cf02d7d85c4aad2af4d9c2d9c03f1ab0`。这表明板上已是R476A镜像，故本轮没有再次下载或触发动作。
- R476A配置为内部1600→1500µs反向单步，300‰上限、240ADC位置保护、800ms截止；方向朝低反馈侧。只读SWD五帧显示core Running、motion phase=COAST（枚举5）、arm=0、internal PWM=0、active=0、当前duty=0；raw/filtered反馈约2142/2140ADC，VDD约3320–3329mV。输入脉宽无效值65535µs，诊断动作计数/轨迹为空，不能据此判断此前是否曾执行过单步。
- **板况与先决条件有未解释差异**：R473A记录反馈约3777ADC，本次读数约2140ADC；差值约1637ADC，且本次读取没有动作轨迹可解释变化。当前已确认无桥输出，但反馈/机构位置来源未明，因此R10/R16未通过、未继续arm。需要用户确认R473A之后是否手动移动机构或做过其他上板动作；在确认当前位置和反馈可信前，不应继续运动测试。外部H桥端电压/电流波形、客户完整曲线及5–8V验证仍缺。
- **R476A受限反向单步结果（2026-12-16）**：在2140ADC稳定基线上启用内部源并于1600µs沿显式arm，执行1600→1500µs单步。候选为300‰上限、240ADC硬位移保护、800ms绝对截止。目标1947ADC；反馈最小1942、约323ms首次COAST时误差−5ADC，`stop_flags=1`表示触发残差修正；主控随后继续执行post-coast位置保持至800ms采样尾段，最终raw/filtered=1944/1943、误差+3至+4ADC。反馈总范围1942–2140（净变化约−196ADC）；请求/最终占空范围均为−300…+300‰，正/反向PWM软件tick=378/2407；VDD约3309–3320mV。位置保护未触发，最终core Running、phase=COAST、arm=0、active=0、duty=0。
- **R476A阶段序列仍失败**：轨迹为DRIVE→REVERSE_BRAKE→再次DRIVE→再次REVERSE_BRAKE→COAST，反向制动后仍发生再驱动/二次制动；虽停点进入±5ADC，R10阶段顺序/抗抖要求未通过。证据`firmware/evidence/r10_r16_motion_phase_20261215/r476a_reverse100_posttest_20261216.jsonl`（SHA256=`14d7a97304b590838225aa57d593f258fc088361bddb9eb7ec7ad3cb6f25a888`）。当前板仍为R476A，测试后反馈约1944ADC。此前3777→2140ADC的巨大变化只被本次额外−196ADC运动解释一部分，其余原因仍未明；需要用户确认此前是否手动移动/执行过其它测试。下一步继续查明反刹后相位重启条件，再从当前位置做有界验证；外部H桥电气波形和客户完整曲线仍未验。
- **R477A残差扭矩分级候选（2026-12-16，已构建、下载和正向板测）**：`src/app_entry.c`在首次反刹后的残差阶段把drive、reverse-brake及approach输出上限降到180‰；初始运动仍保持300‰，240ADC位移保护和800ms截止不变。Ubuntu构建通过，BIN 20,076B SHA256=`0380fc9f803b312e215ad231879e3fa04f737aface4740fe13af9a59e2499cf9`，源码SHA256=`f0595467eda7728e0010236c9cdf4e430283aceef77d9287023671d34e05499b`；build.log确认方向forward、步进100µs、上限300‰、240ADC保护及800ms截止。应用预算余20B，1536B栈保留断言通过。写前R476A整片SHA256=`01cfa1ad56f2c5b2d4c112a3c0197b95747a4bc7a1a0ab7864af00e0989b5c1f`、active0/duty0、反馈1944ADC。2MHz under-reset下载后整片SHA256=`bfc06335ed5b35f9c4ea2bad89065f10586bb6f1c1c7fc5571ed9ee510b848e5`，BIN逐字节匹配，尾384B和剩余间隙均与写前一致、core Running。
- R477A内部1500→1600µs正向单步从1944ADC到目标2137ADC；活动峰值2135ADC，约399ms首次COAST退出反馈2132ADC（误差+5），stop_flags=1；800ms尾段反馈2134ADC（约+3），位置保护未触发。正/反向PWM软件tick=3263/451，活动期请求范围−300…+300‰；残差阶段输出限为180‰，末次反向刹车请求回到−300‰但受桥输出保护后实际为−80‰。VDD约3302–3318mV；最终core Running、arm0、active0、duty0。证据`firmware/evidence/r10_r16_motion_phase_20261215/r477a_forward100_posttest_20261216.jsonl` SHA256=`5d7689c87c16c866759985cb52b3cd3403b30b1818aa501e1f9a7009b1a62d10`。
- **R477A未解决点**：停点误差在±5ADC内，但轨迹仍为初始DRIVE→REVERSE_BRAKE→残差DRIVE→第二次REVERSE_BRAKE→COAST。相较R470A多次相位来回，本轮只有一次残差驱动和一次终结刹车，尚不足以证明客户阶段顺序稳定。当前板为R477A，反馈约2134ADC；下一步用同源码/限幅向低反馈侧做一次对称配对，验证残差上限180‰在反向是否也能停稳且不反复重启。
- **R478A反向配对候选（2026-12-16，已构建、待写）**：复用R477A残差阶段180‰限幅，只将测试方向改为1600→1500µs；首段/刹车上限300‰、240ADC位移保护和800ms截止不变。BIN 20,076B SHA256=`adb2c72768f22c6adefedb56061e8724d3b7533f2f866eb8a9a84ccfc04b57a3`，源码与R477A相同SHA256=`f0595467eda7728e0010236c9cdf4e430283aceef77d9287023671d34e05499b`，build.log确认实际方向及其余限制。Release=`V10.6_R478A_REVERSE100_RESIDUAL180_20261216/`，未下载。当前板R477A已停稳，反馈约2134ADC；写前重新全片备份后执行一次反向配对。
- **R478A反向配对板测（2026-12-16）**：写前R477A整片SHA256=`bfc06335ed5b35f9c4ea2bad89065f10586bb6f1c1c7fc5571ed9ee510b848e5`、core Running、active0/duty0、反馈约2134ADC。2MHz under-reset下载后整片SHA256=`0cd43f49bf00a23de3c40204940c9b01544074b2d38942d306418f1f1239b403`，20,076B BIN逐字节匹配，尾384B及剩余间隙未变，core Running。单次1600→1500µs反向动作目标1940ADC，反馈起点2133、范围1936–2134；约527ms首次COAST退出反馈1938（误差+2），stop_flags=1，800ms尾段raw/filtered=1936/1937（误差约+3）。反/正向PWM软件tick=4140/190，位置保护未触发，VDD约3311–3320mV；最终phase=COAST、arm0、active0、duty0。记录`firmware/evidence/r10_r16_motion_phase_20261215/r478a_reverse100_posttest_20261216.jsonl` SHA256=`0e18317dd6b7a6a35b5d654504a32207e8c4e158db659f591c0c7102546f50af`。
- **R477A/R478A受限双向子测**：正向目标2137，尾段反馈2134，误差+3；反向目标1940，尾段反馈1937，误差+3，均在±8ADC内并COAST，240ADC保护未触发。两向均观察到“初始DRIVE→反向制动→180‰残差DRIVE→末段捕获制动→COAST”，相比R470A的多轮驱动/制动往复更有阶段边界，但仍需与客户曲线时序对照及重复性确认；不能据此放行R10/R16或声称桥脚已独立电测。当前板R478A停机、反馈约1937ADC。
- **R477A正向重复性失败（2026-12-16）**：写前R478A全片备份SHA256=`0cd43f49bf00a23de3c40204940c9b01544074b2d38942d306418f1f1239b403`；重新under-reset写回相同R477A，写后整片SHA256=`bfc06335ed5b35f9c4ea2bad89065f10586bb6f1c1c7fc5571ed9ee510b848e5`，20,076B BIN匹配、尾384B/间隙保持。起点1936ADC，目标2129；初始DRIVE约116ms后反刹，随后180‰残差输出长时间反馈近乎停滞（约2031–2040ADC），约655ms后才重新运动。800ms TIMEOUT时反馈2136、尾段raw/filtered=2137/2137，较目标过冲约8ADC；stop_flags=1、正/反向PWM tick=6862/389，最终active0/duty0、core Running。故即使位置接近目标也不能计为通过。证据`firmware/evidence/r10_r16_motion_phase_20261215/r477a_forward100_repeat_posttest_20261216.jsonl` SHA256=`bbf8e0e12d79b6b9cfb0f325f0b8c95ba8d8a3e78e64d07c510cf852c7704bd2`。
- **当前定位与下一候选**：180‰残差在一轮正向动作中可于399ms停入±5ADC，另一轮却长时间克服不了静摩擦并拖至800ms截止，表明残差输出需要适应方向/负载，不能只靠静态180‰。R10仍未通过。下一候选把残差drive/brake限幅从180调至220‰，初始drive仍300‰，并保留240ADC硬位移保护和800ms绝对截止；先在反向做一次受限验证，不放宽行程保护。
- **R479A反向残差220‰候选（2026-12-16，已构建、待写）**：`src/app_entry.c`仅将已触发残差校正后的drive、untrained drive、反向刹车和approach限幅由180提高为220‰；初始阶段保持300‰。构建参数仍是reverse 1600→1500µs、100µs、240ADC位移保护、800ms截止。Ubuntu构建通过；BIN 20,076B SHA256=`240fe033d5d1e80959cf24d85cd00f37eebef66f3cb076ae2ffb8051aa5591f4`，源码SHA256=`dde5968c373a476d23b454f747a654e6b6b8ce152b21c47773ef1ed8b6254400`，build.log确认宏进入C命令；`_ebss=0x2000057c`，1536B栈保留断言通过。应用预算余20B，未做离板回归。Release=`V10.6_R479A_REVERSE100_RESIDUAL220_20261216/`。当前板R477A idle/coast、反馈约2137ADC；先全片备份/状态复核，随后一次反向测试。
- **R479A反向残差220‰板测（2026-12-16）**：写前R477A整片SHA256=`bfc06335ed5b35f9c4ea2bad89065f10586bb6f1c1c7fc5571ed9ee510b848e5`，active0/duty0、反馈约2137ADC。2MHz under-reset下载后整片SHA256=`941333cf7f90ae59b9033fe9791974ff80686d0890d542919756c8d632cb441a`，20,076B BIN逐字节匹配，尾384B和间隙保持。内部1600→1500µs反向单步从2135ADC到目标1942；反馈范围1914–2136，约470ms首次COAST退出反馈1940（误差+2），stop_flags=1，800ms尾段raw/filtered=1939/1939（误差+3）。反/正向PWM软件tick=2936/1345，VDD约3284–3320mV，240ADC位置保护未触发；最终core Running、active0、duty0。证据`firmware/evidence/r10_r16_motion_phase_20261215/r479a_reverse100_residual220_posttest_20261216.jsonl` SHA256=`302da2581f0730d0cca7ca65a38a449bd6aaed260f2b0326786880444591fef6`。
- **R479A阶段行为**：初始DRIVE后进入一次REVERSE_BRAKE；残差阶段降为220‰，接近目标时进入SETTLE并有小幅方向修正，约470ms COAST。本轮没有R477A重复测试中的800ms TIMEOUT，反向局部停点在±3ADC内；仍需正向同档验证，且单轮成功不能证明重复性、客户完整曲线、外部桥脚波形或跨电压范围通过。当前板R479A、反馈约1939ADC。
- **R480A正向220‰配对候选（2026-12-16，已构建、待写）**：复用R479A残差220‰源码，只将内部单步改为1500→1600µs；初始上限300‰、240ADC位置保护、800ms截止不变。BIN 20,076B SHA256=`ef33fe2d03002ad205c52bd097d6aa16dcdeb83355bb6e4beb145833ad6e5785`，源码SHA256=`dde5968c373a476d23b454f747a654e6b6b8ce152b21c47773ef1ed8b6254400`；build.log确认编译方向及限值，构建通过、未下载。Release=`V10.6_R480A_FORWARD100_RESIDUAL220_20261216/`。当前板R479A停稳、反馈约1939ADC；写前重新整片备份后做一次正向配对。
- **R480A正向220‰配对板测（2026-12-16）**：写前R479A整片SHA256=`941333cf7f90ae59b9033fe9791974ff80686d0890d542919756c8d632cb441a`、active0/duty0、反馈约1939ADC。2MHz under-reset下载后整片SHA256=`416a85b912adf2d0bb3f18f9e1d7feac5293cd6d7efbca06db1a30892508353b`，BIN逐字节匹配，尾384B和间隙保持。1500→1600µs正向单步目标2132ADC，反馈范围1936–2138；约343ms首次COAST退出反馈2137（误差−5），stop_flags=1，800ms尾段raw/filtered=2141/2140（误差−9/−8）。正/反向PWM软件tick=3083/458，240ADC保护未触发，VDD约3306–3320mV；最终active0/duty0、core Running。证据`firmware/evidence/r10_r16_motion_phase_20261215/r480a_forward100_residual220_posttest_20261216.jsonl` SHA256=`0d86eeef6d2d5f0dd233f318bd908d3f40396bf24ed3e6491ab88597c7174d72`。
- **R480A正向首测未放行**：首次COAST误差−5ADC，800ms尾误差到−8ADC边界，阶段序列为DRIVE→REVERSE_BRAKE→220‰残差DRIVE→末段REVERSE_BRAKE→COAST。未超时也未触发位置保护，但停点贴着±8门槛，重复性未证；当前板R480A、反馈约2140ADC。下一步同镜像重复一次正向100µs，先确认同向短步是否重复停入±8ADC。

### 2026-12-16 R480A正向残差220‰重复通过

- 同一R480A镜像重复正向1500→1600µs受限单步；内部PWM已启用，单次arm，240ADC位置保护和800ms硬截止保持。起点2141ADC、目标2334ADC；首次COAST在470ms、反馈2336ADC（目标误差−2），800ms尾段raw/filtered=2336/2335ADC（误差−2/−1）。反馈范围2138–2347ADC，未触发位置保护或超时；正/反软件PWM tick=5704/1770，VDD=3315mV，结束active=0、duty=0、core Running。阶段为DRIVE→REVERSE_BRAKE→220‰残差调整→末段制动→COAST。证据`firmware/evidence/r10_r16_motion_phase_20261215/r480a_forward100_repeat_posttest_20261216.jsonl`，SHA256=`447834819f0cf287746492ab72adc147534ced28d8b2bfbde380ae259a50fc97`。
- **本次正向残差220‰子测通过±8ADC，且较首测−8ADC尾误差明显收敛**。结合R479A反向尾误差+3ADC，当前局部正反单步各至少有一次合格；R480A正向重复也通过。该内部诊断仍不等于客户完整曲线、外部桥脚电气波形或5–8V负载范围验收。当前板R480A停机，反馈约2335ADC；后续补做反向同镜像重复以核对双向重复性。

### 2026-12-16 R481A反向残差220‰重复

- 为复核R479A反向单次结果，使用相同反向1600→1500µs、100µs步进、300‰初始上限、240ADC位置保护和800ms截止构建R481A。源码SHA256=`dde5968c373a476d23b454f747a654e6b6b8ce152b21c47773ef1ed8b6254400`；Ubuntu构建通过，BIN20,076B SHA256=`240fe033d5d1e80959cf24d85cd00f37eebef66f3cb076ae2ffb8051aa5591f4`，与R479A二进制相同。manifest=`V10.6_R481A_REVERSE100_RESIDUAL220_REPEAT_T800_GUARD240_20261216/manifest.json`。
- 写前R480A整片SHA256=`416a85b912adf2d0bb3f18f9e1d7feac5293cd6d7efbca06db1a30892508353b`。2MHz under-reset下载后读回整片SHA256=`941333cf7f90ae59b9033fe9791974ff80686d0890d542919756c8d632cb441a`；20,076B应用与R481A BIN逐字节匹配，20B间隙及尾384B与写前一致。板版本字符串仍为通用`P50 V10.6R10R16P`。复位后反馈2337ADC、VDD约3315mV，active=0、duty=0；启用诊断内部PWM并确认1600µs平台后单次arm。
- 反向单步起点2337ADC、目标2144ADC；反馈范围2139–2338。约346ms首次COAST反馈2145（误差−1），800ms尾段raw=2145、filtered=2144（误差0）；未触发240ADC位置保护或超时，stop_flags=1，正/反软件PWM tick=544/2457，VDD约3309mV。测试后active=0、duty=0、core Running。轨迹为反向驱动→正向制动→220‰反向残差驱动→末段正向制动→COAST；证据`firmware/evidence/r10_r16_motion_phase_20261215/r481a_reverse100_repeat_posttest_20261216.jsonl`，SHA256=`7eb193d254c7dc08ebc714c134a99981ab5714fb4675a246dc19e63fee64ed63`。
- **反向220‰局部单步重复通过±8ADC**，R479A尾误差+3、R481A尾误差0；正向R480A两轮尾误差−8与−1。当前方向配对小步样本满足本地窗口，R10/R16整项仍未放行：这些结果只验证内部命令下受限短步，不证明外部PA6/PB0桥脚波形、客户完整曲线或5–8V负载范围。当前板R481A已停机，反馈约2144ADC。

### 2026-12-16 R479A–R481A局部双向复测汇总及产品路径复核

| 轮次 | 方向 | 起点→目标ADC | 首次COAST误差 | 800ms尾误差 | 结果 |
|---|---|---:|---:|---:|---|
| R479A | 反向 | 2135→1942 | +2 | +3 | ±8内 |
| R480A | 正向 | 1939→2132 | −5 | −8 | ±8边界内 |
| R480A重复 | 正向 | 2141→2334 | −2 | −1 | ±8内 |
| R481A | 反向 | 2337→2144 | −1 | 0 | ±8内 |

- 四轮各执行193ADC等效目标增量，均未触发240ADC保护或800ms超时，终态COAST、active=0、duty=0。这里只能说明这组板况下内部PWM短步具备局部重复性；不能外推到更长行程、外部命令、负载/供电变化或全产品动作。
- 静态源码复核确认LCDM runtime UI验证分支中的customer曲线按固定`DRIVE_MS / BRAKE_MS / TAIL_MS / COAST_MS`计时分段，反向占空仅按观测速度缩放；`HBridge_Brake()`仍直接调用`HBridge_Coast()`。该曲线位于`SERVO_ENABLE_LCDM_RUNTIME_UI_TEST`编译分支，不等于量产生产入口。`--production-lcdm`配置关闭该分支，正式主循环调用通用`Servo_Control_Update1ms()`，并没有customer分段状态机。诊断阶段的主动反向制动/零速捕获尚未进入正式控制路径；后续要先明确客户阶段轨迹如何映射到正式输入命令与`servo_control.c`闭环，再做受限测试。当前诊断镜像BIN已用到20,076/20,096B；产品配置需单独核算Flash预算。
- **仍未通过的原因与后续协助条件**：软件PWM tick和MCU端状态不能证明驱动器/马达端实际双桥波形；需用示波器或逻辑分析仪核对PA6/PB0及马达端的正向、反向、死区和制动波形，并记录电机供电。还需在已知5V与8V供电及可观察负载下重复受限动作。客户完整轨迹的PWM输入验证排在上述其他事项之后最后进行。未完成这些证据前，R10/R16不作整项通过结论。

### 2026-12-16 生产配置Flash尺寸审计（未下载）

- 使用当前源码、`--profile lcdm --production-lcdm`关闭motion-phase诊断宏，构建`V10.6_R482A_PRODUCTION_SIZE_AUDIT_20261216/`通过；BIN17,424B SHA256=`71b15562d3a9703639d48b272ca7ea802b10a45df174700cd050cf485a9fe058`，manifest记录`production_lcdm=true`、comm与TJC RX启用。对应源码`src/app_entry.c` SHA256=`dde5968c373a476d23b454f747a654e6b6b8ce152b21c47773ef1ed8b6254400`。比可写应用区20,096B少2,672B，可作为后续生产控制改造的初步代码空间预算；这只是尺寸审计，不代表运动逻辑验收。未下载，当前板仍R481A。
- 配置审计确认LCDM runtime UI诊断分支的customer曲线常量为drive/brake/tail/coast=7/2/3/24ms，占空930/360/220‰。它不是`--production-lcdm`正式路径；生产主循环使用`Servo_Control_Update1ms()`，当前没有customer阶段序列。该通用闭环仍需评估如何吸收客户加速、反向制动、零速捕获、残差补偿策略，不能直接把单步诊断的240ADC保护当作产品全行程参数。
### 2026-12-16 R483A量产阶段控制接入尝试（失败，未下载）

- 目标是把客户固定时段曲线替换为反馈驱动的阶段控制。首次改动把 `LcdmMotionPhase_Update()` 分支放在 `SERVO_ENABLE_LCDM_RUNTIME_UI_TEST` 的诊断实现中；生产配置关闭该外层开关，因此代码未进入量产路径。R483A构建虽成功，但与R482A生产尺寸审计BIN逐字节相同：17,424B，SHA256=`71b15562d3a9703639d48b272ca7ea802b10a45df174700cd050cf485a9fe058`。此候选不构成产品改动，未下载。
- 已撤回本轮无效的 `src/app_entry.c` / `Makefile` 改动。保留的R481诊断源码基线SHA256=`dde5968c373a476d23b454f747a654e6b6b8ce152b21c47773ef1ed8b6254400`；板仍为R481A，整片SHA256=`941333cf7f90ae59b9033fe9791974ff80686d0890d542919756c8d632cb441a`，core Running、active=0、duty=0。下一步应沿真实生产编译路径梳理控制入口和可复用的阶段决策层，再做独立尺寸审计；不得把R483A视为有效候选。
- 顺序更正：用户要求先处理其他事项，外部PWM验证留到最后。此前零边沿读取继续仅作待办记录，不再作为当前工作的先决条件。
- 生产闭环静态检查补充：`src/servo_control.c`的反馈速度估算、普通位置控制和方向反转保护处于正式主循环；可见的速度门控反向主动制动代码由`SERVO_R01_PRODUCTION_LOOP_TEST`及明确arm/参数宏保护，属于诊断用途。客户固定阶段曲线则在runtime UI测试分支。当前正式闭环没有把客户的加速→预刹→反向制动→零速捕获→残差补偿作为一次命令阶段序列。不能仅复用头文件planner就宣称集成；需先定义命令目标变化如何启动/终止阶段、何时允许残差补偿，以及超时/行程保护关系，再补纯软件决策检查与正式路径代码。

### 2026-12-16 当前源离板复跑

- customer brake duty缩放helper12/12通过；阶段决策层C99/C11及UBSan四配置各25/25，USBee制动边界向量各8/8，guard联测各18/18，合成plant sweep各13/13通过。证据`firmware/evidence/host_recheck_20261216/report.json`。本轮只验证模块/代理plant；R483A已撤回，正式`servo_control.c`阶段集成、实体双桥波形和供电范围仍未通过。

### 2026-12-16 正式闭环阶段控制接入点与保护边界复核

- 沿`--production-lcdm`实际主循环复核：`src/app_entry.c`每个1ms节拍直接调用`Servo_Control_Update1ms()`；目标由`PWM_Input_GetCommandUs()`映射，反馈由`ADC_Feedback_UpdateFiltered()`读取，速度与`Servo_Adaptive_Update()`在同一函数内更新。客户阶段决策若只接在`app_entry.c` runtime UI分支，或在该函数之后改写H桥占空，仍不属于正式闭环。
- 正式输出的安全边界也位于该函数内部：VDD/输入/启动早退、保留目标、hold/pre-coast、堵转恢复、反向暂停与最终`HBridge_SetSignedDuty()`。阶段规划器须在同一控制状态机中选择目标驱动/反向制动输出，并继续经过已有反转暂停、stall/VDD和零输出保护；不能让新分支绕开这些门槛。`HBridge_Brake()`在低层仍是coast，主动刹车只能由受保护的反向signed duty表达。
- **当前结果只是路径审查，没有声称已集成**：生产入口和最终输出位置已定位；客户阶段控制仍未进入`servo_control.c`正式闭环。下一软件实现需采用明确的命令边沿门槛和锁存目标，超时/无效反馈归零，并为阶段状态增加直接编译该生产控制函数的host闭环测试；实际板上客户PWM输入仍排到最后。
- 当前板仍R494A force-coast，整片SHA256=`0c0a50c8a203741439a68b1fc19f94f2aa4081c2f2985f36021f90664f1e51d1`；本次未改固件、未构建、未下载、未驱动马达。R10/R16仍未通过；外部H桥实测及5–8V负载验证继续保留。

### 2026-12-16 正式闭环阶段控制首版（R495B，构建未下载）

- 新增`inc/lcdm_production_motion.h`，由正式`Servo_Control_Update1ms()`在目标命令变化≥20µs且位置误差>8ADC时启动；读取既有反馈速度和方向性制动学习值，使用R09停车预测/R16阶段器产生drive、reverse-brake、brake-coast、settle、coast。初始输出上限300‰、反向制动及非零settle最低180‰、制动基准220‰，绝对阶段超时800ms；超时和无效输入都归零。反向占空继续走原有电机反向映射、reverse-pause、stall保护及最终H桥接口。VDD低和输入失联清除阶段状态。
- `SERVO_ENABLE_LCDM_PRODUCTION_PHASE` 默认为0；Makefile只允许与production LCDM组合并拒绝runtime UI/诊断阶段混编。`tools/build_v10_ubuntu.py --production-feedback-phase`为明确opt-in构建参数，并核对编译命令确实包含feature宏。没有改变默认生产配置。
- 新主机回归直接编译正式`src/servo_control.c`，覆盖原有20项速度测试及4项阶段输出：命令边沿启动、速度驱动反向制动、低速反向输出不低于180‰、输入失联归零、超时归零；C99/C11及UBSan四配置各25/25，共100/100。报告`firmware/evidence/r10_r16_production_phase_20261216/host_report.json`。这只验证源码和注入反馈，不替代实机/桥脚证据。
- Ubuntu production LCDM opt-in构建`V10.6_R495B_PRODUCTION_PHASE_20261216/`通过，BIN 18,516B，SHA256=`a6b25999c51b2bd6f6c7837eb0534db6ed06d15bbd61d367ce776c123c454c84`；20,096B应用区余1,580B，text/data/BSS=18,392/124/2,308B，链接器栈预算检查通过。manifest归档于`firmware/evidence/r10_r16_production_phase_20261216/manifest.json`。候选未下载；默认feature关闭。
- **R10仍未通过**：仿真器已由用户拆除，无法做受限实板阶段/机械验证；还缺PA6/PB0及马达端双向波形、死区/零速时序和5–8V带载记录。用户要求的外部PWM输入验证继续最后处理。最后已知板镜像为R494A force-coast，拆除后不代表当前可运行板况。
- 同日R15欠压守卫扩展回归将production阶段器编译为TSSOP20保护分支：C99/C11及UBSan共112/112，包含VDD-low立即coast及恢复后不续跑；R10原阶段检查仍含在其中。证据`firmware/evidence/r15_production_phase_vdd_guard_20261216/`，无实体欠压、桥脚或马达证据。
- 12月17日生产函数回归增加8ms反向暂停场景，C99/C11及UBSan共120/120：请求counter-drive后先输出0，等待结束才反向驱动。证据`firmware/evidence/r10_r15_r16_phase_deadtime_20261217/`；实际PA6/PB0电气死区仍未测。
- 12月17日随后修复阶段超时后的learner/速度基准冻结，生产回归132/132并构建R495C（18,548B，SHA256=`1be000b4c9ab39dd13ea14efd31bbce8139dfc6f465da783df78cb41babc1ac5`，未下载）。R10仍未通过：真实反向制动、零速和双桥脚/负载证据缺失；外部PWM留最后。
- 随后的R496生产候选加入TSSOP20 ADC贴轨/过期coast，phase联合注入回归184/184，候选BIN 18,748B SHA256=`9ca8b0aa719d6d4106bb5d730975a42f6a4030764c9d5d42d5fa076bfbf6ef9b`，未下载。此故障守卫不改变R10实际反向制动尚缺实体波形的结论。

### 2026-12-17 R497F生产阶段器受限测试候选

- 用户确认仿真器从本轮开始即已接通。R496C force-coast下载/读回和静态状态见`docs/r15_validation_20261111.md`；板当前为R496C，整片SHA256=`dec52804c26d7212e6e7113107eb8e8f176cb5633d074413ee510a5500fb549b`，core Running、duty=0。
- 为不使用外部PWM而测正式`Servo_Control_Update1ms()`阶段器，扩展`tools/build_v10_ubuntu.py`允许显式production-loop R01诊断与`--production-feedback-phase`组合；有界单步可关闭micro trace；增加`--disable-tjc-lcdm`以仅通过SWD观察。`src/app_entry.c`仅在LCD启用时初始化/调用显示函数。默认产品配置不受影响。
- 前两次构建因正式阶段器+诊断占用超出Flash 1,236B/RAM 48B，以及关触摸RX后仍超Flash 188B而链接失败；均未生成可下载固件，板况不变。关闭诊断trace和LCD UI后R497F Ubuntu构建成功：`build/releases/V10.6_R497F_PHASE_GUARDED_20US_HEADLESS_20261217/`，BIN 14,484B，SHA256=`69b79c462fa192b62b9c68062fb71508da4dda29040b827604455380f45f3aca`，text/data/BSS=14,460/24/2,712B。manifest核实production phase开、explicit arm、内部20µs单步、绝对反馈锚点2289、位置窗8ADC、峰值220‰、硬截止2,000ms、触摸RX/LCD关闭、force-coast关闭。
- 首个R497F镜像已下载但没有布防动作；下载前只读显示当前raw约2290，而它的1500us未固定原点映射目标为2048，故未开始试验。改为R497G固定反馈原点=2289后重新备份并下载：整片20,480B SHA256=`9083ddb37e7262aebd1ad87c133ed6e3d0a7dc546757d7c56598bef244a3885f`，14,484B应用与BIN匹配、尾384B保持、core Running。
- R497G显式布防一次内部1500→1520µs。布防前filtered=2290，符合2289±3 ADC门槛。约319ms时raw=2296、signed duty=152‰；约430ms时保护触发、active=0、duty=0。事后只读显示core Running、arm=2、filtered净位移+5ADC、raw锁存位移+9ADC、峰值raw净位移+23ADC；锁原因2为raw位置守卫，锁存时软件桥duty=78‰，forward/reverse桥计数733/0，pad mismatch均为0。可复核证据`firmware/evidence/r10_r16_motion_phase_20261217/r497g_fixed_origin_single20_board.json`。该次未测实体桥脚波形。
- **R497G判定失败且停止追加动作**：raw守卫触发后仍有明显coast惯性，最终raw偏移超出±8ADC窗口；没有反桥ticks，故生产阶段器主动预刹也未证明。R10/R16仍未通过。需先依据本轮低速/反馈速度数据修正预刹门槛并离板回归，再构建更短更低占空的单向验证；当前板R497G、已coast，external PWM未使用且继续留到最后。

### 2026-12-17 低速/早期预刹与受限候选

- 根据R497G实测低速约16 Q4/ms（约1 ADC/ms），将`inc/lcdm_production_motion.h`停速带从8降到2 Q4/ms；另把无训练减速度模型时的回退制动距离从32增至48 ADC counts，避免制动起点落在8-count保护窗之后。`tools/r03_host_sim/test_velocity.c`新增0.5 ADC/ms仍进入制动、以及40-count剩余误差/1 ADC/ms时production适配器输出至少180‰反刹两项断言。
- 正式`servo_control.c`阶段路径主机回归192/192：C99、C11、C99+UBSan、C11+UBSan各48/48。R18确定性简化plant模型6/6，最终误差−3至+3 ADC、峰值占空287–300‰。证据分别为`firmware/evidence/r10_r16_motion_phase_20261217/phase_guarded_r498b/report.json`与`firmware/evidence/r18_production_phase_six_20261217/phase_guarded_r498b/report.json`；不含真实电机、摩擦/齿隙、桥脚波形或PWM捕获。
- Ubuntu受限候选R498B构建通过：BIN 14,484B，SHA256=`8bd191a69f54290282579d2c0fb6d7feb7a38939434e3e1b17bc91e4626164fb`；manifest确认production phase开启、固定锚2289、内部20µs单步、220‰限幅、±8ADC guard、2,000ms超时、LCD关闭、`r01_external_input_test=false`、`flashed=false`。首次构建命令因同时传入互斥的`--production-lcdm`与`--production-loop-r01-test`被builder拒绝，没有编译或板上影响；纠正参数后通过。早一轮只降停速带的R498A BIN SHA256=`d6a886b692985dcb6ef911959b84217bda0e3f4ed66af6f0cb7f05d52c922c86`已被R498B取代，均未下载。
- 源码SHA256：`inc/lcdm_production_motion.h`=`315d66c524a269d919fbe80c43bd2b5e4825d3c89223d7bad257480a57060c8e`；`tools/r03_host_sim/test_velocity.c`=`08d93e4d1d644faca11596de4a7b55ea2d6edbe0d289fac11140a7de0696b34b`。当前板仍为R497G、已coast；本次没有下载/动作。R497G失败仍有效，R10/R16仍未通过；先复核R498B映像和动作保护，再考虑受限重测。外部PWM仍最后。

### 2026-12-17 R498B/R498C板上受限步进

- R498B under-reset写入前完整读回备份与R497G一致，整片SHA256=`9083ddb37e7262aebd1ad87c133ed6e3d0a7dc546757d7c56598bef244a3885f`；写后整片SHA256=`3e10f8da5f3880ccd14e8804dbc520ed63f0dd7ff87ab4404c61787b350d7749`，14,484B应用匹配，间隙和尾384B保持，core Running。静态8帧反馈2305–2306ADC，与R498B绝对锚2289不符，故未布防、未运动。
- R498C依静态反馈重建绝对锚2305；构建BIN 14,484B，SHA256=`bbb6aedf7a107ff336d45873fe25d18f27f5309694c23fa8dfca77108d3860e4`。2MHz under-reset下载后全片SHA256=`d340de1ef6ff64236fd2f7dcfd317df97d17bc943a9eb86b6186b72c4f88c98d`，应用匹配、间隙与尾384B保持、core Running。布防前raw/filter=2304–2306/2304–2305，active=0、duty=0；2305±3门槛通过。
- 一次内部1500→1520µs后，319ms raw=2314、active=1；约430ms active=0、duty=0。锁原因2为raw保护：锁点raw+9ADC，锁存bridge duty=−220‰；之后最大raw位移+16、filtered最大+5ADC。正/反bridge软件ticks=515/42，pad mismatch=0；停后raw 2311–2314、filtered 2312、core Running。主动反刹已被软件计数观察到，但停车惯性仍超±8ADC位置窗3倍；MCU pad计数不等于外部PA6/PB0波形。完整证据`firmware/evidence/r10_r16_motion_phase_20261217/r498c_fixed_origin_single20_board.json`。
- **R498C失败，R10/R16仍未通过。** 新的48-count回退制动距离使反桥阶段出现，但没有把惯性残差压进保护窗；本轮后停止追加运动。当前板R498C、active=0、duty=0、core Running。下一步先用已有事件和生产状态机确定“raw guard停机后滑行”所需刹车相位/保护窗关系，再决定下一候选；不能把反桥ticks记作客户曲线验收。外部PWM仍最后。
- **R498D更小10µs步进复核（2026-12-17）**：写前R498C整片SHA256=`d340de1ef6ff64236fd2f7dcfd317df97d17bc943a9eb86b6186b72c4f88c98d`；R498D BIN 14,484B SHA256=`e92b11cbfc75203394be931b38a372ff0525ffa7478b44cfa26c34a15331248c`，以2312ADC重锚、10µs步进、220‰、±8ADC及2秒保护。under-reset写后全片=`423a76d7de1eff216fbbf47141bf7e09f17ca7029d60fc096f01189aa914b9f3`，应用匹配、间隙/尾384B保持、core Running。锚点2312±3通过；一次1500→1510µs后，锁原因2、锁点raw+13、filtered位移峰值+3、raw最大+26ADC；锁时软件duty仍+220‰，正桥537tick、反桥0、pad mismatch=0。停后raw/filtered稳定2329–2330，active0/duty0。证据`firmware/evidence/r10_r16_motion_phase_20261217/r498d_fixed_origin_single10_board.json`。
- **R498D失败**：更小脉宽仍在滤波速度/方向赶上前触发raw保护，随后超出±8ADC窗口；这说明仅加大fallback距离不足以解决10µs低能量步进下的观测延迟。当前板R498D、停稳反馈约2330ADC、active=0、duty=0、core Running。R10/R16仍未通过；暂停继续调大幅度，先完善raw速度/制动触发与guard联动的离板时序测试，再决定下一板测。外部PWM仍最后。

### 2026-12-17 R500B raw速度守卫单步实板结果

- R499B整片备份后，构建并下载`V10.6_R500B_RAW_VELOCITY_GUARD_SINGLE20_SWDR5_20261217`。候选显式启用production feedback phase和R01 production-loop单步、固定绝对锚2328ADC、20µs内部命令、220‰限幅、±8ADC位置窗、2s测试截止；外部输入测试关闭、LCD UI与micro-trace关闭。关闭LCD UI是为满足TSSOP20空间限制；曾尝试带LCD/micro-trace构建，链接超Flash 564B、RAM 32B，未下载。最终BIN 14,676B SHA256=`33bdf1be0090be823194d9f00755eda8c6e50ddd0e898e9391d6206824f152f1`，ELF SHA256=`716f0f2da30417a7707448c15e73a6328c129a8df268d54ef9110113d8efd7b6`，manifest SHA256=`6a5bbccb075d23ee456e51f1238e0e8b63ae50fc19059f9a503926a4620fdc3a`。2MHz under-reset下载成功；写后整片读回SHA256=`467f00d7c2b3af7f24d8964db44e876d2481311048079656ede51dff5c8aa7cd`，应用读回校验通过、尾区保持、core Running。读回报告`build/board_readback/20261217_r500b_single20_after_flash/report.json`。
- 布防前3帧确认feedback 2329–2330、filtered 2330、VDD 3333mV、active=0、duty=0；符合2328±3锚点。一次内部20µs动作后6帧快照显示raw相对锚点峰值9ADC，filtered峰值5ADC，正向桥软件ticks=750、反向ticks=0、最高duty=220‰；保护结果为position lock reason=2，active=0。随后执行stop/coast复读4帧；再追加5.184秒只读观察，core Running、active=0、duty=0，feedback 2341–2343、filtered 2342、VDD估值3331–3333mV，反馈稳定。动作未通过±8ADC窗，测试已停，未再触发动作。SWD桥脚逻辑计数不是外部电气波形。
- 关键判断：本R01单步诊断路径由自身raw位置守卫锁停，未调用R16生产阶段器里新增的多样本raw velocity vote。因此该轮不能验证raw velocity guard能否提早制动；观察到raw峰值+9ADC仍说明此诊断环存在采样/停机延迟。结构化实板记录为`firmware/evidence/r10_r16_motion_phase_20261217/r500b_r01_single20_board.json`。下一步先离板审查R01诊断分支与production phase的共用入口，并为实际生产阶段器选用独立有界phase测试入口；不要把此结果记作R10/R16通过。R10/R16仍未通过：没有对应新guard实板阶段行为、客户完整轨迹、零速捕获、实体PA6/PB0双路波形与负载范围验收。外部PWM输入仍留到最后。

### 2026-12-17 R498D路径归因复核

- 对照`inc/lcdm_production_motion.h`的`arm_step_us=20`与R498D manifest中的10µs命令，确认R498D没有满足production motion planner的启动边沿；因此该轮**不是生产阶段器10µs性能测试**。production planner只在有效命令变化≥20µs后active。R498D测到的是显式arm诊断下的旧micro-step路径及其raw guard行为。
- R498D raw guard在+13ADC锁存、峰值+26ADC，锁点软件duty仍+220‰且无反桥tick；R498C 20µs命令满足阶段器启动门槛，确实产生42个反向bridge软件tick，但raw峰值仍+16ADC。两轮都失败，但失败机制不同：R498C是已进入生产阶段器而制动未能压住滑行；R498D是低于阶段器门槛，不能用于判断production planner能否控制该小步。
- 离板控制路径检查的下一项是给production planner的启动边界加显式测试，并确认当命令变化不足20µs时系统应由标准闭环而非阶段planner接管；对10µs生产定位问题，需先定义安全的阶段器小步启动策略和新的输出/位移保护，再考虑板测。当前不追加动作，不因R498D结果调高驱动或扩大保护窗。外部PWM仍留最后。
- 已在`tools/r03_host_sim/test_velocity.c`加入边界断言：1500→1510µs不布防；相对原命令累积至1520µs后，production planner布防。正式`servo_control.c`阶段器回归现在C99/C11及各自UBSan共**200/200**通过；新增证据`firmware/evidence/r10_r16_motion_phase_20261217/arm_boundary_r498d/`。测试源SHA256=`2fab71168b471279073e0c631dfdd09eb87c53b0885c5710b97553a6c2214415`，报告SHA256=`f1fe96adeefc9cbbdcad41841c11059183b513db223f117216c6767abe609001`。这验证启动门槛的代码行为，不会改变10µs小步不启动planner的设计，也不等于新的实板通过。
- 边界回归后只读重新读取DAPLink整片Flash：20,480B，SHA256仍为`423a76d7de1eff216fbbf47141bf7e09f17ca7029d60fc096f01189aa914b9f3`，与R498D原读回一致，core Running；证据备份`build/board_readback/20261217_r498d_recheck/`。未写Flash、未运行动作。SWD显示的版本字符串仍为通用`P50 V10.6R13LCD`/`P50 V10.6`，因此板身份以整片哈希及应用逐字节匹配记录为准。

## 2026-12-17 后续当前板覆盖（R499B force-coast）

- R498D仍是最新R10/R16运动结果：10µs未启动production planner，raw锁点+13、峰值+26ADC、无反桥tick；R498C 20µs已运行planner但峰值+16ADC。其后R499B用于R15 ADC守卫SWD注入，已覆盖R498D；R499B整片SHA256=`26422599ec81d4bd1eedfe7d2fc3ac04d76864f4981daf7b23afd702f860c71f`，应用匹配、force-coast、core Running、active=0/duty=0。没有在R499B上运行R10/R16运动，也没有外部PWM。R10/R16失败原因与结论不变；先完成raw速度/guard联动设计及独立双桥测量条件，再安排受限运动。

## 2026-12-17 raw速度联动修复（R500A，未下载）

- 复核R498C同一20µs动作：滤波位移峰值仅5ADC，但raw峰值+16ADC；raw guard锁存时仍需完成反向制动，生产阶段器此前只用滤波速度计算停车距离，存在反馈滤波滞后低估速度的路径。该差异解释了为何不能把filtered结果当作停车安全量。
- 新增`inc/lcdm_raw_velocity_guard.h`，接入`src/servo_control.c`的opt-in production phase：仅消费年龄≤4ms的raw ADC批次；至少2/3个不同样本各有≥2ADC同方向变化，才允许raw速度替代滤波速度，而且只取绝对值更大的速度用于阶段器停车距离/零速判定。单点尖峰、无效输入、过期样本及长间隔都回退滤波速度并清除raw资格。普通闭环默认未启用该phase，force-coast验证镜像也保持桥输出禁用。
- 回归在`tools/r03_host_sim/test_velocity.c`加入raw守卫与production phase联动场景；C99/C11及UBSan四配置总计**252/252**（每配置63/63），报告`firmware/evidence/r10_r16_motion_phase_20261217/raw_velocity_guard_r4/report.json`，SHA256=`0e2ea07c15d9d6c418a02d558c8c91f5545d87dccf7288aa6a986847965ba104`。除单点尖峰、2/3持续运动、方向反转、tick回绕及过期失败关闭外，integration场景确认只出现一个raw运动样本时不刹车，第二个同向raw样本确认后会在滤波反馈静止时进入production反向制动。
- Ubuntu目标构建`V10.6_R500A_RAW_VELOCITY_GUARD_PHASE_FORCE_COAST_20261217/`通过：BIN 19,032B，SHA256=`65b956d51ebcd7b575dcc5097a62aa80c9853beb729bf25ac3314c47bb9ed4b0`；manifest 48/48工作树/归档输入与4项产物哈希一致，`force_coast=true`、phase=true、`flashed=false`。另生成同源production构建`V10.6_TSSOP20_PRODUCTION_R500A_20261217/`：BIN 19,140B，SHA256=`c52afc6727b8f89af2bddf1b960400fd2fc9df75dafe294e93a315139397cb65`；48项输入及4项产物核对一致，phase=true、`force_coast=false`、`flashed=false`。后者仅作构建身份归档，不用于板测。
- **本轮结果边界**：R500A均未下载，当前板仍R499B force-coast，active=0、duty=0。算法仅经离板合成反馈验证；没有运动/负载下的raw噪声分布、实际制动距离、零速方向切换或真实桥波形证据。R10/R16仍未通过；下一步先用受限重复动作验证R500A raw辅助是否降低R498C式filtered/raw分歧与过冲，且须保持既有绝对位置/时间保护，客户完整曲线与物理波形仍待补。外部PWM留最后。
