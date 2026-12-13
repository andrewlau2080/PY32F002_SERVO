# R01 输入范围与灵敏度验证记录

## 当前排期状态（2026-12-13，R01内部脉冲范围临时通过）

- 用户决定为赶进R01–R22后续工作，R01只要内部模拟脉冲通过即可暂时放行；外部脉冲复测及累计/直接100µs角度等效留待后续，不阻塞其他需求。下方仍标注“R01未通过”的旧阶段记录均为当时结论，以本段及需求矩阵开头的最新排期状态为准。
- R298内部脉冲从R292同向清隙后的1932µs继续到1933µs（+1µs），实板filtered反馈同向+1ADC并连续3个新鲜样本，stage1/result8后coast。最大占空220‰、位置锁未触发，active0/duty0。按用户当前范围，**R01内部脉冲灵敏度临时通过**。
- 当前板R299为外部输入复测镜像，PA3尚无有效外部帧，故外部复测未执行；100µs累计/直达等效也未执行。两者后续补验。R01临时放行不等于R01全规格最终验收。

## 2026-12-13 持续推进指令、板况复核与 R295B 外部输入候选

- 用户明确要求：**R01未通过前不要停下来，持续自行运行、修改并推进验收**。验收仍分两阶段：先确认持续单向驱动消除机械间隙/死区，停稳重锚后由同方向1–3µs变化产生额外同方向运动；阶段一通过后再做累计100µs与单次100µs同起点角度等效。阶段二尚未开始。
- 用户确认仿真板已连接。2026-12-13只读检查确认板仍为R292：整片20,480B SHA256=`02517a03e9e070bc2be06978715fa9938dccad8c5752cc449b2c83994d47d58f`，PC=`0x080046a9`、core Running。匹配R292 ELF读取的输入捕获为`input_valid=0`/1500µs；该镜像编译了内部脉冲注入，因此真实PA3/TIM1输入捕获路径没有启用。连续8帧只读观察raw 2401–2403、VDD 3309–3313mV、active=0、duty=0，无动作。读回备份位于`build/board_readback/20261213_r01_acceptance_current/`。此前“仿真板未连接”的判断已纠正。
- 为能先实测外部输入脉宽并避免固件合成输入，新增`SERVO_R01_EXTERNAL_INPUT_TEST`候选通路：`src/pwm_input.c`保留真实TIM1捕获，`src/app_it.c`接通捕获中断，`src/app_entry.c`只在明确SWD arm请求、输入脉宽与编译锚点相差≤2µs、反馈与绝对锚点相差≤4ADC且PA4不在ADC轨端时启动；启动后coast并重置控制器，运行期间保留±32ADC绝对位置保护与6秒硬截止，输入失效、位置锁存或超时即coast。默认未arm时持续coast。生产映射/控制死区默认值未改；该诊断镜像单独覆盖死区为1ADC，以允许测到+1µs对应的目标变化。`Makefile`与`tools/build_v10_ubuntu.py`增加了受限配置门槛和manifest字段。
- 首次R295构建失败：Flash超出508B、RAM超出16B；未下载。关闭本轮不需要的TJC RX后，R295B构建通过：BIN 19,596B，SHA256=`2f09448e93c58569d57177398f921ceef18da65032e4e85fcf4db0603c3b49ae`；manifest确认TSSOP20、真实外部输入捕获、显式arm、1ADC诊断死区、±32ADC、220‰上限、6秒超时和TJC RX关闭。离板脚本语法与`git diff --check`通过。候选位于`build/releases/V10.6_R295B_EXTERNAL_INPUT_SENSITIVITY_20261213/`，当前尚未下载；板仍为R292，未arm、未触发马达。
- 本次源码路径/候选构建未完成实板输入脉宽确认；下载后先只读检查PA3捕获是否valid及脉宽/反馈锚点是否匹配，条件不足时不arm。R01整体仍未通过。若实际PA3没有有效外部PWM输入，需要接通外部脉冲源；后续判定“转动完成”仍需实际观察转臂/角度，软件计数不能替代机械运动。

### R296 外部输入1µs灵敏度通道修正（2026-12-13，构建待录）

- 复查R295C所用控制通路后发现明确的软件死区：通用直接微步资格要求输入变化至少3µs，且目标误差至少2ADC；当前1932µs锚点附近映射约1.45ADC/µs，故+1µs只产生约1ADC目标差，会落入coast死区。它解释了为何固件即使收到+1µs，也可能没有启动测量动作。
- 将门槛改为仅在`SERVO_R01_EXTERNAL_INPUT_TEST && SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY`诊断配置下接受1µs脉宽差及1ADC误差；普通内部/产品控制阈值维持3µs/2ADC。外部诊断的每个微步完成后保留显式arm状态、coast并消费当前输入脉宽作为下次变化基准，允许操作者逐次等待、确认方向后再发下一个1–3µs变化；全局输入新鲜度、±32ADC绝对位置窗、220‰最大占空与6秒截止仍有效。无同向微步反应的现有超时分支仍会结束动作并撤销arm。
- `Makefile`和`tools/build_v10_ubuntu.py`外部输入配置门槛同步要求direct-micro模式。Ubuntu构建通过，R296 BIN 19,632B，SHA256=`80b194556724c3fc7af2b24de4b7b804bb009a5f8fdcd8531bb211902852aced`，产物位于`build/releases/V10.6_R296_EXTERNAL_1US_SENSITIVITY_20261213/`；manifest及编译命令核对确认显式arm、外部PA3输入、1µs步、1ADC死区、1932µs/2402ADC锚点、±32ADC窗、220‰上限、6秒截止、TJC RX关闭。py_compile与`git diff --check`通过。接下来按under-reset覆盖并完整读回核验；覆盖后仍须确认PA3输入有效，失去边沿不会arm。R01仍未通过。

### R296下载、回读及无输入静止结果（同日续）

- R296已用2MHz under-reset下载。整片20,480B读回SHA256=`6e52f7e5ba88e21361ae27a0f5c3f1b0687df47d000276f168ffe09c56531b95`；前19,632B与R296 BIN逐字节匹配，后848B与下载前R295C读回一致（最末384B保留区也未变），PC=`0x0800496d`、core Running。候选BIN SHA256=`80b194556724c3fc7af2b24de4b7b804bb009a5f8fdcd8531bb211902852aced`；读回目录`build/board_readback/20261213_r296_after/`。
- 匹配R296 ELF只读采集5帧、约3.9秒：TIM1/PA3仍为AF13输入捕获、计数器/CC1/中断已启用，但PA3保持高电平，edge/pulse计数为0、`input_valid=0`、安全回退1500µs；active未启动、duty=0、core Running，无动作。raw反馈稳定在2407–2408ADC，VDD约3309–3313mV。它仍不能接受arm；此外固定2402ADC基准与当前反馈差5–6ADC，超出±4准入容差，下一候选需重新确认并锚定静止反馈。证据由本次SWD只读输出及`build/board_readback/20261213_r296_after/`保存。
- R296的1µs/1ADC门槛已上板，但由于PA3无脉冲且arm被双重条件挡住，**尚未触发微步，不能据此宣称灵敏度通过或失败**。本段结论对应R296；后续R297变更见下。阶段一未通过、阶段二未开始。

### R297 同向1→2→3µs连续诊断修正（2026-12-13，候选已构建）

- 对R296微步超时分支复查发现：若+1µs有限微步未观测到反馈运动，原代码会撤销活动态，妨碍在消隙后继续同向试+2/+3µs。R297仅在外部direct-micro灵敏度诊断下改为该次coast、消费当下输入脉宽并保留诊断活动态；后续同方向增量可继续。每次脉冲仍限60ms，且总诊断6秒、±32ADC绝对位置窗、输入新鲜度和220‰上限不变；普通模式和其他诊断的无运动超时行为不变。
- 采集到的静止反馈已从R295C阶段约2400–2402漂至R296约2407–2408ADC。R297将绝对锚点重设为2408ADC（脉宽锚点1932µs不变）；构建前最新五帧反馈均为2408、raw为2407–2408，VDD约3309–3313mV。该锚点是新的软件准入基准，不表示机械角度被独立测量。
- Ubuntu构建通过，R297 BIN SHA256=`7b22a7d314b603030c73ec243f2fcb3b4b282a2552485eebd0312a2c58a48d4c`；manifest含真实PA3输入、direct-micro 1µs步、显式arm、1932µs/2408ADC锚点、±32ADC、220‰、6秒总截止。py_compile与`git diff --check`通过。

### R297实板覆盖与最新输入状态（2026-12-13）

- R297已按2MHz under-reset替换R296。整片20,480B回读SHA256=`9b2a0824235ea7f9a2c46bf497f8804cd32ddce20ad90dce649e2c3076d697a2`；前19,628B与R297 BIN逐字节匹配，末384B保留区与R296一致；BIN SHA256=`7b22a7d314b603030c73ec243f2fcb3b4b282a2552485eebd0312a2c58a48d4c`；PC=`0x08004969`、core Running。读回目录`build/board_readback/20261213_r297_after/`。
- 匹配R297 ELF再次只读采集4帧，约3.1秒：PA3逻辑持续高、AF13及TIM1/CC1捕获与中断配置正常，但edge/pulse仍均为0、`input_valid=0`、命令安全回退1500µs；active=0、duty=0。filtered反馈2409ADC，raw为2408–2413ADC，VDD 3311–3313mV。按2408ADC锚点容差可准入，但由于外部PWM输入无效仍拒绝arm；本轮无动作。R01阶段一未通过、阶段二未开始。须继续解决外部脉冲到PA3的实际路径，不能用RAM写值/内部合成脉冲代替外部脉宽验收。

### 用户纠正验收顺序及R298内部模拟候选（2026-12-13，构建待续）

- 用户再次明确：先由我方诊断固件自行模拟输入脉冲并完成R01阶段一，模拟通过后再接外部脉冲复测。之前把“PA3没有外部边沿”作为当前阻塞，是对既有流程记录的误读；R295–R297外部捕获镜像没有被arm，未产生运动，也不构成R01结果。当前板虽运行R297，但需换回内部模拟输入诊断完成当前阶段。
- `src/servo_control.c`的1µs脉宽/1ADC微步资格、响应中保留参考值以及无运动单步coast后继续累计的行为现扩展到所有显式direct-micro灵敏度诊断（内部模拟与后续外部复测共用），普通控制路径不变。拟以R292已完成的同向清隙终点1932µs为命令锚点、当前稳定反馈约2409ADC（绝对保护锚2408±4）、内部脉冲源逐级生成+1/+2/+3µs、每次有限输出并在检测到同向反馈运动后立即coast。板上现值active=0/duty=0，前述R297期间无arm/无动作。
- R298内部模拟候选已构建通过并已下载：BIN 19,912B，SHA256=`d93abb911c31957d472fe2f2b1d97190b8493fb31eaf6f5fe4f158c412f113b6`，目录`build/releases/V10.6_R298_INTERNAL_1US_SENSITIVITY_20261213/`。显式SWD arm后运行内部`PWM_Input_SetTestPulse()`，从1932µs锚点按同方向+1µs逐级到+3µs，每级1秒，微步输出窗60ms；3个新鲜滤波样本各同向≥1ADC并检测到驱动后立即coast。±24ADC位置窗、220‰上限和6秒硬截止。构建配置确认`r01_external_input_test=false`、内部步进测试开启；py_compile与`git diff --check`通过。
- R298按2MHz under-reset写入；整片20,480B读回SHA256=`e91c4634198658fd9d9ceeaefedbdb5c4a8aa60f1f45b52049db3a2bab179587`，前19,912B逐字节匹配BIN，末384B保护区与下载前一致，PC=`0x08004a8d`、core Running；读回目录`build/board_readback/20261213_r298_after/`。下载后active0/duty0，显式arm前无自动动作。

### R298内部模拟灵敏度结果（2026-12-13）

- 以R292同向清隙后的1932µs命令为输入锚点、绝对反馈锚点2408ADC±4，SWD基线检查通过：filtered=2412ADC，偏差正好4ADC。显式arm后，R298内部模拟输入按1µs级差推进；在1933µs第一级（+1µs）反馈满足同方向filtered增加1ADC、连续3个新鲜样本，阶段器锁存`stage=1/result=8`并立即coast，没有继续尝试+2/+3µs。锁存相对本轮测量基线2410ADC：filtered位移+1、raw位移+2ADC；全程最大filtered相对编译锚点偏移3ADC、raw最大8ADC，未触发±24ADC位置保护。固件记录最大请求220‰、非零请求14次，板内正/反桥tick分别23/103、对应脚计数一致；结果只能证明本轮内部命令和反馈响应，不是实测H桥焊盘波形。VDD约3309–3313mV，core Running。
- 按R01当前内部诊断的预设判据（驱动已出现、滤波反馈同向≥1ADC、3个新鲜样本），+1µs模拟灵敏度**本轮通过一次**；不是仅由软件目标映射推断。测试后`active=0`、arm request=2、duty=0，机构保持coast。由于反馈变化仅1ADC且尚未用外部输入重复，外部复测尚待完成；100µs等效阶段未开始。完整快照来自本轮`read_r01_symbols_swd.py --summary`及后续只读帧，板上R298读回目录如上。
- **下一步R299外部输入复测候选**：以刚完成内部+1µs响应后的脉宽1933µs为外部输入锚点，静止反馈锚点取2409ADC（重新读稳定基线后允许±4ADC）；真实PA3输入direct-micro同向+1µs、显式arm、每步60ms、±24ADC、220‰、6秒截止。收到外部PWM之前保持coast，不自动动作。外部输入复测完成后再决定阶段一是否通过；阶段二仍禁止提前开始。
- R299外部复测镜像已构建通过：BIN 19,628B SHA256=`84d174130ad49fb68526503acb3e0ccf2500a683681aa4d979e42368a75866ad`，manifest确认真实PA3/TIM1输入、direct-micro 1µs步、1933µs/2409ADC准入锚点、±24ADC、220‰上限、6秒截止与显式arm；构建未自动arm。py_compile与`git diff --check`通过；当前板仍R298，R299待under-reset下载及读回。
- R299已按2MHz under-reset替换R298。整片20,480B读回SHA256=`06d42b80dbd062ebefdaeefbcc2454a2b1a646fb313e333172ea440b34ded11b`；前19,628B与BIN逐字节匹配，尾384B与R298一致；BIN SHA256=`84d174130ad49fb68526503acb3e0ccf2500a683681aa4d979e42368a75866ad`，PC=`0x08004969`、core Running，读回目录`build/board_readback/20261213_r299_after/`。
- R299匹配ELF只读3帧：PA3持续高、TIM1/CC1配置正常但edge/pulse均0、`input_valid=0`、输入回退1500µs；raw反馈2408ADC、VDD3309–3313mV，active0/duty0。未arm、无动作。即内部模拟+1µs已按设定反馈判据通过一次；外部脉冲复测镜像已就绪，但目前没有真实外部帧送入PA3，故不能arm/复测。R01整体验收仍未通过；阶段二暂不开始。

### R295B 实板结果（同日续）

- R295B已按2MHz under-reset下载。20,480B整片读回SHA256=`17f17570e4f7684e72cf606cec385d5b54d374caead15e1b36c849d0fc3a67b9`，前19,596B与候选BIN逐字节一致，末384B与下载前R292备份一致，PC=`0x08004949`、固件版本字符串仍为`P50 V10.6R13LCD`、core Running。候选BIN SHA256=`2f09448e93c58569d57177398f921ceef18da65032e4e85fcf4db0603c3b49ae`。读回目录`build/board_readback/20261213_r295b_after/`；下载前备份`build/board_readback/20261213_r01_acceptance_current/`。
- 以R295B ELF只读读取真实PA3/TIM1输入捕获：core Running、`s_valid=0`、`s_edge_count=0`、`s_pulse_count=0`、当前输入安全回退1500µs；PA4 raw=2402、VDD=3311mV、软件duty=0。当前采样未见输入源边沿，明确不arm，未发生电机动作。此结果确认固件真实捕获路径已部署，但不能进行灵敏度动作验收。
- 后续需先让有效PWM源到达PA3，并确认有效脉宽稳定为1932µs、反馈约2402ADC（编译锚点容差分别±2µs/±4ADC），再以明确SWD arm进行单方向有限动作；若无输入脉冲，继续做源码/采集路径分析但不绕过外部输入条件。R01阶段一未通过，阶段二未开始。

### R295C 输入失联保护修正（同日续）

- 源码复查发现：R295B在arm检查/活动结束逻辑中只检查捕获`valid`位；即使输入帧后来超时，生产控制环会自行coast，但诊断活动标志会继续保持到6秒截止。为使失联立即结束诊断，在`src/app_entry.c`的arm准入与活动循环都增加`PWM_Input_IsFresh()`判定。当前PA3实际无边沿，因此没有尝试arm。
- R295C仅加固输入新鲜度检查，其余输入捕获、±32ADC位置窗、220‰最大请求和6秒硬截止不变；`python3 -m py_compile tools/build_v10_ubuntu.py`及`git diff --check`通过，Ubuntu构建通过。BIN为19,600B；SHA256及下载/读回结果待续录。R295C尚未下载，板仍运行已验证读回的R295B，active=0、duty=0。

### R295C 实板覆盖与静止采集（同日续）

- R295C已按2MHz under-reset替换R295B。整片20,480B读回SHA256=`3760f8a60fca631d407da49c45bb3dad48d985fd719375e64eaab0dd285f8b49`，前19,600B应用与BIN逐字节匹配、末384B保留，PC=`0x0800494d`、core Running。R295C BIN SHA256=`2ceee807a5bd94e52152027db2645275fcc7e26509c4b0c593083feccd011ae7`；读回目录`build/board_readback/20261213_r295c_after/`，R295B完整读回保留在`build/board_readback/20261213_r295b_after/`。
- 匹配R295C ELF的8.1秒只读采集6帧：core全程Running、输入命令安全回退1500µs、输入捕获有效标志/边沿计数仍为0、active=0、duty=0、桥计数无增长；raw 2400–2402、filtered 2399–2401、VDD 3309–3315mV。该反馈锚点与2402ADC固化基准在±4ADC范围内，但没有外部PWM边沿，未arm、无马达动作。
- 当前板为R295C；如外部PWM尚未接到PA3，机械灵敏度无法实测。继续只读分析和改进，绝不以内部合成命令替代用户要求的外部脉宽变化；R01阶段一未通过，阶段二未开始。
- 为区别“捕获代码未启用”与“板脚无信号”，`tools/read_r01_symbols_swd.py --pwm-capture`增加只读GPIOA/TIM1寄存器采样。py_compile和实板只读调用通过：PA3 MODER=AF(2)、AFRL映射=AF13，PA3当前逻辑高；TIM1 CEN=1、CC1输入选择=direct(1)、CC1IE=1、CC1E=1，状态寄存器未显示待处理CC1边沿。五帧约3.1秒采集中这些寄存器和PA3逻辑电平不变，捕获edge/pulse计数仍为0。证据`firmware/evidence/r01_ext_input_capture_hw_20261213.jsonl`。即捕获初始化/复用配置已在芯片上生效，但针脚未出现边沿。普冉官方[PY32F002A数据手册](https://download.py32.org/Datasheet/zh-CN/PY32F002A%E7%B3%BB%E5%88%97%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C_Rev1.1.pdf)确认TSSOP20的PA3是14脚并支持AF13/TIM1_CH1；因此当前证据更指向外部脉冲未到PA3/缺少共地或实际接线待核，而非软件选错通道。示波器/逻辑分析仪尚未测焊盘电平，不能判定接线根因。

## 2026-12-06 R162C–R166：死区后3µs响应与反刹过量修正

- **R162C**：1503→1506µs累计+3测试在刚经历REV后执行，桥正向计数386、滤波位移仅+1。因方向反转机械死区尚未清除，不计作灵敏度失败或通过。
- **R163**：为清除REV→FWD死区，受限+10µs一次。生产环触发8-count位置门槛时，滤波相对起点+8、raw +17；coast后约+33 raw。证明反转死区与停后余动存在；该大步仅用于消隙，不作灵敏度验收。
- **R164根因**：在FWD已啮合后执行累计+1×3µs，目标2058→2062；正向PA6+PB0计数285、反向制动93，配对脚计数一致。raw峰值约+21后停稳净位移约−2，最后duty为−220。代码符号映射正确，证据表明默认小步反向制动过量而非正反极性错误。
- **R165守卫拒绝**：把诊断反向驱动缩短到1ms后首次构建仍使用旧锚点2058。静态raw/filtered已漂至约2067–2069，超出±8 ADC基线窗，arm守卫拒绝；没有发生马达动作。整片读回SHA256=`02612be149d2e688d193fdcd7d07e4e6672e3f96bde8b58789c6353ac666864d`，应用匹配、尾384B保持、core Running。
- **R166构建/下载**：只更新锚点为2069并保留1ms微步反刹覆盖、+3µs累计、220‰占空上限、±8 ADC位置保护及1秒硬超时。Ubuntu构建通过；BIN 19,112B SHA256=`f9db414ed4be3c15f24057e7fbf19eb925cf7d85a09bb1b63990544d3f6f9c94`。2MHz under-reset下载后整片SHA256=`ba667e2e785f7933dcd89fe33ffc4c9b7db1d88250f6432c3e18890c3f056adc`，应用逐字节匹配、尾384B保持，SP=`0x20000c00`、PC=`0x0800476d`、core Running。arm前反馈2067–2069、duty=0、VDD 3094–3112mV；基线守卫接受。
- **构建门槛修正**：构建器只在启用触摸点动时验证点动制动参数；`src/app_entry.c`仅在编译出stop-brake状态时引用相应变量。修复此前非touch微步候选的构建误拒/未定义引用，不改变产品控制行为。
- **实测结果**：连续两轮均采用+1µs×3累计，目标2069/2070/2072。第一轮正向桥375 tick、反向0；raw峰值相对锚点约+6、滤波峰值+1，停稳滤波约+1 ADC。第二轮累计正向437 tick、反向61 tick；raw峰值约+7、滤波峰值+1，终态滤波位移+1、raw约−1；配对脚计数差为0。两轮active=0、duty=0、core Running。VDD约3094–3116mV。
- **判定**：R166说明清除方向死区后，+3µs累计命令会产生正向桥输出和正向raw反馈变化，停点约落在+1 ADC；对“3µs应有动作”的初步门槛取得两次一致证据。只测了正向、2轮，未完成反向重复性、单次+3µs对照及多轮稳定0–1 ADC停点验收，故R01整体仍未通过。此前R83/R84对100µs累计/直达的比较接近但起点不完全一致，仍需严格同起点配对复核。
- 记录文件：`firmware/evidence/r01_eq100_pair_20261204/r166_micro3_brake1ms_20261206.jsonl`；R165/R166板读回目录分别为`build/board_readback/20261206_r165_postflash_read/`及`build/board_readback/20261206_r166_postflash_read/`。当前板R166，安全coast，无自动动作。

## 2026-12-06 R167/R168累计+100µs未得到位置行程

- **试验配置**：沿用R166后静止位置约2066 ADC、输入基准1497µs；累计阶梯每步+1µs、间隔20ms，共100步至1597µs，端点保持1500ms后coast。绝对位置窗±212 ADC、总超时6000ms，先用180‰，再只提高最大占空至220‰。该行程仍在日常输入范围内，没有碰机构端点。
- **R167**：Ubuntu构建通过；BIN 18,600B SHA256=`b2b5bbbbe8e04a5197199495c23f609088c911f4355bae3e988fa66dcc24c3de`。under-reset读回整片SHA256=`64b395c1a4b860c1243ef0b84f69aa9109553107b37aec6dc2377e4a91d0d9e2`，应用匹配、尾384B保持、core Running。arm基线2066±8通过。阶梯stage100、result7（未达到端点误差确认），目标2211、反馈约2067、误差约144 ADC；raw净+4、filtered+1、峰值raw约+8。正桥累计29,560 tick，PA6/PB0计数差0；最大请求180‰；结束active=0、实际duty=0。
- **R168**：只把最大占空从180‰改为220‰，其余条件相同。BIN 18,600B SHA256=`70e2f6bcfcf594507ea982effe962563d2189d52ec001a2cdd0f19c477a208ca`；under-reset读回整片SHA256=`38c11de979b3db18c8c3eaa7881e43cb9ef207fa173280830a8682571bc15a0b`，应用匹配、尾384B保持、core Running。基线2066±8通过。阶梯同样stage100/result7，目标2210、反馈约2065、误差约145 ADC；raw峰值约+7、终态净变化约+1，滤波约0；正桥累计35,437 tick，PA6/PB0计数差0；active=0、HBridge duty=0。读取到的持久参数页全擦除，使用默认1kHz PWM，220‰即每周期约220µs导通；状态枚举2为DRIVE，结束后实际`s_duty=0`。此结果没有证明电机真实转动，MCU侧GPIO读数不能替代马达端波形/机械反馈。
- **结论**：不再复测相同100µs/占空条件。两档下内部输入及目标均按阶梯变化，H桥软件调用及MCU侧PA6/PB0读回成立，但ADC基本不动，累计位置控制未通过。默认频率、导通时间与软件状态已核对，当前分界点是电机/齿轮是否肉眼可见转动；需要用户确认R168期间是否转动，区分“电机未转”或“反馈链未跟随”。当前板R168，active=0、HBridge duty=0、core Running，无动作。
- **与稳定9.5桥驱动对照**：`git diff v9.5-internal-pwm-stable -- src/hbridge.c src/board.c`显示HBridge的正反组合、`HBridge_SetSignedDuty()`占空处理及20µs软件PWM定时逻辑没有功能差异；当前分支增加的相关内容是硬截止和MCU脚诊断计数。由此不能将R168无反馈归因于PWM实现被重写；仍需外部观察区分电机未动与反馈未跟随。
- 读回目录：`build/board_readback/20261206_r167_postflash_read/`、`build/board_readback/20261206_r168_postflash_read/`；R166小步试验数据见同目录的`r166_micro3_brake1ms_20261206.jsonl`。R167/R168固件均经 under-reset 流程下载。

## 2026-12-06 断电恢复后 R169–R172：+10µs基准与+3µs高频轨迹

- **断电恢复检查**：用户断电后重新连接。只读确认板仍运行R168，整片SHA256=`38c11de979b3db18c8c3eaa7881e43cb9ef207fa173280830a8682571bc15a0b`，core Running、无自动动作。随后所有候选均使用Ubuntu 2MHz under-reset下载，未用attach写入。
- **R169 +10µs安全基准**：BIN 19,164B，SHA256=`af5218da1a3cafdf829c56fc5043ab7a31b14714eadaac18ba5d8d7ac98d38ae`；下载后整片SHA256=`94bd293ad7a2f87247f1d1e1efaae003be941522571bd6d675f38aa8e8096bb0`，应用匹配、尾384B保持、core Running。首次arm漏传步长参数，遥测确认无占空/无桥tick，因此没有动作；改用显式+10µs后，位置锁触发，目标1507µs，锁点filtered约+9 ADC、raw约+56 ADC峰值、锁误差6 ADC；正桥292 tick、反桥0，随后active=0/duty=0。软件证明了+10µs有方向性反馈响应，但未用独立仪器验证电机端波形；用户目视转动反馈尚未收到。
- **R170 +3µs复测**：BIN 19,116B，SHA256=`a6bff2061f5f1d61510cb891e70fa0763b9fd7f2ab1cd54384f4d8c54eaf413a`；下载读回匹配、尾384B保持。+1µs×3、基准约2091 ADC；滤波最大位移+5、结束约+4至+5，raw峰值+14；正桥286 tick、反桥62，active=0/duty=0。未达到0–1 ADC停点。
- **R171同参数重复**：BIN 19,116B，SHA256=`1a3e319ba233b4f22cedfc2825b61b11f23b612b7ffdf864084008783da3b39d`；下载读回匹配、尾384B保持。基准约2094–2095；动作期间滤波最大位移18、记录终值+15，raw峰值+91，结束后新鲜live raw/filter约2093/2092；正桥147 tick、反桥44，峰值220‰。状态记录出现瞬时越位及回摆，说明高频单次快照会掩盖过程，结果不重复稳定。
- **R172高频诊断遥测**：只改变诊断轨迹采样节拍，不改变闭环/驱动参数；直接微步分支改用1ms填充既有46行RAM缓存。BIN 19,116B SHA256=`0391c0da1ea554ff8d5d334a044275d7cd22b9d93590d344795810d6d753c239`；下载后整片SHA256=`e6084a6e485ac4e6ace9d2279e7e28768a838802645b98d910907ecb579a1d27`，应用匹配、尾384B保持、core Running。单次+3µs运行后active=0、live duty=0；46帧中可见约4–5ms的220‰驱动段与零占空段交替。总计正桥370 tick、反桥45 tick，PA6/PB0和PA1/PA2计数分别相等、错配0。反馈锚点2094；滤波位移峰值+5、结束+4，raw峰值+32但结束raw位移0；停稳live raw/filter约2093/2093，VDD约3110mV。数据证明软件在小命令中交替输出短驱动/停歇并得到小幅反馈变化，但结束位移未稳定越过raw噪声，不能判3µs灵敏度通过；也不能仅凭MCU桥计数断言电机端波形。
- **当前判定/后续**：R01未通过。+10µs及+3µs有方向响应线索；+3µs最终净位移仅约0–4 ADC且多轮散布明显，仍缺稳定的3µs响应、停点精度和同起点累计100µs/单次100µs等效。1ms轨迹已定位到动作由短驱动段组成，但未把每个H桥方向与机械运动独立对应。当前板R172、core Running、active=0、duty=0，无自动动作。下一步先用已采轨迹与状态机核查“为何微步后滤波停在目标附近而raw回到锚点”，再做单项受限复测；不提高占空、不触碰机械端点。
- **证据**：R172高频轨迹与摘要`firmware/evidence/r01_eq100_pair_20261204/r172_micro3_trace_1ms_20261206.json`；release及读回`build/releases/V10.6_R172_MICRO3_TRACE1MS_20261206/`、`build/board_readback/20261206_r172_postflash/`。R169–R171对应release/readback目录按版本号归档。

## 2026-12-06 R173B：把+3µs诊断轨迹窗口移至反刹段

- **改动原因**：R172虽为1ms采样，46行缓存从动作起点开始，只覆盖前46ms；直接微步可持续至60ms，因此漏掉反刹。R173B只将诊断轨迹开始时间后移35ms，仍为1ms采样；闭环、占空、刹车参数均与R172相同。
- **构建与下载**：Ubuntu构建先因默认启用LCD触摸RX而超出Flash 52B/RAM 16B；修正为与R172相同的`--disable-tjc-rx`后构建通过。候选BIN 19,120B，SHA256=`4b8193020efc81ccb2de47f72e225f93092233e1f9ca8190c7ee08752df4dfef`。写前整片备份是R172 SHA256=`e6084a6e485ac4e6ace9d2279e7e28768a838802645b98d910907ecb579a1d27`。2MHz under-reset下载后整片SHA256=`5efa847b44397d367aa9d7e8f276f3ef07cb04e699e4a89d4c3f860d5221e30a`，应用逐字节匹配、尾384B保留，core Running。R173B不自动动作，显式arm才运行一次。
- **动作结果**：arm基线raw 2088、filtered 2090、VDD 3110mV。单次+3µs后fine-exit=5（预刹触发）；20帧延后轨迹直接看到正驱`+220‰`、coast、反刹`−220‰`、再coast。正桥281 tick、反桥61 tick；PA6/PB0、PA1/PA2各自计数相等，错配0。测试峰值滤波位移+14、raw峰值+35；20个停后样本（约20s）core均Running、active=0，raw 2096–2103、filtered 2096–2100、VDD 3094–3114mV。相对2090基线，停稳保留约+6至+10 filtered ADC，出现稳定正向位移；原始波动仍比净位移大。
- **判定**：这一轮证明该起点/方向下，累计+1µs×3能触发短正驱及反刹，并在约20s只读样本中留下约+6至+10 ADC净反馈变化；这是R01灵敏度子项的单轮正向证据，不等于重复性通过。R01整体仍未通过：需要反向和同方向重复，且R167/R168累计+100µs与单次+100µs等效未完成。板上R173B当前active=0、duty=0、core Running。
- **证据**：轨迹和停后统计`firmware/evidence/r01_eq100_pair_20261204/r173b_micro3_brake_window_20261206.json`；候选/构建`build/releases/V10.6_R173B_MICRO3_BRAKE_WINDOW_20261206/`；写前备份及写后读回`build/board_readback/20261206_r172_pre_r173_backup/`、`build/board_readback/20261206_r173b_postflash_read/`。

## 2026-12-06 R174：单次+100µs受限阶跃

- **配置**：基准1513µs，单次跳到1613µs并保持1500ms；最大占空220‰，相对位置保护±212 ADC，写入前核心不动作。运行命令仍处于600–2400µs日常范围。
- **构建/下载**：BIN 19,248B SHA256=`cb2e4c94dbd1c66069b9a2910656e40848a4fc4a471a4dba9d6088055d1a48f6`。写前R173B整片SHA256=`5efa847b44397d367aa9d7e8f276f3ef07cb04e699e4a89d4c3f860d5221e30a`；under-reset写后整片SHA256=`84ffaed844a43daada3dcf09a0f15f15ad35769ac0b8074db3fb356c6afa8cb2`，应用匹配、尾384B保持、core Running。
- **结果**：arm基线filtered约2097–2098、raw2097–2099。到1613µs目标ADC2243；动作峰值filtered位移+179、raw峰值+192，均未越±212保护；停后终点raw净+123、filtered净+124，最终误差21 ADC。正桥6270 tick、反桥1122 tick；active=0、duty=0、位置锁未触发。之后8帧/7.38秒稳定在raw2221–2223、filtered2222–2223，VDD3098–3112mV；ADC终点未再漂移。
- **判定**：单次+100µs已获得可重复读取的约+124 ADC稳定位移，本次不是“无动作”。R01仍未通过，因为还没有在相同起点比较累计+1µs×100的净位移；此前R167/R168累计+100µs没有响应与本轮单次+100µs形成明显矛盾，下一步应先调查R167/R168的阶梯节拍/控制路径，再在回到相近起点后做累计100对照。当前板R174，active=0、duty=0、core Running。
- **证据**：`firmware/evidence/r01_eq100_pair_20261204/r174_direct100_20261206.json`；release及读回`build/releases/V10.6_R174_DIRECT100_SAFE_20261206/`、`build/board_readback/20261206_r174_postflash_read/`；写前备份`build/board_readback/20261206_r173b_pre_r174_backup/`。

## 2026-12-06 R175：累计+1µs×100实板响应

- **配置/下载**：以R174停后位置重新锚定（filtered约2223 ADC），累计阶梯每20ms增加1µs，1513→1613µs；端点保持1500ms，最大占空220‰，位置锁±180 ADC，6秒硬超时。BIN 18,600B SHA256=`74d1304937a6d121d6e55446af443b04281427a4676564dc38708d3dcb4eca61`。写前R174整片SHA256=`84ffaed844a43daada3dcf09a0f15f15ad35769ac0b8074db3fb356c6afa8cb2`；under-reset写后整片SHA256=`6722665a0cbaf476b0a11c01c81f9288e915e6b538d6930f361ace765b25a19c`，应用匹配、尾384B保持、core Running。
- **结果**：累计命令到stage98（约+98µs）时，输入1611µs、目标2365、锁点反馈2374、误差−9 ADC；滤波净位移峰值/停稳+151，raw峰值+217，结束raw+217。正桥5774 tick、反桥113 tick，HBridge coast后锁存；触发`motion_lock_reason=2`（raw保护），active=0、duty=0。停后6帧/约5秒raw/filter稳定在2360–2361，VDD3092–3112mV。未碰机械端点，停止是诊断位置保护触发，并非到达100µs测试终点。
- **与R174的关系**：R174单次+100µs在2098 ADC起点停稳+124；R175累计约+98µs在2223 ADC起点停稳+151。两次均有位移且处在相近中段，但起点不同、阶梯因raw保护提前2µs停止，不能判定同起点等效。先前R167/R168累计测试的零位移与本轮明显不同，说明R01的主要待解项已收敛为工况/保护触发及同起点重复配对，不是“马达完全没有驱动”。
- **下一步**：复查R175 raw保护的两样本锁止瞬间及±180绝对边界，再在安全的中间行程复测累计100；只在证据证明保护设定过紧且绝对位置余量足够时，才微调位置窗。当前板R175，active=0、duty=0、core Running。
- **证据**：`firmware/evidence/r01_eq100_pair_20261204/r175_cumulative100_20261206.json`；release/写前备份/写后读回`build/releases/V10.6_R175_CUMULATIVE100_SAFE_20261206/`、`build/board_readback/20261206_r174_pre_r175_backup/`、`build/board_readback/20261206_r175_postflash_read/`。

## 2026-12-06 R176：累计+100µs完成100级并停稳

- **配置/下载**：从R175停稳位置(filtered约2360 ADC)重新锚定，累计+1µs×100、20ms/级，端点保持1500ms；占空上限220‰，保护±212 ADC，硬超时6秒。BIN 18,600B SHA256=`9f730d7610f3ec6a4aae3fca90c502853e54010db12a5ad4e47a1794940df40c`。写前R175整片SHA256=`6722665a0cbaf476b0a11c01c81f9288e915e6b538d6930f361ace765b25a19c`；under-reset写后整片SHA256=`aedb79925aa556fb917ea25c8932bc36989fe7e6249daa27a69a71586fbd5a26`，应用匹配、尾384B保持、core Running。
- **结果**：stage100、result6、终点连续确认3次。基线2360，目标2503，锁存反馈2508，目标误差−5；滤波净位移+150（峰值+154），raw净位移+150（峰值+191）。未触发位置锁；正桥7137 tick、反桥638 tick；停后8帧/6.88秒raw 2504–2509、filtered恒2506、VDD3104–3112mV，active=0、duty=0。
- **与单次+100比较**：R174单次+100从2098起点停稳+124 ADC；R176累计+100从2360起点停稳+150 ADC。累计两轮（R175在保护前约+151，R176完成100级+150）彼此重复性很好；累计与单次相差26 ADC（约21%），但两次起点不同，不能声称同起点等效通过。R167/R168早先的零位移也未在R175/R176复现。R01主要差项已缩为同起点配对/行程等效容差、+3µs反向与重复性，而非无动作。
- 当前板R176，active=0、duty=0、core Running。下一步基于已知回读位置做安全回程，建立相近基线后完成一次直接100与累计100配对；方向反转死区先单独走完再计入行程，机械端点不触碰。
- **证据**：`firmware/evidence/r01_eq100_pair_20261204/r176_cumulative100_20261206.json`；release、写前备份和写后读回`build/releases/V10.6_R176_CUMULATIVE100_LIMIT212_20261206/`、`build/board_readback/20261206_r175_pre_r176_backup/`、`build/board_readback/20261206_r176_postflash_read/`。

## 2026-12-07 R177：今日单次+100µs基准复测

- **断电后/隔夜只读基线**：板仍为R176，整片SHA256=`aedb79925aa556fb917ea25c8932bc36989fe7e6249daa27a69a71586fbd5a26`，core Running、active=0、桥计数未增加。今天4帧raw/filtered稳定约2480 ADC，VDD估值3258–3265mV；昨晚R176停稳约2506 ADC、VDD3104–3112mV。为避免错配，今日候选以2480重锚。
- **构建/下载**：单次1513→1613µs，保持1500ms；220‰占空上限、±212 ADC保护。BIN 19,244B SHA256=`fd5b52f6eb6b60af4a7c43ce3b8f1e3d683972fadfa2fb512c7e8486c49eef7a`。写前R176整片SHA256如上；2MHz under-reset写后整片SHA256=`d83fc5e881326cf078b6ba0b40d004fd2917d13ea62367cfaf624454c5155654`，应用匹配、尾384B保持、core Running。
- **结果**：arm基线raw约2481、filtered2480；目标2626。动作峰值filtered位移+175、raw峰+196；停后净raw+173、filtered+172，目标误差−27。正桥2101 tick、反桥9986 tick，active=0、duty=0、未触发位置锁。停后8帧/7.40秒raw2656–2661、filtered2657–2665，VDD3256–3265mV。
- **判定**：今天单次+100响应为+172 ADC，比R174的+124和R176累计+150都大；当前运行点与VDD估值也不同，且闭环反向计数明显增加，显示位置/负载及回摆会影响停点。它不能与前一日数据直接作同起点等效结论。当前板R177，停稳、active=0、duty=0。下一步用受限反向命令回到约2480 ADC，再从稳定同向起点跑累计100；过程中单独识别反向死区，避免把死区行程计入灵敏度。
- **证据**：`firmware/evidence/r01_eq100_pair_20261204/r177_direct100_20261207.json`；候选和读回`build/releases/V10.6_R177_DIRECT100_SAFE_20261207/`、`build/board_readback/20261207_r176_pre_r177_backup/`、`build/board_readback/20261207_r177_postflash_read/`。

## 2026-12-07 R178：从R177位置受限回程−120µs

- **构建器安全门调整**：R177终点约2657 ADC，直接负步进不被构建CLI允许；为回到2480附近，扩展`tools/build_v10_ubuntu.py`的显式arm累计阶梯白名单至1–120µs，同时要求最终PWM脉宽仍为600–2400µs、绝对ADC锚点有效、位置窗≤212 ADC、硬超时≤6秒。`py_compile`通过；本候选Ubuntu构建通过。运行中仍显式arm，未放宽占空上限220‰。
- **下载**：R178累计−1µs×120、每20ms一级，1513→1393µs；最大占空220‰、绝对中心2657、位置窗±212 ADC、端点保持1500ms。BIN 18,600B SHA256=`d821454e228615759245210736d083e39bf72587681f53dc9a3c1842d503c8d4`；写前R177整片SHA256=`d83fc5e881326cf078b6ba0b40d004fd2917d13ea62367cfaf624454c5155654`，写后整片SHA256=`e8668631836586135b0b987b2fea9625f838fc580383ee4ca09acc5a6cfa5a40`，应用匹配、尾384B保持、core Running。
- **结果**：基线filtered约2654、raw2653–2657、VDD3260–3262mV。stage120/result6，终点确认3次；目标2481、反馈2475、误差+6，滤波净位移−179 ADC，raw净−180、峰值183。正桥14 tick、反桥10721 tick，无锁止。停后6帧/5秒raw2476–2478、filtered2476–2477、VDD3256–3265mV，active=0、duty=0。回程停在R177单次测试起点2480约3 ADC以内，当前位置适合作为方向切换后死区测试起点。
- **当前板**：R178安全coast。下一项是从负向刚回程的位置触发+3µs，记录是否仍在反向死区；随后只在确认正向运动后建立新的起点，再测试100µs累计与单次配对。
- **证据**：`firmware/evidence/r01_eq100_pair_20261204/r178_return_minus120_20261207.json`；构建/写前备份/写后读回`build/releases/V10.6_R178_RETURN_MINUS120_STAIRCASE_20261207/`、`build/board_readback/20261207_r177_pre_r178_backup/`、`build/board_readback/20261207_r178_postflash_read/`。

## 2026-12-07 R179：反向回程后的+3µs未越过死区

- **构建/下载**：显式arm直接+3µs微步，1ms采样、220‰上限、±32 ADC位置保护、1ms反刹。BIN 19,120B SHA256=`0201d27a1ea0a36a9ebb61d2e8f10d05ae764f4beffa0cffc45f362ca1ac6eee`。写前R178整片SHA256=`e8668631836586135b0b987b2fea9625f838fc580383ee4ca09acc5a6cfa5a40`；写后整片SHA256=`ae254a0a63b9857dc6cc085423d50727417fda0f42f3b7b5b1a427c8bf8756ed`，应用匹配、尾384B保持、core Running。
- **结果**：负向回程后基线raw2476–2478、filtered2477、VDD3256–3262mV。+3µs后fine-exit=2（60ms驱动窗口到期未确认运动），滤波最大变化1 ADC、raw峰2，最终raw/filter各−1；正桥376 tick、反桥0，active=0、duty=0。停后6帧/5.27秒raw2476–2478、filtered恒2477，无位置锁。
- **判定/下一步**：这轮反转后的首个+3µs被机械死区吸收，不能算灵敏度通过；同时无过冲。下一步以+10µs有限步进清除死区，确认反馈开始持续同向变化后重新锚定，再测死区后的+3µs；不得把清隙移动算入灵敏度。
- 当前板R179安全coast。证据`firmware/evidence/r01_eq100_pair_20261204/r179_micro3_after_reverse_20261207.json`；候选/读回`build/releases/V10.6_R179_REV_TO_FWD_MICRO3_20261207/`、`build/board_readback/20261207_r178_pre_r179_backup/`、`build/board_readback/20261207_r179_postflash_read/`。

## 2026-12-07 R180：+10µs清隙动作确认反馈方向

- **构建/下载**：显式arm +10µs，最大占空220‰、位置保护±32 ADC、1.5秒截止。BIN 19,164B SHA256=`93ac1f022c469d84d7f078d579300c8d0bddf8a51ead3f2c33dbbbf65e00e6d1`。写前R179整片SHA256=`ae254a0a63b9857dc6cc085423d50727417fda0f42f3b7b5b1a427c8bf8756ed`；写后整片SHA256=`639a4acf8f0106c092b9b641f8bfead75bfefa6dfea3a0d9b8192e0e33f6c6bf`，应用逐字节匹配、尾384B保持、core Running。
- **结果**：锚点2477，反馈滤波最大偏移+25、最终+22 ADC，raw峰值+27/最终+22；正桥628 tick、反桥433 tick，峰值占空220‰。轨迹显示约200ms时已到+23 ADC，随后闭环短暂反向修正，最终停在约+22 ADC，active=0、duty=0、VDD约3262–3265mV。该轮证明+10µs能越过换向死区并产生正向反馈，但反向修正改变了齿轮受力方向，不能直接拿来作为紧接+3µs灵敏度测试的清隙动作。
- **下一项**：将清隙动作保持缩至100ms，在同样±32 ADC/220‰保护内让正向齿面保持加载；然后新建锚点，立即测试+3µs，并以停稳raw/filtered变化判定，不把+10µs清隙行程计入灵敏度。
- **证据/板况**：`firmware/evidence/r01_eq100_pair_20261204/r180_plus10_clearance_20261207.json`；写前备份及写后读回在`build/board_readback/20261207_r179_pre_r180_backup/`、`build/board_readback/20261207_r180_postflash_read/`。当前R180安全coast，raw/filtered约2500，active=0、duty=0。

## 2026-12-07 R180B–R184：同一轮预载后测+3µs

- **R180B清隙**：把正向+10µs保持缩至100ms。基线2499 ADC，动作后滤波+23、raw峰+29；正桥496 tick，反桥0，最大占空220‰。停后active=0、duty=0，VDD 3250–3265mV。清隙成立，但coast/下载复位会丢失齿面预载，不能跨固件下载直接接着测+3µs。
- **R181/R182无效配对复盘**：R181的基准脉宽1523µs与清隙后的脉宽相同；R182虽改为1533µs，但前一轮已coast并重新下载。两轮+3µs分别仅滤波−1/峰+2、峰+1 ADC，均不能当作“+3紧随清隙”的有效实验。
- **源码/构建改进**：在显式arm、±32 ADC位置保护、≤220‰ duty的direct-micro诊断中新增可选同向预载阶段。预载+10µs保持100ms，随即不coast地再增加+3µs保持100ms；单次动作中连续完成，轨迹窗口对齐到两个阶段的切换处。仅用于诊断，不改产品默认。Ubuntu构建及Python编译检查通过。
- **R183B复合动作**：基线2521 ADC，总滤波位移+22、raw净+23/峰+27，正桥671 tick、反桥0。该版的轨迹窗口晚了35ms，未拆开+3阶段的起止值，因此结果只说明整段复合动作移动，尚不能单独归因+3。
- **R184阶段对齐动作**：基线2545 ADC。轨迹从+3阶段切换点开始：滤波反馈2556→峰值2558→记录末2557，即+3µs阶段出现+2 ADC滤波响应，内部反刹后保留约+1 ADC；raw从2552到峰2563含孤立尖峰，不以raw峰作位置结论。正桥549 tick、反桥96 tick，最大duty220‰，VDD 3260–3262mV。整段停稳滤波反馈约2557（相对起点+12），active=0、duty=0。该结果首次给出“清隙后立即加+3µs时发生同向反馈变化”的单次实板证据，但尚未重复，不能判灵敏度通过。
- **下一项/当前板**：当前R184安全coast，core Running，反馈约2557，输出零。继续同方向、同一固件内做至少两轮阶段对齐复测；保留±32 ADC保护，不碰端点。通过重复性后再回到同起点累计100µs与直达100µs配对。R01整体仍未通过。
- **证据**：合并数据`firmware/evidence/r01_eq100_pair_20261204/r180b_r184_preload_micro3_20261207.json`；构建器、源码和Makefile留有受限预载配置；R180B–R184的构建与板读回分别在`build/releases/V10.6_R180B_CLEARANCE100_20261207/`至`V10.6_R184_PRELOAD10_TRACE_MICRO3_20261207/`和`build/board_readback/20261207_r180b_postflash_read_retry/`至`20261207_r184_postflash_read/`。

## 2026-12-05 R96直接−100µs中间占空档实测

- **下载与复核**：R96在R95基础上只把诊断最大占空从150‰提高到180‰；−100µs目标、110‰×3ms反刹、5,000ms保持、6,000ms总截止、212-count保护、绝对锚点2405±212 ADC及100ms轨迹不变。2MHz under-reset下载后整片SHA256=`2f1e10391f52d2233c2575c88e355a99d21fa2ba728e3cfd7ff86c52cbe29b2f`；19,264B应用逐字节匹配BIN `b9b28d9d558b28e8cbf3c57d57c34e9f15cfdeb1c68c2187d04a61d4a8168f25`，尾384B保持，SP=`0x20000c00`、PC=`0x08004805`、core Running。
- **实测**：锚点filtered=2414，直接命令目标filtered约2269。完整46点/100ms trace显示开始驱动后raw/filtered同向下降；随后最低约2235/2236，较目标多越约33 ADC，驱动转为正向制动/纠正，最后稳定raw约2263–2270、filtered约2264–2268。终态控制反馈2265、目标2269、误差+4 ADC；相对起点filtered净位移−149 ADC。最大锚点filtered/raw位移182/185 ADC，未触发212-count保护；H桥正/反tick累计1033/2671，两组配对脚计数一致；VDD估值3063–3090mV。动作结束active=0、duty=0、core Running。证据JSONL SHA256=`79050f4ec735eaba91492f289f3546be74797afb106e616e5a047cf1f0a53238`，摘要SHA256=`0315e7625c97825e551d85e17ce3908031f4c69a2f3489dfcae0e39d1f063947`，位于`firmware/evidence/r01_eq100_pair_20261204/`。
- **结论与下一步**：R96证明180‰档能起步并最终收敛到4-count内，但中途越过目标约33 ADC，未满足稳定0–1 ADC停点；不得把“收敛到附近”记成验收通过。与R91累计−100µs（净位移−147、停点误差−1）按各自实测起点归一后，直接位移−149与累计−147相差2 ADC，强力支持两种路径行程接近；因停点精度和重复配对仍欠缺，R01整体未通过。下一步保持180‰最大驱动及其余保护不变，只把诊断反刹从110提高至120‰×3ms，重复同一直接−100µs轨迹，观察峰值越程能否下降且停点不变差；先受限+100µs回到约2400 ADC，再读回核对后执行。当前板R96，active=0、duty=0、反馈约2265。
- 当前R96证据文件为新建未提交；板上状态已安全coast。

## 2026-12-05 R97反刹复测与R98窄停点诊断候选

- **R89受限回位**：R96后先读回并确认当前全片SHA=`2f1e10391f52d2233c2575c88e355a99d21fa2ba728e3cfd7ff86c52cbe29b2f`及稳定反馈2265–2266；2MHz under-reset加载已验证R89后整片SHA=`dccdb29135911eff7a6544ba181d65f2c68ae2a45788cda3d6bcc4e60dabf907`，核心Running。显式arm前反馈2266；累计+1µs×100后stage100、active=0、duty=0、锁存=0；反馈raw约2400–2402、filtered约2401，净filtered位移+136 ADC，VDD约3065–3084mV。期间raw瞬态最大约241 ADC，但滤波最大偏移约153且最终稳定回到约2401；未触发保护。R97前读回确认基线反馈2401–2404、filtered2402–2403、active=0、duty=0。
- **R97下载与结果**：R97只把诊断反刹从110‰调到120‰×3ms，驱动上限180‰、直接−100µs、5,000ms保持、6,000ms截止、212-count保护均不变。Ubuntu构建通过，BIN 19,264B SHA256=`2cf875c174500fc2688064851e0f8214b681c4e6da62b927b59a834086363493`；under-reset写后整片SHA256=`7c1bbc5e640876c87d0d687698d064b66c9aca25dc25c824de73e7d22701b90b`，应用匹配BIN、尾384B保持、core Running。arm前反馈2403；动作后target2257、status feedback2254、error+3 ADC；净signed filtered位移−148，最大filtered/raw位移183/184 ADC，未触及±212保护；最高驱动180‰，PA6/PB0与PA1/PA2 MCU侧配对计数差均0，动作后active=0、duty=0、VDD约3055–3090mV。
- **轨迹结论**：46点/100ms trace最低raw/filter约2228/2221，相对目标2257瞬时越程约36 ADC；随后正向纠正，约700ms后filtered回目标附近并保持约2253–2257。相比R96最低filter约2236/目标2269、越程约33，120‰反刹没有减少越程；终点+3也没有比R96的+4明显改善。故停止继续盲目加反刹。R91累计路径净位移−147，R96/R97单次约−149/−148，当前三次路径行程差约1–2 ADC；但累计与单次起点不是严格相同，且终点仍差3–4 ADC。
- **根因定位及R98候选**：R97稳定误差+3 ADC时signed duty=0；源码固定`SERVO_ADC_DEADBAND_COUNT=8`，控制循环在诊断模式下误差落在该死区内即coast，这是3-count终点残差的直接软件原因。R98新增只用于显式arm的诊断死区覆盖参数，设置1 ADC；普通产品默认仍为8、不变。其余采用R97的120‰反刹、180‰驱动、5秒保持、6秒总截止和212-count位置保护。`tools/build_v10_ubuntu.py`校验参数必须为显式arm R01，Makefile将值显式传入编译并在build log核对。Ubuntu构建通过，BIN SHA256=`f91d072c41d5b912cea1963ec688a927c9c2bbcc393a27b5e8a571ba449a35a1`，产物`build/releases/V10.6_R98_DIRECT_TRACE100MS_MAX180_DEADBAND1_20261205D/`。首次候选构建因Makefile未接入宏、以及一次无效`1UU`后缀被正确拒绝，没有下载；修正后最终R98D构建通过。R98尚未下载/实测。
- **当前状态/下一步**：板上仍为R97，core Running、active=0、duty=0、filtered约2253–2255。下一步再次用R89受限+100µs回到约2400，验证读回和稳定反馈后下载R98，做一次显式arm直接−100µs；观察死区降至1 ADC后是否把最终误差压至0–1，及是否出现持续小幅反复驱动。保持180‰上限、±212-count硬保护和6秒截止；任何持续波动均停止，不扩大驱动。
- R97轨迹JSONL SHA256=`31091a2e63c11c78015414fb0884d274b29e7bc6fe1246f57f490bdcbce9653d`，位于`firmware/evidence/r01_eq100_pair_20261204/r97_after_direct_minus100_20261205.jsonl`；R97候选及板读回见`build/releases/V10.6_R97_DIRECT_TRACE100MS_MAX180_HOLD5000_BRAKE120_20261205/`、`build/board_readback/20261205_r97_postflash/`。

## 2026-12-05 R98死区1-count试验与R99起步补偿候选

- **R98下载与实测**：R98把显式诊断死区设为1 ADC，反刹120‰、总驱动上限180‰、±212-count保护和6秒截止不变；生产默认死区仍为8。BIN 19,184B SHA256=`f91d072c41d5b912cea1963ec688a927c9c2bbcc393a27b5e8a571ba449a35a1`，2MHz under-reset下载后整片SHA256=`9b2429052bedbedb368d4e9c0c4bfe074d93ac9df7be1d69dd692e279801b7f8`，应用匹配、尾384B保持、core Running。动作起点filtered约2391，目标2246；最终feedback2261、误差−15 ADC。轨迹raw/filtered最低约2210/2210（较目标过冲36 ADC），随后约900ms后反馈回到约2260并持续约3.6秒，signed duty持续约−69至−72‰但反馈基本不再移动。最大filtered/raw位移181/183 ADC，未触及212-count保护；VDD约3055–3094mV；动作结束active=0、duty=0、core Running。轨迹JSONL SHA256=`1a434d2e2445c1703320e976ab7cd8da585294addc2e21cc2242295b2b39f1c8`，证据`firmware/evidence/r01_eq100_pair_20261204/r98_after_direct_minus100_20261205.jsonl`。
- **原因定位**：较窄死区没有自行改善停点。误差约15时，`close_error_count=24`分支按默认`close_boost_duty=60‰`计算请求约70‰；R95已实测150‰持续5秒仍不动，而R96/R97的180‰可以起步。因此闭环卡在目标外时，低于静摩擦脱离门槛的近目标输出无法继续纠偏。R98仍未通过，不把该结果归咎于ADC噪声。
- **R99候选（已构建）**：在显式arm诊断下新增close-range boost覆盖180‰并保留1-count窄死区；只用于受限近目标诊断，产品默认close boost仍60‰、deadband仍8 ADC。构建器要求显式arm、覆盖值不超过220‰并核对编译命令；Ubuntu构建通过，BIN 19,184B SHA256=`b7a0cc86ca6e0aada1753dce9a966b47bb168c76bc5f153a4de069ff4eb81ea7`，归档`build/releases/V10.6_R99_DIRECT_MAX180_DEADBAND1_CLOSEBOOST180_20261205B/`。
- **R99实板结果**：R98整片SHA=`9b2429052bedbedb368d4e9c0c4bfe074d93ac9df7be1d69dd692e279801b7f8`；R99 under-reset写后整片SHA=`d7f3235b6ace53f340adb58c8f9eb248ffbcca5f1da9036256fece143fe4b598`，应用匹配、尾384B保持、core Running。起点filtered约2393，显式直接−80µs目标约2278；180‰近目标boost引发明显双向反复驱动，trace反馈在约2260–2300间交替。最大raw/filtered位移约149 ADC，未触及212-count保护；正/反桥tick分别23881/23689，配对GPIO计数差为0；VDD约3065–3096mV。6秒后active=0、硬件duty=0，停后raw/filter约2271/2270，约比目标多7–8 ADC。轨迹JSONL SHA256=`d9f877b18aa6986ea4b965f5aa43e30353da75c84d1bc82ff6844c5266c29537`。
- **R100实板结果**：R99下载前整片SHA=`d7f3235b6ace53f340adb58c8f9eb248ffbcca5f1da9036256fece143fe4b598`；先经R89在同一方向做受限+100µs回位，终态filtered约2417、active=0、duty=0，未触发位置保护。R100只把近目标boost从180‰降至165‰；1-count死区、120‰反刹、总180‰上限、±212-count保护、6秒截止不变。R100 BIN 19,184B SHA256=`561161125524cc511778c9385b429a451088fcb6d40b39c05ff78a278aac0da1`，under-reset写后整片SHA=`949fdaaa028ca1dfa20a74424e1cb9778ecb4253859160de55e305750e9ee2d2`，应用匹配、尾384B保持、core Running。直接−80µs从filtered约2417至目标2301；trace反馈约2276–2317间反复变化，动作后live filtered约2288，误差约+13 ADC；峰值filtered/raw位移142/145 ADC，未触及保护。桥正/反tick=21428/20378，配对脚计数差0；VDD约3065–3092mV；动作结束active=0、硬件duty=0。165‰仅小幅降低驱动，没有消除翻转或达到停点要求。轨迹JSONL SHA256=`3cd460809a3dddf4fee05b6d89fae628fe0328d6cc7f969a44c52efd3795807e`。
- **R101候选（构建通过、待下载）**：近目标boost仍165‰，但使用现有`R01BreakawayPulse`限能脉冲节奏，并以速度方向作门控：反馈正朝目标移动时coast，速度停滞或背离目标时才给短脉冲。此逻辑只在显式arm且close-boost诊断宏非零时启用，产品默认不变；死区1 ADC、最大驱动180‰、反刹120‰、±212-count保护和6秒截止保持。Ubuntu构建通过，BIN 19,328B SHA256=`92df534c5c1a6ca89f83e2783c6d2385a8a82e736e4fd9e91842b1f78966485e`，归档`build/releases/V10.6_R101_DIRECT_MAX180_DEADBAND1_CLOSEPULSE165_20261205/`。尚未下载/实测。
- **下一步/当前板况**：当前板仍R100，core Running、active=0、硬件duty=0，停后filtered约2288、目标2301。先用R89受限+100µs回到约2400、读回并确认静止，再下载R101；仍以直接−80µs比较近目标能否单方向脉冲纠偏、停点误差与PWM翻转次数。若有连续往返或逼近±212-count保护，自动coast后结束，不扩大行程。

## 2026-12-05 R90主动反刹剂量对照

- **改动与下载**：仅显式R01诊断版把原有3ms换向制动窗改为沿新纠正方向PWM，最高220‰；其余暂停时间仍coast，产品默认路径不变。R90 BIN 19,124B SHA256=`c96ecbeb1d61c6e7c40f33d702c40b7d617d38940831887d7b278ba81f3eb2c2`。under-reset后整片SHA256=`dc95efb670c67f0349ef919f503c56c2e495e3fd83d2d86e670d0bb4d7928d9c`，应用逐字节匹配、尾384B保持、core Running。
- **R90累计−100µs结果**：以约2383 ADC为诊断基准，100级×1µs、20ms/级、220‰、2405±212 ADC保护、2500ms端点保持、6000ms硬超时。stage100，result7；raw/filtered净位移−126/−127 ADC。12帧/14.7秒后raw=2256–2262、filtered=2258–2259，目标2240、反馈2258、误差−18 ADC；active=0、duty=0、保护未锁存。VDD约3055–3086mV。H桥正/反桥计数574/16841、配对脚不匹配0。摘要SHA256=`85add3be4c4c7435c81cb5628ea1c92d49f175302ed5d13c5a5428f8396b200c`，单帧目标/反馈证据SHA256=`7bd2635479444cf6fe052510ea047ad6f7b6fadb753802b8f4066ce11d78a10a`。
- **剂量结论**：无主动反刹的R87负向终点误差为+18 ADC（过冲）；220‰×3ms反刹后R90为−18 ADC（欠行程）。误差方向翻转且幅度相近，说明制动量已经改变落点，但当前剂量过强；下一轮用110‰×3ms做中间档，并保持相同行程/限幅。此为一组配对方向证据，尚不代表通过。
- **当前板况/下一步**：板上R90，core Running、active=0、duty=0，反馈约2259。先用R89累计+100µs回到约2400，再用110‰主动反刹候选重复累计−100µs；比较端点误差是否收敛至0–1 ADC。R01仍未通过。

## 2026-12-05 R91可调反刹量候选（仅构建，未下载）

- 新增编译参数`SERVO_R01_TEST_COUNTERDRIVE_DUTY` / `--r01-counterdrive-duty`，范围1–220‰，默认值220‰；上限另由源码编译期检查，参数进入release manifest。仅显式R01诊断分支读取该值。
- 按R87/R90误差从+18翻到−18的剂量夹逼，R91将3ms反向驱动幅度从220‰减至110‰，其余R90配置不变。Ubuntu构建通过，BIN 19,124B SHA256=`6a63640c75eafedea1532a29d5b57d9316cf018654888dd7509161730364b8c2`，manifest确认宏值110；仅构建，未下载/未实测。
- 当前板仍R90，core Running、active=0、duty=0、feedback约2259。先用已验证R89累计+100µs回到约2400，再下载R91执行同向范围的累计−100µs。目标是将端点误差从±18 ADC往0–1 ADC收敛；不得把当前离板构建当作实板通过。

## 2026-12-05 R91累计−100µs实板结果

- **下载与核对**：R91 BIN 19,124B，SHA256=`6a63640c75eafedea1532a29d5b57d9316cf018654888dd7509161730364b8c2`；under-reset写后整片SHA256=`25dabb8f5da5b91b2de78e4430fd2d8e3c71b9a57d0f1a0b822929143f3b15b6`，应用逐字节匹配BIN、尾384B保持、core Running。R91测试专用反刹为110‰×3ms，其他动作/位置/超时保护不变。
- **动作结果**：以滤波ADC 2401为基准，累计−1µs×100、每级20ms；到stage100，结果6、确认3。raw净位移−148、filtered净位移−144 ADC；停稳后12帧filtered=2253–2254。单帧精确状态目标2253、反馈2254、误差−1 ADC，active=0、duty=0、位置锁存=0；VDD估值3082–3090mV。正/反桥计数2296/7165，配对MCU脚计数一致。记录`firmware/evidence/r01_eq100_pair_20261204/r91_after_minus100_20261205.jsonl` SHA256=`fb64029b3b98c6738e5eaaf56b34cbc6aacc7e6b5b0b4bf706d8fb54cb607c21`，摘要`r91_after_minus100_summary_20261205.json`。
- **结论/下一步**：这是目前累计−100µs端点最接近目标的一次（误差−1 ADC），支持110‰×3ms比无主动反刹或220‰×3ms更合适；尚只有单次结果，不能宣布R01通过。先记录并提交此结果；随后以R89正向累计+100µs恢复至约2400 ADC，再在同一起点、同一110‰×3ms反刹下执行直接−100µs，对比累计/直接两种输入的停点。当前板R91、core Running、active=0、duty=0，反馈约2253–2254。

## 2026-12-05 R92直接−100µs候选及下载链路阻塞

- **构建**：首次完整LCD RX构建因Flash链接区超184B失败，未生成可下载候选。关闭诊断不需要的TJC RX后重建成功：`build/releases/V10.6_R92B_DIRECT_MINUS100_BRAKE110_20261205/`，BIN 19,260B SHA256=`cbf1b50f8e30134e64e47cada21be02e52e1a94d1171ab663003d46440084c14`；manifest为TSSOP20 LCDM、显式arm、步进100µs、110‰主动反刹3ms、总占空上限220‰、位置限幅212 ADC、绝对锚点2405 ADC、预置1000ms、终点保持2500ms、超时6000ms、TJC RX关闭。Ubuntu构建通过，未刷写。
- **R89回位下载尝试**：下载前整片读回SHA256=`25dabb8f5da5b91b2de78e4430fd2d8e3c71b9a57d0f1a0b822929143f3b15b6`，应用与R91一致，core Running。按2MHz under-reset下载R89时pyOCD陷入等待DAPLink UID；1MHz及500kHz自动降档同样超过2分钟未返回，终止各自无响应的pyOCD进程。没有启动第二个并发写入，也没有arm动作。
- **写后安全核对**：随后整片只读读回仍为20,480B、SHA256=`25dabb8f5da5b91b2de78e4430fd2d8e3c71b9a57d0f1a0b822929143f3b15b6`，SP=`0x20000c00`、PC=`0x0800476d`、版本字符串`P50 V10.6R13LCD`；证明Flash未改写，R91仍完整运行。读符号也确认反馈2253–2254、active=0、duty=0。Ubuntu SSH与DAPLink USB枚举正常，但pyOCD under-reset写连接仍等待探针；因此未做R89+100动作，R92未下载，直接/累计对照尚未开始。
- **下一步**：查明Ubuntu侧 under-reset pyOCD连接为何在写入流程中等待探针（与SSH可达、USB枚举及attach只读成功的状态区分），恢复已验证的2MHz under-reset下载和整片读回后，再按R89→R92顺序继续；不得以attach模式写Flash。当前板仍为R91，core Running、active=0、duty=0；R01整体未通过。

## 2026-12-05 R89回位及R92B直接−100µs实板对照

- **下载链路恢复**：R89、R92B首轮写入都在pyOCD探针轮询阶段等待。隔离发现同一UID的under-reset `status`连接可成功，返回核心Halted；恢复核心Running后，官方under-reset下载重试成功。R89 2MHz写后整片SHA256=`dccdb29135911eff7a6544ba181d65f2c68ae2a45788cda3d6bcc4e60dabf907`。R92B以相同步骤2MHz under-reset成功；下载后曾有一次只读枚举短暂失败，重试即读回成功。整片SHA256=`ef48d40e276cc28f94bde328aeac8a778ea04f78d011d807391e08ecb9a4c252`，19,260B应用逐字节匹配R92B BIN，尾384B与R89保留区一致，SP=`0x20000c00`、PC=`0x08004801`、core Running。
- **R89回位结果**：从R91停点2253 ADC起，R89累计+1µs×100、20ms/级，stage100/result6、确认3；raw/filtered净位移+136/+137 ADC，停稳filtered=2388–2389，active=0、duty=0、位置锁未触发，VDD估值3077–3094mV。为避免第二次反刹配对操作，后续将各轮位移按实测起点归一化。
- **R92B直接−100µs结果**：arm前反馈稳定2390 ADC；固定基准1512µs、直接命令−100µs至1412µs，110‰×3ms诊断反刹、220‰总占空上限、绝对锚点2405±212 ADC、预置1,000ms、命令保持2,500ms、总超时6,000ms。动作后12帧raw=2262–2265、filtered=2262–2264，单帧控制反馈2263、目标2245、误差−18 ADC；相对起点滤波净位移约−127 ADC。active=0、duty=0、位置锁未触发、核心Running；正/反桥计数分别1438/10331，PA6/PB0、PA1/PA2 MCU计数差均0，VDD估值3063–3090mV。证据`firmware/evidence/r01_eq100_pair_20261204/r92_after_direct_minus100_20261205.jsonl` SHA256=`8ad7d67de708d4ed3cd96658d81bb1e6a355434303ace92649f973c3b9f1e76b`及摘要`r92_after_direct_minus100_summary_20261205.json` SHA256=`5cf854fc51dd1286d5d1b681540f49cd424f6403d0b5e14d12b562c863378ef9`。
- **对照结论**：R91累计−100µs由2401到2254，位移−147、停点目标误差−1；R92B直接−100µs由2390到2263，位移−127、停点误差−18。两轮起点相差11 ADC，目标相对位移约差3 ADC，但实测终点位移仍差约20 ADC，直接动作明显欠行程；不能说累计与直接等效，也不能判R01通过。R92B轨迹在2.5秒命令保持后仍有18-count误差，下一步只延长诊断保持至5秒（总6秒超时和既有ADC保护不变），验证是否是直接路径动作窗不足；若误差不收敛，再比较该路径的预刹时机/制动剂量。产品默认不改。
- **最新板况**：R92B，core Running、active=0、duty=0、raw约2262、filtered约2263，目标2245、误差约−18；未触及位置锁。R01整体仍未通过。

## 2026-12-05 R93延长直接动作窗候选

- 根据R92B直接−100µs在2.5秒保持后仍欠目标18 ADC的结果，只延长显式R01诊断的直接命令保持到5,000ms；预置1,000ms、总硬超时6,000ms、主动反刹110‰×3ms、总占空上限220‰、位置锁212 ADC、绝对锚点2405±212 ADC均不变，TJC RX仍关闭以满足Flash空间。Ubuntu构建通过，BIN 19,260B SHA256=`d8154d4950638eb9597f880a9fb8482e81e810c05c9174ee16c3a48db2ea929c`；manifest编译flag核实`SERVO_R01_TEST_DIRECT_HOLD_MS=5000`、`SERVO_R01_TEST_TIMEOUT_MS=6000`。仅构建，尚未下载。
- **下一步**：当前板R92B、feedback约2263、active=0、duty=0。用under-reset流程切回已验证R89，累计+100µs将机构回到约2400；随后下载R93，arm前确认反馈稳定并匹配当前锚点，再执行一次直接−100µs。目标是验证延长直接动作窗后能否将终点误差从18 ADC缩至0–1 ADC，并与R91累计位移按实际起点归一化比较。R01仍未通过。

## 2026-12-05 R93直接−100µs延长保持结果

- **下载核对**：R93 2MHz under-reset下载后整片SHA256=`80db7b0aa2ef63b1ba074643482590056c923db7178a26c31843e46e7a761601`，19,260B应用逐字节匹配BIN、尾384B保持、core Running。
- **实测**：起点filtered=2411；直接−100µs，预置1,000ms、保持5,000ms、110‰×3ms主动反刹、总占空上限220‰。结束后12帧filtered=2277–2278，停点位移−133 ADC；单帧目标2266、反馈2278、误差−12 ADC。相比R92B（保持2,500ms、位移−127、误差−18），延长保持多移动约6 ADC、误差缩小6 ADC，但仍未达到0–1 ADC。active=0、duty=0、位置锁未触发；累计峰值filtered/raw偏移200/203 ADC，尚未解释峰值与最终−133偏移间差异。H桥正/反桥累计tick=1458/20417，成对脚计数差均0；VDD约3054–3092mV。证据`r93_after_direct_minus100_20261205.jsonl` SHA256=`6425a138afb40d328c6cea751cc4b03ff0f0d6fea8c8006e107182b854e8af95`，摘要SHA256=`1fe75b63ccb05d62bccd57256170b37097939a652c32d19f0fde2385e0fb2b1d`。
- **下一步分析**：当前短轨迹只记录直接命令开始后的前46ms，无法解释整个5秒运动中何时到达峰值/预刹；先把同一RAM轨迹改为每100ms采样一次，覆盖约4.6秒，不增加RAM，再决定动作保持或制动怎么调。因峰值偏移已达200 ADC且终点误差仍12 ADC，本轮后不延长动作窗或放宽保护。当前板R93，core Running、active=0、duty=0、反馈约2278；R01未通过。

## 2026-12-05 R94全程轨迹候选

- 将现有46点直接动作轨迹采样间隔从1ms改为100ms；窗口由起步后约46ms扩展至约4.6秒，RAM缓冲大小不变。修改仅用于显式诊断镜像，不改变控制输出、PWM或产品默认。Ubuntu构建通过，BIN 19,264B SHA256=`52c03973141191060818345fead1af208ac6582c6728f31fea9760ed4830334f`；与R93保持预置1000ms/动作5000ms/总超时6000ms/110‰×3ms反刹/220‰输出上限/2405±212 ADC绝对保护相同。未下载。
- **下一步**：当前板仍R93，core Running、active=0、duty=0、filtered约2278。under-reset下载R89并重复受限+100µs回位至约2400；随后下载R94，按实际稳定反馈值arm直接−100µs，动作后读取46点时间序列，定位误差增减及最大位移发生时刻。不得放宽位置保护，也不接近机械端点。

## 2026-12-05 R94全程轨迹实测

- **下载核对**：R94 2MHz under-reset下载后整片SHA256=`662e08e0ac6a336daa547fed0708fe07d3cae870430332b8276988862ecf6237`；19,264B应用与BIN逐字节匹配、尾384B与R89备份一致、core Running。
- **动作与停点**：arm起点filtered=2404；直接−100µs，保持5,000ms、总超时6,000ms。结束active=0、duty=0，12帧反馈raw=2271–2278、filtered=2272–2274；目标2259、末帧反馈2273、误差−14 ADC。最终位移−131 ADC；最大滤波/raw位移200/202 ADC，未锁位。VDD估值约3061–3090mV；正/反桥tick=1291/20361，两对MCU脚计数差0。
- **关键时序（命令开始后）**：0ms raw/filter=2403/2404、duty0；100ms=2384/2386、duty−220；200ms=2265/2275、duty−72；300ms=2206/2205、duty+187；400ms=2266/2266、duty0；500ms=2274/2274、duty−71。此后至约4.5秒，filtered大致2271–2275、duty约−70/−71，没有继续靠近目标。300ms raw与filtered一致且控制输出已反向，故这次近200-count峰值是实际反馈过冲，不应当作孤立raw尖峰过滤；动作先高速靠近并越过目标，随后反向纠正回弹，但末端小占空输出未能消掉14-count残差。
- **结论与下一步**：全程数据解释了R93“峰值200、终点−133”的差异：峰值后发生反向驱动并回弹到目标附近，末端控制停在约−70‰输出。R01直接100µs仍未达0–1 ADC，累计/直接不等效结论保持。下一轮降低显式诊断最大占空至150‰，保持直接−100µs、5秒、110‰×3ms反刹、2405±212 ADC绝对保护和100ms轨迹不变；验证减速起步是否减少峰值，再决定细调，不放宽保护。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r94_after_direct_minus100_20261205.jsonl` SHA256=`031d6b03eb26e507971919221b2b2ec66ac08aa2ed9ac4c7d21db644f6572369`；摘要`r94_after_direct_minus100_summary_20261205.json` SHA256=`98c85d07925739be47ceac2f4ff9e4b52a66d046300b3a9e1c4336c84441bfe8`。当前板R94，core Running、active=0、duty=0、filtered约2273。

## 2026-12-05 R95直接−100µs低占空边界

- **下载核对**：R95 2MHz under-reset下载后整片SHA256=`0cc4ce2733900822766d942980df7560e18dd77fc4d6c0b70d072f3fdcfaa9b8`；19,264B应用逐字节匹配BIN，尾384B与R89备份一致、core Running。
- **动作结果**：arm前filtered=2414–2415。直接−100µs目标约2270，显式诊断最大占空150‰，预置1,000ms、命令保持5,000ms，110‰×3ms反刹、总超时6,000ms、2405±212 ADC保护、100ms轨迹采样。46点轨迹全程raw=2412–2421、filtered=2414–2416，duty保持−150‰；停稳filtered=2414–2416、相对锚点净位移0，控制目标2270、残差约−145 ADC。active=0、duty=0、无位置锁存；未发生可确认运动。VDD约3052–3088mV。证据`r95_after_direct_minus100_20261205.jsonl` SHA256=`7fd7376645953e96694f9b2f9d26a70da71c5095f621bd6664a87efd4d15ade3`，摘要SHA256=`374beeb681000b006f1c9ad6262a19dbdff49d8b5db4c7741015f48425e8a9a5`。
- **边界结论/下一步**：R94在220‰最大输出出现快速大幅过冲；R95在150‰下即使维持5秒仍未克服机构起步阻力。当前起步有效区间被夹在150–220‰之间。下一轮仅把诊断最大输出设为180‰，其余目标、时长、反刹、位置保护和采样方式不变，定位能持续启动且过冲可控的中间档。当前板R95，core Running、active=0、duty=0、filtered约2415；R01仍未通过。

## 2026-12-05 R87累计−100µs终点误差复测

- **下载核对**：R87 2MHz under-reset下载后整片SHA256=`5764c0cf39f274a412f7a0e18cf27bb86c170f8fa9806765efb47b3d5a98552e`；19,028B应用与R87 BIN逐字节匹配，末384B与R89保留区一致；core Running。
- **动作结果**：以R89累计+100µs后的约2397 ADC重新置锚，累计−1µs×100、每级20ms、220‰限幅、绝对锚点2405±212 ADC、端点保持2500ms、硬超时6000ms。到stage100后自动coast，`result=7`、确认数0；这表示端点误差未进8-count确认带，不是“没有运动”。raw净−168、滤波净−163 ADC；14秒停稳观测raw约2234–2241、filtered2235–2237。单帧状态目标2252、反馈2234、误差+18 ADC；active=0、实际duty=0、位置保护未锁存。VDD估值3055–3084mV；正反桥计数对应引脚对差均0。
- **根因线索**：同日R89累计+100µs result6、端点误差≤8-count确认带；R87反向累计−100µs越过目标约18 ADC。源码`HBridge_Brake()`当前仍直接调用`HBridge_Coast()`，控制器的反向暂停/预刹没有主动反向PWM。该差异与客户波形的主动反刹策略相符，是下一版诊断要验证的修复假设；还不能仅凭一组数据断言唯一根因。
- **当前板况/下一步**：板上R87，core Running、active=0、duty=0，反馈约2236。暂不原地重试−100µs，以免绝对保护逼近下沿；先做限于显式R01诊断构建的短时反向制动改动，再用已验证的累计+100µs回到约2390，再进行累计−100µs配对复测。证据为`firmware/evidence/r01_eq100_pair_20261204/r87_after_minus100_20261205.jsonl`及读回目录`build/board_readback/r01_r87_postflash_20261205/`。R01仍未通过。

## 2026-12-05 R89累计+100µs恢复配对起点

- **下载与保护**：R89包含显式arm ADC轨保护；2MHz under-reset下载。整片20,480B读回SHA256=`dccdb29135911eff7a6544ba181d65f2c68ae2a45788cda3d6bcc4e60dabf907`；19,040B应用与BIN逐字节匹配，BIN SHA256=`f396d2d5caa852e65b0529f320a3bf91074be46e2f9cbd878eb16f8be64288ee`；尾384B与R86B一致。core Running。
- **动作前检查**：R86B force-coast只读5秒/20帧，raw=2255–2261、中位2258；VDD估值3052–3088mV，core Running。R89 arm脚本再次确认滤波反馈2258、基准2258、误差0、duty=0后才发送一次arm。
- **R89实测**：累计+1µs×100，20ms/级，1512→1612µs，220‰限幅、2405±212 ADC绝对保护、2500ms端点保持、6000ms硬超时。达到stage100/result6，运动确认3；raw与滤波记录的累计位移均+143 ADC。结束后5帧/4.389秒复核filtered=2397–2398、控制反馈2399，active=0、duty=0、位置锁存=0；VDD估值3069–3088mV。诊断计数正桥7107 tick、反桥102 tick，PA6/PB0及PA1/PA2配对差均0。原始位移峰值约230 ADC但未触发锁存；暂不把该峰值直接定性为噪声或真实运动。
- **当前板况/下一步**：板上R89，feedback约2398、core Running、active=0、duty=0。累计+100µs成功把当前位置带回配对起点附近；接着下载已构建的R87下降方向候选，在同一安全范围内测试累计−100µs终点收敛。R01整体仍未通过。

## 2026-12-05 R87诊断arm ADC轨保护（仅构建，未下载）

- **修改目的**：R85/R86B在PA4反馈掉线时读到raw=4095；此前外部监控脚本会拒绝arm，但固件诊断入口本身没有满量程拒绝。为避免将断线读数当作运动锚点，显式arm的R01 production-loop诊断现在先取一次新raw；raw≤2或≥4093时消费arm请求、置result=9、保持H桥coast并拒绝启动。该改动仅编入显式R01诊断路径，普通产品闭环未改变。
- **构建**：Ubuntu工具链复用R85的100×1µs累计−100µs参数、220‰限幅、2405±212 ADC绝对保护及2500ms终点保持。R87 BIN 19,028B，SHA256=`4cd358c37d57012f2f7ef9c5b811b6a2714798cc8c9c3395735ccd5537529d3f`；构建通过，`flashed=false`。代码仅做编译验证，尚未对拒绝状态做板上arm试验。
- **当前板况/下一步**：板仍为R86B force-coast，core Running、active=0、duty=0；PA4 raw曾连续4095。反馈恢复后先只读确认raw有效，再选择R87进行限幅累计复测；4095状态下不arm、不驱动。R01仍未通过。

## 2026-12-04 R83/R84同起点100µs配对复核（最新）

- **明确排除stall保护**：stall门槛为500‰，stall最小位移4 ADC/300ms；本组限幅最高220‰，因此stall保护不是累计/直达结果差异的原因。
- **安全回到配对区**：R84在绝对锚点2405±212 ADC保护内，从约2276 ADC执行直接+100µs，停稳filtered 2421–2423（净+145 ADC），active=0、duty=0。以2422 ADC为arm基准写入R83累计候选；under-reset下载后整片SHA256=`00905fb2a00ad53383b6d48db5310fd4d5da7af927b683165aa87a7bc8889338`，18,080B应用与BIN匹配、尾384B保持、core Running。
- **R83累计−100µs**：arm反馈2421 ADC；每级−1µs、20ms，共100级，220‰限幅、绝对位置保护±212 ADC。达到stage100/result6，确认数3；基准raw 2419，raw变化−143、filtered位移−146 ADC，停后raw约2270–2274、filtered约2272–2273；反向桥计数5305，PA1/PA2 MCU侧计数一致，VDD约3192–3215mV，结束active=0、duty=0。`result6`表示完成累计阶段并确认过运动，不代表0–1 ADC终点精度。
- **R84直接−100µs同起点复核**：R83结束后under-reset恢复R84；下载后整片SHA256=`22ee0d4fb9c5f977e50638468b16c7c4843e8f737dd174adac40a19f1128e741`，应用匹配、尾384B保持、core Running。先直接+100µs从约2272回到2411 ADC（净+139）；再arm直接−100µs，稳定基准2410、raw与filtered净变化均约−145/−146 ADC，最终raw 2263、filtered 2264。`s_status`显示输入1412µs、目标2265、反馈2265、误差0、duty0、H桥coast；12帧/约12.7秒只读期间位置稳定在raw2263–2264、filtered2264。PA6/PB0正向计数5276、PA1/PA2反向计数4652，各对计数差0；VDD约3195–3215mV。
- **阶段结论**：本次累计和直达路径的滤波行程变化均约146 ADC，差约0–1 ADC；起点差约9 ADC，终点也相差约8 ADC，故位移等效在本次配对中得到支持。R84直达终点反馈误差0；R83累计终点仍约有7–8 ADC残差，且尚未进行多轮交替配对，因此R01整体仍未通过。下一项只针对累计端点保持时间：保持其余条件相同，将终点保持从1200ms延长到2500ms，检查累计路径能否把终点误差收敛到0–1 ADC；不扩大PWM和行程。
- **当前板况**：R84直接诊断镜像，core Running、active=0、duty=0/coast，raw约2263–2264、filtered约2264；没有正在进行的动作。完整摘要在`firmware/evidence/r01_eq100_pair_20261204/summary.json`，R84/R83下载读回分别在`build/board_readback/20261204_r84_repeat_postflash/`与`20261204_r83_repeat_postflash/`。

## 2026-12-05 R85累计端点保持候选与PA4满量程复核（最新板况）

- **R85构建/下载**：基于R83仅把累计端点保持从1200ms延长到2500ms；累计100×1µs、20ms/级、预保持1000ms、220‰上限、绝对锚点2405±212 ADC、总超时6000ms不变。Ubuntu构建通过，BIN 18,084B SHA256=`55669e279fdfbb0c4fc906bec26c05c4069ae2a1404250f72b9b54917825d099`。under-reset下载后整片SHA256=`df33fdae218245a2de301e9e96776e71b381a1158b2b00b137a688d3564161dd`，读回verified、核心Running；镜像仅显式arm，未自动驱动。
- **PA4只读复核**：复位后8帧软件遥测均raw/filtered=4095，控制器反馈结构约2619，与其不一致，arm基线守卫拒绝了动作且未写arm。Ubuntu直接读寄存器的20帧/5秒结果均raw=4095、VDD=3226–3235mV；PA4为模拟模式（GPIOA MODER字段3）、PA4无上下拉、ADC CHSELR=`0x10`（channel 4）、ADC DR空闲读回4095，EOC读前后均保持清除，核心Running。证据CSV SHA256=`6ded9cc9d059cfad815c9c4e704e22b34f4cbb35cea5ac933fb528bbaec0d674`，JSON在`firmware/evidence/r01_eq100_pair_20261204/r85_postreset_adc_registers.json`。这证实满量程来自当前ADC通道数据，不是SWD摘要格式错误；尚不能仅凭这些数据区分外部PA4电压、连线/电位器状态或ADC输入行为。
- **诊断工具改动**：`tools/capture_r02_adc_registers_swd.py`现在允许镜像没有` s_lcdm_servo_current_duty`遥测符号时采集ADC/ GPIO寄存器，缺失字段记为null。语法检查及`git diff --check`通过。force-coast四子样本长采样候选构建因RAM超过保留栈空间8B失败，未下载；无降低栈余量的绕过。
- **当前状态/后续**：板上R85，核心Running、active=0、duty=0；反馈持续满量程，尚不能安全使用本轮端点守卫运行马达。R85累计保持延长候选已构建并在板，但累计端点复测未触发。需先恢复/确认PA4反馈为有效范围（当前读数已证明channel 4持续满量程），然后按2420附近基准执行一次累计−100µs并读取停稳误差；无需再重复本轮已完成的100µs直达等效测试。

## 2026-12-05 R86B长采样排除与当前板况

- **安全诊断固件**：为把239.5周期ADC长采样用于force-coast LCDM而不增加四子样本RAM，构建器现允许`--force-coast --adc-long-sample-diagnostic`组合。R86B BIN 16,136B SHA256=`2bb2c4377275cab09bc37df6839d52b36b03b2a7c4a8635097fe21f69f36dc2f`。2MHz under-reset下载后整片SHA256=`e24bfd4d40f2a6e2c886128cd765ed571b2f4ab080b9c95afb587349f0a01fcb`，应用匹配、尾384B与R85保持、core Running；force-coast硬件层使能，无马达动作。
- **长采样结果**：5秒/20帧raw ADC全为4095，idle ADC DR也为4095；ADC channel 4、PA4模拟模式、EOC清除；VDD约3207–3222mV。R85普通41.5周期和R86B长239.5周期结果相同，因此已排除“采样窗口太短导致反馈满量程”这一软件原因。寄存器证据在`firmware/evidence/r01_eq100_pair_20261204/r86b_long_sample_adc_registers.csv[,.json]`。
- **当前板况/后续**：板上R86B强制coast镜像，core Running、active=0、duty=0。累计端点延长候选R85仍保存在release目录，未运行。需要PA4对板上GND的实测电压，与当前通道满量程结果对照；确认有效反馈后再刷回R85完成累计路径0–1 ADC端点复测。

## 2026-12-04 R76固定绝对锚点回程结果

- R75B arm因反馈约2552、固定起点2405 ADC偏差147而被拒绝。为在不重置跨轮位置边界的情况下回到旧起点，R76采用绝对锚点2405±212 ADC、1512→1412µs反向累计100步、每步1µs/20ms、150‰占空上限、6秒总超时；仍为显式arm，产品路径未改。
- R76构建BIN 19,196B，SHA256=`e776e0823ea040a59cbfeac679071732178da8815f691da0f30068a64d7e57a6`；ELF SHA256=`efe1f8b6a86cf438ff8cb25a18482a8730591b404baf54362040151fefc3f766`。under-reset下载后全片SHA256=`827bd701228984cb70ac0023c633d492c912c4b12dae3daecbea43f8c70e3880`，应用与BIN逐字节匹配，保留区尾384B未变。
- 下载后静态读3帧：core Running、active=0、duty=0，raw反馈2553、filtered 2551–2553，VDD 3203–3209mV。显式arm后阶梯到stage100，结果7（未进入终点容差）；累计反向桥计数24,078 tick，峰值150‰，PA1/PA2的GPIO IDR高电平采样各24,078次、计数差0；结束active=0、实际duty=0。运动期间filtered反馈2551–2553，相对起点最多−1 ADC；raw瞬时最大偏移9 ADC。该IDR读数支持MCU侧PA1/PA2在采样时处于高电平，但不能给出外部波形的频率/占空、负载下电压或H桥端马达电流；仍未证明马达实际得电。
- **当前板况与结论**：板为R76，core Running、active=0、duty=0，反馈仍约2552 ADC。R01未通过。已停止同方向追加驱动；下一步需先确认机构在安全中段并核对实际H桥引脚波形与电机/机构是否响应，再以绝对锚点重做配对试验。不能把R76失败解释成单纯软件终点误差，也不能继续加大占空或时长。

## 2026-12-04 R72 raw保护定位与R73候选

- 用户接好仿真器后，Ubuntu识别到同一DAPLink UID。板上全片只读备份SHA256仍为`fd8b5c6e60ae39625b2a02afae9c6fba23353a50ecb62ee02f61d7ca2a8bd409`，与R72记录一致，核心运行；本次只读，没有触发电机。
- R72锁存时滤波位移+164 ADC、raw位移+234 ADC，测试限值±220；raw两次新采样越限先于滤波硬限触发。随后coast稳定在约+51 ADC，锁存快照与稳态反馈相差约110 ADC。证据指向raw ADC受驱动期间短时偏高并过早截断累计行程的可能性，但尚未排除短时反馈/机械回退。
- `src/servo_control.c`新增诊断编译阈值`SERVO_R01_TEST_RAW_GUARD_FILTER_MARGIN_ADC`，默认32 ADC。raw双样本保护只有在滤波位移已到“位置硬限前32 ADC”时才生效；独立滤波硬限仍为±220 ADC，其他产品默认路径不变。该修正针对R72过早raw锁存，不代表已证明根因。
- R73 Ubuntu候选构建通过：`build/releases/V10.6_R01_RAW_GUARD_FILTER_NEAR_LIMIT_G150_R73_20261204/`；BIN 20,048B，SHA256=`7ceb664fb157eaffb5a1c6c6c8428e63a5ee6ccafafdba27ca1ed14d74d74861`；ELF SHA256=`cc667b098f2dca12c3b34be36f1e23852270d18a940f60d5f782f27e0541e745`。此前该候选已下载并完成实测，不再是未下载状态。
- R73下载前整片备份为R72，SHA256=`fd8b5c6e60ae39625b2a02afae9c6fba23353a50ecb62ee02f61d7ca2a8bd409`；under-reset下载后读回整片SHA256=`adea599b183faa4fc9c49d109b1359b7cf17ef7062004361e3671b5e8fc1c441`，20,048B应用逐字节匹配BIN，尾384B保持。只读静态检查核心Running、active=0、duty=0，反馈约2405–2406 ADC，VDD约3195–3209mV。
- R73在相同150‰、±220 ADC硬限、1µs×100、1512→1612µs、基准保持1000ms及端点保持1200ms条件下完整到stage100，没有再发生R72的stage57 raw提前锁存。最终filtered位移+130 ADC，raw位移+134、峰值raw+208、峰值filtered+148；目标2550、停止时反馈约2535、误差约15 ADC，`result=7`（endpoint miss），自动结束后active=0、实际桥占空0。PA6/PB0软件计数各14477、PA1/PA2各537且成对一致；这不是外部引脚波形证据。与R68B单步+100µs的+146 ADC相比差16 ADC，且起点2405 vs 2386不同，不能算同起点等效通过。
- **当前判定**：R01仍未通过。raw过早保护的具体阻断已通过R73实板复测消除，但±220 ADC硬限内的累计行程未能达到终点容差（约15 ADC误差）；还需改进终点控制/制动与残差补偿，再用同一起点比较累计和单步，并完成1–3µs方向灵敏度及0–1 ADC稳定停点验收。当前板R73核心Running、active=0、实际duty=0；完整数据见`firmware/evidence/r01_eq100_pair_20261204/summary.json`。

## 2026-12-04 R74C最终平台微调复测

- R73端点误差约15 ADC，源码差异检查发现单步路径有一次近目标补踢，累计阶梯路径排除了该重入逻辑。R74C复用已有fine breakaway，只在阶梯最终输入平台重新开放一次，利用`s_breakaway_command_us`作为一次性门闩；低于最终平台不改变每档小步行为。
- R74首轮构建因Flash超限84B失败，未下载；简化为复用已有状态后，触摸RX关闭的R74C构建通过，显示TX仍保留。BIN 19,192B，SHA256=`fcb7048d01f53ffe8acb1fb83e8e3a7c205e35bdaaaab4c4db10b88651b8df1f`。下载前读回R73全片SHA=`adea599b183faa4fc9c49d109b1359b7cf17ef7062004361e3671b5e8fc1c441`；under-reset下载后全片SHA=`20e56406d1aa1b8e007670a7a8819526d7e1fa649a2fc7b518904b10a4364e58`，应用匹配、尾384B保持。
- R74C维持150‰、±220 ADC和累计+1µs×100。测试stage100后`result=7`，当轮锚点filtered=2534，净filtered位移+13 ADC、峰值filtered+19/raw+28，目标2680、末态反馈约2548、误差132 ADC；之后active=0、实际桥占空=0、core Running。VDD范围3186–3218mV。软件正向PA6/PB0计数各23564且相等，反向PA1/PA2各138且相等；未用示波器确认板脚波形。
- **R74C不可作为R73重复性/补偿判定**：没有先把机构返回R73测试前的物理起点；R73已从2405移动到约2535，R74C又以2534为新锚点向同方向命令+100µs。每轮±220 ADC保护只相对本轮新锚点，不能限制跨轮累计行程。这是本轮测试规划错误，故R74C的+13 ADC只说明该次运行未跟随目标，不能归因于补偿代码，也不能与R73作相同条件对比。需防范机构已接近高阻/行程边界的可能。
- **当前判定**：R01仍未通过。当前板R74C，core Running、active=0、duty=0，反馈约2548 ADC。停止进一步驱动；先由用户确认机械位置并回到安全中段，再修正测试夹具：跨多轮保持绝对ADC累计位移限额，只有确认相同物理起点后才做同起点比较。随后再查R74C端点补偿及真实桥脚波形。详细数值已加入`firmware/evidence/r01_eq100_pair_20261204/summary.json`。

## 2026-12-04 R75B跨轮绝对起点保护

- 针对R74C从前一轮终点重新锚定的问题，诊断控制新增编译期绝对ADC锚点。配置基准2405 ADC、绝对位移硬限212 ADC；低于/高于该编译基准±212即进入既有锁停，跨固件重新下载也不会把位移限额重置到当前位置。额外修改`tools/read_r01_symbols_swd.py`：可要求arm前滤波反馈连续两读稳定（差≤2）且位于指定基准±8 ADC内，超出即拒绝arm；本流程将使用2405 ADC。累计诊断仍为1512→1612µs、150‰、100步；关闭触摸RX，显示TX保留。
- R75B Ubuntu构建通过：`build/releases/V10.6_R01_ABSOLUTE_BASE_GUARD_FINE_TRIM_G150_R75B_20261204/`；BIN 19,208B SHA256=`0eab77a1a520c6fc29d0f3b1503c2ddedcbd1e94707cbb50d5272630529dc001`，ELF SHA256=`d877fbec53308d833da8db24159e152605ab06f25b8d055e1138352b95d6db9f`。首次构建宏多写一个U后缀被编译器拒绝，修正变量传递后构建成功；失败构建未下载。
- 下载前整片读回为R74C，SHA256=`20e56406d1aa1b8e007670a7a8819526d7e1fa649a2fc7b518904b10a4364e58`，core Running、active=0、duty=0。R75B使用2MHz under-reset写入；下载后整片SHA256=`16209186db76a6a5f70112a337b9d52a4835fc47f6633edbfe5bd987e87990ee`，19,208B应用逐字节匹配BIN，尾384B保持。
- 板上arm基准保护实测：当前反馈2552 ADC，期望2405、容差8；arm工具以差值147 ADC拒绝请求，拒绝发生在写arm前。随后只读3帧确认core Running、active=0、duty=0、无锁止，反馈2551–2553、VDD 3203–3209mV。另一轮只读因UID输入错误未连接，没有动作；用检查返回的正确UID后读取成功。
- `tools/build_v10_ubuntu.py`、`tools/read_r01_symbols_swd.py` Python语法检查通过，`git diff --check`通过。当前板R75B已装载但未动作，位置仍约2552 ADC；由于不在2405±8 ADC基准窗，arm工具继续拒绝。需要将机构恢复到安全中段/已记录起点后才可进行下一次受限测试。R75B下载和保护拒绝验证通过，不代表R01通过。

## 2026-12-04 实板100µs直达与累计对照

- **仿真器恢复及当前镜像**：11:13 Ubuntu重新看到DAPLink。先读回全片20,480B，原R67 SHA256=`50aa060e474269a5bab3c7de99bddef0e6c98275a70291a20cdb84efa46c0d3b`。今天各次下载均使用2MHz under-reset；未用attach写入。R68B直接候选读回整片SHA=`004d9ef5633f3d17a2b4c4e429e784acced4c390dc3e086d3c8805203f70ca07`，应用19,124B与BIN匹配、尾384B保持。R69C累计候选整片SHA=`4fbadb0558cb467f2b05839bb51b961b583c0791d47d66819a3c2020761e66ac`，应用19,020B匹配、尾384B保持。R70累计修正版当前板整片SHA=`ade1b522044dd043993275c3be9eb06b62d0320656a7a808c9fd32daf6b2441f`，应用19,020B匹配、尾384B保持，核心Running、active=0、duty=0。三个版本字符串仍显示`P50 V10.6R13LCD`，须以整片/应用哈希识别镜像，不能用字符串当候选名。
- **动作前锚点**：R68B有效直达试验前滤波反馈2386–2387 ADC，VDD约3195–3209mV，active=0、duty=0。R69C初次累计前滤波反馈2392–2393 ADC，VDD 3195–3207mV。两锚点差约6 ADC，且均为各自重新初始化后的局部锚定。
- **R68B首次arm作废**：第一次arm没有传`--r01-step-us 100`，0值覆盖编译步进；遥测无占空/桥计数，未形成目标移动。这不是固件验证结果。发现`tools/read_r01_symbols_swd.py`也错误拒绝arm-only模式的步进参数；修复样本数校验后，Python语法检查与`git diff --check`通过。修复后有效直达已显式传入+100µs。
- **R68B有效单次+100µs**：基准1512→1612µs，1000ms基准保持、1200ms动作窗，150‰ duty上限、±220 ADC保护。锚点filtered=2386，稳定目标反馈filtered约2532（净+146 ADC，目标约2531，终点误差约1 ADC）；峰值filtered位移149、raw位移195 ADC。软件最大duty150‰、非零duty控制样本283、PA6/PB0正桥计数各2231 tick且匹配，反桥0；动作后active=0、duty=0、core Running。该结果证明本轮单次100µs诊断确有反馈响应并达到局部停点，不等于已测量实际轴角，也不证明外部引脚波形。
- **同基准回位**：为恢复到累计组的起点附近，R68B再显式执行−100µs。锚点2532，停稳filtered=2389，净变化约−143 ADC；测试后active=0/duty=0。PA6/PB0计数2917、PA1/PA2计数2401，各自成对相等。回位终点与原直接测试起点差约3 ADC，可作为同一起点附近配对的准备；反向死区仍按规格单独处理。
- **R69C累计首次结果（未完成100µs）**：1512→1612µs、+1µs/20ms，累计100步，基准保持1000ms、端点保持200ms、150‰、±220 ADC。单次raw位移峰值248触发旧的204-count阶梯提前回程条件，stage停在41µs；filtered峰值128 ADC，正桥3002 tick、反桥制动803 tick，末态回到锚点附近、active=0/duty=0。没有执行到+100µs，不能与R68B直达比较。
- **阶梯保护修正及R70/R71**：`src/app_entry.c`把阶梯提前回程判据由单次raw位移改为filtered位移，避免一个raw尖峰提前终止；并要求阶梯已进入第1步后才启用该判据，防止基准锚点建立前误触发。生产控制中原有双fresh-sample raw保护与±220 ADC硬限位仍保留。R70因stage=0/result=3、峰值2、duty/桥计数全0作无效。R71构建BIN 19,028B SHA256=`808f6e89c72c5c29f00ec98d8efcd3e8907731cc9df797fdfca26efdadca964c`并下载读回匹配；+1µs×100到stage100，filtered峰值位移130 ADC、停稳约+125，duty上限150‰；端点仅保持200ms，结果7（端点误差窗口未满足），结束时目标约2534、反馈约2511，约20 ADC误差。它与直达+100的+146相差约21 ADC，且起点虽在附近但未校准为完全相同，不作等效通过。R70早期结果未在R71复现，stage门槛修正可能解决了该异常启动路径，但仍应以本轮记录为准。
- **R72延长端点保持及保护锁存**：为给累计端点与直达组相同的1200ms保持，R72 BIN 19,036B SHA256=`813bdf70987b24baaa7e37647cd05f3bb1f6907d6e3c7219fc7e11f29d9a8746`；2MHz under-reset下载后全片SHA256=`fd8b5c6e60ae39625b2a02afae9c6fba23353a50ecb62ee02f61d7ca2a8bd409`，应用匹配BIN、尾384B保持、core Running。该轮基线filtered约2354 ADC，和直达组2386相差约32 count。累计在输入1569µs（stage57）被raw位置保护锁存：锁存filtered=2518（相对锚点+164），raw=2586（相对锚点+234），reason=2；之后active=0、duty=0。锁存后11.7秒只读观察中raw=2404–2408、filtered=2405–2406，VDD=3190–3211mV，反馈落在约2405 ADC并保持稳定；相对锚点净位移约+51 ADC，与锁存快照相差约110 ADC。raw/filtered随后一致且VDD没有对应的大幅变化，支持“保护后实际反馈回退/滑行”这一解释，但没有独立角度/电气测量，不能排除短时反馈异常。软件桥计数PA6/PB0各4390、PA1/PA2各231，成对一致；实际引脚波形未由示波器确认。R72未到+100µs，不能判定累计终点或等效性。当前板R72、core Running、active=0、duty=0；不再重复arm，先查锁存快照与后续ADC回落的原因。
- **当前判定**：单次100µs已观察到+146 ADC稳定移动；累计R71完整走到+100µs但端点误差约20 ADC，R72在+57µs被raw保护锁存。R01整体仍未通过。raw双fresh-sample保护应保留，孤立尖峰不能单独代表角度；需先定位R72锁存快照回落，再按相同已消隙起点完成累计/单步等效和1–3µs剩余验收。完整逐次读回、候选哈希和SWD汇总见`firmware/evidence/r01_eq100_pair_20261204/summary.json`；候选目录为`build/releases/V10.6_R01_EQ100_DIRECT_FROM1512_PREHOLD1000_G150_R68B_20261204/`及`...R69C...`、`...R70...`、`...R71...`、`...R72...`。

## 2026-12-04 同起点100µs对照准备（R68B/R69C未上板）

- **今日目标与当前阻塞**：今天目标是完成R01验收。Ubuntu SSH可达，11:10及11:12两次检查均显示`No available debug probes are connected`（DAPLink UID `070000011a5a5cc500000000000c00b6a5a5a5a597969908`未出现）。因此今天尚未读取仿真板、未下载、未写Flash；不能把上次板况写成今日实测。最后一次已验证板况仍为12月3日R67：整片SHA256=`50aa060e474269a5bab3c7de99bddef0e6c98275a70291a20cdb84efa46c0d3b`，core Running、active=0、duty=0。
- **为解决此前“起点不一致”而做的源码改动**：`Makefile`、`src/app_entry.c`、`tools/build_v10_ubuntu.py`新增累计阶梯与单步诊断各自可配置的基准保持时间。累计路径在首个+1µs前先保持基准脉宽；本次两路都配置为1512µs、同方向增加至1612µs、基准保持1000ms、占空上限150‰、位置保护±220 ADC、显式arm。产品默认控制路径未改。
- **R68B直接100µs候选**：Ubuntu构建通过，BIN 19,124B，SHA256=`f3f4fd5f87406350cea835fe5fa03f51747fcc699d06b34b00a1d8608e6a2276`；基准1512µs保持1000ms，再单步至1612µs并保持1200ms。发布目录`build/releases/V10.6_R01_EQ100_DIRECT_FROM1512_PREHOLD1000_G150_R68B_20261204/`。未下载。
- **R69C累计100µs候选**：Ubuntu构建通过，BIN 19,020B，SHA256=`d33efe43671890688e1605c7d4401c50736ecd11aefa2f26670f55bd65d44019`；1512µs保持1000ms，以+1µs/20ms累计100步至1612µs，端点保持200ms；总活动约3,220ms，硬超时5,000ms。发布目录`build/releases/V10.6_R01_EQ100_CUMULATIVE_FROM1512_PREHOLD1000_G150_R69C_20261204/`。未下载。
- **构建自检**：累计候选首轮因构建器传入`250UU`而编译失败；更正为数值参数后R69C构建通过。失败产物未下载。`firmware/evidence/r01_eq100_pair_20261204/summary.json`保存了构建参数、BIN哈希和探针错误。
- **当前判定及唯一实板阻塞**：R01仍未通过。两路命令条件已对齐，但尚未确认1512µs的反馈锚点在两次运行间可复现，也没有停稳后的实测终点，故不能比较等效性。DAPLink恢复后，先整片读回备份并识别当前镜像；每次下载前确认基线反馈稳定、动作窗已arm、机构仍在±220 ADC保护范围内，再分别运行两候选并记录VDD/raw/filtered及停稳终点。任何一步无反馈、越限或不稳定立即coast，不碰端点。仅当同一初始反馈附近的重复配对满足已定义容差，才判100µs子项通过；之后还需核对R01其余灵敏度/保护验收条件。

## 2026-12-03 R62同方向+3µs、2ms诊断反刹复测

- **下载前核对与镜像**：下载前整片备份SHA256=`8ce0ab873b70c99375dd84dc31353cc86a64100c87ab347489c09d42327d66d5`，与R60B记录一致。R62为TSSOP20显式arm诊断构建，单次+3µs、反刹限2ms、占空上限220‰、±220 ADC位置保护、动作超时1s；产品默认未改。BIN 19,060B SHA256=`b8b036fa5f4a47fb36d31ac736d0f33b52ba58ec2c992bad8cebffa074ceeb2e`。使用2MHz under-reset下载。写后整片20,480B SHA256=`43e5ae8eb1c68f07b6cbed2acd070ac45301cd2391a41f6ac47fb09038a7483f`，应用逐字节匹配BIN、尾384B与下载前一致、核心Running。
- **动作前基线**：6帧只读；core Running，active=0、duty=0，filtered约2359–2360，VDD 3160–3166mV。随后同方向单次+3µs；动作自行结束后active=0、duty=0。正桥PA6/PB0计数233且一致，反桥PA1/PA2计数74且一致，峰值duty 220‰。动作后即时raw相对锚点约+6，filtered约+2；随后12帧/约15.5秒停稳filtered=2360–2362、相对起始仅约0–2 count。
- **同镜像同方向重复**：再触发一次+3µs，驱动期正桥累计363 tick、反刹147 tick，四路成对计数一致；峰值220‰。动作后6帧filtered约2362–2364，raw约2363–2366；12帧/约15.5秒后filtered=2361–2363，最终净变化约0–1 count。两次停稳结果均未达到可确认的3-count反馈位移；VDD范围3152–3170mV。孤立raw偏移未作为通过证据。
- **结论与后续**：2ms反刹设置没有重复留下稳定+3µs位移；与R60的1ms诊断结果相比，较长反刹可能抵消微小行程，但同一镜像配对、同起点随机化对照仍未完成，不能断言纯因果。反向消隙继续独立记录；R56约+11µs的操作性反向确认仍不纳入灵敏度位移。R01未通过。板当前为R62、core Running、active=0、duty=0；接下来先把R60/R61/R62的桥计数、稳态终点和阈值定义并列核对，设计同一运动起点的受限1ms/2ms配对，再做累计3µs与单次3µs稳定终点比较。之后才推进累计100µs与直接100µs等效性；端点不测。
- 证据：`build/board_readback/20261203_r60_before_r62/`、`build/board_readback/20261203_r62_postflash/`、候选release `build/releases/V10.6_R01_POST_REVERSAL_DIRECT3_COUNTERDRIVE2MS_R62_20261203/`、汇总 `firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`。

## 2026-12-03 R63累计+3µs与R64后续单步+3µs

- **R63构建/下载**：在R62基础上改为累计+1µs×3阶梯，动作占空上限220‰、位置保护±220 ADC、总时限1s，显式arm；BIN 19,080B SHA256=`8429aa61c66c8c5ad5476e8a1b297fec593112214a563cb016fc0ab9c5343d0a`。下载前R62整片SHA256=`43e5ae8eb1c68f07b6cbed2acd070ac45301cd2391a41f6ac47fb09038a7483f`；2MHz under-reset后整片SHA256=`65ea134265d5b9bea6ae29541ea0f4e25fa80626d886066a8b4a0fca91eb086c`，应用匹配、尾384B保持、core Running。动作前filtered约2363–2364，active=0/duty=0。
- **R63首次累计动作**：stage3、结果8（3个连续反馈样本确认运动），峰值raw偏移约+15、滤波约+4；正桥279 tick，反桥0 tick。停稳12帧后raw=2369–2376、filtered=2369–2371，相对起始约+6至+8 ADC。证明这一轮累计路径留下了方向一致的位置变化，但不是重复性通过。
- **R63再次arm判读更正**：再次arm时固件仍用固定绝对终点1503µs，而反馈已到该终点附近；该次不是“从新锚点再加3µs”。它以stage3、结果7（终点窗口内未达到确认条件）结束，未产生新的稳定行程。此记录不得被当成独立重复试验，也不得据此判累计路径重复性失败。
- **R64同方向单步动作**：为避开固定绝对终点误读，改以1503µs作新基准，单次+3µs至1506µs；反刹诊断设置2ms、其余限幅与R62/R63相同。R63下载前整片SHA256=`65ea134265d5b9bea6ae29541ea0f4e25fa80626d886066a8b4a0fca91eb086c`；R64 BIN 19,068B SHA256=`ff81bdd99cf6379c6bbb93d8659e8e47eea3760e30659956b3b0b98f4e7aca08`。under-reset写后整片SHA256=`a94976ca23fc3730a89910c9006407db54244239ba49d55bbf48744c2d936ee6`，应用匹配、尾384B保持、core Running。正桥233 tick、反刹74 tick，四个对应MCU脚计数无差异；峰值220‰。停稳12帧反馈raw约2371–2374、filtered约2371–2374；动作前filtered约2365–2367，稳态净变化约+4至+7 ADC。未触及位置保护，active=0、duty=0。
- **当前判定**：R63累计1µs×3（1500→1503µs）停稳约+6至+8 ADC；R64单次+3µs（1503→1506µs）停稳约+4至+7 ADC，方向与量级一致，支持累计与单步响应没有明显数量级差异。但两次起始反馈不同、命令基准分别为1500和1503µs，也未做同一基准下的累计/直接成对复测，不能据此验收“累计100µs≈直接100µs”或宣告R01通过。
- **接续动作**：需先用同一绝对目标完成反向回位，并按用户规则把反向死区与实际反馈确认分开；新方向反馈确认后重设锚点，再用同一基准分别执行累计1µs×3及直接+3µs，等待停稳后比较终点。固定目标已经到位时不可把再次arm当成新的一次步进。当前板R64，core Running、active=0、duty=0。证据及读回：`build/board_readback/20261203_r62_before_r63/`、`r63_postflash/`、`r63_before_r64/`、`r64_postflash/`；候选归档对应release目录；汇总在`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`。

## 2026-12-03 阶梯方向修正与R66/R67同方向响应

- **R65配置错误及现场状态**：R65原构建把1506µs基准按旧逻辑解释为向1500µs回走；它实际发了反向桥输出，非计划的同方向累计测试。动作后active=0、duty=0，filtered方向位移未确认；不纳入R01灵敏度结果。根因是测试器只支持“高于1500就回中、低于1500就远离中位”的隐含方向规则，不能在已消隙的一侧继续累计。
- **诊断工具修正**：仅对显式arm的endpoint-hold staircase新增`--r01-staircase-direction increasing|decreasing`，保留默认`toward-center`旧行为；停止动作所用的预期反馈方向也按同一配置计算。endpoint-hold阶梯允许1–3µs小范围，且只对1–3µs显式诊断开放220‰上限；产品默认控制未改。修改`Makefile`、`src/app_entry.c`、`tools/build_v10_ubuntu.py`。
- **R65方向显式版**：Ubuntu构建通过，明确`increasing`方向、1506→1509µs、累计+1µs×3、endpoint hold、反刹2ms。下载前R65整片SHA=`dcfb6ae073535e19ea7191f57a733452e0011137f012e730bb0f822f51ce8ba2`；under-reset后整片SHA=`1d4c5a69d7013c7b3520e87b2acf0a8f680d96e8784169c885f4310a941b2cf5`，18,948B应用匹配BIN、尾384B保持、core Running。一次端点保持结果6，滤波净变化约+1 ADC、raw约+3；未满足3-count稳定运动，不能通过。
- **R66累计确认运动**：改为累计+1µs×3、基准1509→1512µs、显式increasing、stop-on-motion每个新鲜滤波样本要求同向≥1 ADC并连续3次确认；占空220‰、位置保护±220 ADC、反刹诊断2ms。R65方向显式版整片=`1d4c5a69d7013c7b3520e87b2acf0a8f680d96e8784169c885f4310a941b2cf5`；R66 under-reset后整片=`5962597e6d956d088db3d3b994af317f91806f7ff3dc5d4dafd25e10c1592eb7`，应用匹配、尾384B保持。基线filtered 2363–2364；触发后stage3/result8，3次方向确认，正桥283 tick、反桥0。停稳12帧filtered=2370–2373，净变化约+6至+10 ADC；active=0、duty=0。
- **R67直接+3µs**：同方向基准1509→1512µs单次命令，其他保护/2ms诊断反刹相同。R66整片备份=`5962597e6d956d088db3d3b994af317f91806f7ff3dc5d4dafd25e10c1592eb7`；R67 under-reset后整片=`50aa060e474269a5bab3c7de99bddef0e6c98275a70291a20cdb84efa46c0d3b`，19,068B应用匹配、尾384B保持。动作期滤波确认位移+6、raw峰值+15；正桥382 tick、反刹72 tick；停稳12帧反馈约2377–2379，较动作前约+2至+5 ADC，active=0、duty=0。
- **当前结论和接续**：同方向相邻位置下，R66累计+3µs停稳约+6至+10，R67直接+3µs停稳约+2至+5 ADC；二者均证实该方向有动作，终点差仍明显且起点不是同一反馈值，不能验收累计/单次等效。R65错误方向测试已排除；当前板R67、core Running、active=0、duty=0。下一步先对比动作期确认阈值、raw与filtered停后漂移、R66/R67桥计数和实际目标误差，找出差距来自滤波/制动/终点容差哪一环，再做同一已消隙起点成对测试；R01整体未通过。证据与完整读回位于`build/board_readback/20261203_r65dirplus_before_r66/`、`r66_postflash/`、`r66_before_r67/`、`r67_postflash/`和对应候选release。

日期：2026-11-10  
对象：已下载的 `P50 V10.5` LCDM 开发板固件及未下载的 `V10.6 candidate07` 源码  
结论：**R01 未完成。已修正一个过冲 HOLD 重置静态修正计数的软件缺陷；1–2 µs 微步响应、真实端点、角度、方向和失联/恢复仍需实测。**

> **下次接续提醒：先提醒用户完成 R01 仿真板实测。** candidate07 已构建但未下载；P50 可切到 `INTPWM` 自动执行 1000/2000 µs 行程并读取偏移；无需外部 PWM 源。该现成行程不能验证 1–3 µs 微步，我需要先加入内部微步序列；本次 Ubuntu 未检测到 DAPLink，探针接入后再按既定 SWD 流程继续。

## 需求

- PWM 500–2500 µs，1500 µs 中立；规格书标称 1000–2000 µs 对应 90°，500–2500 µs 约 180°。
- 产品目标要求 1–3 µs 命令变化能被有效响应，不能仅显示目标变化而没有机械响应；验证方向、失联和端点。
- 当前下载的是 TSSOP20 开发板配置：代码定义 PA3 为 PWM 输入、PA4 为电位器 ADC。最终 SOP8 板的预期 PA4 输入、PA3 反馈与此不同，须另行核实最终电路和固件，不能把本次开发板结果当成 SOP8 验收。

## 已完成的核对

| 项目 | 方法与结果 | 边界 |
|---|---|---|
| 板上固件身份 | 通过 Ubuntu + DAPLink attach 读取整片 20 KB；应用仍与 V10.5 发布 BIN 一致，核心 Running。 | 只证明身份和运行状态。 |
| 源码映射 | 从与板上构建哈希一致的 `app_entry.c` 提取实际 LCDM 映射、锁存函数及 HOLD 条件编译主机测试，27 个检查项结果符合源码预期。 | 这些是源码级检查；其中 HOLD 检查**确认了缺陷**，不是灵敏度通过。 |
| 输入捕获逻辑 | 原始 `src/pwm_input.c` 与模拟 1 MHz 捕获定时器编译，38 项检查通过：包括 500/1000/1500/1501/1502/1503/2000/2500 µs、计数器回绕及 100/101 ms 失联边界。 | GPIO、定时器边沿和时钟均为模拟；不能证明实体硬件的测宽精度或机械动作。 |
| 实板外部输入 | 35 秒内采集 346 次；外部源标志为 0、输入有效；输入边沿计数增加 3500、有效脉冲计数增加 1750，按 MCU 时间约 50.03 Hz。312 帧同时满足序号与误差一致性，目标值均符合当时的 LCDM 映射。 | 本段主要停留在 1501–1504 µs，不能代替端点扫描和受控微步测试。 |
| 捕获波动 | 这 35 秒的 SWD 抽样中，原始捕获值为 1501–1504 µs。 | 不能仅凭板上值判断波动来自信号源、接线、时钟或捕获；没有独立基准。 |
| 第二段实板采样 | 50 秒采集 489 次，输入有效、约 50.06 Hz；430 帧序号及误差一致，目标均与 LCDM 映射一致。原始脉宽仍为 1501–1504 µs，输出为 HOLD、duty=0。 | 这段没有采到预期的受控 1000/2000 µs 变化；采样不足以验证毫秒级 H 桥波形。 |
| 19:16–19:18 补充只读检查 | 15 秒读取板上事件环，30 次双读一致但没有采到新事件；随后 10 秒采到 49 个状态样本，其中 46 帧序号及误差一致，输入约 50 Hz、抽样脉宽 1502–1504 µs，采样时为 HOLD。 | 环形历史内容早于本次采集；状态变量与曲线帧分开读取，且采样不足以证明没有瞬时驱动。没有受控微步或实际转角测量。 |
| V10.6 默认参数 | 从实际参数实现提取代码并模拟 Flash：9/9 项通过。无有效保存值时默认 PWM 端点为 500/2500 µs；有 CRC 有效的旧 900/2100 标定时保留旧值。 | 未下载；保留旧标定不等于旧设备已具备完整行程。 |
| V10.6 通用路径映射 | 编译实际通用控制代码及桩：7/7 项通过，包括 500/1000/1500/2000/2500 µs 的目标计算和旧标定。 | 通用默认机械目标为 600–3495 ADC，与 LCDM 的 310–3785 ADC 名义坐标不同；均未实测校准。 |
| V10.6 接脚配置 | 实际 `board.h` 与输入捕获代码在定时器/GPIO 模拟中验证开发板和 SOP8 默认配置及各自覆盖配置，四组各 46/46 项通过。 | 开发板 PA3/TIM1_CH1 为 PWM、PA4 为 ADC；SOP8 配置为物理 PA4/PA10 复用脚上的 PA10/TIM1_CH3 输入、PA3 ADC。尚未接最终板实测。 |
| V10.6 Ubuntu 构建 | candidate06 历史构建及 candidate07 本次 LCDM 构建均通过；candidate07 text=18280、data=576、BIN=18856 B，应用区剩余 1240 B。链接脚本保留至少 1536 B 栈，静态 data+bss=1536 B。 | 未下载候选；SOP8 通用配置与最终板实测另行验收。 |

本次曲线中的 `raw_adc` 是 `ADC_Feedback_ReadRaw()` 的多次转换聚合值（默认四次去掉极值后平均），并非单次原始转换；R02 的滤波、VDD 和反馈验证细节见 `docs/r02_validation_20261110.md`。

源码映射得到下列**目标坐标**，不是电位器电压或机械角度的实测值：

| 输入 µs | 目标 mV（名义） | 目标 ADC（名义 3.3 V） | 验证范围 |
|---:|---:|---:|---|
| 500 | 250 | 310 | 源码级测试 |
| 1000 | 950 | 1179 | 源码级测试 |
| 1500 | 1650 | 2048 | 源码级测试；实板近中位数据与映射自洽 |
| 2000 | 2350 | 2916 | 源码级测试；一次大步进采样存在序号竞争，不能作为严格验收 |
| 2500 | 3050 | 3785 | 源码级测试 |

## 已确认并修正的软件缺陷（未下载）

对 V10.5 实际 LCDM 控制源码抽取 HOLD 判定与 `lcdm_servo_enter_hold()`，以 `overshoot=100`、`abs_error=100`、零速度连续运行 32 轮：原代码 32/32 轮均重新进入 HOLD，静态修正计数始终为 0。候选源码对过冲 HOLD 分支保留该计数，并在达到 8 次静态偏差确认后允许静态修正继续。相同窄场景回归由 32 次 HOLD 改为 7 次 HOLD、随后 25 轮可越过 HOLD，计数到 8。

该修正仅覆盖上述源码控制流场景，不代表该路径曾在实板发生，也不代表 1–2 µs 命令已经能造成可测机械动作。完整源码、生成的测试片段和结果见 `firmware/evidence/r01_overshoot_hold_fix_20261110/`；candidate07 已在 Ubuntu 成功完成 LCDM 完整构建，BIN 18,856 字节；应用 Flash 余量 1,240 字节。链接脚本断言保留至少 1,536 字节栈，RAM map 为静态 data 576 + bss 960 字节并预留该栈。固件未下载。

## 仍未解决的 R01 项

按当前默认映射，1500 → 1501 µs 的目标只改变 1 ADC，1500 → 1502 µs 改变 3 ADC。稳定无速度时，代码将小于 3 µs 的输入变化视为不重启运动，且误差在 16 ADC HOLD 带内时立即进入 HOLD；`HBridge_Brake()` 在当前实现中实际为 coast。因此这些理想条件下的小步不会产生持续纠偏输出。

这说明 R01 的微小指令响应不能判通过。实板原始捕获波动与目标灵敏度同量级，必须在可复现的输入变化和噪声条件下设计/验证修正；直接对每个 1 µs 抖动驱动马达可能重复造成往返抖动，不能把目标 ADC 改变当作机械响应通过。

离线参考：对上述 50 秒数据按每 10 个 SWD 抽样组成相邻窗口（每窗约 1 秒），比较两窗平均值。阈值设为 0.5 µs 时，470 组重叠窗口中约 10.9% 出现表观变化；若对后窗人为加/减 1 µs，约 97.4% 的窗口达到相应方向阈值。阈值改为 0.75 µs 时，表观变化约 0.2%，人工加/减 1 µs 分别约 78.3%/81.1%。这些是同一段轨迹上**重叠窗口的描述性比例**，信号源没有独立基准，表观变化不一定是误报；合成偏移不是实际微步，不能据此设定量产阈值或宣称响应通过。算法和结果见 `firmware/evidence/r01_microstep_20261110/`。

SOP8 复用选择依据[普冉 PY32F002A 数据手册](https://www.puyasemi.com/download_path/%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C/MCU%20%E5%BE%AE%E5%A4%84%E7%90%86%E5%99%A8/PY32F002A_Datasheet_V0.2.pdf)及 [PY32F002A 参考手册](https://www.puyasemi.com/download_path/%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C/MCU%20%E5%BE%AE%E5%A4%84%E7%90%86%E5%99%A8/PY32F002A_Reference_Manual_V1.0.pdf)；具体 PCB 接线、电平与捕获精度仍须实测。

## 尚需完成

1. 在受控信号源下采集 1000、1500、2000 µs 的稳定输入，确认真实目标、反馈和方向；确认机械行程后再测 500/2500 µs。
2. 记录 1500 µs 附近正、反 1/2/3 µs 的输入基准、板上捕获值、目标、输出及实际位移，区分源波动和测宽波动。
3. 修正小命令被 HOLD 吞掉的问题，同时用静止噪声与真实微步回归测试防止抖动；当前过冲 HOLD 计数修复不等于微步缺口已修正。完成离板回归及完整构建后，依项目下载门槛决定是否上板。
4. 实测输入失联及恢复；测量 90°/180° 行程和方向。当前硬件和测试条件不足以认定这几项通过。

## 2026-11-15 源码门控与验证脚本校正

- 本轮 R11 把 LCDM 与通用控制路径的 HOLD 稳定确认改为基于 HAL tick 的连续时间门控；完整测试结果和范围见 `docs/r11_validation_20261111.md`。R01 源码测试据此更新 HOLD 分支抽取，+1/+2µs 在门控未满足时不进入 HOLD，门控满足后可以进入；+3µs仍走运动分支。
- 第一次复跑 R01 时出现 8 个断言失败。查明 6 项映射断言及 2 项范围断言仍使用旧期望（旧 500–2500µs 范围/旧映射），而当前生产 `app_entry.c` 参数已是 600–2400µs，电压目标 250/1650/3050mV；这是验证脚本过期，不是本轮固件回归失败。脚本已按生产函数实际整数舍入结果更新，结果为 29/29 通过，生成证据在 `firmware/evidence/r01_source_after_hold_gate_20261115_r3/`。
- 当前源码名义映射 600/1500/2400µs→250/1650/3050mV→310/2048/3785 ADC；500µs 与 2500µs会分别被映射夹到低/高目标，但被范围状态标记为越界。较早表格中的 500/1500/2500µs作为历史候选/规格映射，不代表当前工作区的输入有效范围。
- 此次 29/29 只证明生产映射、有效范围、输入锁存及稳定时间 HOLD 分支与当前源码一致；不证明 MCU 捕获、闭环输出、方向/角度或 1–3µs 实际机械响应。R01仍未通过，板上方向确认前不触发电机动作。
- 同轮复跑PWM输入捕获四种开发板/SOP8默认及覆盖配置各46/46；Flash参数默认/有效旧标定保留9/9；当前HOLD/过冲计时源不变量检查5/5。报告分别在`firmware/evidence/r01_pwm_capture_20261115_rerun/`、`firmware/evidence/r01_params_20261115_rerun/`和`firmware/evidence/r01_hold_latch_20261115_rerun_r2/`。旧 HOLD harness 因依赖已删除的代码片段报错，现已改为检查真实时间确认和偏移计时器保留不变量；上述结果不含真实硬件测宽/运动。

## 2026-11-16 方向结论澄清

- 用户指出：项目此前已对 PWM 命令方向、电位器反馈方向和马达方向形成明确结论；不能因为最近一次采集未重复捕获到有效位移，就把基础方向链路重新标为“未知”。此前助手将“既有方向结论”与“最新候选小步动作缺少同步/重复性证据”混为一谈，表述错误，现予更正。
- 已有记录可交叉对应：PWM脉宽增大时软件目标ADC增大；用户手动转轴记录顺时针至高端时raw约3835、逆时针至低端约276–281；TSSOP20正signed-duty输出CP2(PA6)+NG2(PB0)，负signed-duty输出CP1(PA1)+NG1(PA2)。马达物理转向的既有定论按用户确认沿用，不再作为重复测试的前置条件。
- R01尚未通过的剩余事项应表述为：当前候选下小幅命令是否产生可重复的真实位移、命令/反馈/输出是否同步捕获、`DIR_ALARM`是否被噪声误触发，以及1–3µs响应的量化结果。先前一次DIR_ALARM或无位移证据不能推翻已有方向定论；它们说明候选行为和采集结果需要修正/复核。
- 下载动作固件不再以“重新确认基础方向”为阻塞项。仍需当前源码的同版构建、既定Flash备份/under-reset/写后读回流程；动作测试沿既定中位、小幅、限幅步骤推进，端点最后处理。

## 2026-11-12 仿真器继续验证

- 下载前和测试后均将仿真器恢复并读回 `P50 V10.5`；整片 20 KB SHA256 为 `2b8eb8be6240a0a246907a35df5cad8f84e64cff6e5c8b9668db64a8f8c79a34`，与测试前备份一致。
- 一轮 V10.6SIMB1 内部测试镜像构建成功并曾下载启动。SWD 共采 311 帧/40.124 秒，但该镜像持续报告 ADC_LOST、signed duty=0，曲线帧未发布；因此没有有效微步或位移结果。测试序列还包含 500/2500 µs 阶段，**按 2026-11-12 用户安全要求不得重复**；最大/最小脉宽测试必须留到最后，并从安全中间值小步递增/递减，观察电位器反馈；反馈不再变化时立即回退。
- 后续只读基线：42 帧/5.134 秒，输入 1502–1504 µs，raw ADC 2102–2106，目标 2051–2055、反馈 2103–2104、误差 −53 至 −48，状态 HOLD，duty=0；帧序号和误差字段 42/42 自洽。它确认 ADC 基线可读，但没有执行运动。
- 按用户要求改用 center-only `V10.6SIMB2` 小幅测试：每 250ms 增加 1µs，1503→1543→1503µs，最大 signed duty 160/1000；没有运行端点或大幅行程。SWD 采 170 帧/27.08 秒，但采集启动时脉宽已到 1536µs，缺少前段记录。采到的目标 2052–2122、反馈 2039–2046、误差 +11 至 +82；状态 DRIVE/HOLD，duty 0–160。诊断结束并恢复 V10.5 后，27 帧只读数据为输入 1501–1503、raw ADC 2039–2042、目标 2049–2055、反馈 2040–2041、误差 +9 至 +14、HOLD、duty=0。
- 与测试前反馈 2103–2104 ADC 相比，恢复后反馈约低 63 ADC。由于采集启动时命令已到 1536µs，起始命令到反馈变化的阶段没有记录，不能据此判定方向。已采部分中，正误差时 duty 达 160 上限而反馈基本不变；没有角度基准，不能换算实际角度。**在补齐起始同步证据前不再触发运动**。
- 原始采集及摘要：`firmware/evidence/simulator_batch_20261112_v10.6simb1/`、`firmware/evidence/adc_light_probe_20261112/`。全片读回、失败下载日志和恢复记录在 `build/board_readback/20261112_*`。

**结论仍为未通过**：已得到一次受限小步命令及 ADC/位置遥测，但命令到反馈变化的起始阶段漏采，实际方向和角度未确认；R01 不能通过。板当前已恢复 V10.5 并核实 Running。端点扫测暂缓，必须补齐方向证据后再按用户要求逐步靠近并及时回退。

板上数据和 V10.5 源码级测试输出：`firmware/releases/v10.5/r01_validation_20261110/`。candidate06 历史检查：`firmware/candidates/v10.6_r01_r03_candidate06/`；candidate07 源码、Ubuntu 构建物和日志：`firmware/candidates/v10.6_r01_r03_candidate07/`；本次源码回归：`firmware/evidence/r01_overshoot_hold_fix_20261110/`。固件未下载，微步缺陷仍在。

19:16 事件环只读检查及 19:18 HOLD 采样分别归档于 `firmware/evidence/r01_ring_20261110_1916/` 和 `firmware/evidence/r01_hold_20261110_1918/`；均无输入调节、控制写入或 Flash 下载。

## 2026-11-13 采集同步准备（离板）

- 新的 V10.6SIMB2 小步诊断构建在序列开始前保持1503µs中位命令30秒；后续仍是每250ms增加1µs、1503→1543→1503µs、signed duty≤160/1000，不含端点或大幅运动。候选 manifest/哈希见 `build/releases/V10.6SIMB2_r03_sync_20261113/`，仅构建、未下载。
- `tools/monitor_r01_swd.py` 只读 attach 后立即写首条采样，默认采集时间70秒，以覆盖30秒预留及约21秒序列，并容纳连接耗时。新增 `--expect-center-sweep`：要求选定 ELF 含 `P50 V10.6SIMB2`、首帧为1503µs、记录到上行峰值及回到1504µs以内，否则保存证据并返回失败。Python语法和帮助解析通过；尚未实机确认 DAPLink attach 延迟和首帧实际早于扫动。
- H桥源码映射核对：LCDM正 duty 驱动 TSSOP20 调试构建的 PA6/PB0 输出；负 duty 驱动 PA1/PA2。此为 MCU 输出组合，不能推断仿真板走线、电机转向或反馈极性；方向仍需先只读核对接线/板卡资料，再做安全的小幅实测。
- 交叉核对 `src/hbridge.c`、`inc/board.h` 与 `docs/servo_program_design_summary.md` / `docs/io_connection_table.md` 后，输出网名关系已确定：TSSOP20正 duty=CP2(PA6)+NG2(PB0)，负 duty=CP1(PA1)+NG1(PA2)；按项目 H 桥表分别是左上P-MOS到右下N-MOS，以及右上P-MOS到左下N-MOS，电机端电流方向相反。最终 SOP8 对应将 CP2/NG2 放在 PA13/PA14。**这只确认电气网表与软件逻辑，不确认板上实际焊接、马达线定义、电机转动方向或电位器角度符号。**工作区没有 `servo-20201008.pdf`/PCB 源文件可供独立检查，现有设计总结也要求限流空载上板验证。
- 新增生产 RX ring helper 测试171/171、observer helper 16/16；构建及清单已存档。**R01/R03仍不通过**，因没有新的板上微步、真实位移/方向和加速度/制动数据。板上最新确认版本仍为V10.5，未进行本次下载或电机动作。

## 2026-11-14 无驱动同步验证

- DAPLink 识别，下载前整片读取为 V10.5，SHA256 `2b8eb8be6240a0a246907a35df5cad8f84e64cff6e5c8b9668db64a8f8c79a34`。初始外部 PWM 边沿为零，控制循环运行，ADC 约2028、软件 duty=0。
- 构建并以2MHz under-reset下载 `V10.6SIMB2C`：强制 H 桥 coast，内部中位慢扫仍运行；写后整片读回应用18572字节逐字节匹配，末尾384字节与下载前一致，当前 Running，整片 SHA256 `247c6af4119fffd4c15b7c779ddac0b47b77d6f5108cb4a7cd9689a999bc866e`。构建 BIN SHA256 `340c730de4254842191091369e1e7bc3124f1bad130d7cf165df811adbd65e1d`。
- 70秒监控首帧1503µs，完整上升至1543µs并回到1503µs，同步判定通过。419帧中373帧序号和误差均一致；这373帧原始ADC 2026–2031，反馈2027–2030。软件曲线中的 duty 是控制器请求值，强制 coast 模式下不能解释成实际输出；之后只读 H 桥状态 duty=0、coast。尚无外部仪器验证电平。
- 证据 `build/board_readback/20261114_pretest_read/`、`20261114_simb2c_flash.log`、`20261114_simb2c_capture.csv`、`20261114_simb2c_after/`；当前板为强制coast诊断固件，并非 V10.5。同步门槛通过，物理方向/安全小步和实机 R01 仍未通过；端点留至最后。
- 另行静态监控60秒：360帧中311帧一致，raw ADC 2027–2030、feedback 2027–2029，仅见小幅噪声，未观察到可判别的人工转动；不能推断实际方向。证据 `build/board_readback/20261114_manual_direction.csv`。
- 用户手动转轴实测：顺时针至其报告的高端时raw ADC约3835，逆时针至其报告低端约276–281；顺时针小幅回退约436，随后回到中位附近约1947。对应方向仅为手动轴角与ADC的关系，PWM 500/2500µs映射及马达通电转向尚未确认。实测期间SIMB2C强制coast，无马达驱动。证据 `build/board_readback/20261114_manual_direction_live.csv`、`20261114_retreat_live.csv`、`20261114_center_manual_live.csv`。前一个采集运行中仅给监控脚本加入行flush，报告中的脚本哈希在运行结束时读取，指向修改后文件；运行内实际执行的是同步采集时的旧脚本，原始CSV保留。
- 回中后只读 GPIO：PA1/PA2/PA6 及 PB0 的 IDR 与 ODR 对应位均为0，H桥软件 duty=0/state=coast，核心 Running；这是单次 MCU 引脚快照，不替代示波器测量。

## 2026-11-14 硬件限时方向探测

- TIM1 OPM内部无输出测试通过；PB0单脚、其余三脚保持低的慢速测试：起初CC2NP极性错误使PB0在起动前为高，保护逻辑中止并恢复；按手册只使能互补输出时不反转修正后，单次输出低→高→低通过，8%同比例慢速检查也通过。PB0/GPIO及定时器寄存器恢复；无示波器微秒波形。RCR=9 与OPM组合实测在第一个周期停止（而非预期十周期），连续模式RCR正常，禁止依赖该组合生成多周期。证据 `build/board_readback/20261114_tim1_*`。
- 新诊断版V10.6SIMB2P默认禁止普通驱动、上电不自动动作；15种生产H桥代码离板场景通过。备份后2MHz under-reset下载，19276字节应用与BIN逐字节一致，尾384字节保留，整片SHA256 `0d12111031190233a281b82670588a50208245bb7e9acb7748fd8ac040ff0e38`。
- 核对固件、GPIO及稳定中位ADC后发起一次80µs定时请求：固件状态2、最终四脚输入低、TIM1时钟关闭；请求前ADC 1945–1948、中位数1947，后1946–1951、中位数1947。没有超出噪声的可确认位移；SWD不能独立测出80µs实际波形，因此不能证明马达方向或认定R01通过。证据 `build/board_readback/20261114_direction_probe_80us.csv`及同名JSON。
- 120µs候选：源码两档各16个离板场景通过（含无请求、错误请求、ADC/引脚/时钟/稳定条件拒绝、异常取消和计时标志故障），构建保留1536字节栈；此前加入独立状态变量一度导致RAM溢出8字节，移除后恢复构建，未降低栈门槛。应用19292字节读回一致、保留区一致；单次请求status=2（比较及更新标志均满足），前/后ADC中位数均1948，未见可确认位移。
- 160µs候选：16个场景通过，161µs编译被上限拒绝；单脚16%慢速比例测试通过。DAPLink曾在连接阶段返回空响应，随后只读恢复，重试单脚测试通过。整片备份后under-reset下载，应用19292字节与BIN一致，尾384字节未变；请求status=2，前后ADC中位数均1933，未见该次请求引起的可确认位移。最终PA1/PA2/PA6及PB0 IDR为0、PB0 GPIO输出、H桥软件duty=0/coast、TIM1时钟关闭、Running。
- 异常待查：120µs请求后ADC约1948，160µs固件复位后、请求前已为1933，相差约−15 ADC；此间没有连续采样，不能判断是机械位置、ADC/VDD或上电瞬态。暂停进一步驱动，等待确认期间是否触碰机械件，并继续只读核查；不得将变化归因于160µs请求。当前板为V10.6SIMB2P160，整片SHA256 `47323e06d7c6f66b916ead779a2eb044c1f9f594d378118e7273369604734a1e`。证据 `build/board_readback/20261114_direction_probe_120us.csv`、`20261114_direction_probe_160us.csv`及同名JSON。
- 用户明确表示120µs版切换至160µs版期间没有触碰或转动机构。按证据时间线：10:39:51 120µs采集结束中位数1948；10:40:36–41只读仍约1947；10:40:58完成PB0单脚16%慢速比例测试（其余三脚采样为低）；10:41:08备份Flash；10:41:35下载复位；10:42后160µs请求前ADC约1933。单脚测试后至复位后的缺口没有ADC连续记录，不能区分单脚测试、供电/ADC、复位引脚瞬态或机械响应。用户未触碰。随后60秒只读281个一致帧，raw ADC 1933–1936，反馈1932–1935，稳定。无示波器/电压基准时无法定位原因。
- 源码审查发现原诊断启动在HBridge_Init之前有200ms调试窗口和ADC初始化；这只是潜在复位风险，不能认定为本次变化原因。新离板候选在HAL_Init后尽早初始化coast、配置输出模式前预载低电平，仍不能保证MCU开始执行前的外部引脚状态。17个host场景在80/120/160µs三档通过，R01 HOLD窄场景和R08 slew回归通过；独立版本 `build/releases/V10.6SIMB2P160E_EARLY_20261114/`，BIN 19300B SHA256 `5a01e2f66b1657239ab1ca42251d7d96ef6de391be954f2acdea89efb10b9014`，未下载。
- 启动顺序补充：真实 `Board_Init` 片段离板核对在HAL初始化后、时钟/电位器/200ms等待前调用 `HBridge_Init`，并验证 GPIO 配置输出前预载低电平；最新 E 版manifest源码哈希一致。当前板未重置或下载E版。待确认工具：开发板PA4反馈与VDD的可溯源电压、复位期间H桥双路逻辑电平或独立位置观测；若无法提供，需在机械/电机供电安全隔离后才能进一步做复位对比。

### 本轮文件修改索引

- `src/hbridge.c`、`inc/hbridge.h`：强制 coast、诊断请求门槛、TIM1 单脉冲、异常中止及 GPIO 输出前预载低电平。`src/board.c`：仅在方向诊断构建中提早初始化 H 桥。`src/app_entry.c`：接入诊断服务并区分固件标识。E 版仅离板构建，未下载；复位前外部电平无法单凭源码保证。
- `Makefile`、`tools/build_v10_ubuntu.py`：显式控制诊断构建开关、脉冲宽度上限和产物 manifest；方向探测必须同时启用内部诊断和强制 coast。
- `tools/monitor_r01_swd.py`：每帧立即落盘，脚本哈希在启动时记录。`tools/verify_tim1_oneshot_swd.py`：在匹配的强制 coast 镜像上核对 TIM1，并在仅 PB0 输出时核查另外三脚；极性首测失败和重复计数失败均保留证据。`tools/capture_direction_probe_swd.py`：完整应用核对、稳定位置及引脚门槛后发出一次请求并记录。
- `tools/r01_host_sim/test_direction_probe.c` 和 `tools/r01_host_sim/probe_stubs/`：对实际 H 桥代码运行拒绝、限时配置、完成、取消、不可重复触发和启动预载等 17 类离板场景；80/120/160µs 各通过。工具和模拟不能替代微秒级实测波形。

## 2026-11-14 VDD同步候选部署与状态

- 下载前 Ubuntu-local 100kHz attach 全片读取确认仍为 `P50 V10.6SIMB2P160`，20,480B SHA256=`47323e06d7c6f66b916ead779a2eb044c1f9f594d378118e7273369604734a1e`。新版 P160F VDD诊断镜像用2MHz under-reset写入；写后20,480B读回应用与19,424B BIN逐字节一致，尾384B保持不变，核心Running。写后整片SHA256=`18d449abfcdf7f0345ac15b9e6b3b1fb3977c36324fc4d21e04f60f831fdd8f2`。
- 固件启动强制H桥coast，无自动运动；在45秒静止监测后按中心稳定、GPIO低、软件duty=0等条件发出一次160µs请求。诊断状态2，ADC中位数前后1937，VDD预采3230–3243mV、后采3237–3245mV；最终GPIO低、TIM1关闭、核心Running。实际脉冲宽度仍需示波器验证；此次不能证明马达方向或实际机械位移，R01未通过。
- CSV/JSON及方法边界见 `firmware/evidence/direction_vdd_p160_20261114.csv`、`.json`；VDD静止相关性见 `firmware/evidence/vdd_sync_static_20261114.csv`。当前板状态以本节为准，早前“板上P160并暂停”的条目为下载前历史记录。

## 2026-11-14 P160G只读复核

- 为排查跨复位约15 ADC基线变化及VDD读数可靠性，构建并下载 `P50 V10.6SIMB2P160G`。相对F版增加启用VREFINT后15µs等待（HAL原路径未提供该启动等待；PY32F002A手册给出的最大启动时间为15µs）。G版仍强制coast，不会上电自动动作。
- 2MHz under-reset写入前核对F版整片SHA256=`18d449abfcdf7f0345ac15b9e6b3b1fb3977c36324fc4d21e04f60f831fdd8f2`；写后整片20,480B SHA256=`561a80cabe2962019eb15b534ffb2178c547fcc8415b2d0fdbaa4f2356ca2882`，应用与19,516B BIN逐字节匹配、尾384B未变，核心Running。BIN SHA256=`ea62a76b2a9c13bac5d9463370823623a7ac9bff571d654231910ed18cb5af4a`；manifest `build/releases/V10.6SIMB2P160G_VREFSETTLE_20261114/manifest.json`。
- G版静止监测24秒、129帧：同一SWD数据块中的live raw ADC为1935–1942、均值1937.28；VDD估值3224–3256mV、均值3248.43mV，Pearson相关约+0.147。按`raw×VDD/3300`归一会产生约22.5 count的跨度，因此只作诊断，未送入闭环。与F版结果合看，目前没有证据支持应用VDD补偿系数；也没有复现P120→P160约15 count变化，原因仍未知。
- 证据：`firmware/evidence/vdd_sync_static_g_20261114.csv`（SHA256=`c41c1f7c0e4465b9c66135534b5675423448bd3018463c4f15ca07783665eb78`）及同名JSON。**完成此段时板为P160G、force coast；之后已由P160H替换。R01仍未实机通过。**当时停止驱动并转做同步采样/只读检查。

## 2026-11-14 P160H只读配对采集

- 在G版基础上修正版本标识并加入位置ADC完成tick，构建 `V10.6SIMB2P160H_PAIRTIME_TAG_20261114`。下载前备份为临时H版，随后用2MHz under-reset再次写入明确标识H的镜像；写后整片读回应用与19,532B BIN一致，尾384B一致，核心Running。写后整片SHA256=`0ca98f1879864bf0dddf70ee1ea5dc5c4ecf4900952f876087e919d329f4cc83`；manifest及构建哈希见 `build/releases/V10.6SIMB2P160H_PAIRTIME_TAG_20261114/manifest.json`。
- 只读监控8秒43帧：PWM输入保持1503µs、没有扫动，核心前后均Running。软件曲线duty请求值为160，但该镜像强制H桥coast，因此不代表实际输出。没有单脉冲请求，没有观察到确认的机构位移；本次只验证固件状态和遥测读取。
- 结论：下载、运行、全片读回和配对时间戳遥测均通过；**R01仍未通过**，因为没有实际微步响应、马达方向/角度或物理波形证据。当前板为P160H force-coast，无脉冲请求；不得将此候选描述为产品验收固件。

## 2026-11-15 TSSOP20小步测试启动安全审查

- H版8秒只读数据中，输入一直1503µs，目标ADC恒为2052；反馈1941–1948，误差104–111。软件控制状态显示DRIVE、请求duty=160，但H版编译为force-coast，实际桥保持关闭。因此该数据不能表述为“无驱动时duty为0”。
- `lcdm_runtime_pwm_test_sample()` 现有内部测试先保持1503µs 30秒，再用10秒由1503逐步升到1543µs并返回。测试输出上限160不消除启动时104–111 ADC静态误差；若仅关闭force-coast，固件会在中心等待阶段就请求驱动，不能直接用于下一次实机小步测试。
- 按当前TSSOP20默认标定（500/1500/2500µs映射250/1650/3050mV，VDD名义3300mV）由生产映射函数整数运算可算得1503µs→2052 ADC、1504µs→2055、1505µs→2056、1506µs→2057；即1/2/3µs步进对应+3/+4/+5 count。HOLD释放默认16 count、可调最小6 count，而1–2µs变化不重启运动相位（当前判据`pulse_delta >= 3`）。因此微步变化容易仍处于HOLD带；这是源码行为分析，不是实机运动结果。
- 输入稳定带的实际默认来自运行参数表第3项 `Bd=0µs`，所以内部生成的精确1µs变化不会被稳定带丢弃。真正的窄步瓶颈在运动状态：1–2µs只更新目标，不设`command_step`；若目标误差仍在HOLD释放带内，快环会重新进入HOLD并返回。3µs虽会触发一次运动相位重启，但其目标变化约5 ADC仍低于HOLD带，持续纠偏是否发生尚无实板证据。下一版需为保持中的1–3µs目标偏移增加持续、受限的纠偏通路，并给定低占空/时间上限；不能用单周期输出认定灵敏度通过。
- 下一版主动测试固件必须先以实时反馈建立中位基线/验证静止稳定，再让目标只相对该基线作小幅偏移，并确认零偏期间输出被禁止；先做单方向1–3µs小步、立即回中、低占空上限和超时coast。方向映射/角度需同步看H桥物理输出和ADC反馈。该测试固件尚未构建或下载，本阶段不触发电机。
- 本次为TSSOP20源码审查；H版仍运行、force-coast，Flash未改。实测需要用户回来并确认转臂周围无阻挡；当前没有要求用户操作的事项。

## 2026-11-15 P20中心/端点标定入口修复（仅源码）

- 用户确认机械绝对中位暂不作为前置条件；中心可用偏移值校准，低/高端也允许分别校准，不要求左右对称。此原则适用于当前TSSOP20验证。
- 用户补充：正常使用不会到达机械两端。Lo/Hi代表受控的使用行程映射点，可设在机械端点以内；不能为校准而把机构推到物理极限，也不假定对称行程。
- 用户进一步指定：此前端点参数按500–2500µs假设，实际常用范围采用600–2400µs，给机构两端留余量。已将TSSOP20 LCDM标定页InL/InH默认值和可调界限改为600/2400µs；映射函数异常回退值也设为600/2400µs。1500µs仍为独立中立点，低/高中间映射分段不强制对称。
- 审查发现 `s_lcdm_cal_params[]` 已定义 Lo/Md/Hi/InL/InH 且控制映射读取它们，但 `LCDM_PAGE_CAL` 未加入页面绘制、参数表分发及菜单触摸分发，P20此前不可达，标定值也无法通过运行界面调整。
- 修改 `src/app_entry.c`：接通P20 CAL菜单、五项参数显示与通用触摸增减编辑。Lo/Md/Hi可独立设定；现有映射会限制递增关系。当前这些值仍为RAM默认值，未实现掉电保存；尚未在LCD实机上验证触摸坐标及映射生效。
- 安全限制：此项记录时尚未构建；随后已构建并下载force-coast诊断版，完整过程见下方2026-11-15记录。标定入口未作LCD实机触摸验收，也未在可驱动状态下修改映射。
- VDD问题当前结论不变：监测通路及同帧/时间戳记录已修，静止数据不足以证实需要补偿；负载动态下的VDD波动尚未验证，补偿系数未启用。R02仍未通过。

## 2026-11-15 TSSOP20 force-coast标定候选和同步采集

- 初次Ubuntu构建因RAM静态占用超出栈保护约112B失败；减少诊断曲线环形缓存后，最终候选成功构建。候选 `build/releases/V10.6_CAL600_2400_COAST_R4_20261115/`，BIN 19,068B，SHA256=`1d97aed48e13f7cdef6f4f36c7ff7707213218f3f05ca1af2867f46337ff02f0`，ELF SHA256=`4c260cc5a45e8a8b7aa632d67eeb8f14999252e8715e6bfe1f17f30be662096b`。内部步进输入测试开启、H桥force-coast开启；任何自动输入扫动都不产生桥输出。缓冲缩至9帧以保留链接器要求的1536B栈余量。
- 下载前全片20,480B只读备份确认为H版，SHA256=`0ca98f1879864bf0dddf70ee1ea5dc5c4ecf4900952f876087e919d329f4cc83`。用户已授权仿真器自主调试，使用2MHz under-reset下载；后续去掉下载脚本的100k attach写入回退，避免under-reset失败后继续attach烧录。
- 下载后全片读回SHA256=`946e751d8653349df4a62498123571e3ea2d3eb10a5c8aa54b9262b67e59614e`；应用19,068B逐字节匹配BIN，尾384B与下载前一致（SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`），版本`P50 V10.6SIMB2C`，核心Running。最终读回及下载前备份分别在 `build/board_readback/20261115_cal600_2400_coast_final/` 与 `build/board_readback/20261115_precal_coast/`。
- 重启同一coast固件后只读采集70秒，392帧；首帧1503µs、最高1543µs、回中检查通过，核心始终Running。满足序号一致、误差一致、VDD/ADC配对年龄0–20ms的355帧中，raw ADC 2190–2270（中位2211）、VDD估算3186–3222mV（中位3211），VDD到ADC年龄0–19ms（中位8ms），Pearson(raw,VDD)=+0.021。证据 `firmware/evidence/r01_vdd_pair_coast_20261115/capture_full.csv`（SHA256=`44b9b7803e4536b68ccf678268f4659abeee646a96baad7a5bafe54d940a1009`）及同名JSON（SHA256=`bb511d6cc06b630629c3b601b15af78052b69be52fedd48f73a2a226ce6bf2d6`）。
- 本次证明了force-coast固件的内部小范围命令时序、配对遥测和写后完整性，不证明电机微步响应、H桥波形、屏幕P20触摸/标定生效或负载时VDD行为。软件状态duty=-160是控制请求值；编译强制coast，不能当成实际驱动。raw ADC相较前一批H版静态值明显不同，原因未知；不得将此差异归因于VDD或强行加补偿。
- 当前板状态：`V10.6SIMB2C` force-coast运行。R01实机运动响应仍未通过；R02负载VDD变化仍未验证。下一步先核实只读遥测和标定UI可见性，再制定零偏互锁的低占空测试，不触及600–2400µs以外的使用范围或机械端点。

## 2026-11-15 反馈基线锚定与微步诊断复核

- 在内部诊断构建加入启动位置偏置：首次输入必须在1500±50µs，否则输出保持coast并报告CAL；在中心范围内把当前反馈与映射目标差作为诊断偏置。自动序列由此前40µs扫动缩为1503→1504→1505→1506→1503µs，诊断动作最多34秒、duty绝对值不超过80/1000。序列与同步采集工具35秒门槛检查一致。
- 第一版 force-coast 监控224帧确认目标基线约贴近反馈、target随脉宽变为+1/+3/+5 ADC，但保持中的1µs偏移仍回到HOLD，duty为0；因此增加微步平台保持标志。第二版仍受速度估计/制动符号影响。第三版试验暴露反向报警被ADC噪声触发的问题，不能据此确认电机方向。
- 主动限幅候选BIN 18,864B，SHA256=`92294afe98b3290839e9583bbe9b9cd3d1de3f2810ba1b25144839ee68157362`，ELF SHA256=`65617a3d47d21d0cd6914af2903e6f93291b39df77d1285cc09643ff3020295e`。下载前板为 force-coast R3，完整备份见`build/board_readback/20261115_r01_anchor_coast_r3_after/`。主动版在预定中心微步序列中出现`DIR_ALARM`；90个有效采集样本中的记录duty均为0，局部反馈ADC变化落在既有噪声范围内，不能确认实际PWM输出、机械位移或方向。未重复动作、未扩大脉宽。
- 主动版随后以2MHz under-reset恢复到 force-coast R3。恢复后20KB Flash SHA256=`2d523920e4941e8754a432c46ac0e4f01eb1fc95f8b1aa60c7ee36fb0a6fc0ee`，18,768B应用与R3 BIN逐字节一致，尾384B保持（SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`），核心Running；证据`build/board_readback/20261115_r01_force_coast_restore/`。
- R01仍未通过：闭环微步未获实机位移证据，正反方向及方向报警的噪声免疫未核实。当前板为R3 force-coast；不得再运行主动80候选。下一步应先在代码中修正诊断级方向判据/单次短动作锁存，并改善高频同步采集，然后再评估新的单次实动候选。用户指定的600–2400µs日常范围不变，不测试机械端点。
- R02仍未通过：主动候选采集的VDD估值3182–3224mV，但由于没有可确认的驱动/电机负载，仍不能判断VDD动态变化是否造成反馈偏差，也没有启用补偿。

## 2026-11-15 R5 force-coast读回复核与后续采集状态

- 已核实候选 `build/releases/V10.6_R01_CENTER_ANCHOR_M3_COAST_R5_20261115/`：BIN 18,552B，SHA256=`3368a8279632375574addcbdb1b0c660ce281ee3b6ddfca5884683ecd12adf1e`。板上20KB Flash SHA256=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`，应用区与BIN逐字节一致；末尾384B参数区SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`，与先前备份一致。版本`P50 V10.6SIMB2C`，SP/PC为有效启动地址。读回记录在`build/board_readback/20261115_r01_anchor_coast_r5_after/`。force-coast仍开启，软件duty只是控制请求。
- 第一次R5只读40秒采集首帧和全程均为1503µs、最高1503µs，自动序列检查失败；核心始终Running，数据保存在`firmware/evidence/r01_center_anchor_m3_coast_r5_20261115/capture`及同名`.json`。原因是采集启动时板已错过固件内部30秒基线后的序列窗口，不是Ubuntu或共享目录故障。
- R01结论仍未通过：缺少可确认的实机位移、方向与闭环纠偏证据。R02也未通过：没有负载下VDD同步变化证据，不能判断电源波动是否造成ADC偏差，暂不启用系数补偿。
- 已通过Ubuntu SSH复用`/home/andrew/ARTERY/.tools/pyocd-venv`中的现有pyOCD及Mac侧共享目录`/media/psf/MOTOR_PY32F002_SERVO`继续验证，无安装或复制项目。软件复位后立即采集40.149秒，166帧，核心始终Running；1503→1506→1503µs同步检查通过。证据`firmware/evidence/r01_center_anchor_m3_coast_r5_20261115/capture_after_reset`，SHA256=`d6bafaff9629259e11b9197b38accd6f011ad865133877c6420155ebf94ca0fe`，摘要同名`.json`。
- 其中119帧满足序号/误差一致及VDD-ADC配对年龄≤20ms：raw ADC 2212–2259（中位2230），filtered feedback 2212–2243（中位2230），VDD估值3166–3211mV（中位3195），VDD到ADC年龄0–18ms（中位8.5）。软件duty请求范围−56至+80/1000、请求计数末值1677；force-coast仍开启，不能据此声称H桥实际输出或电机移动。
- R01仍未通过：实机位置变化、方向与闭环纠偏未验证；R02仍未通过：此次无负载，无法判定VDD波动对反馈偏差的影响或配置补偿。下一步先审查方向/位置保护和安全单脉冲路径，再在中间位置评估低占空短时动作；禁止大幅或端点驱动，600–2400µs为日常范围。

## 2026-11-15 R01/R02主动中心微步复核与实操准备

- Active R1（duty上限80）中心序列运行中保护在首个可确认非零请求前进入DIR_ALARM；这版不计作运动验收。Active R2修正了驱动前的方向趋势误报，但出现16次软件请求、峰值80/1000，随后反馈相对锚点短时下降约24 ADC并由位置保护锁存coast；方向不接受，不重复该80 duty版本。Active R3将上限降至40、位移阈值8，但驱动前ADC跳变仍触发保护、没有drive请求。每版结束均恢复已核实的R5 force-coast。
- Active R4进一步将方向判据仅在首个受限drive请求后启用；位置阈值8 ADC需连续两次50ms检查超过才锁存。R4 BIN 18,944B，SHA256=`181b4f94abff3652553ed3301798f925785fc455b6ac315e80c9f9da7651aeae`。写后读回20KB Flash SHA256=`d6c08ee71f66895c17fdc455630cc213f04dd29d58e0697c2d56802ed029c556`，应用与R4 BIN逐字节匹配，尾384B参数区保持；随后已恢复R5并再次读回确认。下载/读回归档：`build/board_readback/20261115_before_active_center_r4/`、`active_center_r4_after/`、`20261115_r5_restore_after_r4/`。
- R4只读采集40.091秒、165帧，核心始终Running；1503→1506→1503µs同步通过。109帧满足帧序号/误差一致及VDD-ADC配对年龄≤20ms。非零软件请求累计1449次、峰值40/1000；未出现DIR_ALARM，主动微步段误差1–6 ADC。锚定后目标从约2190升至2195，反馈由约2189到约2194，回到1503µs后反馈约2186–2188，方向与小步命令一致。该结果支持**中心3µs小步闭环响应已初步通过**；1504µs单独1µs的响应仍无法与噪声可靠区分，且无示波器桥脚波形/转臂角度记录，所以R01整体为“部分通过，实操阶段待确认”，不宣称产品验收通过。证据`firmware/evidence/r01_r02_active_center_m3_r4_20261115/capture`，SHA256=`518031f95b449ec540dfc1decf532bba5d8cee8aa1cc2ecf04af3983262c1f1e`。
- R4 VDD/ADC同步样本中，中心基线108帧的VDD中位数3197mV（3174–3213），主动微步期间9帧中位数3197mV（3190–3205），未见持续VDD下降；position raw在active窗口2185–2193。该短时低占空测试只能说明此条件下未观察到持续压降，不能排除SWD采样间隔内的瞬态或更重负载差异，故R02为“监控链路通过、轻载结果未见压降，满负载结论待实操”。未启用VDD补偿。
- **实操准备状态**：当前板已恢复并核实为R5 force-coast，整片SHA256=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`，不能直接当成可驱动实操固件。下一版实操候选以R4保护逻辑、40/1000 duty上限和8 ADC双采样位置锁存为基础，先在当前位置做1503→1506→1503重复往返并同步采集；方向/位置异常立即coast。日常使用范围600–2400µs；本轮不触及机械端点、不作大幅动作。当前无需用户按键；若实操需目视角度/机构安全确认，再请用户在场观察。

## 2026-11-15 R4第二轮重复中心往返

- 复用同一R4 active候选再次下载，下载前备份确认板为R5 force-coast；R4写后20KB读回SHA256=`d6c08ee71f66895c17fdc455630cc213f04dd29d58e0697c2d56802ed029c556`，18,944B应用与BIN逐字节匹配，尾384B参数区一致，核心Running。
- 40.137秒采集162帧，首帧1503µs、峰值1506µs、回中检查通过；118帧VDD/ADC有效配对。非零软件请求计数最高599，限幅40/1000。此轮回中阶段触发9个DIR_ALARM帧；SWD采样到的主动段反馈中位约2209 ADC、目标中位约2210，回中反馈中位约2209，与本轮静止基线约2208仅差1 ADC。当前采样不能分辨这是保护误触发、短时位置/ADC异常还是机构没有明显位移，因此不能用第一轮R4单次小步证据宣称重复性通过。
- 此轮active段9帧VDD中位3192mV（3176–3209），基线106帧中位3197mV（3166–3211）；差值5mV小于静止样本自身变化范围，且采样点少，不构成明显持续压降证据。R02负载结果仍部分通过。
- 采集证据`firmware/evidence/r01_r02_active_center_m3_r4_repeat_20261115/capture`，SHA256=`ca5ba9057e0827d2335704eaee3994925f3249a546ecca632585e7824d161d20`；整片读回`build/board_readback/20261115_active_center_r4_repeat_after/`。
- 测试后立即恢复并读回R5 force-coast，20KB SHA256=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`，核心Running；证据`build/board_readback/20261115_r5_restore_after_r4_repeat/`。当前板保持安全coast。
- **R01结论更新**：第一轮R4中心3µs反馈响应方向合理，但第二轮复现时保护又报警且反馈位移仅约1 count，重复性未通过。进入实操前只允许一个有目标的收尾：给位置/方向判据加入可观察的触发计数/锁存原因，并用同一单次往返复测一次；若仍不能稳定重复，停止自动调参，转为同步可视/示波器诊断。不要继续追加相似盲测。
- 收尾诊断修改已完成（待构建/实板复测）：`src/app_entry.c` 新增锁存的保护原因、触发反馈、误差及相对位置锚点位移；`tools/monitor_r01_swd.py` 同步记录这些字段。reason=1表示8 ADC位置连续两次越限，reason=2表示连续三次反向反馈趋势。保护阈值未放宽、最大duty仍40/1000。此为最后一次原因采集候选；结果用于决定冻结或转仪器诊断。

## 2026-11-15 R5主动原因遥测：停止重复运动试验

- R4重复轮后只进行一次已计划的原因遥测。40.228秒、161帧；内部1503→1506→1503µs序列同步核对通过；138帧有有效VDD/ADC配对。软件请求计数242，最大请求40/1000。
- 保护锁存原因为`1`（位置阈值），锁存反馈2165、误差+46、相对锚点位移−41 ADC；触发附近反馈从约2207短时落至约2163。VDD中位数约3197mV，整体范围3174–3211mV，没有同步持续下跌。该记录不能区分真实机构跳变、ADC输入/地弹噪声或采样异常，但足以说明本轮保护触发不能由可见VDD跌落解释。
- 结论：R01重复性**未通过**，不能称作中心微步验收；原因遥测阶段完成。停止重复主动扫动，先审查ADC通道切换、采样聚合与位置阈值判据，并做离板回归。只有找到明确软件根因才允许一次限幅复测；否则转仪器观测。用户当前无需按键或转动。
- 测试证据：`firmware/evidence/r01_r02_active_center_m3_r5_20261115/capture`，SHA256=`9bb0310231f920f0d3f0f633008635ac4760847f1c6f92a0c0cf08d61a091dd9`。
- 测后状态：只读整片回读SHA256=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`，与R5 force-coast一致；核心Running。恢复命令当时遇到探针暂时无法打开，没有完成写入；探针恢复可见后，整片读回确认板仍为R5，未发生固件变化。回读日志见`build/board_readback/20261115_after_r5_coast_restore_retry.bin/`。
- 后续一次源码审查：`ADC_Feedback_ReadRaw()`按配置采样4次、去掉最大和最小值后平均中间两次；位置保护每50ms检查一次相对锚点位移，连续两次超过8 ADC才锁存。现有遥测只保留聚合结果，不含4个单次原值，因此目前无法判定−41 ADC来自持续机械位移还是多个转换同时受扰。现有生产ADC主机回归在TSSOP20配置28/28通过（`/tmp/motor_r02_adc_review_20261115`，临时结果不纳入版本归档）；它只验证模拟HAL逻辑，不构成实板结论。未发现可据此安全改滤波/放宽保护的源码错误。
- 下一次动作限定为一轮带4个原始ADC子样本与各自采样时刻记录的诊断候选、一次1503→1506→1503µs中心动作；40/1000上限和8-count保护不放宽。若再次触发保护或原始数据无法解释，停止软件试错，转示波器观察PA4/电位器供电/地及H桥；日常600–2400µs、端点最后确认的规则不变。

## 2026-11-15 R8/R9定点ADC诊断结果

- R8首次含子样本记录的候选下载成功，但采集器接入时内部上电序列已结束；70.132秒/264帧中输入始终1503µs，未捕到1506µs峰值。该次不能作为中心动作结果。确认原因是动作自动从上电后计时，下载和接入间的时间足以耗尽序列。R8不再使用。
- R9改为采集器连接后由SWD写一次性启动标志，再开始30秒中心稳定段及1503→1506→1503µs序列。Ubuntu under-reset以1MHz重试后下载成功；写后整片20KB SHA256=`209e412d61deb942925c07f2cecad197217d38561be6c359ace456fcf40d8f01`，19,068B应用与BIN逐字节一致，尾384B与下载前一致，核心Running。序列采集通过：263帧/70.041秒，首帧1503、峰值1506、返回中心，启动标志由采集器写入。
- R9主动段8个SWD样本，目标中位2198 ADC、反馈中位2193.5；基线反馈中位2193、回中2192。主动样本反馈未显示超过基线范围的可重复位移。软件非零请求计数最终1447，峰值40/1000；5帧状态DRIVE、3帧BRAKE，位置锁存原因全程为0。软件请求/状态不等同于可见角度或双路桥脚波形。
- 四次转换子样本中，主动段中位间距约3.5 ADC；基线/回中中位间距约6/7 ADC，基线偶见更大的孤立子样本跨度，但位置聚合/反馈没有同步确认同等位移。ADC/VDD配对VDD主动中位约3178mV，静止与回中约3182mV；没有可见持续压降。采集频率50ms，且子样本字段不是连续高速波形，不能排除采样间隔内瞬态。
- **结论**：R01仍未通过——3µs命令已触发受限软件请求，但反馈/实体角度未证明可重复跟随。R02同步监测链路可用，当前负载下未见持续VDD下降；PA4绝对电压、供电拓扑及快速瞬态未测。停止本轮后续自动动作，不再重复盲扫。下一步需要目视确认转臂微动；如不可见，需同步测PA4/模拟地、电位器供电与H桥输出。
- R9证据：`firmware/evidence/r01_r02_adc_subsample_m3_r9_20261115/capture`，SHA256=`74b67027da500174138b3c3eb90f6963bbfa2504b12d4c2eef9142201046b8d2`；采集报告为同目录`capture.json`。候选BIN SHA256=`3de44ec8b70369fe412a3b2228e07a972a4ebe45fc63980d11f5b76526b8f4c0`。
- 测试后已恢复R5 force-coast，并核实整片SHA256=`5ad1ea0521c1b03bc99b9a62f9d3b7836a6e2df20299ea90cf21c26bb3a7f51b`、核心Running；读回证据`build/board_readback/20261115_after_r5_restore_after_r9.bin/`。

## 2026-11-16 不驱动电机的生产诊断候选

- 内部step-test加force-coast组合构建失败：RAM链接区超出8B，并触发保留1536B栈空间的链接断言；该失败镜像未生成、未下载。
- 为避免诊断序列额外占用RAM，构建工具现支持“production LCDM + force-coast”组合。当前候选`build/releases/V10.6_TSSOP20_PROD_FORCE_COAST_R15_20261116_R2/`使用生产LCDM/正式控制路径，H桥驱动层强制四输出coast，无内部扫动测试。Ubuntu构建通过；BIN 16,172B，SHA256=`02b492cbcb561704be1ab0674b725bcd076d5568efc0dca18c601d0c282abc2e`；manifest标记`force_coast=true`、`flashed=false`。
- Ubuntu探针检查返回“Expected exactly one DAPLink probe; found 0”。因此本轮没有读板、备份或下载；仿真板的当前Flash状态沿用最近归档，不视为本轮确认。接板后先只读整片备份并确认目标，再决定是否下载此force-coast候选。

## 2026-11-16 force-coast生产LCDM下载与读回

- DAPLink重新可见后，下载前只读整片20,480B，板上为`P50 V10.6SIMB2C`，SHA256=`89600fe63b3212efd5eaaf69503f06b06012296aae36e3cceef357b343098826`；备份`build/board_readback/20261116_222414_282959/before.bin`。
- 使用`tools/download_py32_ubuntu.sh -t py32f002ax5`的2MHz under-reset流程，下载候选`build/releases/V10.6_TSSOP20_PROD_FORCE_COAST_R15_20261116_R2/`。BIN 16,172B，SHA256=`02b492cbcb561704be1ab0674b725bcd076d5568efc0dca18c601d0c282abc2e`；manifest标记`production_lcdm=true`、`force_coast=true`、`flashed=false`（构建时状态字段）；下载后已单独核实实际已刷写。
- 下载后整片读回20,480B，SHA256=`4cd012670496b4e42b8edeec30be5afa32ae87aaf2e442f2a1f4641219662394`；BIN范围逐字节匹配，末尾384B参数/模型区未变（SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`），PC=`0x08003c1d`，核心Running。详细校验`build/board_readback/20261116_222544_313132/verification.json`。
- 读回还在新BIN末尾之外、offset 17,908发现旧`P50 V10.6SIMB2C`字符串；启动区版本为`P50 V10.6`，PC在新BIN范围内。该字符串是未用Flash尾部的旧残留，不是运行版本。本固件在H桥驱动层强制四路coast，不可能驱动马达；本次只完成启动/下载读回核验，不构成R01运动验收。

## 2026-11-16 R01中心微步主动诊断 R4

- 为完整同步采集保留四点ADC诊断，同时将本次不使用的TJC RX环形缓冲、触摸帧和RX中断裁掉，修复此前构建超出RAM/Flash余量的问题。另增加动作诊断专用超时：内部序列启动34秒后无条件coast并持续保持，避免序列完成后回到普通闭环继续驱动。`git diff --check`通过；Ubuntu LCDM构建通过，BIN 19,092B，SHA256=`36dac7fc5399fe5381033cbbd7692df57ab012b9d7ded1f2d92f2a199456c028`，ELF SHA256=`db1642734393d3a115b329a80285b8cb4669df3be37b7d0617c5e011f92cd338`。完整manifest在`build/releases/V10.6_TSSOP20_R01_CENTER_M3_ADC_DIAG_20261116_R4/manifest.json`。
- 下载前仿真器20KB全片SHA256=`4cd012670496b4e42b8edeec30be5afa32ae87aaf2e442f2a1f4641219662394`，与force-coast板镜像一致并完成新备份`build/board_readback/20261116_224131_140149/`。经已验证2MHz under-reset流程下载R4后，立即启动SWD监视并由监视器写入一次性触发；未使用外部PWM/按键。70.056秒共254帧，首帧1503µs、峰值1506µs、回中1503µs；核心始终Running，ADC四点批次计数从23,486增长至93,255，批次新鲜标记254/254，软件占空请求峰值40/1000，保护锁存未触发。CSV/JSON：`build/board_readback/20261116_R01_center_m3_R4.csv`及同名`.json`。
- 动作窗口仅有少数SWD帧：反馈ADC从约2141–2143变化到回程2139–2142；静止基线全程约2133–2146，变化处于静态噪声/取样稀疏能够解释的范围。此记录没有物理H桥双路波形，也没有可重复的机械位移或角度证据。故R01仍未通过；本次仅验证内部微步时序、软件限幅、同步ADC采集与超时coast，不据此判断马达方向或真实运动成功。
- 写后读回全片SHA256=`d85c10829bb3413b5a21e33e659c08a52724824c3209fcada21ffd6666ded170`，应用区前19,092B与候选BIN逐字节一致，尾384B保持原值（SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`），向量有效、核心Running；读回记录`build/board_readback/20261116_R01_center_m3_R4_after/`。当前板上为R4内部步进诊断固件，动作窗结束后已持续coast。R20仍未通过：此为需求未关闭前的诊断下载，不是产品验收发布。

## 2026-11-16 R01阶段聚合、极性及60/1000复测 R6–R11

- R5首次增加每阶段统计后链接器报告RAM超56B；诊断事件日志容量从4减到1后，R6构建通过。R6运行数据证明旧监控器的帧同步检查会漏报：SWD读取的`frame_pwm_us`一直停在1503，但阶段累计分别记录1504/1505各约2000周期、1506约1000周期。监控器已改为核对固件内部阶段统计；LCDM发布帧同时保留为单独指标，避免再把内部序列和发布帧混为一谈。
- R7复现反向保护误触发：reason=2、error=−3、锚点位移3 ADC。将诊断级反向趋势条件提高为误差和单次反馈变化均至少4 ADC，保留8 ADC位置保护。R7运行发现1506阶段受到position guard提前终止；事件锁存reason=1、feedback=2142、error=−3、displacement=3（原始采集行与锁存变量不同步，不能依锁存字段断定实际位移）。统计器后续改为在HBridge_SetSignedDuty后读取实际软件HBridge duty；零输出分支明确记0。
- R8记录到reason=1、feedback=2133、error=+14、anchor displacement=−9 ADC，最大HBridge软件duty 40/1000。反馈相对目标反向偏移达到安全门限后已锁coast；这不是端点测试。由于没有独立角度/双路物理波形，位置变化的物理来源和H桥引脚波形仍未独立验证。为沿用用户既定方向结论，R10在诊断动作中反转软件符号；R9未包含实际编译宏，未下载。随后修正Makefile将宏写入`C_DEFS`，manifest与R10 BIN哈希不同后才下载。
- R10中心序列完整，1503→1506→回中通过；峰值软件HBridge duty 40/1000、无position/direction guard锁存，核心Running。CSV抽样下目标误差约+1至+15 ADC，反馈仍在约2131–2143波动，未看到可重复位移证据。
- R11将诊断输出从40提高至60/1000，仍限1503–1506µs、1秒每步、8 ADC位置保护，动作38秒后持续coast。45.233秒采集141帧，所有阶段统计同步检查通过；每档约998–2000个控制周期，最大HBridge软件duty=60/1000，未锁存位置保护。1505µs阶段raw ADC范围2115–2165、反馈ADC范围2121–2203、VDD估算范围3267–3365mV。它们是阶段内各自的极值，非同一时刻配对；SWD帧未捕获VDD>3330mV时刻，不能据此确定VDD引起了多少ADC偏差，也不能把反馈宽范围当成真实机械位移。
- R11产物BIN 19,416B，SHA256=`f4fcef4059b248886c0f7abaee01115e161b18cf0d4e98f71d4932d4d2a8755d`，ELF SHA256=`317f791883edcd1f8efb83a6862510fd4991287578be6dda150e955355b2723b`；manifest在`build/releases/V10.6_TSSOP20_R01_CENTER_M3_ADC_DIAG_20261116_R11/`。下载前整片备份为`build/board_readback/20261116_232448_304206/`。写后整片SHA256=`fded5d72812cfe48958d5648095ff9b7f863b3d79169d1fdada90fbe2bd42f22`，前19,416B逐字节匹配，尾384B保持，核心Running，证据`build/board_readback/20261116_R01_center_m3_R11_after/`。采集CSV SHA256=`fc5bdad2bd48dc8470ee07a9798f4221e3f689bcacdc2ff4ab524cd8af589436`，JSON SHA256=`6c04d39d832cf942909f8aa63187a0663e5a7493d1f1a4dd51eeedf6f57a06c9`。当前板上R11诊断版，动作窗口后持续coast。
- 结论：R01仍未通过。已确认阶段序列、实际软件HBridge duty限幅、保护与自动coast；仍缺可靠的同步raw ADC/VDD样本、可重复位置变化和物理HBridge双路/角度证据。R20仍未通过产品放行门槛；R11只是受控诊断下载及读回。


## 2026-11-17 R01同步VDD采样与中心微步诊断 R12–R13

- R12/R13在同一受限中心序列上验证：监视器在SWD attach后立即采样并触发，内部命令1503→1504→1505→1506→1505→1504→1503µs，每档约1秒，随后强制持续coast；不使用外部PWM/按键、不触碰机械端点。R13编译产物BIN 19,448B，SHA256=`476b786fd048bbd5031e487700b907996267fdb493358a593de1b130f30e1937`，ELF SHA256=`3aab82c42a1051b403a0e2136e3f787c240173885bff4c6f1acf12c466fe0e36`，manifest为`build/releases/V10.6_TSSOP20_R01_CENTER_M3_ADC_DIAG_20261117_R13/manifest.json`。
- R13将每个ADC子样本与当时最近一次VDD读数一起记录，并计算二者时间差。监视器45.077秒采到139帧；命令首帧1503µs、峰值1506µs、完整回中，内部阶段同步通过；四点ADC批次持续更新。每点所配VDD读数相对ADC转换时间约滞后18.0–42.3ms（四点合并的q4时间差约287,796–676,359，即约18.0–42.3ms），所以这是带明确年龄的最近VDD值，不是同时采样。VDD约3254–3289mV（动作请求期间）；没有证据支持据此改动补偿系数。
- 分档反馈范围：1503基线2138–2172、1504为2131–2147、1505为2123–2155、1506为2128–2144 ADC；软件桥占空峰值100/1000，非零请求计数4018，保护锁存原因0。反馈区间重叠静态噪声/历史变化范围，SWD稀疏抽样也没有观察到可重复的实体位移；软件占空请求不等于引脚上真实H桥波形。
- 采集CSV `build/board_readback/20261117_R01_center_m3_R13.csv` SHA256=`f5be4f522bb99b5a036a31d34e90f47296ac2f23e63b215d6ac369cc9bc33ab6`；采集JSON同名，SHA256=`7c3772691bc8599f25e8c9e18e7df23ae59856b4a02400cc1962eb899836ff11`。下载后整片读回20,480B SHA256=`6582ca9532407779d16184c05d2b666ffa6ff0770b3e099c24cda32e99632f2c`，前19,448B与BIN逐字节相同，尾384B未变、SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`，核心Running；读回文件`build/board_readback/20261117_R01_center_m3_R13_after/before.bin`（read报告标记verified）。
- **结论：R01仍未通过。**本轮改善了每个ADC子样本对最近VDD的时间配对并实机验证了小步程序/限幅/回中/自动coast，但反馈没有可重复超出基线范围的位移证据；VDD时间分辨率仍只有约18–42ms，不能分析更快瞬态。继续解决需要同时观察转臂或电位器轴的实际微动，并用示波器/逻辑分析仪采集H桥两路；无需用户按键或输入PWM。当前板为R13诊断固件，动作窗结束后coast。


## 2026-11-17 R01诊断快照一致性修复 R14候选

- 复核R13四点ADC记录发现：每次`ADC_Feedback_ReadRaw()`逐项覆盖四个子样本、VDD快照及时间戳，而SWD监视器以一次内存块读取这批字段；`g_adc_diag_batch_count`只在第4点之后增加，不能判断读取过程中是否开始了下一批。因此R13里个别四点值可能来自不同批次，之前的子样本极值不能可靠解释为真实ADC噪声或位置变化。此项是采集一致性缺口，尚不能认定为控制不动的根因。
- 已在诊断固件增加`g_adc_diag_seq`奇偶序列锁：采样批次写入前变奇、全部样本/VDD/时间戳写完后变偶；监视器读完字段再复读序列号，仅将前后相同且为偶数的行标为一致，混合批次会明确标为无效。输出另外统计一致/撕裂行数，避免把不完整快照用于判断。
- R14候选已通过Ubuntu交叉构建，BIN 19,484B、SHA256=`09cb57215b19845ca74e212b6ad5428f7f163e81d5de1da39809f2446627c614`；ELF SHA256=`a4c7f9961237d3bd71d265fedfa4bd762f242d9a80b8992b85cb759b6c2db13b`，manifest在`build/releases/V10.6_TSSOP20_R01_CENTER_M3_ADC_DIAG_20261117_R14/manifest.json`；**R14尚未下载**。监视器序列锁判断的偶数稳定、序列改变、奇数进行中等边界用例5/5通过，Python语法和`git diff --check`通过；若一轮捕获全部撕裂，现会失败退出而非给出貌似通过结果。
- **R01仍未通过**：修复的是诊断数据一致性，不会单独让马达产生位移；R13也没有可重复位移、实体角度或H桥引脚波形证据。由于之前相同安全中心动作未能证明位移，本次不重复触发动作。后续若需区分驱动、电机/机构与反馈链路，需先能目视转臂/电位器轴，并同步测H桥两路；R14可在此条件具备时用于一次受控复测。


## 2026-11-17 R15序列锁主机回归与候选整理

- 扩展R02 ADC主机仿真，启用与R15相同的`SERVO_ADC_SUBSAMPLE_DIAGNOSTIC=1`编译路径；验证完整采样后序列号从偶数增加2并保持偶数、批次计数递增、首/末子样本与模拟输入一致。TSSOP20开发板配置48/48通过、0失败；证据报告`build/r01_adc_sequence_lock_20261117/report.json`，SHA256=`4c9483f8e1bb826744dc62acb331a5de1ce7985c6776507af8f2501550fc613d`。这是HAL仿真，不是实体ADC测试。
- 重新构建R15以匹配当前源码：BIN 19,484B，SHA256=`09cb57215b19845ca74e212b6ad5428f7f163e81d5de1da39809f2446627c614`；manifest在`build/releases/V10.6_TSSOP20_R01_CENTER_M3_ADC_DIAG_20261117_R15/manifest.json`。动作范围仍只含1503–1506µs中心微步，软件占空限制100/1000，**未下载**。
- 监视器现在要求至少有一个完整一致快照，否则将捕获判为失败；一致/撕裂行分别计数。序列锁回归和构建通过只关闭“采样快照可能混批”的软件缺陷，不证明R01实体位置响应。当前仿真板保持R13，动作窗后coast；不做重复实动，仍需转臂/轴微动观察及双路H桥测量。


## 2026-11-17 R16诊断VDD逐批刷新

- R13配对数据的VDD读数相对位置ADC约滞后18–42ms，原配置按20ms间隔刷新，无法观察电机动作期间更快的供电变化。R16仅在ADC诊断构建启用逐批刷新：每个四点PA3位置采样批次前切换到VREFINT，等待15µs启动稳定后读VDD，再立即执行四点位置采样并记录时间戳；生产固件路径保持原配置。
- ADC HAL主机仿真分别核对原20ms间隔与逐批刷新路径；TSSOP20开发板配置在新路径下49/49通过、0失败，包括每批增加一次VREF转换、VDD/位置样本时序差小于模拟1ms门槛、VREF无效时标记无效并按诊断批次重试。证据`build/r01_vdd_pair_retry_20261117/report.json`，模拟HAL不代表实体ADC时序。
- R16 Ubuntu构建通过，BIN 19,484B SHA256=`09cb57215b19845ca74e212b6ad5428f7f163e81d5de1da39809f2446627c614`；ELF SHA256=`a4c7f9961237d3bd71d265fedfa4bd762f242d9a80b8992b85cb759b6c2db13b`；manifest`build/releases/V10.6_TSSOP20_R01_CENTER_M3_ADC_DIAG_20261117_R16/manifest.json`标记`SERVO_ADC_VDD_EACH_DIAG_BATCH=1`、100/1000软件占空上限、`flashed=false`。
- **当前板仍为R13并持续coast；R16未下载。**逐批刷新增加诊断环路的VREF转换与15µs等待，实际占用/反馈效果尚未测量；R01实体运动仍未通过。不会把模拟时序结果当作实板性能结论。


## 2026-11-17 R01/R02补充根因假设：比例式反馈被重复补偿

- TSSOP20诊断构建把PA0配置为电位器供电脚，同时PA4为位置ADC输入、MCU VDDA为ADC参考。R13 raw ADC约2155、VDD约3278mV；旧TSSOP20 LCDM控制路径乘VDD/3300会计算约2141，相差约14 count。该量级与用户关注的15 count误差相近，说明之前候选中的VDD归一可能人为制造位置偏差。
- 已修正R17：PA0供电配置下控制器直接使用raw ADC；仍以逐批VREFINT遥测电压并执行低VDD安全门控。仿真ADC回归测试共源激励raw不重复补偿、独立激励保留归一，两种刷新模式均通过；Ubuntu构建通过。**这只是代码层纠偏，不能单凭历史读数宣布R01通过**；需要R17板上输出/反馈对照和实际位置观察。
- R17尚未下载，仿真板仍为R13。按当前“先审同步采集、暂不触发电机”的状态，没有执行实机动作；R01/R02仍未通过。

## 2026-11-17 R24同步ADC/VDD快照实板验证

- 修正R16–R18构建记录：manifest曾声明`SERVO_ADC_VDD_EACH_DIAG_BATCH=1`，但当时Makefile没有将该宏传给编译器；所以旧版本实际未启用逐批VDD采样。Makefile现已加入宏传播，构建脚本会检查日志中确有`-DSERVO_ADC_VDD_EACH_DIAG_BATCH=1`，缺失即拒绝候选。R24构建日志和manifest均确认实际启用。
- R24为TSSOP20 force-coast诊断版，内部微步程序存在但监视器没有写入触发标志；H桥强制coast。下载前完整备份已归档于`build/board_readback/20261117_R24_before/`；使用2MHz under-reset写入，整片20,480B读回SHA256=`083e4346b17dd74fb01cf1c21a7469fc8836347b6edaafce4b107a43b199e7e3`，应用区与R24 BIN逐字节匹配，尾384B保持不变，核心Running。R24 BIN 19,132B SHA256=`801f27fcacb2378d501007bd760c441ec73dbf96342ab566f226a55087db87bd`；manifest=`build/releases/V10.6_TSSOP20_R01_R02_DIAG_FORCE_COAST_20261117_R24/manifest.json`。
- R24只读静止监测20.404秒、52帧；快照一致52/52、撕裂0，ADC批次持续前进。监视器未触发内部扫动，H桥强制coast。CSV SHA256=`5d2ca8e654ec0d87b794663b69f218ecf35a1328a01e9f85d0a12f34e99575ca`，JSON SHA256=`04aaf8fc439230605893d22f4ef54a5f30f6be5635358e1e0035f5602be89d31`。
- 同一冻结批次中VDD样本到位置ADC首末样本跨度约3,207–3,449个Q4 tick（约200–216µs）；快照约86–303µs内读完。静止VDD估值约3,252–3,260mV。此结果证明诊断配对和采集一致性，不是负载瞬态、外部电机电源或PA0供电拓扑的测量。
- R24静止时PA4/ADC4诊断子样本sample0为3306–3976（中位3893.5），sample1最小3640且中位4095，sample2最小3948且中位4095，sample3全为4095；52帧`raw_adc_last`中位4095。用户随后实测PA4仅1.120V，按VDDA=3.225V应约1423 count，因此R24遥测不能用来判断电位器处于高端；该矛盾仍待软件采样链路排查。
- ADC主机模拟（逐批VDD诊断）60/60通过、0失败；快照冻结/释放专项回归通过；Python语法检查与`git diff --check`通过。报告`build/r01_adc_snapshot_freeze_final_20261117/report.json`，SHA256=`3dbfb7c3b91c0842c7db5bffb24dbe25ebe0706196ccb453b42dc73ddcd3e555`。报告列有development与SOP8配置；本轮实际验收仍仅采纳TSSOP20，不表示SOP8验收。
- **R01仍未通过**：解决了诊断采集快照混批问题，但没有命令步进、可观察角度变化或物理H桥波形。沿用用户既有方向结论，不要求重新确认方向；R01仍缺当前安全候选下可重复实体位移证据。PA4电压与R24 ADC遥测矛盾需先由软件侧排查；不把高raw推断为机械高端。端点留到最后，禁止大步/极限驱动。
- **板上当前状态**：R24 `force_coast=1`，没有动作触发，核心Running。PA3/PA4映射按2026-06-20后硬件规划确认，不再要求重复测引脚映射或ADC高低端。下一步核对ADC转换序列、HAL读取及SWD采集解析；矛盾解释前不触发运动。

## 2026-11-17 用户提供的模拟电压读数与项目接线规划复核

- 用户测得PA4=1.120V、PA0=3.155V、VDDA=3.225V，随后测得PA3=0.005V。按项目后期硬件改线记录（`docs/lcdm_screen_layout_plan.md`的2026-06-20条目），当前TSSOP20接线为PA3/TIM1_CH1接PWM输入、PA4/ADC4接电位器反馈；R24的`inc/board.h`映射与此一致。PA3的0.005V是PWM输入脚电平，不是反馈电位器滑臂，不能据此判断机构在低端。此前把旧版PA4-PWM/PA3-ADC规划误当成当前定义，是错误判断，已撤回。
- 若PA4=1.120V、VDDA=3.225V且两者测量参考一致，理想12-bit转换约1423 count；但R24冻结快照的四次ADC样本约3963–4095。VDD变化约2.2%不能解释该差异。已存在的ADC高低端实测与离板全量程回归仍作为历史有效证据，不因这次矛盾而推翻；它们并未解释本次R24静态读数与万用表间的差异。
- 目前结论是“当前测量点与R24 ADC遥测不一致，根因未定位”，不是接脚映射错误。PA0=3.155V、VDDA=3.225V可提供供电比例参考，但尚不足以证明实际传感器激励拓扑或VDD负载瞬态。
- 用户补测PA3=0.005V。PA3在现行TSSOP20规划中是PWM输入脚；此前因引用过期接线资料而要求补测PA3，是不必要的操作，现已更正。该值不表示电位器反馈位置，不要求用户再测端点或引脚。
- 原计划做R24逐批VREFINT刷新与旧20ms节奏对照；R25对照已完成，结果见下方。保持PA3/PA4映射不变、不调整补偿、不触发电机。用户此前完成的ADC高低端验证继续沿用。
- R25已作为force-coast对照固件下载：与R24相同的TSSOP20映射和四点ADC诊断，但不启用逐批VREFINT刷新（恢复20ms节奏）。下载前R24整片备份SHA256=`083e4346b17dd74fb01cf1c21a7469fc8836347b6edaafce4b107a43b199e7e3`；2MHz under-reset写入后整片SHA256=`f7c62dd81d97687ff41a93ef1ca51383fbfd9665e8a6d81f09405296a3ac8fa3`，20,480B应用前19,032B与BIN逐字节匹配、尾384B未变，核心Running。R25 BIN SHA256=`8a2f1154d1313921ff7f04615c5b1630cf41f59c05b6d5780fd68e6a5f1edc6d`，manifest=`build/releases/V10.6_TSSOP20_R01_R02_DIAG_FORCE_COAST_20261117_R25/manifest.json`。
- R25静态只读采集51帧、一致51/51、撕裂0，未触发内部扫动。`raw_adc_last`中位4095；四个子样本中位数均4095，sample0最低3638、sample1最低3971；停用逐批VREF刷新后异常仍在，故该改动不是充分原因。CSV SHA256=`3ceae5c0f686d7174d4e0c500513095316937e95c1979dbf391feab20926f7fe`。
- 静态状态下SWD只读ADC寄存器：`ADC1->CHSELR=0x10`（选中通道4），`GPIOA->MODER=0xEBFF97D5`（PA4模式为模拟输入），`ADC1->DR=0x0FFF`。这验证固件选通道和GPIO模式符合当前TSSOP20规划，但不能解释PA4万用表1.120V与满量程转换的矛盾。PA3=0.005V是PWM输入脚读数，与反馈无关。
- **R01/R02状态**：不因这次读数矛盾重做既有ADC高低端验证。R01仍缺当前固件下可重复实体位移；R02同步快照通过，但PA4电压与ADC转换不一致、负载瞬态未验。当前板已从R24换为R25，仍force-coast、不驱动机构。后续源码侧应核对ADC数据读出和转换完成标志；若源码确认无误，才需要对比MCU PA4引脚处的电压与板上测点电压。

## 2026-11-17 R25 ADC读取路径复核与R26长采样候选

- 按后期TSSOP20规划核对：`BOARD_POT_ADC_PIN/CHANNEL`指向PA4/ADC4；初始化将该脚设为模拟输入，`HAL_ADC_ConfigChannel()`配置ADC4。每次读取依次`HAL_ADC_Start()`、`HAL_ADC_PollForConversion()`、`HAL_ADC_GetValue()`、`HAL_ADC_Stop()`；VREFINT切换前先禁用旧通道rank，再启用目标通道。Ubuntu HAL实现会在Start清状态并从DR取值。源码审查未发现把PA3 PWM值当作反馈或明显读取旧变量/错误通道的路径；因此没有据此改动量程映射或VDD补偿。
- R25在通道4/PA4模拟模式正确的情况下仍饱和近4095。新增R26仅把ADC采样时间由41.5 cycles提高到PY32F002支持的239.5 cycles，用于隔离源阻抗/采样建立时间影响；保留四点诊断，并强制H桥coast。构建脚本要求长采样标志必须与ADC子样本诊断、force-coast同时启用。
- R26 Ubuntu构建通过，BIN 19,032B，SHA256=`986e0ae33decc2599a47a71acf7e9af486850cd9376c178a17e55fb5096c5ad3`；manifest=`build/releases/V10.6_TSSOP20_R01_R02_DIAG_FORCE_COAST_LONG_ADC_20261117_R26/manifest.json`，编译日志确认`SERVO_ADC_LONG_SAMPLE_DIAGNOSTIC=1`。候选尚未下载。
- 下载前只读备份未能启动：Ubuntu报告未发现DAPLink（0 probes）。未执行任何擦除/写入，当前板仍是已确认的R25 force-coast固件，R26不能作为板上结果。待DAPLink重新枚举后，先读回并核对R25整片镜像，再决定是否下载R26；不触发电机。
- **结论**：R01仍缺当前候选下可重复实体位移，且方向既有结论沿用、不要求重测；R02的PA4电压/raw矛盾尚无根因结论，既有ADC高低端验证沿用。下一项只需比较R26四点ADC与R25静态数据：若raw明显回到约1423，采样建立时间是重要因素；若仍饱和，则转查PA4引脚实际电压/走线与输入源阻抗。当前没有要求用户按键、移动机构或重复测高低端。

## 2026-11-17 HAL初始化顺序复核更正

- 二次检查本地PY32 HAL实现后，撤回“校准早于HAL_ADC_Init是不妥”的判断：校准API写明的前提是ADC禁用；当前实现启动校准前已开ADC时钟且ADC未启用。先前把通用ADC注释误读为本PY32 HAL存在单独稳压器启动序列。源码保持原校准顺序，不据此声称找到R01/R02根因。
- R27曾以该顺序调整加239.5-cycle长采样构建成功，BIN SHA256=`e873ca2481f97adf1f0fbc0d4ee551d8178e56810871df6fd1c423bed17bb5aa`；但没有下载，且顺序调整无证据支持，故R27不采用、不作为后续板测候选。R26（仅长采样诊断、force-coast）仍是本轮可比较的诊断候选；仿真器不在手边，不做板上操作。


## 2026-11-19 一次受限活动中心小步验证 R28E

- **构建器调整**：此前内部动作构建器将占空上限硬编码为100/1000；本次增加`--r01-test-max-duty`并限定1–100，明确构建40/1000版本。内部动作固件标签条件块也补上了普通活动测试分支。为满足RAM至少1,536B栈预留，R01阶段汇总数组现在只在`SERVO_ADC_SUBSAMPLE_DIAGNOSTIC`启用时编译；活动测试保留锁存原因、请求计数、PWM/ADC/VDD常规遥测，本次未编入逐转换四点诊断。
- **构建失败和处理**：初版因上述版本标签条件漏分支而未编译；修复后带ADC逐批诊断的候选及不带逐批VDD刷新候选均触发链接器RAM超限8B；将未使用的阶段统计数组限定到子样本诊断构建后，首次出现`lcdm_r01_stage_record`未定义，补齐无子样本时的调用保护。最终R28E构建通过，保留1,536B最低栈断言。产物`build/releases/V10.6_TSSOP20_R01_ACTIVE_CENTER_LOCK_DIAG_20261119_R28E/`，BIN 18,836B SHA256=`c797e948692d0e415fc5d9abb3819a35ce6510a87015b1a05bc5225df8547f3a`，ELF SHA256=`981a2f48542317373a002a363315a19aedb8ce94187ad189f8a82bd2cdda494d`；活动宏`SERVO_R01_TEST_MAX_DUTY=40`、方向反相诊断开启、force-coast关闭。
- **下载前/后核对**：下载前20,480B force-coast镜像SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，2MHz under-reset下载R28E后核心Running。测试后读回全片SHA256=`a91ac7b9d871614564cd4e044dd0c0d649e67045f5da28a9f315af27808a6267`，应用区18,836B逐字节匹配BIN，尾384B与下载前备份相同。
- **一次动作窗口**：监视器attach后只读48秒、181帧，无需外部PWM；内部序列1503→1504→1505→1506→1505→1504→1503µs，首帧、峰值和回中检查通过。非零软件请求累计2,977次，最大软件桥占空40/1000；位置/方向保护原因锁存为0。全行`adc_raw_last` 2027–2045、曲线raw 2036–2042、反馈2037–2041，VDD估值3254–3309mV。采集一致性有限：frame序号一致105/181，error字段一致133/181，两者同时一致仅78/181；在1506µs阶段只有1个双一致样本（反馈2040），不足以作阶段重复性判定；VDD样本年龄74–112ms，不能看快速瞬态。各档读数没有超出1503µs基线证据，不能确认可重复位移；软件占空请求不证明H桥物理引脚波形或目视轴角变化。**R01本轮未通过**，不扩大行程、不重复相似动作。
- 采集CSV SHA256=`c4f3095cbb36b2464f15bcb81cf88cafa0639a932b05a2dada9103f8514a139a`，JSON SHA256=`885956fb52c0f635b50d6790ae6a19bf0ff4ae90ac1680b90a7cb336c2a2e37f`；路径`firmware/evidence/r01_active_center_lock_20261119_R28E/`。完整Flash备份/读回见`build/board_readback/20261119_before_active_test/`、`20261119_after_active_R28E/`和`20261119_after_coast_restore_R28E/`。
- **恢复与当前板况**：动作窗后立即以2MHz under-reset恢复此前force-coast镜像；恢复后20,480B SHA256再次为`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，与下载前全片逐字节一致，核心Running，当前板为`P50 V10.6SIMB2C` force-coast。测试过程中及恢复均未更改尾部384B。
- 源码SHA256：`src/app_entry.c` `0255cfa0d9c06a0e37c323cf8c0ec51a9986036dfa60ba4c1d617265ab679019`；构建工具SHA256：`tools/build_v10_ubuntu.py` `412e40421303620aa76f0fb8237f3f3796e0898f295d30a3d42ec86f4840d7b3`。失败候选和远程临时副本已清理；保留最终BIN/ELF、下载读回和一次有效采集证据。


## 2026-11-19 用户观察时机流程纠正

- 本次R28E动作前虽告知了中心序列，但没有在30秒基线结束、动作即将启动时再次即时提醒用户观察转臂；我直到48秒动作窗口结束后才询问是否看到运动，用户因此错过观察机会。此为测试协调失误，不能把“未获得用户观察”记成“机构未运动”。
- 后续任何需要用户目视/听声/触碰（仅在安全且明确允许时）观察的实板动作：先说明动作窗口和大致开始时刻；动作开始前立即发出提醒，确保用户有机会观察；动作结束后再询问并记录结果。若无法提供即时提醒/观察同步，本轮仅作为软件遥测，不启动需要用户目视确认的动作。
- 当前板已恢复为`P50 V10.6SIMB2C` force-coast，整片SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，核心Running，不会自动驱动。R28E活动诊断和证据仍按上一节记录；该轮没有用户目视反馈，不能据此判定机械是否动作。


## 2026-11-19 第二次用户观察窗口协调失败

- 用户已回复“准备观察”后，我重新下载了R28E自动定时诊断镜像；该固件复位约30秒后自行启动小步序列，而监视器没有在动作前连接成功。首次监视器启动因未把`runtime_pwm_start_ms`加入内存读取组而以`KeyError`退出；第二次启动被遗留的空CSV挡住；清理后重启监视器时读到启动计时已为58,934ms，动作阶段（约30–36秒）已经结束，固件早已进入38秒coast。此时错误地报告了“watch now”，再次错过用户目视窗口。这是我的第二次协调失误；未取得本轮目视结果，不能作为R01观察证据。
- 中断本地SSH后，Ubuntu上的监视器进程仍占用DAPLink，导致读写尝试报`Unable to open device`。已按PID结束本任务遗留进程；随后读回确认板仍为R28E活动镜像（全片SHA256=`a91ac7b9d871614564cd4e044dd0c0d649e67045f5da28a9f315af27808a6267`），再通过2MHz under-reset成功恢复force-coast。恢复后20,480B全片SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，核心Running。
- 监视器已新增启动计时和提前提醒功能，但本次提醒迟到，不能算成功。工具SHA256（本次修正后）=`893c63cce827d056b02db0e5bdb85068fc9349920fdaee6b2e1736d987d50006`。未保存有效的新CSV/JSON，远程临时文件已清理。
- **纠正措施**：后续不得再用复位后固定30秒自动动作给用户观察。要先构建等待SWD显式arm的候选，监视器连接并开始落盘后，先发出即时动作提醒，再由监视器发出一次性启动请求；仅在能确保提醒先于触发时运行。当前板保持force-coast；本轮没有有效用户目视结果，R01保持未通过。


## 2026-11-19 快速离板回归与观察器时机修复

- 当前源码TSSOP20相关R01回归：LCDM源函数29/29、参数9/9、HOLD/offset计时5/5、PWM输入配置两个TSSOP20 profile共92/92；ADC低/高故障、失联及范围释放遥测脚本重跑通过。该故障脚本先前编译失败是测试桩未纳入`servo_stability_timer.h`及对应定时器状态，不是生产代码失败；现已修复，脚本SHA256=`ad8f132bc7decd8511bf0d786ada2ae7d3c41220e465b6ec98a869b863b0f826`。
- 用户准备观察期间，先完成20秒只读采集但未及时提示手动转动；该捕获没有配套观察动作，未保留为行程证据。随后在`monitor_r01_swd.py`加入“SWD连接成功后立即flush提示”的启动行并重跑25秒，只读100帧；采集期间按提示转动电位器，PA4 raw 2043起始、峰值3850、结束1856，反馈1797–3847。VDD 3258–3269mV；frame序号一致49/100，error一致100/100。该结果是电位器反馈通路证据，未启动任何内部PWM序列，未证明R01动作响应。
- 最终实时采集证据`firmware/evidence/r02_manual_rotation_20261119/r02_manual_rotation_20261119_run4.csv` SHA256=`0394aef07aef9e46ae5a54307d37f399137867bda435be4a5a2c60ea568cd1ac`，报告JSON SHA256=`d39191c0d2aaf79a051cdbf54f50979c8e19b46a535ab37c4ccfbdf6e9fa03ea`。监视器新哈希=`de64948d322676aa08e3d78c35797bf864fc5611ab2242d0f5768bdd1cac980f`。
- 另执行TSSOP20 host回归：带计数报告的项目合计608项通过、0失败；R01故障遥测脚本另行成功运行但不报告断言计数。Ubuntu production LCDM构建通过（BIN 18,472B，SHA256=`8271acf54e4e42937a91e45511a567ce0ed542c2e7d2f24fe5c6dadf4bdba0b9`），均不代替板上微步/机械运动验收。当前仍为SIMB2C force-coast，R01未通过；下一次动作须使用SWD显式arm流程，待监视器确认采集后再立即提示观察并启动。
- 后续补跑`test_direction_probe.c`当前H桥源码：80/120/160µs三档、每档17个模拟情形，共51/51通过；`test_generic_mapping.c`当前通用映射7/7通过。使用的H桥构建定义了TSSOP20 debug pins和force-coast；这些是源码仿真，不是波形或马达实测。Mac端交叉编译器运行库自检失败（缺`stdint.h`和`libc.a`），但Ubuntu正式目标构建已通过；此Mac工具链检查不作为固件失败。

## 2026-11-19 显式触发R01候选审查：R29A作废、R29B修复中

- `src/app_entry.c`增加了仅在活动内部微步诊断构建中存在的SWD arm请求；编译约束为非force-coast且占空≤40/1000。运行流程采纳魔数后从1503–1506µs执行中心序列，8秒后coast。`tools/build_v10_ubuntu.py`新增`--r01-explicit-arm`及配置限制，`Makefile`显式传递arm宏并检查内部测试许可、非coast和占空限制；`tools/monitor_r01_swd.py`只对标记的armed ELF接受一次请求并提供8秒观察提示。
- **R29A构建记录**：首次构建后被版本标识检查拒绝，原因是Makefile未把新增宏传入C编译；修Makefile后构建成功。进一步为栈余量把事件环由8项减至4项，地图`_ebss=0x2000059c`、剩余1636B。R29A BIN 19,020B SHA256=`f1c1d0c51f683173fcdd02a3be2425c2f9308de923fd53bce4be680559757db4`，ELF SHA256=`681e3c7f5cf7ef333f69de6fed4677234b4babe89eb4a8481f2eae2397623643`。
- **R29A预检失败与纠正**：以2MHz under-reset下载后，整片20,480B SHA256=`1e486cc45f444b70f16bc450e17b53277198dd9e21742ae7c8c9858c333a201e`，应用匹配，尾384B不变，核心Running。4秒SWD预检14帧显示arm request始终0、frame始终1503µs、软件duty始终0，但`active_started=1`。源码审查发现独立的启动计时分支仍能不经arm设置active flag；因此R29A禁止再用，未触发电机动作。证据CSV SHA256=`f766d5cf77be4e0a12ed4edbf7e1711a34270d85eb7b0dc5172b95e88d587a41`，JSON SHA256=`88e0b9bde1b003bc268b192974a2e68b7ac1da8e9e9bfc40dbdfa0ad4a72d121`，位于`firmware/evidence/r01_r29a_prearm_review_20261119/`。
- **板已恢复**：立即使用2MHz under-reset恢复`P50 V10.6SIMB2C` force-coast，完整读回SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`、核心Running，报告`build/board_readback/20261119_after_r29a_prearm_review_restored/report.json`。R29B已加第二道门：除触发采样时钟外，设置active状态也必须看到已消费的arm值`1`；无arm时始终停在1503µs。
- **R29B构建、下载及未arm实测通过**：Ubuntu候选`build/releases/V10.6_TSSOP20_R01_ARMED_CENTER_R29B_20261119/`，BIN 19,044B SHA256=`478b61f390286b86b39a2abc535a16e710c048676c8086b26104b2cc5fd658b8`，ELF SHA256=`a37d132ec36f5579786de8e8c108e61b462cdbaccc71c225e4f6f152289b4256`；源码SHA256=`2931eb4540ec0a7c86099fa5fa628463aaaefc7ca8276d710dc7b714aefc1cf4`，`Makefile`=`9d630a011458bdb76fc7206d83bc2302f5f343cdb8c8080b6aede0db2e9b298a`，构建器=`3f4a4a61a79ab5c516aade3839ee47d6bc941658fd223b7a32f71bcfc73d9301`，监视器=`715e96844b985273c34ed5dac61b46f328dc517bf5a1f37057de5f0dae85a020`。2MHz under-reset写后整片SHA256=`f8a3e63979cde160a6eb72e91715cf9c1db97c0534ac5f4df84ee776cd4fef85`，19,044B应用逐字节匹配BIN，尾384B不变，核心Running；读回报告`build/board_readback/20261119_r29b_after_download/report.json`。
- 监视器未arm只读运行32.194秒，112帧：arm request始终0、`active_started`始终0、PWM始终1503µs、duty始终0、状态HOLD；raw ADC范围270–273。通过超过30秒的无arm防自动启动检查。证据`firmware/evidence/r01_r29b_unarmed_watch_20261119/r29b_unarmed.csv` SHA256=`f8e3cb7bcc9754e7855dd3d6f66fd956faf2bf28111e1ddfe81080fd09602754`，报告JSON SHA256=`0d78dc161b5a7f367078af8d12b14781c2de5c1cfe929204c577bbe4e3c30b37`。接下来开启8秒提示的arm动作窗口；当前仍未触发动作。


## 2026-11-19 R29B显式arm动作窗与采集失败

- **动作前安全检查**：R29B板上固件已通过32.194秒未arm观察；arm与active标志保持0、PWM 1503µs、软件duty 0、HOLD。候选上限40/1000，动作范围只限1503→1506→1503µs，8秒后自动coast；没有端点动作。
- **实际触发结果**：监视器提示观察后，已成功向`g_r01_active_test_arm_request`写入一次性arm魔数`0x52303141`。随后第一次SWD遥测分组读取发生pyOCD `TransferError`，未获得动作窗期间有效CSV；因此不能从SWD判断此次软件请求、ADC位移或物理桥输出。错误发生在arm写入之后，动作窗预期已启动并自动结束。
- **动作后核对**：未复位或重新下载，仅以只读方式确认板仍为R29B镜像，全片SHA256=`f8a3e63979cde160a6eb72e91715cf9c1db97c0534ac5f4df84ee776cd4fef85`，核心Running。动作窗后4.12秒采集14帧，arm=1、active=1、PWM=1503µs、软件duty=0、HOLD；这些是窗口结束后的状态，不能代替窗口内观测。CSV保存在`firmware/evidence/r01_r29b_after_coast_20261119/r29b_after_coast.csv`，SHA256=`da057e86c65410c0488cc43de3746ef33324e040039492c3cf25867fe86a6a58`。
- **结果与未解决项**：R29B超过30秒未arm不自启通过；动作后自动coast状态通过。R01仍未通过，原因是8秒动作窗遥测丢失且尚无可确认的重复实体位移；不能把“未捕获”写成“没有运动”。用户目视反馈待补记。R02/R04/R15/R20状态不因这次动作窗改变。当前R29B已过一次性arm且处于coast，不能再次触发；下一轮先修监视器SWD读失败并保证CSV先落盘，再重新做受限中心测试。
- **已识别的采集流程缺陷**：arm在CSV文件打开之前发送；这导致触发后才进入数据采集，失去动作前基线，也使首次传输失败无法恢复窗口记录。下一版监视器应先创建并flush CSV、采集至少一组基线，再执行8秒提醒和arm；对可恢复的分组读取错误做短重试并记录丢帧，不应异常退出整次采集。

## 2026-11-19 R29B采集工具修正（未再次触发）

- `tools/monitor_r01_swd.py`调整动作流程：显式arm前先创建并flush CSV；观察提示和8秒倒计时在文件已就绪后进行。RAM分组读取最多重试4次；持续失败写入`swd_error`标记并继续后续采样，JSON报告累计重试/失败数。避免一次传输异常直接中断整段采集，也避免arm前没有落盘文件。
- 工具SHA256=`38ebd464b6b5dd65ed6afc1a1ee9b53cfb9c796b916548e290d740efc7f199a7`；`python3 -m py_compile tools/monitor_r01_swd.py`及`git diff --check`通过。没有在板上重跑此改动，R29B的一次性arm已消费，未再次触发。
- 上一节动作窗内TransferError与动作后14帧证据仍有效；R01仍未通过，R29B当前在1503µs、零duty、HOLD/coast。下一轮先同步部署此监视器，然后待观察者准备好再做受限中心小步；不测试端点。


## 2026-11-19 R29B第二轮动作窗失败及恢复

- R29B在2MHz under-reset重载后，读回全片SHA256仍为`f8a3e63979cde160a6eb72e91715cf9c1db97c0534ac5f4df84ee776cd4fef85`，确认候选/尾部一致。更新后的监视器以Ubuntu pyOCD虚拟环境只读预检5秒：17帧、无重试/错误、PWM=1503µs；这是监视链路静止状态通过。Ubuntu系统Python缺pyOCD；使用项目虚拟环境解决。指定UID直传给ConnectHelper会报告找不到probe，省略UID后能attach；此限制已用于本次捕获命令。
- 第二轮显式arm前已打开并flush CSV，提醒用户观察后8秒写入arm。捕获22.148秒、56行；每行的首次运行tick分组读在地址`0x200002cc`失败，四次重试均失败（报告`swd_read_errors=56`，无任何有效动作期遥测），断开时pyOCD提示probe disconnect错误，核心状态报告LOCKUP。该结果说明新监视器保存了失败行，但仍不能在动作负载下读RAM。没有PWM/ADC数据可用于判断机械位移或实际桥输出。CSV SHA256=`3275022d754cd8a77c58596dfa4059dc8f1ab672fb4a47b3d5928bca90f73afc`，JSON SHA256=`76072cd7550ad12f2d8eb23654c1d510aac2258979a95c7cd9516a58338f6bf8`，见`firmware/evidence/r01_r29b_retry_lockup_20261119/`。
- **安全恢复已验证**：用已确认与原force-coast备份应用区逐字节匹配的TSSOP20 force-coast镜像`V10.6_TSSOP20_R04_R15_OVERRUN_FORCE_COAST_20261119`（BIN SHA256=`ff23b26b2851d64c27f85301f8732f1be4334c44be61306464483b52d997e6be`）2MHz under-reset下载并运行。第一次读回出现pyOCD `index out of range`瞬时错误，未写入；重试完整读回通过。当前整片20,480B SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，版本`P50 V10.6SIMB2C`，核心Running。**当前板回到force-coast，不会主动驱动**。证据`build/board_readback/20261119_after_r29b_lockup_restore_retry/report.json`。
- R01仍未通过；下一步暂停R29B活动测试，不因这次重试继续动作。必须先定位“运动窗开始后SWD读失败/LOCKUP”是目标供电/电机干扰、固件异常还是DAPLink传输问题；现有动作期无样本，无法断言是哪一项，也无法确认是否转动。用户若刚才观察到动作，可补充方向/幅度；不需要再测端点或输入信号。

## 2026-11-19 R30A：LCDM显示+10µs中心动作；动作后SWD仍失联

- **用户要求**：动作命令用10µs级别便于目视，并让LCDM同步显示动作阶段。源码在仅限显式arm诊断构建中，P50第5行改为R01状态，按WAIT/ARMED/+10us/CENTER/COAST切换；脉宽行仍显示当前命令。活动序列只为1503→1513→1503µs，1513µs约1秒后回中，占空上限40/1000，8秒窗口结束后coast。其他构建保持原行为。
- **工具改动**：monitor只在arm时写一次SWD；动作窗前1秒输出1513µs提示，1秒后输出回中提示，剩余7.5秒不轮询SWD，待窗口结束0.5秒后才恢复采集。用户希望实时收到动作开始/回中提醒，但本终端的空轮询至少等待5秒，两条时间提示在同一输出块返回，不能保证文字提示实时送达；LCDM是本轮同步显示手段。监视器SHA256=`4833abb032b2a895be375529120e69f1bd2e595ac3ee1ab27695731d85732d58`。
- **R30A构建**：目录`build/releases/V10.6_TSSOP20_R01_LCDM_VISIBLE_10US_R30A_20261119/`，BIN 18,740B SHA256=`e7e855fe5cfc4f463d2692ab0da9ecef8a1e9fa44e0e33d24085865057c60e68`，ELF SHA256=`f162f33f899e80de4962412662e70a1f9d858730691ce5148217fdefccefea39`。宏为显式arm、10µs、最大40/1000、TSSOP20 LCDM；`_ebss=0x20000590`，保留栈空间1648B（高于1536B门槛112B）。Ubuntu构建通过；R01源码回归29/29通过；BIN含WAIT/+10us/CENTER/COAST及R30A版本字串。构建及回归不等于LCD实际显示通过。
- **下载与动作**：下载前force-coast完整备份`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`；2MHz under-reset下载R30A，应用匹配、尾384B未变，整片SHA256=`748e043b19b70e15ff3fd3484f831d8cb0eda55c4548d69bf93a308627e64e7f`，核心Running。5秒待机只读使用正确R30A ELF：18帧、无SWD读错，arm=0、active=0、PWM1503µs、duty=0、HOLD。期间误用R29B ELF做过一次额外5秒只读，因地址表旧而数据作废；没有写/触发，随后正确R30A待机采集通过。
- **动作窗结果**：监视器在打开CSV后等8秒，写入arm；执行22.093秒监视，22行均未能读取RAM分组，重连时报告`State.HALTED`且probe disconnect错误。没有动作期间PWM/ADC数据；无法确认软件是否完成1513/1503命令、H桥波形、实际转臂或LCD显示。CSV SHA256=`6627fe860de86bd62991eafdefc6ccb8582db594b994aca5ec3805b04eb56e80`，JSON SHA256=`1b79b0d5a5a146fbbd185b2892c49966aff8d0b8569b822b728d2621a414594f`，见`firmware/evidence/r01_r30a_10us_lcdm_20261119/`。
- **安全恢复**：动作后立即2MHz under-reset恢复`V10.6_TSSOP20_R04_R15_OVERRUN_FORCE_COAST_20261119`；恢复读回完整20,480B SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，版本`P50 V10.6SIMB2C`，核心Running。当前force-coast，不会主动驱动。读回报告`build/board_readback/20261119_after_r30a_force_coast_restore/report.json`。
- **状态/下一步**：R01仍未通过，R30A目前不能继续重试。无论是否暂停SWD轮询，动作窗后目标仍不可读，需先判定MCU复位/锁定、SWD探测异常或供电/电机干扰；当前证据不足以归因。请用户补充刚才是否看见LCDM的`+10us`和`CENTER`，以及转臂是否动、方向/大致幅度；若未看清不必碰机构。之后先做不会驱动的LCD刷新/故障状态检查，再决定是否需要下一轮。

## 2026-11-19 自查LCDM固定1500显示并修正（R30B）

- 用户反馈R30A屏幕一直1500µs、未出现1510/1490。源码复核确认诊断行取的是`s_lcdm_servo_last_control_pulse_us`（控制器锁存值），而内部测试脉宽由`sample.pulse_us`生成；LCD显示与测试源不是同一数据源。另R30A把诊断中立设为1503µs，与LCDM名义中立1500µs不一致。故R30A的“LCDM已同步显示”结论撤回；动作窗无SWD数据，不能确认1513命令实际执行或物理转动。
- R30B修正为：显式arm诊断中心1500µs，1510µs保持2秒后回1500；控制锚点也使用1500。P行直接显示内部测试`sample.pulse_us`，阶段行显示WAIT/ARMED/+10us/CENTER/COAST。活动上限仍40/1000，8秒后coast；非诊断构建和原1503微步序列不变。
- R30B Ubuntu构建`build/releases/V10.6_TSSOP20_R01_LCDM_DIRECT_10US_R30B_DWELL2_20261119/`通过，BIN 18,736B SHA256=`55ac05f66fa757d67684d9b53f9c78cc94f95720e14e999fd284c091409a6f1f`，ELF SHA256=`e01b3dda97814d7d4c64bddd2cca0a9c2e1c056fc5dbe108fc9b2f1144f30fcc`；`_ebss=0x20000590`，栈余量1648B；编译标志`SERVO_R01_TEST_STEP_US=10`、显式arm、最大duty40。源码回归29/29通过；编译/静态检查不证明LCD实屏。
- 下载前整片force-coast备份SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`。R30B使用2MHz under-reset下载后读回整片SHA256=`c52e8dd971b5bd0abf0ba74a08f58acb52d1ec221efa39667c0577a283e5d2fb`，版本串匹配、核心Running。正确R30B ELF待机只读14帧：frame PWM=1500、arm=0，核心Running、无SWD读错。
- 一轮显式arm后，监视器不在8秒活动窗内读SWD，显示命令提示1510并在2秒后提示回1500；动作窗结束后继续读SWD仍有30组全部失败，断开提示probe error，core_end=HALTED。没有动作期PWM/ADC/核心变量，不能确认LCD实屏是否真的显示1510或机械是否动作。捕获CSV SHA256=`8aafdacaadc1d1e6336655f0e773e3e6879104a20b49a6d1bdaa22dc3f543202`，JSON SHA256=`7f51efc0023ddde0d736d08ce908db902293fabf775f651a1716c89477d0d5ba`，位于`firmware/evidence/r01_r30b_direct_display_20261119/`。
- 已立即2MHz under-reset恢复force-coast；读回20,480B SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，版本SIMB2C、核心Running。当前板force-coast。R01仍未通过；重复动作停止，下一步查复位/停机与SWD同时失联原因，LCD显示和动作期反馈仍无实证。用户尚未报告R30B屏幕是否变化及转臂是否移动。

## 2026-11-19 R30D：重复10µs动作并在LCD显示软件桥占空

- 用户反馈“看见输入值变化，但没有马达PWM/马达不动”。源码路径中R30D在每个内部1500↔1510µs阶段调用`HBridge_SetSignedDuty(duty)`，并将`HBridge_GetDuty()`软件状态显示为LCD的`Dxx`；诊断最大请求限40/1000，三轮来回后coast。该LCD字段是软件占空请求，不是引脚波形测量。
- R30D Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_LCDM_DUTY_10US_R30D_20261119/`：BIN 18,812B SHA256=`5374a07acc9b78c68c909b62e35cd17fdb712735efe379e364392b4200b196b0`，ELF SHA256=`b0cfdc4815212650af12cfe41935ba3fecad93c302e7996f28ec53058cbbb048`。下载后板上诊断版运行开始，活动后SWD无法读回；因此下载成功不代表PWM/马达验收。
- R30D显式arm动作窗后 SWD 采集共30次读取全部失败（无重试，`core_end=HALTED`），有效样本0；因此本轮无法确认LCD的D值、软件占空是否非零、H桥引脚是否有PWM、马达是否转动。测试日志JSON中的`max_abs_bridge_duty=0`只是无样本默认值，不能解释为实测零占空。日志CSV SHA256=`5352a849c858e149ae12dcd176937eb5bf072e8c0853695fc8402b0710d7e298`，JSON SHA256=`41d7e03ba68b7d08466c17f3a7087c90b98b7f0e871d5fae79d29f90ed0561b0`，位于`firmware/evidence/r01_r30d_pwm_duty_lcd_20261119/`。
- 立即以2MHz under-reset恢复force-coast镜像；整片20,480B读回SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，版本`P50 V10.6SIMB2C`，核心Running。当前板为force-coast。
- **R01未通过，不能回答这轮“实际有无输出PWM”为是。** 固件确实含软件PWM请求路径，但无动作期遥测/引脚测量，实际PWM未证实。连续几版动作窗后均出现SWD失联/HALTED；暂停再次动作，先查MCU复位/锁定与DAPLink/SWD失联原因。下一次应以独立逻辑分析仪/示波器直接观察两路H桥引脚，并同步读取LCD `Dxx`；若Dxx为0，查控制误差/请求门控，若非零但引脚无PWM，查H桥定时器/GPIO/使能/硬件连接。

## 2026-11-19 R30D 示波器观察轮

- 用户已接示波器，按既定TSSOP20正向输出脚PA6/CP2与PB0/NG2观察。下载R30D后全片读回SHA256=`f9d109de40e2aaa92fefa098265da9a9aa97f86d4a22c2fcfe260ead296aacd7`，版本串匹配、核心Running。
- 已arm一轮1500↔1510µs中心动作（3次来回、占空≤40/1000）；终端提示各次1510阶段和回中阶段，动作期间不轮询SWD。动作后SWD再次30/30读失败，core HALTED，故无有效软件遥测。监视CSV SHA256=`784e6f770b4191f525b55328dc85684ddd1bebdc66d94455f3682922c8b6468f`，JSON SHA256=`6657c1f6f8a432eea548060a912a019267b11ea9acb328e0e323a40d29b6c6f1`，见`firmware/evidence/r01_r30d_scope_20261119/`。用户的示波器结果待其报告，当前不切换反向输出。
- 动作后2MHz under-reset恢复force-coast；整片20,480B读回SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，版本`P50 V10.6SIMB2C`，核心Running。当前板force-coast。

## 2026-11-19 PA6独立GPIO单脉冲核验

- 用户质疑内部PWM命令是否连到H桥；按要求新增独立测试固件，仅初始化PA6为推挽低电平，等待500ms后拉高约100µs再拉低并停住；不初始化LCDM、输入捕获、舵机闭环、HBridge PWM或PB0等其它桥脚。此项只验证MCU PA6焊盘/示波器连接，不证明HBridge_SetSignedDuty逻辑。
- 修改文件：`src/app_entry.c`添加受宏控的一次性GPIO测试；`tools/build_v10_ubuntu.py`增加`--pa6-single-pulse`隔离构建选项。Ubuntu构建成功：目录`build/releases/V10.6_TSSOP20_PA6_SINGLE_PULSE_100US_20261119_R3/`，BIN 9,468B SHA256=`51b96ffc350b3d439f002825882a4690b869734974f3cd655129d34845e0324e`，ELF SHA256=`e15446f8d0b909d0249a8197ecda90ef8437744043bb4383c2339989c72c843e`。前两次构建因版本字符串校验不适配无UI小固件而失败，调整校验后R3通过；Python语法、`git diff --check`通过。
- 用户已接示波器。R3以2MHz under-reset下载并复位运行，复位约500ms后应在PA6产生唯一脉冲。全片读回20,480B SHA256=`b84c4c65cd61822f1bb1ab496b34f37765fde04561405eb82a9899c551166e07`；因镜像短于旧固件，未覆盖高地址残留版本字符串`P50 V10.6SIMB2C`，不能用该字符串识别当前应用；以下载BIN哈希和读回镜像为准。用户的PA6波形观测待回报。
- 随后立即恢复强制coast镜像；整片20,480B SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，版本`P50 V10.6SIMB2C`，核心Running。当前板force-coast。下一步只依据用户的PA6单脉冲结果决定：若可见，PA6与示波器通路已证实，再单独测HBridge_SetSignedDuty；若不可见，先核对探头接点/公共地和端口复用。
- 用户指出先前只观察到PA5约48ms心跳、未看到PA6脉冲。复核发现Makefile原先未将`SERVO_PA6_SINGLE_PULSE_TEST`转为编译器`-D`；R3/R4镜像未执行PA6分支。另R3调用`Board_Init()`会产生PA5调试心跳；R4移除该调用但仍未修复缺失的编译定义。已在Makefile加入宏映射，R5 BIN SHA256=`845bea3bf844ec6e1dfb1aea338d9772b4caba1d50d75770a83cb535e819db15`，版本标记`P50 V10.6SIMB2PA6P`，下载后用户仍未捕获其一次性脉冲。
- 为便于示波器持续捕获且避免重复复位，R6改为仅PA6持续输出约100µs高、约9.9ms低的脉冲列（约100Hz）；无PA5心跳/舵机闭环/H桥PWM逻辑。Ubuntu构建通过，BIN 1,552B SHA256=`3574dbff3e6b0e1ac8faa045859ac259fb5bbf8ead5674578351c015b01f7b85`，标记同R5。已2MHz under-reset下载运行；**当前板留在R6持续PA6输出状态，未恢复**，等用户示波器确认。R6只证明GPIO/探头通路，不验证HBridge_SetSignedDuty连接。

## 2026-11-19 用户要求回到V9.5已运行基线

- 按用户要求停止PA6诊断并在板上测试V9.5。仓库无可直接下载的V9.5 BIN；从标签`v9.5-internal-pwm-stable`（commit `e3542a047aedbe6e2f627c2930ca4f26aae7b6ce`）构建。源归档SHA256=`53835a7d601b987b11cf4f3d6b223c2d2c5218f7ca7b6c4a1b22caf2014ee9f9`；使用项目固定OpenPuya SDK 1.4.4（SDK归档SHA256=`9f0511ea5ef700022c76b4b7da1f3e6d85cfe6669b6608aeb03ca2d7cb90f01a`），编译选项`BOARD_TSSOP20_DEBUG_PINS=1`、`SERVO_ENABLE_TJC_LCDM=1`、`SERVO_TJC_UART_ALT_PINS=1`、`LTO=1`。首次仅TSSOP20编译因缺LCDM源文件链接失败；加启用LCDM后Ubuntu构建通过。
- 产物位于`build/releases/V9.5_TSSOP20_TAG_REBUILD_20261119/`：BIN 14,544B SHA256=`007b762dc38bfe629ba39c83f1902693a94d020e53b8ae0b7edc321b77c9a5c4`，ELF SHA256=`39a17b0ab9dbb9672c36f80141df2aa6b9fbe74f7ae42105428139c1f4ce4ce1`。这是从已标记V9.5源码重建的TSSOP20镜像，不声称与当年二进制逐字节相同。
- 下载前完整20,480B板镜像已备份于`build/board_readback/20261119_pre_v95/`，SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`。V9.5使用2MHz under-reset下载后，读回全片SHA256=`96e57471990530f17bed0c2c30cd800179f4f4f1866d409f1903d81e174619ea`；读回前14,544B与BIN逐字节匹配，核心Running。尾部未保持下载前内容；因短应用残留，读回探测到的旧版本串`P50 V10.6SIMB2C`不代表当前应用版本。当前板保持V9.5重建版，等待用户按熟悉的正常输入方式观察驱动结果；尚无本轮行为验收结论。
- 用户报告首个V9.5重建版无马达响应、LCDM空白。复查后确认该版漏配LCDM当前所用的230400波特率及PA0电位器供电。使用同一V9.5 tag/TSSOP20源码修正选项`TJC_LCDM_BAUD_OVERRIDE=230400`、`SERVO_ENABLE_PA0_POT_POWER=1`后重建并下载。新产物`build/releases/V9.5_TSSOP20_TAG_REBUILD_230400_PA0_20261119/`：BIN 14,580B SHA256=`364b8a2b65e22319055d138263b16499ae99dfac23e0ae01f134476df77d7393`，ELF SHA256=`adc676e2af2d9e4698e59404f26c1718855331d0ce3ddc06af96c9ee27cd50d4`。写后全片SHA256=`b1025dcdd95e934f2d5101a39e3b2ba75b61f3f2716ac58764496109efaf02fd`，应用14,580B逐字节匹配，核心Running。读回旧版本串仍是残留数据，不用于判版。当前板为修正配置的V9.5 TSSOP20重建版；LCDM是否恢复显示及马达行为等待用户确认。
- 用户要求改用更早旧版、只验证H桥。V9.0标签（commit `30ba8555d1091ed5c9216b40696a05536df50cba`）按相同TSSOP20/LCDM/PA0选项构建后，BIN SHA256与修正V9.5完全相同（`364b8a…77d7393`），不构成不同固件测试；不要将它报告为已验证的旧版。
- 已改用仓库现有预编译`v7.10h-recovered-20260621`镜像。该旧版反汇编确认HBridge coast清四个TSSOP20输出PA1/PA2/PA6/PB0。标签记录为内测暂时可行但端点偶有摆动；当前仅做小范围H桥响应，不扫端点。BIN 20,120B SHA256=`762d06c4c209bc1319e4139e3751cc7772e4e3320b34d5b1163cd73868aec79e`，ELF SHA256=`2f1f3660567a5f9f83a8f92fc5968121a1fee5e3d6f0eb5c5171f26ccdee7fd7`。2MHz under-reset下载后全片SHA256=`4c0f8d7d219c5644b529acce821ae848d4a800f8d04aee0928ca2a43133a74f9`，读回版本`P50 V7.10h`，应用20,120B逐字节匹配，核心Running。当前板保持V7.10h，H桥实际动作结果待用户报告。

## 2026-11-19 采用V7.10h H桥基线构建最新LCDM候选

- 用户明确指定：V7.10h的H桥工作正常，后续最新驱动按该程序的H桥实现为基准；不再把H桥本身作为当前反复排查对象。
- 源码对照：V7.10h和当前`src/hbridge.c`均使用正向PA6+PB0、反向PA1+PA2，20µs软件PWM节拍及约1ms周期；`HBridge_SetSignedDuty()`采用有符号占空请求并限制到±1000，`HBridge_Coast()`清零四输出。当前源码多出诊断/force-coast编译选项及初始化前预置低电平，正常生产构建关闭这些诊断项，保留上述H桥映射和PWM核心。故本次不重写桥层；驱动问题优先检查上游闭环是否调用非零请求及启动/保护门控。
- Ubuntu正常LCDM构建已通过：`build/releases/V10.6_TSSOP20_V710H_HBRIDGE_BASE_20261119/`；TSSOP20、生产LCDM、PA0电位器供电、230400波特率，未启用force-coast/诊断。BIN 16,228B SHA256=`8271acf54e4e42937a91e45511a567ce0ed542c2e7d2f24fe5c6dadf4bdba0b9`，ELF SHA256=`c3fa85497d1953f581ebb6c568398d6cf7b50a8e237ecf76a8d209d0233fc2e2`；构建器报告`flashed=false`。这份候选沿用最新闭环源码，尚未实板验证。
- **板上状态**：保持已下载的`P50 V7.10h`，没有刷入新候选。最新候选构建成功不等于H桥波形或整机通过；下一次按用户安排决定是否下载运行。R01仍未通过整项验收，需后续依据实际驱动动作验证最新闭环；已知V7.10h H桥基线不要求重复验证。

## 2026-11-19 生产LCDM闭环1500↔1510µs往复核验

- **前一轮失败与根因**：用户报告LCDM始终没有显示1500↔1510变化。自查确认当时的重复动作镜像选中了`SERVO_ENABLE_LCDM_RUNTIME_UI_TEST=1`测试入口，未启用生产`SERVO_ENABLE_TJC_LCDM=1`模块；其PWM发生器处于自定义UI路径，不能证明生产`Servo_Control_Update1ms()`接收了步进值。主机终端的十轮提示也不是屏幕显示证据。该错误路径的CSV为`firmware/evidence/r01_repeat_1500_1510_20261119.csv`（SHA256=`fe1766a16a4f16786321c75fde52f6a72c133f190a1577d64be76580f89424ef`，63行均为SWD读取错误）。前一镜像不作为驱动/显示验收。
- **纠正实现**：仅测试构建增加`SERVO_R01_PRODUCTION_LOOP_TEST`。待机时不调用闭环并持续coast；SWD显式arm后，通过`PWM_Input_SetTestPulse()`在实际`PWM_Input_GetCommandUs()`路径注入1500/1510µs；正常主循环执行`Servo_Control_Update1ms()`，控制占空在`Servo_Control`内限制到±40/1000；生产TJC LCDM显示真实`ServoStatus`。每档1秒、十轮（共20秒），随后1500µs保持2秒并coast；复位不自动驱动。修改文件：`Makefile`、`inc/pwm_input.h`、`src/pwm_input.c`、`src/servo_control.c`、`src/app_entry.c`、`tools/build_v10_ubuntu.py`、`tools/monitor_r01_swd.py`。
- **下载前自检**：manifest确认TSSOP20、`SERVO_ENABLE_TJC_LCDM=1`、230400波特、生产LCDM开启且runtime UI harness关闭；链接映射含`PWM_Input_SetTestPulse`、`PWM_Input_GetCommandUs`、`Servo_Control_Update1ms`、`TJC_LCDM_Process`及arm状态符号。`_ebss=0x20000354`，估计栈余量2220B，高于1536B最低要求。H桥仍为V7.10h相同PA6+PB0正向、PA1+PA2反向，20µs节拍/约1ms周期。
- **构建**：`build/releases/V10.6_TSSOP20_PROD_LCDM_R01_1500_1510_20261119_R4/`，BIN 15,716B，SHA256=`e0f19bdb94aa00c2a82ab5304a8b0f03d2902e676c02d6197c373be141013c01`；ELF SHA256=`3eeab7a66aa314c230ca8fe6f16c0caf6f86dc25facf374b91c42d15ad2d6c2f`。Ubuntu构建、Python编译/语法及`git diff --check`通过；构建器报告未下载，随后才单独执行下载。
- **下载核对**：下载前板上为前一轮已完成/滑行的R30D测试镜像，全片SHA256=`137feb8704c90dfa26d5d1a7a01072fcafe4d11dbffcc00cfd17531b89301766`，核心Running。R4用2MHz under-reset写入；下载后20,480B读回SHA256=`d4b8bf4b4336e2def62603a073ecdd501db05e44dcb617b7a07eaf51ab052b11`，前15,716B与候选BIN逐字节相同，384B保留尾区与本次下载前一致（全FF），核心Running。旧版本字符串`P50 V10.6SIMB2R30D`在未覆盖的高地址残留，不代表当前应用；当前应用前缀字符串为`P50 V10.6PRODSTEP`。下载前后报告见`build/board_readback/20261119_prodloop_before/`、`20261119_prodloop_after_download/`。
- **动作与读回**：连接监视器后等待8秒显式arm，软件序列发出十轮1510↔1500µs命令，20秒后回1500并coast。动作期间不轮询SWD；动作后批量监视CSV 63行均遇到RAM读取失败（首错地址`0x200000ae`），但pyOCD状态和随后独立读取均确认核心Running。CSV SHA256=`53550cd0bd3df90d56551dc2c1239338abcfe96e5e85f04f722420cd7ba7fee5`，文件`firmware/evidence/r01_prod_lcdm_1500_1510_20261119.csv`。
- **动作后独立RAM快照**：arm请求=`2`（已消费/完成）、active=`0`、测试脉宽=`1500µs`、注入采样计数=`21`、有效=`1`；生产LCDM UART发送计数=`371`、HAL发送错误计数=`0`。`ServoStatus`为DRIVE、输入1500µs、目标2048、反馈2017、误差31、控制器最后请求duty=40；HBridge当前实际duty=`0`（测试结束coast）。这证明生产闭环收到合成脉宽并运行过，LCDM UART命令发送无HAL错误；**不等于LCD屏幕实际显示已由视觉确认，也不证明机械轴有可见转动或H桥引脚PWM波形**。用户对前一测试报告的“LCDM无变化”已记录；本轮正确生产路径后的屏幕/机构目视结果待记录。R01仍未通过整项验收。
- **当前板上状态**：R4生产LCDM诊断镜像，已消费一次性arm，测试完成后HBridge coast、核心Running；不会复位自动再动。下步只根据本轮目视结果补记录，随后以实际LCDM输入显示、可见位移或示波器桥脚波形判定；不重复同一轮盲测。
- **保留区历史更正**：本轮下载前尾384B已全FF且下载后保持；更早由V7.10h切换到上一诊断镜像时，V7.10h备份尾区原有24个非FF字节变为全FF。原20KB备份仍保存在`build/board_readback/20261119_repeat1500_1510_before/before.bin`；该旧数据格式未确认，未盲目写回当前固件参数页。

## 2026-11-19 R4完成后的再次1500↔1510µs往复

- 用户要求立即再次往返测试。首次重触发被SWD脚本拒绝：固件用`arm_request=2`标记上次单次动作已完成，脚本原先将任何非零值都当作正在运行。修改`tools/monitor_r01_swd.py`：仅在`active=0`且arm状态为0或已完成值2时允许触发；运行中及其它状态仍拒绝。`python3 -m py_compile`通过。该修改不会改写固件，只复用其显式arm入口。
- 重触发后核心起始状态`RUNNING`；脚本明确输出1/10至10/10各次1510µs和回1500µs，固件执行20秒往返后自动回到1500µs并coast。测试后核心仍`RUNNING`。SWD批量读取得64个错误，不能据此报告动作期状态或LCD画面；本轮CSV SHA256=`29118452754ff00d686ee2d4ed882eed30dbb429f55e7a26c61bdfbcc0c5e2ae`，在`firmware/evidence/r01_prod_lcdm_1500_1510_repeat2_20261119.csv`。
- 本轮仅确认固件命令序列已运行并安全结束；用户尚未回报LCDM是否可见1500/1510变化、机构是否往返。R01仍未通过实物验收。板上仍是R4诊断镜像，当前已coast；每次显式触发仍是20秒/十轮，非无限循环。

## 2026-11-19 LCDM直接绘图诊断（R2，H桥强制coast）

- 用户观察到上一版LCDM无显示变化、机构无可见动作，并反馈按复位无效。根因确认：R4是需SWD显式arm的一次性动作固件，复位不会自动开始动作；其LCDM通过控件变量更新，UART软件发送计数不能证明屏幕收到了命令。另40/1000（4%）测试占空可能不足以克服机构静摩擦，不能据此验收马达。
- 为先排除显示链路，构建LCDM runtime直接绘图诊断，H桥强制coast；保留现场PA7 TX / PB2 RX、230400bps和TSSOP20 H桥脚映射，不含动作触发。首构建因Flash超200B、栈余量RAM超8B失败，未下载；裁掉此显示测试不需要的触摸RX后重建通过：`build/releases/V10.6_TSSOP20_LCDM_DISPLAY_DIAG_FORCE_COAST_20261119_R2/`，BIN 19,420B，SHA256=`ff23b26b2851d64c27f85301f8732f1be4334c44be61306464483b52d997e6be`；`text/data/bss=18724/696/2336`。显示测试页由PA7 UART直接绘制。
- 用2MHz under-reset下载并复位运行。全片读回20,480B SHA256=`f44ef9b3d69ab55286b8f60c27a5d463e53f4ab75fea2cef3c586a82062c5e7d`，应用19,420B逐字节匹配BIN，核心`RUNNING`，尾区1060B全`FF`。读回文件`build/board_readback/20261119_lcdm_display_diag_r2.bin`。本诊断强制H桥滑行，不会驱动马达。
- 当前先等用户目视确认LCDM是否画出测试页；若仍无显示，下一步改查PA7实际串口波形、LCDM电源/地线和屏端波特率，不进入马达动作测试。若显示恢复，再将动态1500/1510µs数据接入同一可见页面并推进H桥小步验证。R01显示及马达驱动仍未通过实物验收。
- 用户确认R2直接绘图诊断仍无可见显示。按用户要求改用V9.0标签源码作LCDM对照：V9.0的PA7/PB2发送路径、默认波特恢复和绘图页均已与当前比较；USART驱动文件相同，绘图主干相同。为使BIN不超过20,096B应用区，仅从V9.0对照副本删除了无关的64项触摸禁用调用，保留PA7硬件USART、230400bps和直接绘图；`SERVO_HBRIDGE_FORCE_HIZ=1`锁住电机输出。构建BIN 20,040B SHA256=`061d9f61284070887b4c5e1291a88186b1e302e6c5077df4a60ec7a666c58e5a`，ELF SHA256=`88405eb913fdef8335caf5d9f8268c56ed2b3f491e783b66c91154a670ec120e`，构建清单`build/releases/V10.6_TSSOP20_LCDM_V90_UI_BASELINE_HIZ_20261119_R1/manifest.json`。
- V9.0对照已2MHz under-reset下载。读回全片20,480B SHA256=`aa65a6d7df3479ecd1c17ffa869d8f8b3363d7b9ac75171fc43f497b22cc278e`，应用区逐字节匹配，核心Running；读回`build/board_readback/20261119_v90_lcdm_baseline.bin`。SWD确认runtime UART ready=1、USART BRR=0x68（约230400bps）、CR1启用UART/TX/RX、PA7复用AF8；未测PA7线上实际波形。V9.0屏幕目视结果待用户反馈；若该基线仍无显示，单靠MCU源码不能区分PA7线路/屏端供电接地/屏端状态，需对PA7 TX做一次实际波形核对。当前仍未进行任何马达动作。
- **用户更正显示现象**：屏幕并非空白，之前仍有1500一类静态内容；问题是1500↔1510没有实时显示。此前按“屏幕全无显示”推进PA7硬件排查是误判。V9.0/R30B类LCDM路径通过`xstr`直接绘制，R4生产TJC路径则给`n0.val`等工程控件赋值；现场旧界面上的1500不会因软件发送计数增长而自动变化。
- **R5源码修正（已构建，尚未下载时记录）**：`inc/tjc_lcdm.h`、`src/tjc_lcdm.c`增加仅测试构建的`TJC_LCDM_ShowR01Pulse()`，使用旧版同类`page`/`cls`/`fill`/`xstr`指令把`CMD 1500`或`CMD 1510`直接画在屏幕中央；`src/app_entry.c`在生产控制主循环每次命令改变后调用。原有SWD显式arm、1秒一档/十轮、±40/1000占空限制、结束coast保留。Ubuntu构建成功，`build/releases/V10.6_TSSOP20_PROD_LCDM_R01_DIRECT_DRAW_20261119_R5/`，BIN 15,888B SHA256=`37a5cf1da3c31390b3763744cbe0260727aec498b6feb022b2188540228a2e3f`，ELF SHA256=`a2c2d13c6f7e62a244e46bc38d3ae7fc5570db96141b25471b1014f3ecdd21de`。板上当时仍是V9.0高阻对照版；R5显示与马达动作均待板测。
- **R5板测**：2MHz under-reset下载；全片20,480B SHA256=`88f2b11241e42c7b2321cb8f587f645deec5d14fbfef156956b27d1056fd2e5e`，15,888B应用逐字节匹配BIN，尾384B与V9.0对照下载前相同，核心Running。十轮1500↔1510µs后用户确认屏幕数值变化，马达没有转动；动作后直接SWD读取输入计数21、输入有效、控制请求duty=40、反馈2025、目标2048、H桥最终coast，LCDM发送456条命令/错误0，核心Running。批量SWD采样65行均读失败，无动作期桥脚波形；屏幕显示已通过，驱动未通过。
- **R6待下载候选**：针对4%起动不足，将受控测试duty上限改为150/1000；修改`Makefile`、`src/app_entry.c`、`tools/build_v10_ubuntu.py`，同样只执行10轮1500↔1510、完成自动coast。Ubuntu构建通过，`build/releases/V10.6_TSSOP20_PROD_LCDM_R01_DIRECT_DRAW_DRIVE150_20261119_R6/`，BIN 15,888B SHA256=`bf9d704787c28ece0edfe9dc20db7cd616b3af9b8562251272ce88b24bfe35d7`。物理转动和桥脚PWM待实板验证。
- **R6板测失败原因已定位**：2MHz under-reset下载后全片20,480B SHA256=`cd85fca2ec31185c517961871607f6c425bb555f581d9a4e1b8876c3e3f0a974`，应用逐字节匹配R6 BIN，尾384B与R5相同，核心Running；读回`build/board_readback/20261119_r6_direct_drive150.bin`。显式arm后十轮1500↔1510命令执行，结束回1500/coast；动作后单项SWD读得arm=2、active=0、非零驱动请求计数=0、最大请求duty=0、锁存原因=0、核心Running。批量监控64/64组读失败，故无动作期波形/位置数据。源码核查发现生产主循环先将arm magic改为1，内部LCDM采样函数因而错过重置运动计时基准的条件；若arm时旧基准已过52秒，就全程禁止驱动。R6实际未请求PWM，不能以这轮判断150/1000能否起动。用户马达观察结果待反馈。
- **R7源码修正待板测**：`src/app_entry.c`在生产循环消耗arm magic时同步把内部运动基准设为当前tick减30秒，让内部20秒驱动窗与屏幕1500↔1510序列同起点；`tools/monitor_r01_swd.py`去除旧40/1000提示，新增`tools/read_r01_symbols_swd.py`用于逐项只读RAM，`tools/build_v10_ubuntu.py`修正帮助文字。只执行中心10µs往返，无端点命令；构建、下载、实测结果后续补记。
- **R6原因判断更正**：上一条“生产循环抢先消耗arm导致内部计时没重置”的判断不适用于R6构建。`SERVO_R01_PRODUCTION_LOOP_TEST`编译的是`Servo_Control_Update1ms()`生产路径，LCDM旧内部控制函数被`SERVO_ENABLE_LCDM_RUNTIME_UI_TEST=0`排除；`g_r01_diag_*`因此恒为0，不能用它判断R6是否输出。错误的同步计时改动在编译报未声明后已撤销，R7该候选未生成/未下载。改为在生产控制计算duty处和H桥20µs ISR实际on分支增加仅测试构建计数，动作后单项SWD读取；涉及`src/servo_control.c`、`src/hbridge.c`、`tools/read_r01_symbols_swd.py`。R6马达是否转动仍需用户目视反馈，实际桥脚波形未测。
- **R7板测：软件链已接通但电机未动**：`V10.6_TSSOP20_PROD_LCDM_R01_BRIDGE_TRACE_20261119_R7` Ubuntu构建通过，BIN 15,968B SHA256=`60e5648e2598670d7978a7db805b1956a5fa85f81ad0f2c4a465d8766cfee75c`；2MHz under-reset下载后全片SHA256=`5e4b9dbb9307dcdf159f0cece6adad8238405eec259ccdebe6d2b4e0d26c3062`，应用逐字节匹配，尾384B保持，核心Running。十轮1500↔1510后用户报告马达无反应；单项SWD读得生产控制非零duty 12,480次、最大77/1000、最后−76，H桥ISR正向on 0次/反向on 51,188次；反馈范围2068–2071 ADC，动作后目标2048、反馈2070、误差−22。说明软件从模拟输入到duty再到H桥定时器导通分支已通，但**未测物理桥脚PWM波形**。1500名义目标2048低于当前反馈约22，1510也未跨过当前位置，故两档同向；最大实际duty77，调高上限到150并未实际提高输出。批量SWD监控65组读失败，以上采用独立单项读数。当前板为R7已结束/coast。
- **R8源码待板测**：仅在显式arm的1500↔1510测试期间，以当时反馈锚定1500目标，1510相对锚点作小步；使用真实deadband而非16 ADC HOLD退出带，且非零输出在本轮测试设为150/1000，位移达到锚点±40 ADC即锁存coast。新增锚点/偏移SWD遥测；改动`src/servo_control.c`，日常固件路径不采用该测试逻辑。目的为让两档真实形成从当前位置出发的小步和回程；构建、下载、引脚波形及实物动作结果待核。
- **R8实板结果与R9修复**：R8 BIN 16,236B SHA256=`331c09ab0fbbddb9155af8a6d893a238fa097f5659d6451da208f5467a376eb9`；2MHz under-reset后全片SHA256=`01b4f3d73263b50def84b87019c25e10fc8d5b0e60bcebf60d80f8e0230c4a1a`，应用逐字节匹配、尾384B保持、核心Running。显式arm十轮结束后锚点1565 ADC、偏移−483 ADC，生产非零duty96次、最大+150，H桥正向on 822次、反向on 0次；请求期间反馈1565–1576 ADC，结束反馈1592（相对锚点+27）。这比R7静态3-count跨度明显，提示出现小幅位置变化；**用户目视是否看到转动仍待确认，引脚物理波形未测**。R8测试结束coast。源码复核发现反向等待期届满后，`s_reverse_pending_dir`清零但`s_last_drive_dir`仍为旧方向，下一次调用又启动等待，导致反向PWM永远进不去；板上剩余pending=-1与反向on=0吻合。R9在`src/servo_control.c`区分“同一反向请求的等待已完成”，让届满后的该请求越过重复启动等待并执行回程；构建/下载/实测待补。
- **R9反向修复实板结果**：Ubuntu构建`build/releases/V10.6_TSSOP20_PROD_LCDM_R01_REVERSE_FIX_20261119_R9/`成功，BIN 16,240B SHA256=`7d5a6fe8877989dd0aa6f48442808beaa7ed0ef5582bae825fdac79f19e3a1c6`；2MHz under-reset下载后整片20,480B SHA256=`e2579254f562502e645ad163ba9e89c4c9b76490b6ff4e604f03253002182ec4`，应用逐字节匹配、尾384B保持、核心Running。十轮1500↔1510自动结束后单项SWD读：生产非零duty15,329次、峰值150/1000、正向H桥ISR on 42,782次、反向on 84,855次，反向pending已清零；锚点1592 ADC，请求时反馈1574–1623 ADC，结束反馈1609，中心误差−17。显示测试的输入计数21且有效，固件结束coast、核心Running。批量SWD监控62组均读失败，以上为板上累积计数及动作后读数；无法从这些计数单独证明物理PA6/PB0引脚波形，用户可见转动结果待反馈。R01尚未整机验收；下一步根据用户观察决定是否测引脚PWM或调整可见动作幅度。
- **用户现场结论/暂停（2026-11-19）**：用户明确报告R9期间“看不到变化”，要求停止折腾、只讲实际。故本轮**马达目视转动验证失败，R01未通过**；ADC变化和软件PWM ISR计数不能替代肉眼动作或示波器在马达引脚的实测波形。已停止进一步下载、arm和马达动作。当前板仍为R9镜像，测试窗口已结束，H桥当前duty=0、state=coast、核心Running；不将R9当成可交付驱动固件。若用户以后要求恢复实测，先用示波器直接测PA6/PB0等对应桥脚的实际电平和马达端电压，再判断驱动器/接线/马达供电，避免继续盲目改占空或重复动作；此项需用户现场提供探头读数，当前不进行。
- **用户新指令：最低端固定1500µs回中单点实测**：用户已故意将机构转到最低端，明确授权只检验该点能否把马达驱动到1500µs位置。R9停止控制后的`s_last_raw=1609`是旧采样，不能当作当前机械位置；首次SWD连接报DAP协议`IndexError`，第二次重连成功且核心Running、桥当前coast。新源码在`src/app_entry.c`/`src/servo_control.c`/`Makefile`/`tools/build_v10_ubuntu.py`增加独立显式arm中心回归模式：空闲每20ms刷新真实ADC，只有低端范围200–900 ADC允许arm；固定命令1500µs、以名义中心2048 ADC为目标，实时监测反馈，到位/无位移/反向/超时即coast，记录原因。与先前1500↔1510的锚定小步逻辑分开。构建、下载、实板结果待后续逐步记录；当前R9仍在板且不会自动动作。
- **R10构建及调试方法**：`build/releases/V10.6_TSSOP20_R01_CENTER_RETURN_20261119_R10/` Ubuntu构建通过，BIN 16,256B SHA256=`906a00f378dc553d19648bf06e13f59901c40cbe778925ce68acefb0451f7d5d`；`git diff --check`通过。新增`tools/run_r01_center_return_swd.py`，先只读实时ADC/目标/arm状态，只有低端确认且未曾启动才在8秒观察预告后写arm，随后每秒显示ADC和结果。尚未下载；板仍R9结束/coast。R10不是产品固件，目的是单点实测物理回中。
- **R10下载及首次arm拒绝**：下载前只读全片Flash SHA256=`e2579254f562502e645ad163ba9e89c4c9b76490b6ff4e604f03253002182ec4`，与R9本地备份一致，未再复制一份到Mac。2MHz under-reset下载R10，写后整片20,480B SHA256=`b736be330b9697229dca8d2385abd6628ca549db52c50c9ea85fb43d8e6cbccf`，应用逐字节匹配R10 BIN、尾384B保持、核心Running。首次只读实时ADC273、目标2048、arm=0、桥coast；8秒预告后SWD单次读回不可能的ADC=21509，脚本拒绝arm，**没有发生马达动作**。再次独立读回ADC272、arm=0、非零duty计数0、H桥导通计数0、核心Running。修改`tools/run_r01_center_return_swd.py`为多次读取、仅接受0–4095有效ADC且至少3次与中位数相差≤12才准启动；不改固件。实际回中尚未测试。
- **R10第二次未启动与方法调整**：脚本起点多次一致读ADC273、目标2048、arm=0；8秒等待后同一SWD会话连续读取失败，脚本再次拒绝arm。独立重连确认arm=0、ADC273、H桥on计数0、核心Running，无电机动作。`tools/run_r01_center_return_swd.py`改为起点多次一致检查后倒计时直接写arm；固件`src/app_entry.c`收到arm时仍实时检查ADC须在200–900，否则拒绝且保持coast。该改动仅调试方法、不改已下载R10固件；下一次尝试的物理结果待记录。
- **R10固定1500µs回中实板成功（用户目视确认）**：第三次起点一致ADC272、目标2048、arm=0；8秒预告后发送显式arm。用户现场明确报告“回中了”。同一SWD会话动作期间返回不可能ADC=21509及异常结果，舍弃该瞬时读数；独立重连只读确认核心Running、arm=2、active=0、result=2（到位停止）、当前H桥`s_duty=0`/`s_state=coast`。板上记录起点ADC272、驱动请求期间反馈273–2025、峰值duty500/1000、正向H桥on 7,227 ticks、反向on 787 ticks；停止时控制状态目标2048/反馈2025，随后只读live ADC约2195，显示停止后仍有惯性过冲，**不能称精确停在2048或R01整项验收通过**。此轮唯一明确通过的是“从人工最低端给1500µs，马达确实转回中间”，据此确认本板H桥/马达回中方向的物理驱动链路可工作。未测马达引脚波形；当前不再触发动作。R02、1–3µs灵敏度、稳定精度和过冲仍待后续独立验证。
- **R11按用户指令准备1500↔1510µs实物往返**：用户基于R10真实回中结果，授权再试中心附近往返。复用R9已验证的生产控制正反转路径、显式arm、LCDM直接显示，1500目标按启动时反馈锚定；只调测试输出为350/1000，并把本轮位置保护阈值设为锚点±160 ADC，测试完自动coast。修改`src/servo_control.c`、`tools/build_v10_ubuntu.py`；R10仍在板且coast。R11构建、下载与物理往返结果待逐步记录。
- **R11板上往返运行完成，现场目视待用户答复**：Ubuntu构建`build/releases/V10.6_TSSOP20_R01_1500_1510_REPEAT_20261119_R11/`成功，BIN 16,260B SHA256=`7350dd7fc2ab4018d20ea7ec5d2b36564044a86d18dcd526e1d4771f1a6915cb`；下载前整片回读SHA256=`b736be330b9697229dca8d2385abd6628ca549db52c50c9ea85fb43d8e6cbccf`与R10本地备份一致，未重复复制存储。2MHz under-reset下载后全片20,480B SHA256=`c13ab3767545104b954d4ceecfbc0548428a011074a18a0b99c437721e2fb1ca`，应用逐字节匹配、尾384B保持、核心Running。8秒预告后显式arm，十轮1500↔1510各1秒运行并自动回1500/coast。动作后独立SWD读：arm=2、active=0、桥duty=0/state=coast、锚点2197 ADC、请求期间反馈2089–2316 ADC，生产非零duty19,660次、峰值350/1000；H桥正向on 187,989 ticks、反向on 184,274 ticks、位置保护未锁存。结束状态目标2197/反馈2234、误差−37，说明中心回程精度仍未闭环。批量SWD监控65组全失败，不用于位移结论；上述反馈为板上运行期累计极值，**用户是否肉眼看到来回转动仍待答复**。R01整项未通过，当前无进一步马达动作安排。
- **R15连续1500↔1550实操（用户目视确认运行）**：用户明确要求不限10轮、持续动作，并指出必须把ADC反馈接入控制。R14屏幕改为每100ms显示CMD/ADC/TARGET/ERROR；`Servo_Control_Update1ms()`按PA4实测反馈计算位置误差并调整H桥duty。随后构建R15连续测试版，链接器text段16,112B、data段128B，objcopy后BIN 16,240B（路径`build/releases/V10.6_TSSOP20_R01_1500_1550_CONTINUOUS_20261119_R15/`），显式arm后命令每秒在1500和1550µs间交替，移除固定10轮结束及测试锚点位移锁存；ADC失效、堵转等通用控制保护仍生效。用户先报告未动，随后确认“是现在有动了”。这证明目前持续往返动作已由用户现场观察到；因DAPLink再次open failed，当前无法读回R15动作遥测/板上哈希，且无示波器引脚读数。**R15当前保持持续运行，遵照用户指令不停止。**是否长期稳定及ADC误差收敛仍待观察。
- **R16慢转参数**：按用户要求再降速，设置最大duty 200/1000，每侧命令保持2秒，1500↔1550µs无限往返；LCDM同步显示CMD/ADC/TARGET/ERROR。下载后用户确认已经动作。只读SWD数据显示当前1550µs目标2595、反馈2530、误差+65；累计非零请求1,193,165，峰值duty200，反馈累计范围ADC1335–2636，正/反H桥on计数均持续增长，active=1、核心Running。该累计范围跨越连续运行全过程，非稳态摆幅指标。R16继续运行；用户要求完成R01–R22源码/记录问题点，板上运行期间不重启下载。
# 2026-11-19 停转记录

用户同意在查找项目R16问题期间暂停马达动作。通过SWD写`g_r01_production_test_active=0`并置arm=2；回读确认active=0、arm=2、H桥duty=0/state=coast、核心Running。当前板保留R16测试固件，但不会自动动作；不再arm。停转脚本操作已加入`tools/read_r01_symbols_swd.py --stop`。本条覆盖上一条“R16继续运行”的即时状态；运动已停止，后续继续离板软件与需求修复。

## 2026-11-21 接板后R16状态复查

- DAPLink重新出现后只读确认板上仍是归档R16 BIN（详见R19记录），随后通过修复后的远程RAM读取工具采集8帧、实际约3.8秒。核心始终Running；arm=0、active=0、PWM命令1500µs、`input_valid=0`、反馈raw=2256、signed duty=0、`s_state=0`、正反桥导通计数均为0。
- 结论：本次观察中R16没有动作且H桥处于coast；输入无效是因为未启动该测试的内部命令序列。没有尝试重启运动，未复位/下载/写Flash。R01仍未通过，下一项可做的受控实机验证仍需在已知安全位置启动限幅中心步进，并同步采到有效反馈/输出。

## 2026-11-21 R16限幅慢速往返实测

- 用户要求不要只记文档后，复用此前用户确认过的R16参数（1500↔1550µs、每档2秒、signed duty上限200/1000），从当前反馈raw约2256处显式arm；未下载、未复位、未改固件。为Mac→Ubuntu采集增加远程只读attach和有限动作arm能力，脚本`tools/read_r01_symbols_swd.py` SHA256=`9b13a75c14d66755da3fa30d7e32c52633f0db79c10e20d6d8a782cb47889bcf`；`py_compile`与`git diff --check`通过。
- 20帧约10.38秒：命令确实在1500/1550µs间变化，目标在2256/2328 ADC间变化；反馈仅2253–2258 ADC，未显示可确认位移。signed duty峰值200，production非零duty计数30465→36305，正向桥on ticks 327347→389873；反向桥on ticks保持48，核心全程Running。结论：软件目标与正向HBridge请求链路有活动，但本轮没有反馈位移/往返，软件计数不证明PA6/PB0焊盘波形或马达端电压。
- **输入链路范围更正**：R16构建启用了`SERVO_ENABLE_INTERNAL_STEP_TEST=1`；`PWM_Input_Init()`和硬件PA3捕获被编译掉，`PWM_Input_GetCommandUs()`读取的是测试程序通过`PWM_Input_SetTestPulse()`注入的内部脉宽。因此此轮确实证明了**内部脉宽→生产Servo_Control目标→signed duty/HBridge请求**有关联（1500µs约零误差/零duty，1550µs目标+72count/duty约+198），但完全没有验证物理PA3脉冲捕获→驱动链路。此前R15用户目视确认过马达动作、V7.10h基线也已证明硬件驱动可工作；本轮无位移不能据此归咎H桥电路，亦不能把内部注入当成PA3输入验证。下一步先核对R01要求对应的输入来源/控制分支与既有能动作版本差异，不重复验证H桥电路。

## 2026-11-21 对照已动作的R15，重建同一1500↔1550候选

- R15归档确认参数为step=50µs、max duty=350/1000，用户现场确认过马达动作；R16将上限降至200/1000。为避免继续用偏低档位误判，修正`tools/build_v10_ubuntu.py`：增加可配置dwell并让manifest如实记录step/max duty/dwell（此前production manifest把step写死为10µs，虽编译flags实际为50µs）。Ubuntu构建R17：50µs、每档1,000ms、350/1000，BIN 16,240B SHA256=`045558f3095ed9dc0bb876be15bbb82bde91ad8d6a36b2be0e670a8162d859fb`，归档`build/releases/V10.6_TSSOP20_R01_1500_1550_350DUTY_20261121_R17/`。
- 下载前全片备份为R16，SHA256=`1d4058ff42797b7ef4671866118528a96fd730fe621005bf0541537c55186f24`。R17按2MHz under-reset下载；写后整片20,480B SHA256=`8ca4ffe7c371e99addd3bb60a5a5ed9943a9ff1371a886ac7b24fddd4451ca2b`，16,240B应用逐字节匹配R17 BIN，尾384B保持全FF，核心Running。
- 显式arm后20帧约10.37秒：命令1500/1550µs、目标按相对起点映射变化，raw ADC仅2253–2259；signed duty峰值350，nonzero request计数152→6,826，正向桥on ticks 4,557→131,295，反向桥计数未增加。未观察到反馈位移。第一次coast连接遇DAPLink `IndexError`失败；立即重连成功执行stop，随后3帧约1.09秒确认active=0、duty=0、正向计数冻结、核心Running。当前板为R17 coast，未复位/重下载。
- **停机后只读快照**：core Running；arm=2、active=0、输入有效且为1500µs，目标/反馈均2256 ADC、误差0、HOLD；位置报警锁存=0、堵转计时=0。累计生产非零duty请求28,404次、峰值350，反馈范围2252–2257 ADC。内部输入、目标和控制请求均已进入闭环，未见锁定/报警阻断；这些计数不等于实际马达位移。板保持coast。
- 用户报告本轮LCDM和马达均无可见变化；测试已coast。LCD此前已验证，本轮不重复检查。

### 2026-11-21 反向命令配对ADC诊断复核

- **构建/下载**：Ubuntu候选`build/releases/V10.6_TSSOP20_R01_GUARDED_ADC_PAIR_REVERSE_20261121_R3/`，step=50µs、dwell=1000ms、signed duty上限160‰、锚点命令1550µs、raw或filtered相对锚点达到8 count锁存coast、5秒总超时；启用每批4个ADC子样本及同批VDD采样。BIN 15,676B SHA256=`d60c0acb1251724570083c88175940e3f3b73757b070d5b3c2100f01bc1b9f56`，`flashed=false`仅指构建器manifest默认字段；本轮随后确实经2MHz under-reset下载。下载前全片SHA256=`531ebfe856a2e1892ac1e3deb46e108548df0017805085d66bb4be2715300187`；下载后整片20,480B SHA256=`a3b9869f4ba0519be65e6bac131bdbe8f48f7ac05ec47ff84ab8756dce3aa45a`，应用15,676B逐字节匹配BIN，下载前后未写区域4,804B一致，核心Running。读回见`build/board_readback/20261121_pre_guarded_adc_pair_reverse_r3/`与`post_guarded_adc_pair_reverse_r3/`。
- **动作与结果**：arm前3帧反馈raw/filtered均2526、VDD=3237mV、duty与桥计数均为0。显式arm后40帧、SWD采集耗时25.593秒；命令记录含1500/1550µs，目标方向设计为1550→1500µs。位置锁存原因仅raw位（reason=2），anchor filtered=2525、anchor raw=2522，锁存时raw相对锚点+8，filtered相对锚点−1、filtered最大位移2；有效duty峰值60‰，正桥tick增加63、反桥tick为0，VDD=3235mV。锁存后active=0、arm=2、HBridge当前duty=0、核心Running。锁存时四个ADC子样本为2524/2523/2536/2536，VDD=3235mV；单批内跨度13 count，滤波反馈没有相应的反向变化。
- **判定/下一步**：本轮**未验证反向驱动**：软件在到达1500µs反向阶段前已因raw锚点变化锁停；只记录到短暂正桥计数，不能判断实际机械位移、ADC瞬态来源或反向PWM方向。静止基线四样本与运动期间子样本不一致且同批VDD估值稳定，说明不能把偏移归为持续VDD下降，也不能排除快速地弹/输入采样瞬态。此次raw guard对单次聚合值立即锁存，可能被短时采样变化触发；保留其保护行为，不再用该镜像重复arm。后续先增加锁存瞬间的命令/误差/duty/原始子样本遥测，并审查arm进入时序及ADC子样本跨度；在原因可解释前不重复主动动作、不放宽保护阈值。
- **R4锁存遥测版**：在`src/servo_control.c`加入一次性锁停快照（锁存时间、输入脉宽、反馈raw/filtered、目标、误差、锁停前桥占空）；`tools/read_r01_symbols_swd.py`增加这些字段和摘要。`tools/build_v10_ubuntu.py`同步保留ADC子样本/VDD诊断编译选项并校验实际gcc宏。`py_compile`与`git diff --check`通过，Ubuntu构建BIN 15,732B SHA256=`796b16593864a9eaa4f9acad131b5bb6af0f328df048a89f1834d8f38dfdce04`，归档`build/releases/V10.6_TSSOP20_R01_GUARDED_ADC_PAIR_REVERSE_20261121_R4/`。下载前全片SHA256=`a3b9869f4ba0519be65e6bac131bdbe8f48f7ac05ec47ff84ab8756dce3aa45a`；2MHz under-reset下载后整片SHA256=`4bc7ee6d066af5e697ec8cde370c0fab4dbd4b8c93a8ccb57e3a05881e5d1262`，应用与BIN逐字节匹配，应用区后4,748B保持不变，核心Running。启动后只读确认active=0、arm=0、duty=0、raw/filtered约2524、VDD=3237mV；没有arm，锁停快照为零（待下一轮受限触发时读取）。R4默认不动作；当前板况已由R4替换R3。

### 2026-11-21 R01锚点、ADC采样及屏幕诊断修正

- **确认错误原因**：R4/R5配对采样显示，测试停在1550µs锚点、误差仅0–2 ADC时仍记录约60‰输出。源码原因为闭环在HOLD稳定确认之前把`boost_duty`作为最低输出，即使误差已在死区附近；raw反馈随输出偏移并先触发保护。R6在`src/servo_control.c`加入R01诊断专用死区coast。R6以标准41.5周期采样下载后，首次读取仍显示反向PWM计数增加、ADC raw短时变化达到23、filtered变化约3，raw保护停机；四样本子通道变化较大，不能将raw跳变直接认作机械位移。
- **ADC对照**：R5/R7使用239.5周期长采样、每批VREFINT/VDD配对；R7仍出现raw阈值触发，未证明长采样单独解决问题。各批VDD估值范围存在随时间变化，R02仍未通过。R6、R7两版的测试命令仍会按1秒周期往返，因此桥计数可能混入来回动作；不得将这两版数据用作单向定位结论。
- **一次单向序列**：R8将非阶梯测试改为锚点coast 250ms后只切换一次命令，并保持至8-count锁存或5秒超时；采用239.5周期采样、signed duty上限160‰。构建BIN 15,744B SHA256=`f1b12f5d48bf5b7b4a76e72103a3800cc6027acfbb307c155103cd035734f176`。下载前整片SHA256=`2ca908e24f40a9961335abd1ef5524210fd261d8bbb1790fda4d88e5156aeb63`；下载后整片SHA256=`da36879d71c7bd5e976189a365d572a45dab86a5baaf62ef22dff260e49fbd6b`，应用匹配且尾384B保持。arm后1500µs单次命令目标2454、反馈2522、误差−68，软件signed duty峰值−160、反桥ticks增加36,688；raw/filtered相对锚点最大位移5/4 ADC，未触发位移锁，5秒超时后active=0、arm=2、HBridge duty=0。ADC没有达到目标，且用户现场未见明显动作/显示差异；本轮只能确认软件命令→负duty请求→反向桥软件计数，不能确认PA端波形或机械位移。超时快照中的`ServoStatus.motor_duty`仍保留−160，但实际HBridge duty已归零；此状态字段不能当作当前输出。
- **LCD同步显示改进**：R9将测试行改为单行`P/T/A/E/D`（命令、目标、反馈、误差、当前HBridge duty），仅命令改变或每秒刷新以控制UART阻塞。构建BIN 15,812B SHA256=`50489293ea4547fc94f4e5e00ccd12250bb9bcf53c5db5fdbe0394fb4a09baa3`；下载前整片SHA256=`da36879d71c7bd5e976189a365d572a45dab86a5baaf62ef22dff260e49fbd6b`，下载后整片SHA256=`8d428113104e48fc7099817c46cab8a23d5f4bcd5507fd0831d7324edd6451df`，应用匹配、尾384B保持、核心Running。板上只读为active=0、arm=0、HBridge duty=0、反馈2526、VDD=3235mV；R9未arm。屏幕新行尚未由人眼确认，R01仍未通过。
- 涉及文件：`src/servo_control.c`、`src/app_entry.c`、`src/tjc_lcdm.c`、`inc/tjc_lcdm.h`、`tools/build_v10_ubuntu.py`、`tools/read_r01_symbols_swd.py`及本记录/需求矩阵。`py_compile`、`git diff --check`、Ubuntu R4–R9构建和写后整片读回通过；没有通过项被升级为整机验收。

### 2026-11-19 离板准备：定点1500µs回中候选

- 审查发现显式R01构建器将步进默认传为1µs，但Makefile要求显式arm诊断步进至少10µs；修正为仅显式/production-loop诊断默认10µs，普通内部步进维持1µs。Makefile中duty上限报错文案由150更正为与检查一致的500 permille。
- Ubuntu TSSOP20构建`build/releases/V10.6_TSSOP20_R01_CENTER_RETURN_DIAG_20261119_R1/`通过；BIN 16,332B SHA256=`2a204ad96fcbf37183948482a8566f3d7ce5e9989f19cb68f49d95b29ac438e6`，ELF SHA256=`695dd49cb92fc42d838327808e8832dae63374ac7b4d6ca0e568c11c846d2fd0`。manifest确认显式arm、10µs配置、单次1500µs回中模式和最大150/1000 duty；`flashed=false`。
- 本轮没有下载或驱动机构。此候选上板前仍须先只读识别并备份当前镜像；上板动作须明确ARM，源码限定反馈起点ADC 200–900、最大9秒，目标±24ADC停止，反馈错误方向超过12ADC立即coast。回中精度、实际位移及保护响应均未验证。
- **离板回归摘要**：Ubuntu R01候选构建成功（BIN/ELF哈希见上）；首个构建尝试因默认输出目录`build/releases/V10.6`已存在而在本机拒绝覆盖，改用唯一输出目录成功，未触碰旧产物。临时目录主机回归：PWM捕获4种配置各46/46，参数9/9，源码控制流29/29；R02 ADC两配置各60/60；R03时间19/19、速度20/20、LCDM observer19/19、RX ring171/171；R05质量15/15、等效对象10/10；R07调整22/22；R08轨迹17/17；R09制动8/8；R10制动缩放12/12；R11稳定计时48/48；R13 mock Flash 33/33；R15故障/欠压路径13/13，另外LCDM故障遥测分支检查通过。显式计数合计749项通过、0失败；均为主机/模拟检查，不证明硬件行为。产物仅写入`/tmp`后清理，项目目录没有复制回归二进制。

## 2026-11-21 内部脉宽阶梯与ADC联动核验（R20）

- 修复两项测试构建缺陷：Makefile此前未把阶梯/驻留宏传给编译器；首版位移判定又把滤波启动差当成机械位移。R20改为1500→1510…→1600µs、每级1秒；以启动raw ADC为基线，脉宽上升后连续3次raw变化≥8才回1500，连续3次回到±5才停止；到1600仍无变化即coast。最大signed duty 350/1000。
- R20 BIN 16,588B，SHA256=`6771734d89ce8f11e919087a5adf91b66f7874acb5a42ccb72bcfb85a5fc5ccd`；实际gcc命令含阶梯、10µs级距、1000ms驻留和350 duty定义。2MHz under-reset下载后整片20,480B SHA256=`bd927ada9828ae76e68bff303452b2ada2f631515667fc33c7034139cdef0981`，应用逐字节匹配、尾384B保持；核心Running。
- 显式arm后命令覆盖1500–1600µs全部11级；raw基线2255、变化范围0–3 ADC，滤波反馈2256–2257。1600µs时目标2400、反馈2256、误差+144，软件duty请求达到350；无ADC跟随，固件到上限自动coast（结果码4）。停机后active=0、H桥duty=0、核心Running。**结论：内部命令→位置目标→控制duty请求已接通；本次ADC未见机械位移。**
- R18曾因Makefile漏传阶梯标志而实际运行1500/1510交替，已立即stop；R19首个阶梯版本把反馈滤波初始差误判成位移，已由R20修正。当前板为R20 coast。

## 2026-11-21 LCDM可见阶梯复测（R22/R23）

- 为确保LCDM每次重绘都选回page 0，`src/tjc_lcdm.c`的R01状态页每次发送`page 0`后再显示`CMD/ADC/TGT/ERR`；`src/app_entry.c`将测试序列固定为1500→1510…→1550µs，每级1秒，反馈确认后再回中。R22加入raw ADC峰值和相对启动滤波反馈差遥测。构建R22 BIN 16,680B，SHA256=`f3b8b1e3ef5476b2369a700057f135efb9e005abe9c6e488f2ec951d5f6588fb`。
- 用户随后明确纠正目视结果：R22期间马达有动作但LCDM不变；R23期间屏幕和马达均无可见变化。因此R22/R23均不得记作屏幕显示通过。UART发送计数和HAL无发送错误只证明MCU侧发出数据，不能证明屏端实际更新。R23全阶梯变量变化与低占空H桥计数也未转化为可见运动。
- **R24按已验证组合回归**：源码恢复此前R5用户确认可见的`page 0`初始化、`fill 20,70,440,100,65535`和蓝色`xstr`坐标/颜色；阶梯上限改为由编译步进参数计算，允许复用R16已确认动作的1500↔1550µs、200/1000、每档2秒。BIN 16,672B SHA256=`9faca04751b91b2049f2a5fd906ade1e4d441607289283c4f3d96e73b3be8e4d`。
- R24按2MHz under-reset下载；应用区逐字节匹配、尾384B保持，整片SHA256=`6e867a6a6edf9dc5f76d1f7b0729bb780280cd75e54079f8e890eabd1a636394`，核心Running。自动arm后命令1500/1550µs均出现，反馈raw范围2420–2527（启动2433），滤波反馈范围2415–2509，峰值raw位移97；结束结果码3，raw回到基线+3、滤波回到锚点−5，满足当前源码回中门槛。测试后active=0、实际duty=0、核心Running，LCD UART TX错误计数0。**屏幕及此次马达是否可见由用户现场确认；未收到本轮目视确认前不判显示/实体动作通过。**
- **当前板况：R24测试已结束并coast。** R01仍未通过整项验收；本轮屏幕实显和马达可见动作待用户反馈。GitHub推送因本机GitHub凭据失效未完成。

## 2026-11-21 回归V9.x P50页面及PA7发送链（R25–R28C）

- 用户报告R22马达有动但屏幕未变，R23屏幕/马达均无变化；R24后用户仍指出屏幕无刷新。撤销此前仅凭UART计数判定显示已验证的结论。
- 对照`v9.0-customer-pid-baseline`和`v9.5-internal-pwm-stable`：旧P50页面使用固定标题与P/T/A/E行，值写入P行的x=286、y=42 LCD坐标；旧路径通过PA7 GPIO按SysTick逐位发串口，并在每条命令后留间隔。R25虽复用页面坐标，仍走USART1硬件TX；R26改PA7 GPIO发送并用R16的1500↔1550µs、200/1000、2秒组合，但SWD未抓到1550状态，用户实屏结果仍失败/未证实。
- R27纯显示版原定每秒切换1500/1550并强制coast，但发现`SERVO_R01_LCD_ONLY_TEST`只出现在构建清单、未由Makefile传给gcc，显示测试分支未编入。该构建失败原因已修：Makefile增加宏映射和前置条件；构建器强制检查实际gcc命令含LCD-only及PA7 soft-TX宏，并修正对应版本字符串识别。
- **R28C独立显示测试**：构建`build/releases/V10.6_TSSOP20_R01_P50_LCD_ONLY_PA7_20261121_R28C/`通过，BIN 13,208B SHA256=`dab0ec9146e06ed2419f8b4809a1347785fb472c114b04324b43c9dcbf4cb956`。gcc实际命令含`SERVO_R01_LCD_ONLY_TEST=1`、`SERVO_TJC_SOFT_TX=1`。2MHz under-reset下载后应用区逐字节匹配、尾384B保持，全片SHA256=`554e159f7adf1ef919e6b5580eadc3656652aa2b578e6fcda869b3b0cf239bd2`，核心Running。
- R28C之后用户确认LCD屏幕没有可见变化，纠正此前把软件命令交替误报为屏幕刷新。对照V9.5确认当前软串口LCD路径缺少波特率恢复及页面初始化；此次修复在PA7 soft-TX启动时依次尝试9600/38400/115200并将屏幕和发送端统一设为9600，恢复`bkcmd=0`、`dim=100`、`page 0`、`sendxy=1`初始化；绘制P50时在`cls`后等待30ms，并在LCD-only测试中禁用并行的旧页面刷新，电机仍强制coast。变更文件：`src/tjc_lcdm.c`、`src/app_entry.c`。
- **LCD刷新实板通过**：Ubuntu构建`build/releases/V10.6_TSSOP20_LCD_PA7_RECOVERY_20261121_R1/`，BIN 11,308B，SHA256=`f3ae6ed5feb4ffac38b29a5a095047de22ff8bf41e832c7ee05b3cbf0e654c02`；下载前板全片备份SHA256=`554e159f7adf1ef919e6b5580eadc3656652aa2b578e6fcda869b3b0cf239bd2`。2MHz under-reset下载后整片读回SHA256=`54a304e7dc2435aab4acd3083a7b9cba5b15abecb2a809f40389c9e26e6ac76f`，应用区匹配BIN、保留尾384B未改、核心Running。用户现场确认屏幕已打通。当前运行R1 LCD-only诊断固件，P行每秒切换1500/1550µs，H桥持续coast；仅屏幕刷新通过，R01运动/反馈验收仍未通过。
- **R2运动联调失败并已停止**：保留R1波特率修复，使用生产控制路径、显式SWD arm、1500/1550µs每档1秒、duty上限350‰。启动后输入变化已证实，但`ServoStatus`持续`NO_SIGNAL`、duty=0，反馈2348–2353 ADC，正反桥导通计数为0。现场目视无马达动作。复核发现状态页此前每100ms同步重画全部数值，阻塞主循环；R3将无变化时的整页刷新改为1Hz、命令变化立即刷新。R2 BIN/板况及完整回读在`build/releases/V10.6_TSSOP20_LCD_PA7_MOTOR_1500_1550_20261121_R2/`及`build/board_readback/20261121_pre_lcd_refresh_throttle/`。
- **R3危险运动复盘**：R3只改上述LCD刷新节流，构建BIN 15,376B，SHA256=`a119b05192c263e7090de184f9215c1bd32f71c0767f5b22742f7fd672df224b`；下载前整片SHA256=`acb619dcb81c5786070e31f9cedb2f9dbb8781c40eb5a502391023b0f25b520f`。2MHz under-reset下载后应用区与BIN匹配、尾384B保持、整片SHA256=`c0c61929238e4daa80d8ebd4f9d06a41bc2a8e64c91c893273dc48f3c13bd6d8`。显式arm后不足5秒，SWD读到反馈ADC范围373–3507、滤波范围92–3884、duty峰值350‰，正/反桥导通tick分别增加44,038/32,946；用户报告齿轮已被打坏。停止请求后active=0、arm=2、软件/H桥当前duty=0，反馈ADC=3751，状态仍报误差−1408 ADC。R3不存在有效位移锁和总时长保护，且把350‰错误用作非零输出下限，导致动作幅度不受限制。
- **R4 guarded方向诊断**：`src/servo_control.c`删除强制最低duty，增加从启动反馈起±8 ADC锁存coast；`src/app_entry.c`在触发位移锁或5秒后停机；LCD改成命令变化时单条`P/ADC`显示；构建器记录并核对位置阈值，SWD读工具增加锁存/位移遥测。Ubuntu构建通过，BIN 15,284B SHA256=`a84f81f0dfa59d00ac0739c6ddbfa508ace99f05de451f11e50d3a218b3d10fc`。2MHz under-reset下载后应用逐字节匹配、尾384B保持，整片SHA256=`01884e6ec93d940dc1d1e45c79bd57d34f682837fea3c8da5951327ca678d1c2`。首次受保护运行中命令1500/1550µs、目标差72 ADC、正向duty峰值80‰，桥正向导通；反馈2359–2361（锚点2360，最大位移1），5秒自动停止，active=0、arm=2、H桥coast。80‰不足以验证方向。
- **R5受保护增档**：最大duty 120‰，仍为±8 ADC锁存和5秒超时。BIN 15,284B SHA256=`eb30a0030190ec7d87a38115620e81a18c1f607216988e72b1963cdd509cf022`；下载前全片SHA256=`01884e6ec93d940dc1d1e45c79bd57d34f682837fea3c8da5951327ca678d1c2`，下载后全片SHA256=`5f8c5f7b893f9add3ba7b425b2ebde95d7de688ab4336f9edcfd4ca71837b016`，应用匹配、尾384B保持。正向PWM和H桥导通确认，5秒内ADC最大位移1 count，未带动反馈；超时后active=0、H桥coast。证据`build/board_readback/20261121_pre_guarded_direction_r2/`、`post_guarded_direction_r2/`。
- **R6正方向小步已确认**：最大duty 160‰，启动锚点2362 ADC；1500→1550映射目标2362→2434（+72）。控制输出正duty+160，正桥导通1,556 tick；滤波反馈增加至2371（+9），触发±8 ADC锁存（采样最大位移9），active自动清零、软件和H桥duty=0、核心Running。原始ADC短时峰值2411，明显大于滤波变化，原始/滤波差需继续保留区分。该数据确认此板当前接线下“目标增加→正duty→反馈ADC增加”的首个小步方向；未完成往返、线性及动态误差验收。BIN 15,284B SHA256=`87def78ec0f0dbe80f112312a8529c3e10bba6a67178597c45580a053c5b3596`；下载前全片SHA256=`5f8c5f7b893f9add3ba7b425b2ebde95d7de688ab4336f9edcfd4ca71837b016`，下载后全片SHA256=`68413da29041ede14734be89bbce81dd8b67a11b0447f028df0971c3583cd4ed`，应用匹配、尾384B保持。正向触发后自动coast；当前固件锁存，不会重复动作。
- **R7反方向小步已确认**：同一160‰上限、±8 ADC锁存、5秒超时，锚点设为1550µs，切到1500µs后目标2424→2352（−72）；实际duty=−160，反向桥tick增加2,108，滤波反馈2424→2416（−8），最大锚点位移8后锁存，active=0、H桥duty=0、核心Running。与R6合并确认本板正向duty对应反馈ADC增加、负向duty对应反馈ADC减少；这里只验证各方向最多8 ADC的小步，不能据此判定50µs全行程、往返误差、速度或稳态性能通过。构建BIN 15,284B SHA256=`cb0aa5f13d9feb1cc04cd56e0f0443e039d97bd214e7670162f23d935e2a306b`；下载前全片SHA256=`68413da29041ede14734be89bbce81dd8b67a11b0447f028df0971c3583cd4ed`，下载后全片SHA256=`0aa48dd7049ed26e20dda85f610c2fdc536d3f4b4e0e2ee5dc46864558227c67`，应用匹配、尾384B保持。当前板为R7，显式arm已解除、位置锁存、软件/H桥duty=0。
### 2026-11-21 R11单次反向诊断及安全锁原因

- 沿用用户确认过的V9.x LCD绘图区域与CMD/ADC/TGT/ERR文本；构建后下载R11生产LCDM测试版。候选`build/releases/V10.6_TSSOP20_R01_REVERSE_350CAP_1S_20261121_R11/`，BIN 15,252B SHA256=`b33234aeb364dff7cf1cbc179929258e9cf9c5dbbc7e85c1b5a57077013d93c8`。下载前R10整片SHA256=`07ac8154e72c2b3a73608cf3c96c41dbf06f791e4d6c77aa4bf3ca364fa7e152`；下载后整片SHA256=`314d5520d3bb48d75635df34c70b40d01055b617bd135db557c4944a0194cca0`，应用区与BIN逐字节相同、尾384B未变、核心Running。板版本字符串仍是通用`P50 V10.6PRODSTEP`，未区分R11，是版本标识缺陷。
- 显式arm后只触发一次1550→1500µs反向命令，最大duty实测210‰（配置上限350‰）；R01保护锁存后自动停机，未重复动作。16帧SWD采集约11.44s，反馈过滤值2519–2524、raw 2487–2523；anchor过滤位移最大5 count、raw位移最大37 count，VDD 3232–3235mV。锁定原因位2对应raw相对anchor达到8-count门槛（本次最大37），不是动作成功判据。结束只读快照：active=0、arm=2、HBridge duty=0、正向on-ticks=0、反向on-ticks=2041、核心Running；signed duty状态为0。实际PA脚波形及可见机械位移未独立确认。
- **结论与纠正**：这次没有通过R01。之前把350‰上限及粗略限时直接作为下一步，是未先解决raw ADC安全锁误触发和反馈采样跳变的逻辑缺口；本次锁止证明保护生效，不能据此宣称反馈方向错误或马达动作成功。下一步先离板追踪raw ADC批次、过滤器与position guard的取样语义，并补齐逐帧guard触发前后日志；修正后以唯一版本标识重建。未完成这些前不再触发马达、不扩大duty、不碰端点。
### 2026-11-21 R12恢复原有LCDM主页

- 根因确认：R11诊断绘图主动发送`page 0`、`cls 65535`，再以`fill 20,70,440,100`覆盖主页，故屏幕只剩单行；仅复用`fill/xstr`格式并没有恢复9.x的多控件首页。
- 修复：移除清屏/矩形覆盖；R01诊断值改送入现有`send_home_page()`的P00遥测控件（n0–n5、j0–j2、t0/t1），保留原TJC页面对象及100ms缓存刷新。LCD-only诊断也继续调用原主页刷新。版本标识改为`P50 V10.6R12LCD`。
- Ubuntu构建`build/releases/V10.6_TSSOP20_R01_HOME_UI_20261121_R12/`通过；BIN 15,096B，SHA256=`db2c3f091ad0a2821df5ed019cd55e630e3c95919d3880970750c7cc2b77406f`。下载前R11只读状态active=0/duty=0；R12通过2MHz under-reset下载。写后全片20,480B SHA256=`87c72032afd272b1ee02317647a418c8d3fab6d5709eb8be08c4e6e50f0e08c5`，应用逐字节匹配、尾384B与R10前备份相同、版本串正确、核心Running。
- 写后RAM只读：active=0、arm=0、duty=0、正反H桥计数均0、核心Running；没有触发运动。R12已验证固件路径不再清屏/覆盖且主页控件发送路径编译下载成功；实体屏幕是否显示完整多项主页仍需目视确认，不能以UART计数代替屏幕显示验收。
### 2026-11-21 R13清除单行残影并强制重载主页

- 用户确认R12仍未恢复9.x多项主页。现场实际原因：R12虽停止画单行，但未擦除R11留下的显存覆盖；仅发对象值并不能清掉旧像素。R13在PA7初始化加入`ref_stop`、`cls 65535`、page1→page0页面切换、`ref_star`，再继续用既有P00 `send_home_page()`更新控件；未改控制环、未arm电机。
- Ubuntu构建`build/releases/V10.6_TSSOP20_R01_HOME_RELOAD_20261121_R13/`通过；BIN 15,188B SHA256=`749dc0207236f6f9cc4ea200b73d3bae61ef5575865f6c9a9c6ccd074b3ca49e`。R13通过2MHz under-reset下载；读回整片20,480B SHA256=`a23aae6f7e605ac9d23fcb3410cd72a66b7fcefd42715b5581a59823340144b0`，应用逐字节匹配、尾384B保持、版本`P50 V10.6R13LCD`、核心Running。
- RAM只读确认active=0、arm=0、duty=0、正反桥tick均0；LCD TX命令计数28、错误0，包含新的重载序列。计数只能证明软件执行了发送路径；用户尚未报告实体屏幕是否恢复多行，故显示项仍未通过。
### 2026-11-21 R14B复用V9.x P50整页绘制

- 用户要求先恢复显示。R12/R13的主页控件路径均失败；R14B改用现存`run_lcdm_runtime_ui_test()`与`lcdm_draw_p50()`整页绘制（标题、P/T/A/E/H五行、底栏）及PA7软发送。`SERVO_HBRIDGE_FORCE_COAST=1`，不驱动马达。
- Ubuntu构建`build/releases/V10.6_TSSOP20_R01_P50_RUNTIME_UI_COAST_20261121_R14B/`通过；BIN 19,036B SHA256=`6e9b060737f02440abbb51d2d0925d9f14e2334f828cf5456bc62ccde1b19671`。首次构建RAM超16B；关闭此路径未使用的USART RX后构建通过。R14B经2MHz under-reset下载，整片20,480B SHA256=`82ec502ff5b8dd18eed8762619d3355689709659465e4f845531fe7772c0b621`，应用逐字节匹配、尾384B保持、核心Running。
- 目前验证到旧整页绘制入口已经运行且H桥强制coast；实体屏幕显示仍以用户目视为准，尚未记为通过。

### 2026-11-21 R15修复PA7软发送与UART复用冲突

- R14B仍无屏幕显示。源码追查发现：旧整页绘制确实走PA7 GPIO软串口，但波特率切换辅助函数随后调用`HAL_UART_Init()`，把PA7重新复用为硬件UART，导致后续GPIO位操作无法到达屏幕。
- R15只在`SERVO_TJC_SOFT_TX=1`时跳过这两处硬件UART重初始化，保留原有P50整页绘制和PA7软发送；硬件UART模式行为不变。无电机动作：`SERVO_HBRIDGE_FORCE_COAST=1`，测试不arm电机。
- Ubuntu构建通过，BIN 18,204B，SHA256=`fc625b0395da03e3106793a1edb9ecd011d4a0299e2863f8f6bf9cebc6fc8882`；manifest `build/releases/V10.6_TSSOP20_R01_P50_RUNTIME_UI_COAST_20261121_R15/manifest.json`。2MHz under-reset下载成功，目标复位后Running。整片20,480B读回SHA256=`89d81f26c775ee4ced2815ef67a743cfb311a33c1738c8ea605977c1632ebc29`；应用逐字节匹配BIN，尾384B与R14B下载前镜像相同，版本字符串`P50 V10.6SIMB2C`。读回证据 `build/board_readback/20261121_post_r15_display_fix/`。
- **屏幕是否恢复尚未通过**：软件/镜像链路已核实，最终画面需用户目视确认；此前R14B“没有显示”仍记录为失败，不以下载成功代替显示验收。

### 2026-11-21 R33恢复已显示过的LCDM直绘路径

- 更正前条：R15跳过UART初始化后，用户仍确认屏幕完全无显示，因此“PA7被UART重映射”不是已证实的显示根因，不能再据此宣称修好。
- 对照已确认有显示的R5源码，发现`TJC_LCDM_ShowR01Status()`原先直接发送`page/cls/fill/xstr`绘制P50页面；后续改成只更新缓存，依赖主页控件刷新。R33恢复R5直接绘制实现，继续用PA7 GPIO软发送，波特率保持230400；初始化不再把面板改成9600。页面每秒交替1500/1550及ADC/目标/误差。H桥强制coast。
- R33构建通过：BIN 12,236B，SHA256=`bebe2c6566095bd93139d42a719d825da45dd810145b79dc80103cd608c6dd19`，manifest `build/releases/V10.6_TSSOP20_R01_P50_DIRECT_DRAW_SOFTTX_COAST_20261121_R33/manifest.json`。已调用2MHz under-reset下载，下载器报告目标Running；随后Ubuntu SWD整片读回失败（DAPLink报告`open failed`，本轮无法确认写后镜像/哈希）。下载期间无电机动作指令；候选编译含H桥强制coast。
- **显示仍待用户目视确认，R33尚不能记为通过。** 当前显示差异已收敛为R5直接绘图代码与运行时P00控件缓存路径的区别；若R33仍无显示，下一步需查PA7实体线上波形/面板接收状态，不能再只靠软件发送计数下结论。

### 2026-11-21 R33无屏幕响应；R34切回R5硬件USART

- 用户确认R33上屏幕完全没有反应。R33采用PA7 GPIO软发送，不能作为有效通讯方案；撤销其“已恢复可见路径”的判断。
- R5已目视显示成功的构建清单明确为`SERVO_TJC_SOFT_TX`未启用、`SERVO_TJC_UART_ALT_PINS=1`、230400 baud；因此本次复用R5硬件USART1 TX（PA7 AF8）及直接`page/cls/fill/xstr`绘制，不再用软发送。纯显示循环每秒切换1500/1550，H桥强制coast。
- R34 Ubuntu构建通过，BIN 13,076B，SHA256=`d10b9386385ccda7e636c39ebe4a7750c6fe09eb37f7146b3b86033583d012cf`；输出目录`build/releases/V10.6_TSSOP20_R01_P50_DIRECT_DRAW_USART_COAST_20261121_R34/`。2MHz under-reset下载器报告目标复位后Running；本次SWD写后整片读回未完成（DAPLink曾报`open failed`）。
- **用户目视确认R34屏幕现在有显示，显示链路通过。**电机保持强制coast；R01整项及本次写后读回校验仍未完成。

### 2026-11-21 R35输入到H桥占空单次诊断

- R34为显示恢复专用版，H桥被强制coast，因此它不可能产生马达PWM；此前把它当作输入到PWM诊断是错误的。R35保留R34已确认的USART1/PA7 AF8/230400直绘方式，LCD新增`PWM DUTY`行读取`HBridge_GetDuty()`；控制模式改为一次受SWD arm触发的1500→1550µs诊断，最大占空200/1000，位移阈值8 raw ADC count，1秒超时，不做往返/端点扫描。
- R35 Ubuntu构建及下载成功：BIN 16,116B，SHA256=`9033ec7c966607db3aa445777a151d4ce3b2cf1046e654a65547e454544c4fc9`，目录`build/releases/V10.6_TSSOP20_R01_INPUT_TO_PWM_LIMIT200_20261121_R35/`；下载器报告复位后Running。SWD触发成功，运行后arm=2、active=0、HBridge当前`duty=0/state=coast`、核心Running。
- 运行遥测：命令到1550µs，目标2514、反馈2446、误差+68；峰值HBridge duty=+200/1000，非零duty计数68，正向桥ISR导通计数1093、反向0。raw ADC相对锚点最大位移23 count触发保护（原因位2），滤波反馈最大位移4 count；未证明该raw跳变是实体转动。VDD估值3237mV。动作自动结束并coast。
- 结论：**输入脉宽→控制目标→软件HBridge duty/正向桥PWM调制计数已观察到变化**。这些软件计数不等于PA6/PB0物理焊盘波形；尚无示波器记录，故物理输出波形与马达是否实际动作仍待确认。LCD `PWM DUTY`行实屏显示待用户确认。

### 2026-11-21 R36反向输入到H桥占空诊断

- 用户指出不能只检查一个方向，并确认H桥既有映射继续沿用：正向PA6+PB0，反向PA1+PA2；不重复怀疑或要求用户重测已验证的H桥硬件。
- R36保持USART1/PA7 AF8/230400及P50直绘，使用已确认的R35 `PWM DUTY`实时字段；一次SWD arm后先锚定1550µs，再切换到1500µs，最大duty 200/1000、raw位移阈值8、1秒超时。BIN 16,112B，SHA256=`628634d8e64160673b0172aaeff09c942047d613a7e1ef3a898bd11b90283cf9`，目录`build/releases/V10.6_TSSOP20_R01_INPUT_TO_PWM_REVERSE_LIMIT200_20261121_R36/`。下载器报告复位后Running。
- 反向遥测：输入1500µs、目标2420、反馈2486、误差−66；HBridge duty达到−200/1000，反向桥导通计数997、正向0。raw位移−26触发保护（原因位2），滤波位移最大6；自动结束后active=0、arm=2、当前HBridge duty=0/state=coast、核心Running，LCD UART发送错误0。
- **结论：**R35/R36分别观察到输入变化后软件HBridge duty正向+200与反向−200，且仅对应的正/反桥ISR计数增加。两轮均已自动coast；该软件链路检查不取代实体PWM焊盘波形读数，也不能据计数推断马达实际转动。R01整项仍未通过。

### 2026-11-21 放宽诊断保护及LCDM四路H桥PWM显示（R37–R41）

- 用户要求先放宽位移保护使响应可观察，再逐步收紧。R37/R38正向保护32/64 count时，滤波反馈分别+24/+52；R39反向64-count时反馈−60。raw门限分别触发后均自动coast。
- R40将保护上限放至128 count，仍为duty≤200/1000、单次1秒。1500→1550µs运行到超时：滤波反馈位移+88、raw峰值99，非零控制更新484次；正向桥导通1437 ticks，目标附近反向修正1980 ticks。结束active=0、HBridge duty=0/state=coast、核心Running。BIN 16,116B SHA256=`98e53285b294003bfda6c9e1a64e70107c73e083471da697a9306ca603c8f4e9`。
- 按用户要求，R41新增LCDM四路占空显示，映射到PA6、PB0、PA1、PA2，单位permille；正向时PA6/PB0显示同一duty，反向时PA1/PA2显示同一duty，其余两路为0，coast四路全0。实现通过`HBridge_GetInputDutyPermille()`读取状态/duty并映射，屏幕分两行显示`PA6/PB0`、`PA1/PA2`。构建BIN 16,244B SHA256=`627e7ba2e7df0082b555959b87c0b3fd4c30147cf91556ddc9faa25b1ba77c74`；2MHz under-reset下载，核心Running。待机SWD读数duty=0、桥正反计数0、LCD UART错误0；一次arm测试后反馈位移+83、正向计数1559、反向修正1926，自动1秒超时coast，当前HBridge duty=0/state=coast、active=0、核心Running。
- **当前待确认**：用户尚未反馈R41 LCDM是否实际看到四路数值切换。LCD数值是按固件HBridge状态映射的请求duty，不是外部引脚电压采样；R01整项仍未通过。

- **R41四路PWM显示重试**：按用户现场观察请求，通过SWD重新arm现有R41（未下载/复位）；沿用1500↔1550µs、duty≤200/1000、128 ADC位移保护、约1秒动作窗。读板确认命令到1550µs，控制器峰值请求200/1000，累计正桥计数3426、反桥计数4787；反馈锚点2598 ADC，监测最大滤波位移110、raw位移114。抓取时仍在动作，随后自动停止：active=0、arm=2、HBridge duty=0/state=coast，核心Running，LCD UART错误0。TX无错误不证明屏幕实际刷新；**本次R41屏幕四路数值是否可见仍待用户目视反馈**。测试后反馈相对锚点约+70 ADC，建议下一轮前先确认机构位置/安全余量。

- **R41第二次触发未执行**：首次 SWD attach 在配置探针时钟处返回空响应，未写 arm；随后只读重连成功并确认板仍active=0、coast。不可把这次失败记为电机/显示测试结果。
- **R42四路PWM峰值保持显示**：因用户反馈瞬时值太快看不清，`src/tjc_lcdm.c`增加本轮四路duty峰值锁存，运动结束后继续显示至下一次动作；标题标注`PWM PEAK/1000`，正反四路仍分别按PA6/PB0、PA1/PA2呈现。`src/app_entry.c`把诊断活动标志传给显示函数，仅在新一轮上升沿清峰值。Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_FOUR_HBRIDGE_PWM_PEAK_LCD_20261121_R42/`，BIN 17,616B SHA256=`e0209fcde23cf2cc477b7dad32eb0953bf8e9d01aa4066c19ee5e767d165b05a`。下载前整片SHA256=`ca426ab12541b2d58be46031c043090079b793a50f63503fb2d8de1ab14ca90a`；2MHz under-reset下载后整片SHA256=`3d50f8afaaef6d3455173bc4bd894a19de04b574fa99e0cd1a13e1d28d868bd0`，应用逐字节匹配BIN，尾384B保持、核心Running。R42仍是显式arm的一次性1500↔1550µs测试，duty≤200/1000、位移保护128ADC、单轮约1秒，不因显示修改扩大运动量。
- **R42峰值显示动作结果**：arm成功，启动锚点raw ADC 2672；1500→1550µs后反馈范围2672–2757，最大滤波位移85、raw位移87；生产控制峰值duty 200/1000，反向桥导通计数55→1983、正向保持1346，随后自动coast（active=0、arm=2、duty=0、核心Running），LCD UART错误0。用户目视确认四路峰值是否可读仍待反馈；R01整项未通过。

- **R43分路显示与LCDM手动点动键**：按用户要求把四路峰值拆成PA6、PB0、PA1、PA2独立行；右侧加FWD/REV触摸区。LCDM 0x67坐标帧开启`sendxy=1`并由USART1 RX取出；按下开始对应 signed-duty 点动，松开coast，另有400ms自动停机及相对单次起点±32 raw ADC停机，duty上限200/1000。仅用于当前TSSOP20仿真板诊断。
- 构建目录`build/releases/V10.6_TSSOP20_R01_LCD_TOUCH_JOG_SEPARATE_PWM_20261121_R43/`，BIN 14,384B SHA256=`a7545a67e3303e5ba349f78de9552f82bb130fb958e65a2f78dd28942d4f679e`。第一次误用attach写入失败并擦除启动向量；已立即按历史记录要求改用`tools/download_py32_ubuntu.sh`的2MHz under-reset恢复R42（全片回读恢复哈希与原一致），再以同一under-reset流程下载R43。R43应用区逐字节匹配BIN，整片20,480B SHA256=`4c5d113324e169b9bfa8d8c530f4b6daaf2aef3d940a849e4a673c65ea5a6685`，尾384B与下载前一致；核心Running。启动只读状态active=0、HBridge duty=0/state=coast，反馈raw约2759，UART错误0。
- **待实板触摸核对**：R43/R44尚未收到按钮触摸；屏幕按钮位置/坐标事件/按下与松开点动/四路读数均未通过实机操作确认。下一步可先按住FWD约0.2秒再松开，观察PA6、PB0是否出现峰值及马达方向；每次受400ms/32ADC保护自动停止。之后独立试REV，期间我可通过SWD读回ADC、signed duty和正反桥计数。触摸键未现场验证前，不把按钮动作或R01整项记为通过。
- **R44 LCD刷新冲突修复**：检查发现production-loop页面会被通用`TJC_LCDM_Process()`主页刷新覆盖；该诊断构建现在只用自定义状态页刷新，通用主页刷新已跳过。R44 Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_LCD_TOUCH_JOG_SEPARATE_PWM_20261121_R44/`，BIN 13,080B SHA256=`30df0747df0c06e7ceae0751ddab19a09ed60c0eef89c3b9fdc41722b85e9952`。2MHz under-reset下载，整片读回SHA256=`f3513df19119aa16c4b2de0f1f969a52c0df438d976e4611045dd00422cb16c2`，应用匹配、尾384B保持，核心Running；只读状态active=0、HBridge duty=0/state=coast、raw ADC=2758、LCD UART错误0。**当前板为R44；屏幕显示及触摸坐标仍需用户现场核验，未触发电机。**
- **R45屏幕刷新/触摸回读诊断**：用户报告R44显示无法刷新。页面初始化现在显式发送`tsw 255,1`和`sendxy=1`；右上角增加每秒变化的`UI nnn`计数，用于直接判断屏幕重绘。`tools/read_r01_symbols_swd.py`增加LCD RX字节/帧、末包及触摸坐标的只读遥测。Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_LCD_TOUCH_JOG_REFRESH_PROOF_20261121_R45/`，BIN 13,196B SHA256=`3f8d4af6944b4e3fab9d89b1a0dcb5a0b359514fa15a60b1ddfdd53f11f942c9`。2MHz under-reset下载；整片20,480B读回SHA256=`84c38b7e4475f0892fd7196b849be44215091201cafd9ce334aa90eaae87a381`，应用匹配、尾384B保持、核心Running。只读状态duty=0/state=coast、raw ADC=2757、UART错误0；LCD RX累计19字节/2帧，最新触摸坐标(229,151)、event=0（释放），落在FWD/REV按钮区域外，因此没有点动。**UI计数屏幕上是否可见/递增仍待用户确认，R01及触摸控制未验收。**
- **R46绘屏时序修复**：R5已确认页面路径在`page 0`后等待250ms、`cls 65535`后等待30ms；R44/R45的直接绘屏将这两段长等待误缩为每条命令2ms。R46恢复R5的切页/清屏等待，再绘制R45四路显示和FWD/REV键。构建目录`build/releases/V10.6_TSSOP20_R01_LCD_R5_TIMING_RESTORE_20261121_R46/`，BIN 13,256B SHA256=`f0ce15f4e2151cce89dabbe46d9ffec6a5f0ed55bb6db305a1cfbf6bb8f079d6`。2MHz under-reset下载后整片SHA256=`deaa2e8c8051f366ea5af366caf6e8a2c5f2ddb4b68d87b1a8bbd8ef405e2936`，应用逐字节匹配、尾384B保持。SWD只读确认核心Running、active=0、HBridge duty=0/state=coast、raw ADC=2758、UART TX错误0。**尚未收到R46屏幕可见结果；不能据写入计数或成功读回宣称屏幕恢复。**

### 2026-11-21 R47恢复R34已验证的LCDM刷新调用

- 用户要求每次改动后先严格自查再执行。对照R34（用户确认有显示）与R46完整归档源码后，发现R44引入的`#if !SERVO_R01_PRODUCTION_LOOP_TEST`跳过`TJC_LCDM_Process()`是两版之间唯一的`app_entry.c`差异；R34实际顺序为先调用通用LCDM刷新、随后调用自定义状态绘屏。此前“通用刷新会覆盖诊断页”的说法没有R34证据，已纠正，不再作为事实。
- R47仅恢复该调用，未改绘屏命令、USART1/PA7 AF8、230400bps或触摸点动逻辑。逐行diff核实`app_entry.c`相对R46只有移除该条件编译的两行差异；R34/R47调用位置一致。Ubuntu构建通过，BIN 14,548B，SHA256=`9254b7b0f096ecfa5e7b234a5090a9ab6d106ddd00e0990d41efb74e12888283`，manifest的源码与BIN哈希复核一致，标记`flashed=false`。宏复核：触摸点动启用、duty上限200/1000、ADC位移限值128、USART RX启用；非force-coast，动作仍需触摸按键触发。`py_compile`通过。
- 下载前整片只读备份与R46记录一致：20,480B，SHA256=`deaa2e8c8051f366ea5af366caf6e8a2c5f2ddb4b68d87b1a8bbd8ef405e2936`。R47用2MHz under-reset流程下载；写后整片读回20,480B、SHA256=`fdce634ff09903c82021e0fba48c6402ea861fa64850ebe54e6c197a7e065a01`，前14,548B与R47 BIN逐字节一致，尾384B与下载前相同，核心Running。证据位于`build/board_readback/20261121_r47_preflash/`和`build/board_readback/20261121_r47_postflash/`。板上宏配置下点动仍须触摸FWD/REV才会触发；本次没有触摸或触发马达。一次后续遥测重连未找到DAPLink，故本轮未取得RAM状态采样。
- **当前板为R47**；屏幕最终是否可见仍需用户目视确认，尚未记为通过。若仍无显示，下一步只读检查PA7实际发送波形/屏幕接线，不以UART发送计数代替目视验收。

### 2026-11-21 R47显示仍失败；恢复已目视确认的R34作基线

- 用户反馈R47仍完全无显示，因此R47显示修复判失败；恢复`TJC_LCDM_Process()`本身不足以修复。本次进一步精确对比发现R34/R47在LCD布局、初始化等待、触摸RX/`sendxy`及FWD/REV点动配置均有差异，不能把R47概括为只差刷新调用。此前宣称“R47已修好”的结论撤回。
- 为隔离面板/线路与新增固件功能，恢复已由用户确认显示的R34 force-coast基线。下载前R47整片备份SHA256=`fdce634ff09903c82021e0fba48c6402ea861fa64850ebe54e6c197a7e065a01`已留存。R34按2MHz under-reset下载后，整片读回20,480B SHA256=`b23a346b25ae6cca7fc9d8a8223939ef8a72c0793609c0b76e7a1505640c12de`；13,076B应用与R34 BIN SHA256=`d10b9386385ccda7e636c39ebe4a7750c6fe09eb37f7146b3b86033583d012cf`逐字节一致，尾384B保留、核心Running。读回证据`build/board_readback/20261121_r34_baseline_after_r47/`。
- **当前板为R34显示基线，强制coast，无马达动作。**现需用户只观察屏幕是否重新显示：若R34显示，问题在R47新增/变更LCD功能；若R34仍空白，优先查PA7波形、屏幕供电/串口接线或面板状态。未得到目视结果前不宣称显示恢复。

### 2026-11-21 R48 LCD自动上电等待与四路PWM/点动界面（待下载）

- 用户反馈需手动复位后R34才显示，说明R34绘屏命令路径本身可用，但上电时序未适配面板启动。R48在硬件UART初始化前等待1,000ms，保证首次LCDM命令晚于面板上电启动；不再要求用户手动按复位。此延时基于“手动复位后恢复显示”的实测现象，仍需本板验证。
- R48保留四路H桥值及FWD/REV触摸页：正向signed duty映射PA6+PB0，反向映射PA1+PA2，另两路显示0；数值读自`HBridge_GetInputDutyPermille()`。触摸点动仅按键触发，±200/1000 duty，松手coast，400ms自动停止或相对起点位移达到32 raw ADC即停止。未自动触发动作。
- Ubuntu构建通过，目录`build/releases/V10.6_TSSOP20_R01_LCD_AUTO_READY_JOG_20261121_R48/`，BIN 14,556B，SHA256=`64b905f5aebcce73685e1223f01f2ba511f1a542e1109a0cf1121f5e3da049e`，manifest源码/BIN哈希、230400bps/PA7 AF8和触摸保护宏复核通过。R34下载前整片备份见`build/board_readback/20261121_r34_baseline_after_r47/`。R48按2MHz under-reset下载后，整片读回20,480B SHA256=`b4be64a4489c86ca3b0a325fb86ac0931d0cb1a26d35094d68535af5e1b2f355`；应用与BIN逐字节一致，尾384B保持，核心Running。没有自动点动。**当前板为R48，正在等待用户目视确认自动上电后是否显示四路PWM和按键；显示及触摸尚未验收。**实板动作需用户主动按键。

- **R48现场失败**：用户反馈按复位后画面只闪现一次后消失。检查确认诊断主循环每100ms仍执行通用`TJC_LCDM_Process()`，向主页组件`n0..n5/j0..j2/t0..t1`发送覆盖更新；自定义页会被主页刷新盖住。之前恢复此调用的假设错误。
- **R49修复**：保留R48首次LCD命令前1,000ms启动等待，只在R01诊断模式跳过通用主页绘制；USART RX中断和触摸事件读取仍启用，不影响FWD/REV键。相对R48的功能差异仅为该诊断模式绘制调用条件。Ubuntu构建通过，目录`build/releases/V10.6_TSSOP20_R01_LCD_AUTO_READY_JOG_NO_OVERLAY_20261121_R49/`，BIN 13,268B SHA256=`734037ae36222a045383e6a86f8babce9f0a1122983988effee622c941305c9f`；波特率、PA7 AF8、duty≤200/1000、位移限值128及触摸点动配置复核通过，未自动触发动作。2MHz under-reset下载后整片读回20,480B SHA256=`9b4c4bb6c384a395243cd648c9288c6a70302bbefe70e9cac2bf1aa47888974b`；13,268B应用与BIN逐字节匹配，尾384B与R48下载前一致，核心Running。证据`build/board_readback/20261121_r49_postflash/`。
- **当前板R49**：本次没有触摸按键或触发马达。请目视确认页面是否不再闪退，四路显示及按键是否可见；未经屏幕和后续按钮实际确认，不记为通过。

- **R49实测仍只闪现**：用户复位后仍报告画面闪现。只读SWD三次采样核心均Running，TJC发送命令计数227→357、TX错误0、UART错误0，H桥duty=0、正反计数0；RX字节0。发送计数只证实固件执行发送，不证实PA7电气波形/屏幕接收。检查显示初始化顺序时发现更具体问题：R49在`page 0`之前发`ref_stop`，而换页会恢复TJC屏幕刷新；绘制后又发`ref_star`恢复刷新，故原页面控件可在画面短暂出现后覆盖直绘。协议说明`ref_stop`只暂停当前页刷新，换页后要重新停止；触摸等其他指令仍可工作（[TJC指令说明](https://forum.arduino.ir/attachments/3083d1477725352-nmaishgrhaaye-hmi-nextion-instruction-set-itead-wiki.pdf)）。
- **R50刷新状态修复**：将`ref_stop`移至`page 0`及250ms切页等待之后，移除绘制结束的`ref_star`，保持面板页刷新停止；R01模式已跳过MCU主页控件刷新。触摸RX及FWD/REV保留。Ubuntu构建通过，目录`build/releases/V10.6_TSSOP20_R01_LCD_REFRESH_HOLD_JOG_20261121_R50/`，BIN 13,248B SHA256=`37bf08d2584533ee4e79bc48180e2b310c7a95f681b1cf743d4c56141d89dd4b`；核实`page→等待→ref_stop→直绘`顺序、无`ref_star`、USART 230400/触摸保护宏及manifest哈希。R49下载前整片镜像已留存。R50按2MHz under-reset下载后，整片读回20,480B SHA256=`c14fd4f1a455a916544b068452628bd1df4f277899db7618bfe276874dd9a2be`，13,248B应用与BIN逐字节匹配，尾384B与R49下载前一致，核心Running；证据`build/board_readback/20261121_r50_postflash/`。本次未触发马达。
- **当前板R50**：需现场目视确认页面是否保持可见，再确认四路占空值和按键；尚未取得新屏幕观察结果，不把软件/读回结果当作显示通过。
- **R50用户反馈失败及原因**：R50将`ref_stop`移到切页之后，却删掉绘制结束的`ref_star`。切页会短暂刷新旧页面；随后停刷使面板保持最后一帧，后续`cls/fill/xstr`未提交到显示，因此呈闪现后消失。此前我误以为停止后直接图形命令会立即显示，判断错误。R49失败是停刷发生在换页前而被换页恢复；R50失败则是恢复刷新指令缺失。
- **R51刷新提交修复**：依次执行`page 0→等待250ms→ref_stop→清屏和自绘→ref_star`，绘制结束只恢复一次刷新；R01诊断模式仍跳过MCU主页控件刷新，保留触摸RX。Ubuntu构建通过，目录`build/releases/V10.6_TSSOP20_R01_LCD_REFRESH_COMMIT_JOG_20261121_R51/`，BIN 13,268B，SHA256=`b572f8568d1494654ce52af3bd7d96ab1b0728fa697a1d45cfaedba5b2bfe7bd`。对比R50仅增加绘制后的`ref_star`；page/ref顺序、touch jog配置、230400bps与manifest哈希核验通过。R50下载前备份已保留；R51按2MHz under-reset下载后整片读回20,480B SHA256=`6ef1668e7154e93303cd9045cad9ab6ce81134837b146c54ccf06c2e89c53ad2`，13,268B应用逐字节匹配，尾384B保持，核心Running。证据`build/board_readback/20261121_r51_postflash/`。
- **当前板R51**：没有自动触发马达。需用户确认画面是否稳定显示；确认后再目视核验四路PWM与FWD/REV按键，未确认前不算显示通过。

### 2026-11-21 R51点屏花屏与局部变化刷新R52

- 用户反馈触摸屏幕后画面花屏。对照`docs/lcdm_screen_layout_plan.md`的2026-06-16 LCDM参数页历史修复：过去错误是在每次参数触摸都重画整页，正确原则是切页才全画、触摸只刷新受影响行。R51启动时整页只画一次，但随后每100ms无条件发送8个动态值`xstr`，即使未变化；并每秒刷新标题，复现了过密且无差别的刷新行为。
- R52将动态状态最小间隔从100ms增至250ms，缓存每行数值和颜色，仅变化的行发送`xstr`；取消每秒变化的UI标题。整页和按钮仅在初始化时绘制；HBridge、触摸按键和限位逻辑未改。Ubuntu构建通过，目录`build/releases/V10.6_TSSOP20_R01_LCD_DELTA_REFRESH_JOG_20261121_R52/`，BIN 13,188B SHA256=`269fca2dd1400457a59759687eea0d32b65ccdb9720ff7a90b14daf52540681a`。manifest与BIN一致；与R51比较，`app_entry.c`、`hbridge.c`、`app_hal_msp.c`及触摸/波特率宏不变，局部刷新静态核对通过。R51下载前读回已留存；R52 under-reset下载后整片20,480B SHA256=`53dfd0c4ea645d2bed45b47ff86fb0795f28dd45cd3871279fcdf85c14addedc`，13,188B应用逐字节匹配BIN，尾384B保留，核心Running。读回`build/board_readback/20261121_r52_postflash/`。没有自动触发马达。**当前板R52；等待用户再次点屏确认不再花屏，触摸显示尚未验收。**

- **用户指出的历史根因**：不能只停 MCU 的原主页绘制；屏端原页面控件/背景刷新也必须屏蔽。R49仅跳过`TJC_LCDM_Process()`，R51/R52自绘后执行`ref_star`重新启用屏端背景刷新，因此旧页面可再次覆盖诊断UI。2026-06-16记录的“触摸只重画变化行”适用于runtime参数页，不能代替屏端背景遮盖。
- **R53背景刷新修正**：保留“切页→等待→`ref_stop`→清屏/自绘→`ref_star`提交”，提交后立即再次`ref_stop`，避免屏端原背景重绘；后续变化值仍用串口直绘。仅修改`src/tjc_lcdm.c`绘制末尾刷新状态及`tjc_lcdm_integration.md`规则说明；点动/桥输出参数不变。Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_LCD_BACKGROUND_MASK_JOG_20261121_R53/`，BIN 13,200B SHA256=`3b209580fd0a8da8de7416fdfb0d212f4ed8e3be404445cad236fa623ccb3edc`。使用2MHz under-reset下载；回读整片20,480B SHA256=`1b8f12a35f737e6052e4508591fc1c9d05612e3670f6700cc9cecf729093e35d`，应用前13,200B逐字节匹配，尾384B与R52相同，核心Running。证据`build/board_readback/20261121_r53_postflash/`。没有自动触发马达。**当前板R53；屏幕稳定性及触摸后的显示尚待用户现场观察，故未判通过。**
- **R53实测失败**：用户反馈仍是“点一下屏就花”。因此单纯停止原页刷新不足以解决触摸时的重绘；上一版“原背景刷新是唯一根因”的判断不成立。
- R54下载后只读SWD 2帧：核心Running，active=0、H桥duty=0、正反桥tick=0，ADC 2335稳定、VDD估值3230mV；无自动动作。证据与固件在同一R54 release/readback目录。
- **R54实屏确认通过**：用户确认“可以了”，即触摸后画面不再花。将“先隐藏屏端原控件并关闭其触摸，再启用`sendxy=1`；直绘提交后继续屏蔽原页刷新”列为所有LCDM直绘/复用旧页面时的强制检查项。以后开始任何LCDM改动前先核对此规则；若改了页面切换、触摸或刷新初始化，必须确认没有恢复旧控件/背景覆盖。R54是当前已目视确认版本；本确认仅针对显示/触摸不花屏，不代表马达或R01通过。

### 2026-11-21 FWD/REV点动时P脉宽随反馈位置变化（R55）

- 用户指出FWD/REV触发点动后，P显示仍固定1500µs，应随位置反馈同步变化。根因是R54点动支路将常数`test_pulse_us=1500`传入显示；A虽然实时读ADC，P却未和反馈映射关联。
- 新增`Servo_Control_MapAdcToPulse()`，按当前参数的左右独立线性映射、中心偏置和方向反转选项，将实时raw ADC反算为等效输入脉宽；R01点动显示支路使用该值作为P，A仍显示raw ADC，T为起始锚点，E为当前位置与锚点差。没有改PWM映射、H桥输出、点动占空上限或保护阈值。
- 修改`inc/servo_control.h`、`src/servo_control.c`、`src/app_entry.c`及本验证记录。Ubuntu构建通过：`build/releases/V10.6_TSSOP20_R01_JOG_FEEDBACK_PULSE_20261121_R55/`，BIN 14,020B，SHA256=`3297a7e364954cbc71b1e6b6dcfe00022cef603017629525a7e2b88c056f26c5`。2MHz under-reset下载后整片20,480B读回SHA256=`bcef495e80264ae53897d59a30ad506b001c6a13233a37da16b629352a6a9fbc`，应用与BIN逐字节匹配、尾384B与R54相同、核心Running；证据`build/board_readback/20261121_r55_postflash/`。
- 下载后只读SWD 2帧：反馈ADC=2626、active=0、duty=0、正反桥ticks=0、VDD估值3226mV；未触发动作。软件映射及读回已核，**P随实际点动变化仍需短按FWD/REV实机目视确认，R01未因此通过**。

### 2026-11-21 将点动范围收窄用于P/A同步验证（R56）

- 用户要求先收窄范围，验证此前P不随FWD/REV变化的问题。R55点动上限为200‰、32 ADC count、400ms；R56收窄为100‰、8 ADC count、150ms，触发任一限值立即coast。PWM/ADC位置映射和显示算法保持不变。
- 修改`Makefile`、`tools/build_v10_ubuntu.py`、`src/app_entry.c`及本记录，新增三个独立构建参数并写入manifest。首轮构建暴露时间宏重复`U`后缀，已修正；错误构建未下载。最终候选`build/releases/V10.6_TSSOP20_R01_JOG_FEEDBACK_PULSE_LIMITED_20261121_R56B/`，BIN 14,016B SHA256=`c1386666b800e5ac6a50814244c4c5055244ec96c080319092b97a19997122ec`；manifest核实100‰/8 count/150ms，Ubuntu构建通过。
- R56按2MHz under-reset下载；整片20,480B读回SHA256=`a05a9b0c153ba877a4bf2fe57c56d622ecf41996e9a76a2c45ddff673a71370d`，应用与BIN逐字节一致，尾384B与R55相同，核心Running。证据`build/board_readback/20261121_r56_postflash/`。下载后只读SWD两帧：active=0、H桥duty=0、正反桥ticks=0，raw ADC=2313、VDD估值3230mV，没有自动动作。
- **当时板况R56（2026-11-21）**。下一步计划仅短按一次FWD或REV并观察P与A是否同步变化；自动位移≤8 raw ADC count或运行≤150ms，之后coast。该历史时点的实测尚未发生；当前板况见文档末尾最新R60/R61记录。

### 2026-11-21 用户报告REV触发死机（R56只读检查）

- 用户报告按REV会死机；未再次触发动作。R56只读SWD采样时核心`State.RUNNING`，active=0、arm请求=2、H桥duty=0；反向桥导通tick=0。寄存器快照PC在正常`Servo_Control_MapPulseToAdc()`代码内，不在`APP_ErrorHandler`/HardFault；此前瞬时采样曾落在正常`__udivsi3`计算中，不能作为卡死证据。
- 当前触摸遥测末包为0x67坐标x=410,y=78,event=1，落在自绘FWD区域(342–470,58–104)，不是REV区域(342–470,112–158)；RX共25包、UART错误0。该值可能是历史末包，不能证明本次REV按压有没有发到MCU。当前没有捕获到REV桥输出或复现死机。记录结论：REV死机报告未定位、R01不通过；需先区分“LCD停更”还是“MCU/整板停机”，并取得REV按压时坐标/核心PC/桥输出证据，再决定代码修复。没有修改源码、没有复位或触发动作。

### 2026-11-21 R56 REV嗞声、无位移；R57小幅提高点动占空

- 用户用示波器更正实际H桥PWM为周期1ms、高电平约100µs；这与R56软件命令100‰（10%）相符。用户报告REV时马达只有嗞声、不能起转，故将此前“死机”描述更正为**反向低占空下未观察到转动**；它支持起动转矩不足的可能性，不构成MCU死机证据。
- 保持8 raw ADC count与150ms自动coast限制，仅把点动占空由100‰提高到150‰（1ms载波下目标高电平约150µs），验证P/A显示映射及REV低幅起动。R57候选`build/releases/V10.6_TSSOP20_R01_JOG_FEEDBACK_PULSE_DUTY150_LIMITED_20261121_R57/`，BIN 14,016B SHA256=`117f2a4c551815bcc263906c7ed7a2d7f7f681a952ab9eb9a4e388b1321c020f`；manifest核实150‰/8 count/150ms，Ubuntu构建通过。
- R57按2MHz under-reset下载后，整片20,480B SHA256=`9bdc8d2f819b32a3e587cb55a1644c1112a52f7657176525b90b3f90d30f7519`，应用逐字节匹配BIN、尾384B与R56相同、核心Running。读回证据`build/board_readback/20261121_r57_postflash/`。只读2帧确认active=0、H桥duty=0、反向桥ticks=0、VDD估值3237mV；没有自动动作。**当前板R57，等待一次短按REV观察是否起转及P/A是否变化；真实动作尚未验证，R01未通过。**

### 2026-11-21 用户报告部分位置可转、部分位置推不动；R58小幅增占空

- 用户反馈R57点动“有些角度转不动，目前能转”。这表明至少部分角度有实际动作；原先把REV低占空嗞声概括为完全不起转不准确。SWD导通计数是累计、非按键配对数据，不能据此判断每次动作是否成功，也不能排除负载/位置导致的起动差异。
- 在不改变方向/反馈映射和安全行程限制的前提下，将点动占空从150‰小幅提高至175‰；仍限制位移8 raw ADC count或持续150ms，先到即coast。1ms PWM周期下目标高电平约175µs（17.5%）。
- R58 Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_JOG_FEEDBACK_PULSE_DUTY175_LIMITED_20261121_R58/`，BIN 14,016B SHA256=`7a225b2b996cb513949f21773ca351f58d6d50bf256ff11c33c606f1fd4d99a3`。2MHz under-reset下载后整片20,480B SHA256=`389a739d4b0df35fa3930fbac6c577b48301f7eb77b9eb8c808aba4cd6213a6f`，应用与BIN逐字节匹配、尾384B与R57相同、核心Running；读回证据`build/board_readback/20261121_r58_postflash/`。
- 下载后只读状态为active=0、duty=0、正反桥tick=0，raw ADC约2469、VDD估值3247mV，无自动动作。**当前板R58，尚待用户在先前推不动的位置短按FWD/REV，确认能否起转及P/A是否同步变化；本次不宣称故障已修复，R01未通过。**

### 2026-11-21 R58双向点动反馈重复核对（SWD触摸事件注入）

- 用户无法稳定按键/看清显示，授权由我代测。我先只读确认R58核心Running、active=0、桥输出duty=0；电脑没有可操作的LCDM窗口，因此通过SWD向固件触摸解析层写入按钮中心坐标和一次已解析触摸事件，让**原固件FWD/REV点动处理逻辑**执行。此法验证板上桥输出和ADC响应，不验证LCD面板的实际UART触摸包或肉眼显示。
- 175‰占空、8 ADC count/150ms上限保持不变，顺序各做FWD、REV两次。每轮自动coast后active=0、状态duty=0。日志：`firmware/evidence/r01_r58_touch_injected_repeat_20261121.json`。

| 方向/轮次 | 点动锚点raw ADC | 采集raw ADC范围 | 方向桥导通tick增量 | 遥测等效命令 |
|---|---:|---:|---:|---:|
| FWD 1 | 2334 | 2334–2351（+0至+17） | 正向945，反向0 | 1550µs |
| REV 1 | 2376 | 2358–2377（−18至+1） | 正向0，反向801 | 1450µs |
| FWD 2 | 2347 | 2347–2355（+0至+8） | 正向657，反向0 | 1550µs |
| REV 2 | 2374 | 2360–2377（−14至+3） | 正向0，反向657 | 1450µs |

- 两个方向的H桥计数及反馈变化符号相符；这是局部双向响应的实测证据。动作前普通raw读取与随后点动锚点相差最多25 count，SWD采样间隔无法拆分触发前采样差、动作期间位移和coast后的惯性滑行。按点动锚点计算，结束采样偏移超过8-count阈值的轮次达到14–18 count；8-count是触发coast门槛，不是保证最终停在8 count内。VDD末值约3243mV，三帧静止复查raw=2360、active=0、duty=0且桥tick不再增长，核心Running。
- **结论：R58已确认两个方向都能通过固件点动路径产生对应桥输出及同符号反馈变化；不代表P/A屏幕已目视核实，也不代表机械行程/角度已验收。由于coast后位移超过阈值且低速SWD无法精确分离滑行，停止本轮后续电机动作；R01仍未通过。下一步先缩短/收紧点动脉冲并分析滑行，不得继续提高占空或做端点测试。**

### 2026-11-21 R59软截止与R60中断硬截止验证

- 针对R58主循环可能延迟触发coast，先构建R59：175‰、8 ADC count、最大50ms，但截止仍由主循环检查。候选BIN 14,016B，SHA256=`51bff14249387d347be0bc72cc05f68880725877c0fab2ec84155e2c44e086b7`；R59 under-reset下载后整片20,480B SHA256=`81bb10ac8ee3c2446b0892825dc95116737e85ce132141b3e56356636a69caa2`，应用匹配、尾384B保持。稀疏SWD首轮FWD/REV导通节拍585/468；快速块采样复测分别522/513，第一次采样仍晚于点动触发，且active在约98ms后仍为1、随后约163ms观察为0。快速复测raw锚点到末值FWD约+9、REV约−2 count，方向动作窗内未捕获脉宽显示，不能确认位移。证据`firmware/evidence/r01_r59_touch_injected_pair_20261121.json`及读回`build/board_readback/20261121_r59_postflash/`。
- R59采样显示点动时active可持续到50ms配置之后才被观察到，且桥导通节拍多于理论50ms×175‰预算。为让PWM中断在主循环/UI延迟时仍能关断，R60新增硬截止：按钮事件时记录绝对HAL tick截止，HBridge 20µs ISR到期后直接清占空并强制coast；保留主循环ADC位移和超时保护。修改`inc/hbridge.h`、`src/hbridge.c`、`src/app_entry.c`。Ubuntu构建通过，候选BIN 14,096B SHA256=`45f4bc6cdb8595eedc5da2fb854a086acd690cae0d19cc48f9db64b46a28598b`。
- R60先完整备份R59（SHA256=`81bb10ac8ee3c2446b0892825dc95116737e85ce132141b3e56356636a69caa2`），2MHz under-reset下载后整片20,480B SHA256=`71a17e4068f1edcbd9da313c9507382d12d8c914adcea0115eb75303238b96ea`，14,096B应用逐字节匹配BIN、尾384B不变、核心Running。175‰/8count/50ms下FWD/REV桥导通计数各441个20µs节拍（8.82ms累计导通时间，折算约50.4ms载波时长），均在主循环延迟后停止；R59对应522/468，说明ISR硬截止把最长输出窗收敛到设定值附近。证据`firmware/evidence/r01_r60_hard_coast_pair_20261121.json`、读回`build/board_readback/20261121_r60_postflash/`。
- R60 FWD动作锚点2379→末值2388（+9 raw count），REV锚点2389→末值2388（−1）；反向反馈变化不足以确认可重复位移。三帧复查核心Running、active=0、duty=0，raw=2388稳定、VDD=3237mV，桥计数不再增长。**当前板R60安全空闲。硬时间截止已板测通过；机械最终滑行/8-count限位、反向位置响应、实体LCD触摸包和P/A显示仍未通过，R01未通过。后续不得恢复150ms窗；先改善快速位移记录并审查反馈锚点/滑行后再决定动作幅度。**

### 2026-11-21 R63板内短点动轨迹记录

- 为避开SWD读分散变量每帧约45–80ms的延迟，加入20×8B RAM轨迹区：名义每10ms记一次elapsed/raw ADC/等效命令/方向/active，最多200ms；不改变R60 50ms硬截止、175‰ duty或8-count门槛。修改仍仅适用于LCDM点动诊断配置。Ubuntu构建通过；BIN 14,288B SHA256=`c4cb6a27ec2f7d2884414023b8f6a8765ea25d39326649889281f738717fc652`。
- 先备份R60整片SHA256=`71a17e4068f1edcbd9da313c9507382d12d8c914adcea0115eb75303238b96ea`；R63 2MHz under-reset下载后整片20,480B SHA256=`73966a3cbc16c7e8eeed7b275d660f7faab4fef3298e1c4350cfcd0e64c0c69f`，14,288B应用匹配、尾384B保持、核心Running。板内轨迹和读回证据分别在`firmware/evidence/r01_r63_onboard_jog_trace_20261121.json`、`build/board_readback/20261121_r63_postflash/`。
- SWD注入已解析坐标事件，各触发FWD/REV一次。FWD在t=0/32ms记录命令1550µs、方向+1、active=1；t=50ms转为1500/coast；ADC锚点2389，滑行采样峰值2392（+3），后续2390–2391。REV在t=0/44ms为1450µs、方向−1、active=1；t=61ms观察为coast；ADC锚点2389，随后范围2389–2392。两向桥导通计数各441个20µs tick，证明50ms ISR硬截止有效；ADC变化不超过约3 count，无法区别静态波动，**未确认真实位移或反向反馈**。末次只读核心Running、active=0、duty=0、raw=2392、滤波反馈2389、VDD=3237mV，计数稳定。
- R63结束时板安全空闲；后续R64–R66结果及当前状态见下文。

### 2026-11-21 R64–R66收紧点动与位置门槛复测

- R64保持175‰、8-count位置门槛，将20µs ISR硬截止从50ms改为80ms。BIN 14,288B SHA256=`36b36bae7f749bfeace1b04e687d745265954ac9ad518fe40790291a942412cc`；R63→R64整片读回SHA256=`43fe18535579b34f2db7bec408d19b2edb128d0a828cf93d59c8da646f3220a8`，应用匹配、尾384B不变、Running。先前配对FWD/REV板内轨迹表明：FWD 710个20µs输出tick、raw锚点2391后峰值2413（+22）；REV 693 tick、锚点2410后最低2393（−17）。同位置附近重复两轮响应减弱：第一轮FWD约+12、REV约−7 ADC；偏移后再测FWD约+12、REV约−3。重复性和双向对称性不足，且8-count触发阈值不限制coast后最终位移。完整首轮轨迹在`firmware/evidence/r01_r64_onboard_jog_trace_20261121.json`；另两轮摘要按SWD只读结果记于本节。
- 为处理偏弱位置，R65仅把占空由175‰增至185‰，80ms硬截止/8-count门槛不变。BIN SHA256=`eb98f264018aa738cc43175fdbbc880b14831ff82cd8694a17233b4a7920bb7f`。同一附近REV锚点2411/2412后降至最低2388，最终约2389（约−23至−24 count），桥计数670；相对R64弱响应有明显增强，但滑行大且越过位置阈值，R65不适合作为更长动作窗依据。原始采样`/private/tmp/r65_rev_trace.json`仅作临时分析；其关键结果已固化于本记录。
- R66保留185‰和8-count门槛，把ISR硬截止从80ms收紧至60ms。构建目录`build/releases/V10.6_TSSOP20_R01_JOG_ISR_TRACE20_DUTY185_60MS_20261121_R66/`，BIN 14,288B SHA256=`270b91689625b4f01191e1c6a270f58faf3304029fe5b54d42a13fca8c4e0db5`。先备份R65整片SHA256=`a701e065d211841ae9a9b5ac8e74bf3437c80579e569ac28da5d7889e59cf6bb`；使用2MHz under-reset 下载后整片SHA256=`e7c4147165c6b115c2fd735a0994c04fe61f86d25b39b3d626633f090cb80429`，应用与R66候选匹配、尾384B与备份一致、核心Running。完整读回见`build/board_readback/20261121_r66_verified/`，板测证据`firmware/evidence/r01_r66_onboard_jog_trace_20261121.json`。
- R66只触发一次REV：命令1450µs，锚点2390 raw ADC。位置差达到8 count后，ISR/应用将命令复位到1500µs并coast，发生在配置的60ms最大时间之前；桥实际导通330个20µs tick（累计6.6ms高电平时长）。轨迹raw从2387降至最低2374–2376，最终相对锚点约−14；coast后仍继续滑行约7 count。三次只读快照核心Running、active=0、duty=0、计数保持330，VDD约3243mV。此次测试说明8-count触发条件仍不能保证最终位移在8 count内；60ms硬截止因位置阈值先触发，未被本轮独立测到。动作仅在局部中间位置，不触碰端点。
- 烧录复核中曾调用`servo_swd_ssh.py flash`，但该工具固定使用attach连接，不符合本项目禁止attach烧录的约束；整片前后SHA256相同、应用状态未变。随后按既定2MHz under-reset脚本重新确认并读回，R66应用匹配、尾384B未变。该attach调用未造成可见Flash变化；后续仍只用under-reset写入。
- 随后在同一局部位置做一次相反方向FWD，185‰、8-count、60ms配置不变。锚点2378，20µs桥tick累计590（约11.8ms导通）；本次先观察到60ms硬截止，之后raw达到2388–2390，最终2388（相对锚点+10）。三帧只读复查raw=2388、滤波反馈2389、VDD=3241mV，核心Running、active=0、duty=0，FWD/REV tick稳定590/330。故局部双向raw响应均可观测，但两侧coast后最终位移均能超过8-count门槛。完整配对记录已并入`firmware/evidence/r01_r66_onboard_jog_trace_20261121.json`。
- **当前板R66已安全空闲**。本轮确认局部FWD/REV命令能产生相应桥tick和raw反馈方向响应；REV位置限值先触发，FWD 60ms硬截止先触发，但coast后raw偏移分别约−14/+10 ADC。R01仍未通过：最终滑行超出门槛、相同条件响应幅度/重复性不稳定，无法据此设定安全闭环动作。此轮通过SWD注入“已经解码的触摸事件”，并非实体屏幕触摸测试；物理触摸包、P/A画面联动、实体位置重复性仍未验。下一步先离板分析减速/制动与滑行，不再提高占空；若需要进一步板测，只做单次小幅中间位置动作，不碰端点。

### 2026-11-25 R17/R18自动分级试机结果（当前板R18）

- 用户明确授权无需其观察示波器，按要求逐级自动试机。试机前DAPLink只读确认R16应用和整片哈希匹配，核心Running；无复位、写Flash或动作。
- R17在软件PWM导通槽内读取MCU GPIOA IDR PA6、GPIOB IDR PB0，并记录两脚高电平与不匹配次数。17,988B BIN SHA256=`4b136f51bb4a1c5b25c0b2bf222b8337bc260eef76ccc75f6cf8fb5216e00b25`。2MHz under-reset下载后整片SHA256=`8640bc09f843ac96e54341b668801733434dffae474153028c364023808f1e23`，应用匹配、尾384B与旧镜像一致、核心Running。
- R17一次受限1500/1550µs动作：200‰、8-count锁存、500ms总截止；正向PWM tick=4,982，PA6 IDR高=4,982、PB0 IDR高=4,982、不匹配=0，反馈raw=2,390–2,397、锚点2,393。动作超时后active=0、duty=0/coast。由此确认MCU焊盘回读随软件PWM导通；不等同于板外H桥输出或电机端电压/电流，ADC没有确认机械位移。
- R18在该回读基础上只将试验占空上限从200提高至220‰，同时把硬截止从500ms缩短到60ms；8-count保护及单次arm不变。Ubuntu构建候选BIN 17,976B SHA256=`88e3152efb915e75b0fa974f2238580e8b13c49abc06de575266417d2dcbb40b`，配置宏核实为220‰/60ms。2MHz under-reset下载后整片SHA256=`e057ce65716f63a9882f153efc55b7dd77ec5661195deb5f6e6e26098dbc3686`；20,480B读回中应用逐字节匹配、Flash最后384B未变、核心Running。
- R18一次动作有效快环61周期，DRIVE后触发TIMEOUT；signed请求峰值220‰，正向PWM tick=639、PA6 IDR高=639、PB0 IDR高=639、不匹配=0，反向0。锚点raw=2,390，动作raw范围2,389–2,394、VDD估值3,158–3,180mV；无超出静止噪声的位移。结束时active=0、duty=0/state=coast、核心Running；未反向、未碰端点。R01仍未通过。
- **当前板R18安全空闲。**后续每次仅小步调整且保留60ms绝对截止、8-count锁停、单次arm；一旦反馈出现可重复且方向正确的变化就停止增档，先核算滑行偏差。R17/R18均为诊断镜像，不是产品固件。

### 2026-11-25 R19短时占空递增（当前板R19）

- 在R18结果未见位移后，将单次试验占空从220‰小步增至240‰；60ms绝对截止、8-count位置锁存、1500/1550µs内部命令及单次arm均不变。构建BIN 17,976B，SHA256=`19d3c48a4486d80d15c66202a3b2203b5ddc16f355759d9a2fe108c5e28a24b5`；编译配置核实240‰/60ms。2MHz under-reset下载后整片20,480B SHA256=`9acd64b9a4a7f911976d934c3dea8c24dc55259b9c923c6661999c428a78cc65`，应用匹配、最后384B与R18相同、核心Running。
- 一次动作有效周期61，TIMEOUT先停；正向请求峰值240‰，正向桥PWM tick=702，PA6/PB0 IDR高=702/702、不匹配0，反向0。raw反馈2,390–2,393、锚点2,391，未确认机械位移；结束后active=0、duty=0/state=coast，核心Running。
- 当前R19安全空闲。240‰未产生可确认位移；继续试机只允许剩余的小档250‰、同样60ms硬截止与8-count锁停，之后不再盲目加大。

### 2026-11-25 R20受限上限复测（当前板R20）

- 将试验配置提取为显式构建参数：`--motion-phase-duty`限100–250‰、`--motion-phase-timeout-ms`限60–500ms；生产试验继续使用8-count锁停和单次arm。此项仅供诊断构建，不改变生产默认值。R20用250‰/60ms，Ubuntu BIN 17,976B SHA256=`eec0462e725bedaff43581c65e91c8543d45ed86b47c389f58c6bfc338b2ffb9`；宏与manifest均核实250‰/60ms。under-reset下载后20,480B整片SHA256=`6b33d765ecdef4ca0fc6af60bb3ea757e8dc2b67825f628ab77e8fecb6697ba0`，应用匹配、最后384B与R19一致、核心Running。
- R20只触发一次：61个有效快环周期后TIMEOUT；signed请求峰值250‰，正向PWM tick=752，PA6/PB0 IDR高=752/752、不匹配0、反向0。raw反馈2,390–2,394、锚点2,392，未出现超出静止噪声的位移；结束`active=0`、duty=0/state=coast、核心Running。没有反向或端点动作。
- **当前板R20安全空闲。**250‰是本轮受限测试上限，停止继续增大。下一步离板比对用户指定的已验证旧版驱动初始化、PWM极性/周期和H桥输入映射；再决定需不需要另一种受限诊断。R01仍未通过，软件到MCU焊盘的链路已有读回证据，但机构响应未确认。

### 2026-11-25 R21小步试机（当前板R21）

- 经旧V9.5源码对照，正反组合、1kHz PWM周期和20µs软件tick与现版一致；TSSOP20 `BOARD_TSSOP20_DEBUG_PINS=1`启用PA6/PB0。继续做一次受限档位核查：占空上限275‰、60ms硬截止、8-count锁停，内部1500/1550µs命令单次arm。Ubuntu BIN 17,996B SHA256=`b13c9770e1e9a46cbceecadfa1cb1ac78ac0711d6044acde83352d3087cbe93c`，编译宏/manifest核实275‰/60ms。under-reset下载后整片SHA256=`4bd6f6abcc6b86f82abf547e6c185fb683ed95fd93b85a57d66bdef292beb3a0`，应用匹配、最后384B与R20相同、核心Running。
- 一次动作61有效周期后TIMEOUT；正向PWM tick=808、PA6/PB0 IDR高=808/808、不匹配0、反向0；raw ADC 2,390–2,395、锚点2,392，未见超过静止噪声的位移。结束时active=0、duty=0/state=coast、核心Running。
- 当前R21安全空闲。下一档仅300‰、60ms、8-count、单次arm；之后停止增档并复盘。

### 2026-11-25 R22受限300‰复测（当前板R22）

- R22为本轮诊断档最后一步：占空上限300‰、60ms硬截止、8-count锁存、内部1500/1550µs及一次性arm。候选BIN 17,988B SHA256=`88c54d0fa5031567cc10c8d084e565788bfaae24a913000ea6b4618b696669b4`；under-reset下载后整片SHA256=`5f4feccb5f547d50ec57cca011ab9b59f6c01ab23df72ed8f5e4a1f12825ef94`，应用匹配、最后384B不变、核心Running。
- R22一次动作61个有效周期后TIMEOUT；正向PWM tick=864，PA6/PB0 IDR高回读864/864、不匹配0、反向0。raw ADC范围2,390–2,393、锚点2,391，无可确认位移；结束后active=0、duty=0/state=coast、核心Running。未做反向或端点动作。
- **当前板R22安全空闲。**200→220→240→250→275→300‰均在单次、60ms、8-count保护下未产生可确认位移。R22达到本轮上限；不再仅凭加大PWM试错。离板源码对照显示V9.5与诊断版H桥方向组合及1kHz/20µs软件PWM一致；下一步核实MCU焊盘到桥输入/电机电源的实体通路，以及当前板与旧版测试时的供电/负载接法。**更正验收解释：正负PWM方向与raw反馈变化符号子项，已有受保护小步和R66局部FWD/REV实测证据；R17–R22在当前小步条件下未复现位移，不推翻此前方向结论。R01整项未通过的剩余原因是完整闭环精度/重复性/行程点/停点滑行、微步灵敏度、失联降级和角度精度尚未整体验收。**

### 2026-11-25 R23阶段器试验复盘与已知点动路径纠正

- R23是内部1500/1550µs闭环阶段器，不是此前有效的LCDM FWD/REV直接点动路径。R23单次325‰、60ms硬截止、8-count门槛：61个有效周期后超时，PA6/PB0 IDR高计数975/975且不匹配0，raw ADC 2390–2396、锚点2393，未见可确认位移；结束后active=0、duty=0、coast。BIN SHA256=`a42d670048b44aa5b7340e83eb2cd88db1df0f672fa7f985126c7f88122678a2`（17,996B），整片读回SHA256=`746705c076f755dcdbcaf6e84d87a222278606eec0fa6d51e1c0c2ff755587eb`（20,480B），应用匹配、尾384B保持、核心Running。证据目录`build/releases/V10.6_R10_R16_PAD_READBACK_20261125_R23/`及`build/board_readback/20261125_r23_postflash/`。
- 用户提醒：此前已一起验证过约150‰（1kHz周期下约150µs高电平）的直接FWD/REV点动，至少在部分位置能够转动。记录相符：R57用户报告部分角度可动；R58 SWD注入FWD/REV均观察到对应桥输出和反馈符号；R66也有局部双向响应。R23与R17–R22的阶段器结果不能覆盖或否定这条既有证据。先前连续提高阶段器占空没有复现相同方法，属于测试路径不一致，不能据此继续盲目加大PWM。
- **当前板R23空闲、coast。**后续先复用已验证过的FWD/REV直接点动固件路径和事件触发方法，在中间行程、单次短动作下对照R58/R66遥测；不再重复内部闭环阶段器递增试验。记录继续区分“有桥输出”“有反馈位移”“LCD实触摸/显示验收”和“R01整体验收”，避免把局部已通过子项重置为未验证。
- **R24直接点动候选已构建**：按既有方法设置150‰、8-count自动coast及60ms最大动作窗，构建目录`build/releases/V10.6_TSSOP20_R01_TOUCH_JOG_REPRO_20261125_R24/`，BIN 14,288B SHA256=`b5567ca947a3fc5044457d370abda78c1128973ceeebb6c2cb318554ec95a9ea`；manifest已核对TSSOP20和触摸点动参数。第一次备份时DAPLink未出现；恢复后已完成全片备份、under-reset下载和读回，实测结果见下文R24/R25复测记录。
- **R24/R25直接点动复测（2026-11-25）**：DAPLink恢复后，先完整备份R23，整片SHA256=`746705c076f755dcdbcaf6e84d87a222278606eec0fa6d51e1c0c2ff755587eb`。R24按2MHz under-reset下载，整片读回SHA256=`2cea1276f54c52b7845e7217559a073a3a7a255f5e866cfc97ef24603d1323b6`，14,288B应用与BIN逐字节匹配，尾384B保持，核心Running。SWD注入已解码FWD/REV触摸事件各一次；150‰、8-count/60ms保护下，方向桥计数各472 tick，raw反馈约2391–2394，未确认位移。R24整片和下载前后文件见`build/board_readback/20261125_r24_preflash_retry/`、`20261125_r24_postflash/`。
- 为复用R58的事件注入方法，`tools/read_r01_symbols_swd.py`新增`--inject-touch-jog fwd|rev`：先核对核心Running、当前duty为0、无活动点动且触摸队列为空，才写入单个已解码事件；随后读取板内200ms轨迹。另加`--redraw-r01-lcd`，仅在电机coast时复置页面绘制标志并读回页面/发送状态。Python语法检查通过；两种操作均不等同实体屏幕验收。
- 为直接复现此前有响应的R58占空，将点动占空设为175‰，其余保护不变。R25 Ubuntu构建目录`build/releases/V10.6_TSSOP20_R01_TOUCH_JOG_REPRO_20261125_R25/`，BIN 14,288B SHA256=`796954afbf2edf05bca553e26864009e8e82c18fc8452b3ffc9396f673a7a836`。下载前整片仍为R24（SHA256=`2cea1276f54c52b7845e7217559a073a3a7a255f5e866cfc97ef24603d1323b6`）；2MHz under-reset下载后整片SHA256=`ff4d7fedbca1117b93a3969a3af2e9374320ca935b39d5f2607a71dd48be0409`，应用匹配、尾384B保持、核心Running。R25触发FWD/REV各一次，方向桥计数各531 tick，动作结束active=0、duty=0、state=coast；板内raw轨迹FWD约2391–2394（锚点约2394），REV约2391–2395（锚点约2393），幅度落在既有ADC噪声范围内，未确认机械位移。VDD估值约3203–3207mV，UART错误0。SWD注入验证固件触摸处理路径，不验证实体LCD触摸通信/屏显。
- **R25阶段板况：**直接点动路径和正反桥输出均已复现，但150‰/175‰在当时2390-count附近未复现超出噪声的ADC位移；与R58早前反馈差异仍未解释，不撤销既有实测。版本字符串仍显示源代码既有`P50 V10.6R13LCD`，以release manifest及读回哈希识别镜像。随后已由R26覆盖，当前状态见R26条目。
- **R26复用R66已验证配置复测**：R26使用185‰、8-count/60ms直接点动，BIN SHA256=`270b91689625b4f01191e1c6a270f58faf3304029fe5b54d42a13fca8c4e0db5`，与R66 BIN逐字节同哈希。下载前R25整片SHA256=`ff4d7fedbca1117b93a3969a3af2e9374320ca935b39d5f2607a71dd48be0409`；under-reset下载后整片SHA256=`da866ce0696f856500862fb94158356f8c7aee64013f7af1d8690b740524c0ae`，应用匹配、尾384B保持、核心Running。一次FWD和一次REV各输出590个对应方向桥tick，60ms后停止；raw ADC轨迹均约2390–2395，未确认净位移，最终active=0、duty=0、coast。证据在`build/board_readback/20261125_r26_preflash/`和`20261125_r26_postflash/`。
- **电机电源未接时的R24–R26无位移结果已纠正**：用户指出此前这几轮测试时马达电源未接；因此当时桥tick正常而ADC无机械响应是预期结果，不能作为“185‰推不动”的证据。R26 BIN与R66完全相同，排除了固件版本不同这一解释。
- **R26接通电机电源后的双向实测（2026-11-25）**：保持185‰、8-count/60ms硬截止、同一R26 BIN。FWD桥输出590 tick；动作锚点raw约2395，动作结束后轨迹升至约2407（+12 count）。随后REV桥输出590 tick；反向锚点约2409，轨迹降至约2397（−12 count），末帧raw约2399。正反响应方向相符，已确认本次供电条件下马达确实能动；60ms超时后仍有coast滑行，最终位移超过8-count触发门槛，故只通过局部方向/反馈响应子项，不代表精确停点或整项R01通过。过程记录见R26板内轨迹；最终核心Running、active=0、duty=0、state=coast，未碰端点。
- **当前板R26空闲。**用户指出先前R24–R26无位移轮次时马达电源未接；此前“不复现”比较作废。电源接通后同一R26 BIN在185‰/60ms下FWD raw约2395→2407（+12 count），REV约2409→2397（−12 count），确认本次双向机构动作与反馈符号相符；超时coast后仍有滑行，R01整项未通过，需继续改善停车/制动、精度、重复性、微步灵敏度、失联降级及角度精度。
- **R26 LCDM显示待核**：用户随后报告LCD无显示。只读状态为page=0、`page_drawn=1`、核心Running，LCD TX命令计数114、TX/UART错误0；这只证明固件侧调用UART，不证明PA7焊盘波形或屏端收到。电机coast后执行一次安全重绘（将`page_drawn`清0让原流程重画），计数增至155、page_drawn恢复1，未触发马达。屏幕是否恢复待目视确认；若仍空白，需取得PA7到屏端RX的电气波形证据，不以软件计数代替。
- **R54已知显示基线临时恢复仍失败（2026-11-25）**：精确对照R54/R26 manifest后，确认`src/tjc_lcdm.c`、`src/app_hal_msp.c`及TJC 230400/PA7 USART配置哈希完全相同；R54和R26均是带FWD/REV的触摸点动页。为回到实屏确认过的基线，R26完整备份后下载R54：BIN 13,216B SHA256=`386e34b751d63a0ea0bc7337869c6fb6866187598b857b689d97fa674d844dc3`；整片读回SHA256=`d742b3a8cd90395855624ffd22b70ca42d53cc3f287b6e0d7e2062026aa4d406`，应用匹配、尾384B保持、核心Running，active=0、duty=0、桥tick=0，无马达动作。只读LCD状态page=0、绘制标志=1、TX计数50、错误0；用户确认R54下仍无显示。**当前板R54且coast。**R26与R54屏幕代码/引脚/波特率相同，且已恢复确认过的R54镜像；无显示不能靠重复改绘图解决。下一步必须取得PA7实际波形或屏端RX证据：PA7无230400bps突发则查MCU引脚复用/输出，有波形则查屏端RX、供电和波特率。软件计数不是电气证据。
- **按用户要求直接对照并恢复真正的原显示链路（R34，2026-11-25）**：R34 release归档的`source.tar.gz`与R54归档逐文件比较，`src/tjc_lcdm.c`从R34五行`P50 STEP`页面改成R54八行`P50 PWM JOG`布局并加入FWD/REV按钮、触摸RX及`vis/tsw/sendxy`序列；R54另增加启动延时。PA7 USART引脚配置和230400 baud相同。R34正是用户实屏确认有显示、H桥强制coast的基线。已备份R54整片SHA256=`d742b3a8cd90395855624ffd22b70ca42d53cc3f287b6e0d7e2062026aa4d406`，按2MHz under-reset下载R34；整片读回SHA256=`cd08e1b5edf2f3ec54ce9c9ac56423ac1030e6ffcc72865a63bda621308bce4f`，13,076B应用匹配R34 BIN SHA256=`d10b9386385ccda7e636c39ebe4a7750c6fe09eb37f7146b3b86033583d012cf`，尾384B保持，核心Running。**当前板R34显示基线、H桥强制coast；屏幕是否已恢复待用户目视确认。**下载与读回见`build/board_readback/20261125_r34_recovery_preflash/`、`20261125_r34_recovery_postflash/`。
- 用户指出前轮R34显示基线仍无显示后，R34镜像已再under-reset启动一次；写后整片仍为SHA256=`cd08e1b5edf2f3ec54ce9c9ac56423ac1030e6ffcc72865a63bda621308bce4f`，Running、coast。读回`build/board_readback/20261125_r34_recovery_retry_postflash/`。未改代码、未触发马达；目视结果待用户确认。
- **用户更正LCD现象（2026-11-27）**：不是LCDM从未显示；点触屏幕后，画面返回屏端原始背景/控件。这是旧控件触摸事件触发重绘，不是波特率或PA7通讯失效。撤回前条把波特率不匹配列为本次主根因的判断。
- **源码根因已定位**：当前板上R34绘制顺序只有`page 0→ref_stop→cls/fill/xstr→ref_star`，未发送`vis 255,0`隐藏原控件、`tsw 255,0`禁用原触控，再以`sendxy=1`接收自定义触摸。`ref_stop`仅停页面周期刷新，无法阻止触屏事件使原控件重绘背景。R54里已存在并曾实板确认有效的完整修法：切页并等待→`ref_stop`→`vis 255,0`→`tsw 255,0`→`sendxy=1`→自绘→`ref_star`→立即再次`ref_stop`。来源`build/releases/V10.6_TSSOP20_R01_LCD_WIDGET_MASK_JOG_20261121_R54/source.tar.gz`及`docs/tjc_lcdm_integration.md`第2.1节。
- **直接复用既有R54镜像（2026-11-27）**：按用户要求不重新构建，直接调用已归档的R54 ELF下载。下载前整片R34 SHA256=`cd08e1b5edf2f3ec54ce9c9ac56423ac1030e6ffcc72865a63bda621308bce4f`；2MHz under-reset下载`build/releases/V10.6_TSSOP20_R01_LCD_WIDGET_MASK_JOG_20261121_R54/py32f002_servo.elf`后，整片读回SHA256=`d742b3a8cd90395855624ffd22b70ca42d53cc3f287b6e0d7e2062026aa4d406`，与既有R54镜像一致，尾384B保留，核心Running。SWD只读确认active=0、arm=0、duty=0、正反桥tick=0、page=0、触摸队列空；未触摸按钮、未触发马达。当前固件已直接复用R54控件隐藏/触摸屏蔽顺序；用户尚待目视确认点触后是否不再返回原背景。读回目录`build/board_readback/20261127_r54_existing_display_postflash/`。
- **R54无显示后的恢复（2026-11-27）**：用户报告R54下载后仍无显示。按用户要求直接使用已实板确认显示通过的R1 LCD-only既有镜像，不重建。under-reset下载后整片20,480B读回SHA256=`7306c243dbb374d250d3d47fa20227bb1ce14be1e852500cf0abeff1bb7a0bac`；应用前11,308B逐字节匹配R1 BIN SHA256=`f3ae6ed5feb4ffac38b29a5a095047de22ff8bf41e832c7ee05b3cbf0e654c02`，末尾384B参数区保持。SWD只读确认核心Running、活动=0、duty=0、正反桥tick=0；LCD TX命令计数650、发送错误0。**当前板R1 LCD-only恢复版，画面待用户目视确认；没有触摸或马达动作。**读回目录`build/board_readback/20261127_r1_known_display_postflash/`。
- **复用既有波特率恢复后加载R54（2026-11-27）**：为保留R54的FWD/REV按钮与原控件屏蔽，同时处理R1把面板设为9600、R54 USART固定230400的冲突，先直接加载既有R15 force-coast恢复镜像（其初始化扫描9600/38400/115200并把屏端设到230400），随后直接加载R54 ELF；没有构建新固件、没有触摸按钮。最终整片读回SHA256=`03101313b6db3fc78efe55f10d8ebed3cabb76445f1d791a0cc2592f56fe54e3`，13,216B应用与R54 BIN SHA256=`386e34b751d63a0ea0bc7337869c6fb6866187598b857b689d97fa674d844dc3`逐字节匹配，尾384B与R1下载前保持一致，核心Running。SWD确认active=0、arm=0、duty=0、正反桥tick=0、触摸队列空。用户随后确认屏上FWD/REV可见，空白处触摸后原始控件未重现。读回目录`build/board_readback/20261127_r54_after_baud_recovery/`。
- **R54安全重绘已由SWD触发（2026-11-27）**：使用已有`--redraw-r01-lcd`诊断入口将`page_drawn.7`清零，固件自行重放既有页面初始化/遮罩/绘制序列；不注入触摸、不操作FWD/REV。触发前核心Running、active=0、duty=0、page=0、TX计数91；重绘后`page_drawn.7=1`、TX计数132、错误计数0，raw ADC=2392，两个采样间H桥正反tick均为0。该结果证明软件重绘路径发出了命令且电机保持coast，不能替代肉眼确认屏幕像素或触摸后的效果。当前固件仍为R54；待现场确认是否出现FWD/REV和PWM值，以及普通空白处触摸后是否仍返回原始控件背景。工具输出保存在本轮终端记录中。
- **R54空白处触摸目视复核（2026-11-27）**：用户实屏确认FWD/REV按钮可见；点按按钮以外的空白处后，原始页面控件没有重新出现。结合本轮SWD重绘后`page_drawn=1`、TX错误=0、active=0/duty=0/正反桥tick=0，判定LCDM自绘页面可见且空白触摸未触发原控件背景回绘，此LCD显示/遮罩子项通过。SWD采样未捕获完整触摸包（RX仅见1字节、packet/touch sequence未增加），因此不将此结果当作自定义触摸坐标链路验收；FWD/REV按键动作及电机响应仍未测试，R01整项仍未通过。用户未触摸FWD/REV，马达未动作。
- **R54触摸回传检查已停止（2026-11-27）**：用户指出项目此前已有触摸实操通过记录；查阅`lcdm_screen_layout_plan.md`确认PB2坐标回传曾通过。本轮R54只读到孤立字节`0x1A`，未形成新验收结论，不再把触摸回传当作当前主线或要求用户重查接线。
- **R54受限FWD动作复核及回退R66（2026-11-27）**：误按当前Makefile默认值估算R54保护参数；核对R54归档源码后更正为FWD/REV最大占空200‰、位置门槛8 ADC count或400ms截止。单次SWD注入FWD后，active=0、arm=2、duty=0/state=COAST、反向tick=0；R54锚点raw=2397，动作后raw=2429（+32），桥正向软件计数1033。超count后的滑行明显超过门槛，未继续动作。随后下载既有R66安全档（185‰、8-count、60ms硬截止、板内20×8B轨迹）；没有自动动作。读回整片SHA256=`f2b1b0700230978ea27a70c4f8410992ec8981d901cc4d1531a1cce13900c249`，20,480B读回前14,288B与R66 BIN逐字节匹配（BIN SHA256=`270b91689625b4f01191e1c6a270f58faf3304029fe5b54d42a13fca8c4e0db5`），尾384B与R54相同。R66写后只读8帧/7.47s：核心Running、active=0、arm=0、duty=0、正反tick=0、raw/滤波反馈始终2449、VDD估值3123mV。该稳定值是点动后/回退后的静止读数，不能归因于R66动作。当前板R66无运动；R54单次动作表明现有门槛无法限制最终滑行量，后续须先处理制动/脉冲缩短，不再直接重复动作。读回目录`build/board_readback/20261127_r66_after_r54_jog/`。
- **R01/R10离板制动逻辑复核（2026-11-27）**：复跑客户归一化刹车边界向量8/8，以及速度缩放反向刹车helper算术12/12；仅验证决策/定点算术，不模拟真实马达或惯性。R66此前185‰/60ms点动记录最终仍+10/−14 count；R54本次200‰/400ms动作锚点后+32 count，且本轮稍后raw=2449稳定。两组条件、起点和测量时刻不同，不能线性外推成比例；共同结论是“达到ADC门槛后直接coast”无法保证最终误差在门槛内。与客户波形中约55–82%行程处转入反向PWM的样机策略一致，下一改进应将速度/停车距离预测与短时反向主动制动接到量产运动状态机；`HBridge_Brake()`目前仍调用coast，R54/R66按钮点动也在门槛触发后coast。不能把R10算术回归通过当作R01整机通过。测试输出仅在`/tmp/r10_customer_brake_20261127/`，没有向MCU写Flash或继续驱动。
- **“新方案核对”的明确含义（2026-11-27）**：当前没有可下载的新制动候选。源码审查发现：R66触摸点动是固定正/反duty，达到8-count或时间限值后直接coast；`HBridge_Brake()`也仍等于coast。另一个`LcdmMotionPhase_Update()`有速度缩放反向制动，但仅在`SERVO_ENABLE_LCDM_MOTION_PHASE_TEST`分支编译，该配置要求runtime UI测试，而Makefile又禁止它与`SERVO_R01_PRODUCTION_LOOP_TEST`并用；分支内部的`displacement >= 8`还会在调用相位控制前直接coast。因此不能把现有motion-phase主机测试误当成当前R66已经具备的制动功能。下一版的具体准入项是：把速度/停车距离状态机接入R01诊断运动路径；位置门槛后禁止继续同向驱动并进入受限反向制动，速度进入零速带或独立硬截止后coast；保留单次触发和绝对时间截止；先对四种客户方向/行程边界及故障输入做离板回归、构建并核对实际宏/二进制，再决定单次实板动作。以上是待实现项，不代表已有候选或已通过。

### 2026-11-25 R10/R16阶段器限幅实测更新（当前板R16）

- 为核查闭环阶段与输出链路，构建R10–R16独立诊断候选，限制内部1500/1550µs输入、当前位置锚定、8 ADC count位移锁存及500ms硬截止；使用TSSOP20板，SOP8未涉及。R16板BIN 17,772B SHA256=`d681df196f8ee06b0db11f1d309264cfb53940cd5c0f39afe611b98b79f83c0e`，全片读回SHA256=`14c3f78c67b3f2afb346fe3c0b326603cd09743957baf41f8e6eeecae2a11fc6`，应用匹配、尾384B保持、核心Running。
- R14/R15/R16单次动作分别请求峰值约137/184/200‰；R16运行501个有效快环周期，阶段DRIVE后到TIMEOUT，反馈误差95–100ADC。正向H桥PWM ISR计数4982 tick、反向0；之后只读确认HBridge内部`duty=0/state=COAST`。该计数说明程序进入正向GPIO输出分支，尚不是PA6/PB0实际引脚电气波形证据。
- R16 raw ADC约2390–2395，监控期间总范围2389–2396；与先前静止噪声重叠，不能证明机械位移。VDD约3158–3207mV。三档都没有可确认位置响应，R01未通过；R10/R16没有零速反向制动/客户曲线证据，仍未通过。当前板R16已超时回到coast，无动作在运行。
- 下一步先取得PA6/PB0示波器波形或电机端PWM/电流证据，确认输出的电气幅度和机构响应，再决定是否调整电流/驱动参数；停止盲目提高PWM，不碰端点。构建、读回与统计细节见`docs/r10_validation_20261111.md`、`docs/r16_validation_20261111.md`。
# 2026-11-27 R01 点动主动制动候选 R67（离板）

- 针对R66/R54点动在达到8-count或时间门槛后直接coast、滑行仍超出门槛的问题，将速度观测和客户波形中“驱动后反向制动”的方式接入实际FWD/REV触摸点动路径。新增`inc/lcdm_r01_jog_control.h`；`src/app_entry.c`点动启动时锚定当前ADC，每个新毫秒样本更新控制器；在剩余目标≤3 ADC或驱动35ms时进入反向制动，按观测速度缩放制动PWM（上限70‰），速度进入停止带或制动15ms后coast。总硬截止60ms、点动占空上限185‰、相对锚点8-count保护仍保留；异常ADC立即coast。按钮页面、LCD直绘/触摸屏蔽顺序未改。
- 离板控制器回归`firmware/evidence/r01_jog_brake_host_20261127/test_r01_jog_control.c`：正/反方向驱动→制动→coast，输出限幅、ADC故障、超时和位置保护共8/8通过。此测试只验证软件状态机/整数算术，不证明实板速度估算、PWM脚波形、刹车力或实际停距。
- **下载尝试失败及恢复（2026-11-27）**：R67构建后先备份R66（全片SHA256=`f2b1b0700230978ea27a70c4f8410992ec8981d901cc4d1531a1cce13900c249`）。误用`servo_swd_ssh.py flash` attach写入，pyOCD在Flash算法中报“target was not halted as expected”；立即只读发现向量SP/PC=`0xFFFFFFFF`，确认发生部分擦写。没有重试attach写入；随后按已验证的`tools/download_py32_ubuntu.sh` 2MHz under-reset恢复R66，并整片读回核对恢复到相同SHA256=`f2b1b0700230978ea27a70c4f8410992ec8981d901cc4d1531a1cce13900c249`、SP=`0x20000c00`、PC=`0x08003489`、核心Running。证据目录`build/board_readback/20261127_r67_preflash/`、`20261127_r67_flash/`、`20261127_r67_postflash_failure_read/`、`20261127_r66_recovered_after_flash_failure/`。R67未成功下载、未触发马达；当前板恢复为R66 coast。后续只用under-reset下载脚本并读回验证。
- R01仍未实板通过。R67候选目前不再尝试下载，需先把SWD轨迹扩展到可直接读出raw ADC、速度估计、每毫秒有符号duty和控制阶段，再重新审查一次候选；实机仍只做单次受限短点动，不做连续往返或机械端点。
- **R68遥测候选（已被R69替换）**：20×16B、3ms轨迹含phase、signed duty、Q4 velocity和target ADC。BIN 14,832B SHA256=`f065c6192f7b2fd32731e3c6266a4ce6fb242b9525164ee0a80123594e6669d5`。使用under-reset下载成功，整片SHA256=`8a3bfc3c829a1740859fc19f868a881822e210e9555b5e449b0c3e0823b7be0b`，应用匹配、尾384B保持、核心Running。一次FWD注入后正向tick480、反向0，raw约2446→2466（约+20）；位置门槛后速度被清零而直接coast，证实长采样间隔问题。板况已被R69覆盖。
- **R69 stale-speed修正（已被R70替换）**：加入>4ms时以区间平均ADC速度补充刹车方向估算。Ubuntu构建通过，BIN SHA256=`b55723b361cb443b113f1696580f4a43f777ca2a4ddf1b15489451c5dab1aa3e`，离板9/9；under-reset下载后应用与BIN匹配。一次FWD结果约raw2463→2475（+12），正向tick470、反向0：35ms驱动截止时速度估计仍为0，状态机立即coast，之后仍有滑行。板况已被R70覆盖。
- **R70零速制动脉冲（已被R71替换）**：零速时加入30‰、3ms有界反向脉冲，构建通过、host 10/10；BIN SHA256=`3b281123c33b77d72c6c24887f6e5290f1387ac5f90ec86014fbb13f1dd1b911`，under-reset下载及整片读回通过。单次FWD raw约2474→2500（+26），forward tick480/reverse tick52。确认有反向输出，但制动仍未把停后偏移压到8-count以内；此后不再用R70动作。
- **R71/R72边界迭代（均被R73替换）**：R71在点动活动期间停止LCD UART状态刷新、coast后再刷新；R71 FWD因为起始噪声已接近3-count预刹线，正向tick0/reverse tick2，raw约2495→2496，不能视作有效行程。R72将目标扩至完整8-count并把零速制动提高至100‰，但PWM设置后同一毫秒再次进入主循环会落到`else HBridge_Coast()`，反向命令被立即清掉；实测forward tick10/reverse0，读数没有可确认的运动响应。两次都不算通过。
- **R73 PWM保持修复（当前板，2026-11-27）**：修复同一毫秒重复循环错误：活动期间仅在新tick更新控制器并保留上次signed duty；只有非活动才coast。R73用150‰驱动、120‰速度缩放制动、100‰最低制动、3ms最短制动、8-count目标/锁止范围、60ms硬截止。Ubuntu构建通过，BIN 14,832B SHA256=`f8b2f77278e9c21aacdf0a60b7c610d4305806b0ee5e5f158a0bcf1d056c31b9`；离板11/11。under-reset下载后20,480B整片SHA256=`6dad0a88b1087386b21721127b1073b1d3026271cdfd9acc450ce2bc2e786682`，应用匹配、尾384B保持、核心Running。一次FWD：轨迹约raw2489→2498，随后制动；到FWD结束时累计正向8 tick、反向30 tick，结束raw约2497（约+8 count）。随后单次REV：阶段约36ms转制动、约59ms后coast；截至REV结束累计正向23 tick、反向302 tick，相对FWD后计数基线，REV本次增加反向272 tick和正向制动15 tick；raw最终2494。只读9.08s为2494稳定、VDD 3121mV、active=0、duty=0、核心Running。tick为固件软件计数，不是PA端示波器波形；动作后角度未目视确认。结果显示PWM关联和双向制动路径开始实际工作，但FWD停点约处在8-count边界，REV终值未回到目标带，重复性仍未建立，故R01未通过；当前板R73 coast，不再叠加点动。轨迹证据`firmware/evidence/r01_r73_jog_brake_20261127.json`，下载前后读回`build/board_readback/20261127_r73_preflash/`、`20261127_r73_postflash/`。
- **R74采集优先级修复（已被R75覆盖，2026-11-27）**：按用户建议将LCD暂停范围从“马达active”扩到完整位置/速度轨迹采集。采集最多32×16B、每6ms一帧并有200ms总期限，active期间轨迹raw复用控制器本次ADC样本；采集进行时不调用LCD状态刷新、忽略新点动按键，窗口完成后再恢复显示。Ubuntu构建通过，host jog vectors 11/11，BIN 14,864B SHA256=`50bae0d5dfab84d5464ddfd30a6d98fd337be00f6d78fa4606d0343395025301`。R74 2MHz under-reset下载后整片SHA256=`1e3d75b6de4a319d7d92502d9d7d9ef6a8d33c2c1aac6442c31d3e22c8e3ffe2`，应用匹配、尾384B保持、核心Running。后续一次FWD记录出现稀疏帧相位疑点；R75复测显示应看成每毫秒控制、每6ms轨迹采样，帧间ADC变化可能触发门槛，不能用6ms帧还原每毫秒瞬态。LCD刷新在采集窗口被源码门控；独立TX计数边界证据待补。R01仍未通过。

- **R75制动原因遥测与单次FWD（已被R76覆盖，2026-11-27）**：为核查R74稀疏轨迹疑点，`inc/lcdm_r01_jog_control.h`给点动状态增加`brake_reason`（位置保护/目标余量/驱动超时），`src/app_entry.c`轨迹字段改为记录真实锚点及原因；保留16B步幅和R74占空/时间/位置保护参数。Ubuntu构建通过，BIN 14,916B SHA256=`97af2c0fab6e7c2947d3fdd17b546d16169d20af574bed007d5b3e3252663e81`；下载后整片SHA256=`6fe3f32c8f5f926014dae5392b9466ce0b161d5ceb0f2fa577bf5d00e06f604b`，应用匹配、尾384B保持、核心Running。单次FWD锚点2493、目标2501；轨迹0/6ms为DRIVE，12ms为COAST，原因是目标余量门槛。细节见前述R75记录；R01仍未通过。

- **R76高分辨率轨迹与raw噪声实测（2026-11-27）**：轨迹前16ms逐毫秒采样，后续11ms采样至191ms；LCD刷新仍整窗暂停。参数150‰/8-count/60ms未变。BIN 14,916B SHA256=`3a9fa3224a3d9ee84dfd93e06bd7e46e882f93e1dbc9c3b79710fffed847491f`；下载后整片SHA256=`7a9b4d1a1f9cffc0380ffb6e457b32ac9e246957acac55e002eb309f56cb7bd1`，应用匹配、尾384B保持、核心Running。一次FWD在35ms驱动截止后触发制动，raw范围2491–2498，桥tick FWD280/REV15，无可确认位移。随后一次REV的静止噪声raw跨度约8 count，单个raw尖峰使位置保护在1ms触发；该次不作为机械位移结果。证据`firmware/evidence/r01_r76_fwd_20261127.jsonl`、`r01_r76_rev_20261127.jsonl`。

- **R77三点中值控制与噪声回归（已被R78覆盖）**：`LcdmR01Jog_Update()`对最近三笔raw取中值，速度/目标/8-count保护使用同一控制值；轨迹仍同时记录raw和滤波控制值，缓存仍16B/帧。离板host regression覆盖R76 REV噪声序列不误触发及持续真实位移仍触发，连同方向/故障/截止测试通过；Ubuntu构建BIN 14,996B SHA256=`cc9b52c0cd6ef05641fe0466c77945a86b0ded947d49e7d61eb7da059970f88c`。under-reset下载后整片SHA256=`b4cdddaa15b720f50440feb35a23f905d1055b3a839a24662dbde7f412d409a1`，应用匹配、尾384B保持、核心Running。一次REV未再立即误触发8-count位置保护，滤波控制值只变化约+0至+2 count，35ms驱动截止后coast；未确认位移。该滤波只用于R01点动诊断，未经整机噪声/延迟验证，不代表量产闭环已采用。证据`firmware/evidence/r01_r77_rev_20261127.jsonl`及host test。

- **R78方向性点动与R79过冲边界（当前板恢复R78，2026-11-27）**：R78将限幅提高至历史有响应档175‰，同向驱动50ms、总硬截止65ms、8-count位置保护；构建器/Makefile新增可配置`SERVO_R01_TOUCH_JOG_MAX_DRIVE_MS`并在manifest记录，R78 BIN 14,996B SHA256=`c1a642e68e65fad25fbcccd5c196b0fbe5ce3a96963feebac815c219341afec4`。FWD单次锚点2498、目标2506，滤波值到2505，末端raw约2507；桥计数增加正向405/反向65，动作结束coast。REV单次锚点2506、目标2498，控制滤波值只下降约3 count、触发50ms驱动超时；未达到目标。之后R79仅把同向驱动增至65ms、总硬截止80ms，BIN 14,996B SHA256=`44ead0b931cf14eb50ce6f14be0cb6f920e5de3d831e06acceaeb9973b5cdbe1`，under-reset下载/整片读回原SHA=`515e60bc4a79c9557e7cf31491ab4ef420c9c7ebe2bbb0467e6ee42e0187f1ad`。一次REV锚点2505、目标2497；制动原因是驱动超时，随后硬截止使状态coast，但滑行将raw推至2483（−22 count）、控制滤波值最低2489（−16 count），超出8-count保护。此结果证明时间上限不能约束断电后的惯性位移；未再动作。现已恢复R78，整片SHA256=`4b18be21792e99b1a93d859ab148882209a016b4a87376fc7c42dea762aaa84f`，BIN匹配、尾384B保持、核心Running；只读raw=2482、VDD3118mV、active=0、duty=0，桥tick静止。R01未通过；禁止继续延长同向开环时间。R78/R79轨迹分别见`r01_r78_fwd_20261127.jsonl`、`r01_r78_rev_20261127.jsonl`、`r01_r79_rev_20261127.jsonl`；R79动作后备份及恢复读回见`build/board_readback/20261127_r79_after_motion/`与`20261127_r78_restored_postflash/`。

- **R80零速制动补踢修复（离板候选，2026-11-27）**：R79复盘发现点动制动分支无条件套用最低反向占空比，零速或速度已反向时仍可能输出反向脉冲。`inc/lcdm_r01_jog_control.h`现仅在实测速度仍沿原方向且高于停止门槛时允许反向制动；否则置零并在停止判据满足后coast。主机回归覆盖零速不补踢、仍在向目标运动时保留制动、静态噪声不误锁、持续位移触发保护及方向/故障/超时。C99 `-Wall -Wextra -Werror`回归、构建器语法检查、`git diff --check`均通过。Ubuntu TSSOP20候选`build/releases/V10.6_R01_R80_ZERO_SPEED_BRAKE_20261127/`构建通过，BIN 14,892B SHA256=`66becafbfd8849c20125856390b0773f6678e42f314b022245b3664918beb6e0`；manifest配置175‰、8-count、50ms驱动截止、65ms总截止和显式arm。R80未下载，板仍为已恢复R78且active/duty为0。该修复避免零速反向补踢，但不能解决R79实测的断电滑行过冲；实测速度/减速度与停车距离仍未知，所以尚不放行新动作。后续先离板回放R78/R79轨迹并评估提前制动和采样延迟，再形成短行程单次试机候选。

- **R81复用motion-phase的8-count主动制动（中间候选，已被R81B替代，2026-11-27）**：初版加入位置保护主动减速，但尚未锁存保护；发现位移从8回落到7时可能重新进入drive。该R81未下载，产物仅作历史记录；最终保护行为及候选哈希以R81B条目为准。

- **R81B位置保护锁存与故障语义（离板候选，覆盖R81，2026-11-27）**：8-count触发后，即使反向制动把反馈拉回7 counts，也保持保护锁存，不重新进入目标drive；每次SWD arm及新动作起点均清除锁存。无效反馈和500ms硬超时仍由阶段器报告FAULT/TIMEOUT。此版回归12/12、原motion-phase 25/25、USBee四方向边界8/8。首个R81B产物只包含锁存修复，BIN 18,264B、SHA256=`5c9f2a70492cc82540c6fdf2b5b100222931f2aeda4d8f9749041082c652b340`；发现需保留FAULT/TIMEOUT语义后，源码补齐并重新构建为R81B2。最终Ubuntu产物`build/releases/V10.6_R01_R81B2_GUARDED_BRAKE_20261127/`，BIN 18,284B、SHA256=`56c69c93194c06163a40a9d0f07093bda7664359330a95cfe70e8b366b5d1532`，manifest确认motion-phase test启用、200‰占空上限、500ms硬截止、`flashed=false`。当前板仍R78；R81B2未下载、未arm、无动作。该改动只修正原有motion-phase测试路径的8-count保护，不覆盖独立touch-jog；实际刹车距离、反馈过零与停止滑行仍需限幅板测。
- **R81B3限时板测与结果（当前板，2026-11-27）**：沿用现有USBee阶段器、8-count位置保护锁存及200‰占空，仅把单次硬截止收紧到60ms。Ubuntu BIN 18,280B SHA256=`ab04db69dc10a529d0db00b277fd5cfa3db1ea2412f23df41f883fb7cc0fca56`。下载前整片备份为R78，20,480B SHA256=`4b18be21792e99b1a93d859ab148882209a016b4a87376fc7c42dea762aaa84f`；按under-reset下载，写后整片读回SHA256=`2dd4c7c721cf893efb6da2f6cae7480aaacf23d4a0917849950e6dc5c896ebf0`，前18,280B逐字节匹配候选、尾384B与备份一致，核心Running。先只读确认arm=0/active=0/duty=0，再启用内部1500/1550µs源但保持未arm，10帧跨5.59s确认两种命令均出现；raw ADC 2479–2482、VDD 3102–3123mV，核心Running。随后仅一次SWD arm，60ms硬截止：有效阶段周期58，request峰值200‰，PA6/PB0正向tick各572且错配0，反向tick=0；阶段位图34仅含DRIVE与COAST，未出现REVERSE_BRAKE/BRAKE_COAST。阶段期间估算反馈2479–2488（起点2480，恰到8-count门槛），随后raw/滤波反馈升至约2507，最大raw=2511，停后相对起点约+27 count；最终arm=0、active=0、duty=0、桥coast、核心Running，VDD约3114mV。**R01该次板测失败**：保护门槛触发时，平滑速度估计落入停止带，guard helper立即coast，没有反向制动；停止后反馈仍继续偏移，证明当前估速/保护组合不能把8-count限位作为可靠停点。用户要求避免齿轮过冲，因此不再重复动作、不加大PWM。下一步离板基于本次真实轨迹，核对位置/速度观测延迟与现有USBee制动相位，优先补足限位触发时的运动证据；需要新增板内短轨迹记录（raw ADC、observer反馈/速度、请求及最终duty、phase），随后再构建和复核候选。实测记录目录`build/board_readback/20261127_r81b3_download_check/`与`20261127_r81b3_pretest_read/`；此次SWD逐帧输出在本轮工具结果中，尚未另存CSV。
- **R81B4短轨迹实测（覆盖R81B3，2026-11-27）**：24帧trace已确认地址/解码有效，CSV字段elapsed/raw/observer位置/Q4速度/request duty/final duty/phase。一次1500→1550µs阶跃（200‰、60ms、8-count）中，前35ms位置基本静止；43ms反馈2512、速度12 Q4，51ms反馈2516（相对起点2506为+10）、速度14 Q4。名义停止带28 Q4把14 Q4判断为已停，控制从DRIVE直接COAST，未发反向PWM；此后trace最高raw2523，后续只读raw2520、filtered2522（约+16 count），active=0、arm=0、duty=0、核心Running，VDD约3106–3127mV。R81B4整片读回SHA256=`45246fb157ee912008cef872eeb32ae435e681c427a84d140ca04e7c72657891`；18,368B应用匹配BIN、尾384B保持。数据与CSV归档在`firmware/evidence/r01_r81b4_motion_trace_20261127/`。本次确认observer的28 Q4停带过宽，不能据它在8-count保护点直接coast；未证明电机停止或制动有效。
- **R81B5按本次实测速度范围缩放保护制动（离板候选，2026-11-27）**：只在8-count保护已锁存后，基于本次动作observer峰值速度设置局部停止带（峰值的1/4，至少1 Q4）和制动归一速度（峰值）；其余位置仍照常使用现有阶段器、速度缩放制动、过零BRAKE_COAST、锁存coast和故障/超时逻辑。依据R81B4实测速度14 Q4，保护点应请求反向制动而非coast；同速度峰值host向量输出受限反向200‰，速度降至3 Q4则coast。主机位置保护14/14、原阶段器25/25、USBee边界8/8通过。Ubuntu TSSOP20候选BIN 18,472B SHA256=`8dbafae16ea50f4755941ab3cd4cf004d578b4f4cfa9cb5ada1c697aabde5b05`；200‰上限、60ms绝对截止、8-count保护不变；manifest `flashed=false`。RAM `.data + .bss=1352B`，至少1536B栈储备及约184B额外余量。当前板仍R81B4，disarmed/coast。该速度范围只有一次同向短动作样本，R81B5仍是诊断候选；先离板审查峰值更新/符号换向及低速噪声向量，之后才考虑一次同限幅验证，不接近端点。
- **R81B5候选窗口审查（未下载）**：8-count保护约在动作51ms触发，而普通反向输出guard有8ms dead-time；60ms总截止只留约1ms反向导通，不足以验证制动。故R81B5（200‰/60ms，BIN SHA256=`8dbafae16ea50f4755941ab3cd4cf004d578b4f4cfa9cb5ada1c697aabde5b05`）不下载。
- **R81B6按实测速度范围缩放保护制动（待板测，2026-11-27）**：控制与R81B5完全相同，仅把单次绝对截止改为80ms，为8ms换向dead-time后留约21ms制动窗口；最大占空200‰、8-count保护不变。Ubuntu候选BIN 18,472B SHA256=`62ec541437be108488f15ec52e91c96a91745d0ed7190aeed911327c7841269d`，manifest `flashed=false`。位置保护14/14、motion-phase25/25、USBee边界8/8通过，RAM静态数据1352B且满足1536B栈储备。当前板R81B4 idle，动作后raw约2520、observer反馈2522、arm=0、active=0、duty=0，核心Running。板测只做一次内部单阶跃并保留24帧轨迹；不会扩大PWM或行程。

- **R81B6下载与板测结果（2026-11-27）**：R81B6已按under-reset下载；20,480B整片读回SHA256=`eaeae4ae7cc0708f9df6b7ff190a0f58db137f1d125b95b4c91d37c6967399e7`，18,472B应用逐字节匹配BIN，尾384B与下载前备份一致，核心Running。短暂CMSIS-DAP空响应后只读通信恢复；24帧确认内部命令源出现1500/1550µs，arm前active=0、duty=0、桥tick=0。按计划只arm一次：phase全程COAST，控制器有效循环仅1次，error=1 ADC、request duty全为0；最终duty最高36‰但正向仅1 tick、反向0 tick，raw/filtered仅静止噪声变化。最终只读core Running、arm=0、active=0、duty=0、raw/feedback约2519/2520、VDD约3121mV。没有可确认机构位移，也没有验证到反向主动刹车，**本次R01板测失败，不是刹车通过**。证据在`firmware/evidence/r01_r81b6_motion_trace_20261127/`。离板复盘发现阶段器在error=1时合法输出COAST并结束one-shot；需要先修正arm触发条件，使单次测试只在实际目标误差超过起动门槛后才开始计时/锁存，且保留8-count和80ms保护，再做板测；当前不重试、不加PWM、不碰端点。下载读回在`build/board_readback/20261127_r81b6_postflash/`。
- **R81B7单次arm启动门槛修正与板测（2026-11-27）**：R81B6有效控制循环只有1次、error=1 ADC并coast，故arm改为仅在输入步进≥40µs且目标误差>8 ADC时消耗；误差≤8保持armed等待下一次有效边沿，普通生产闭环路径不变。回归门槛4/4、阶段/输出保护18/18、原阶段器25/25、USBee边界8/8通过。Mac到Ubuntu SSH账号纠正为`andrew`后，Ubuntu构建通过；BIN 18,496B SHA256=`3f2b5c6eba82a4178b624d93dd458bf664c3979b569fd7139c2233c0ec41e815`。按2MHz under-reset下载；整片20,480B回读SHA256=`2dffcb448b6d1ae400c82e020be25b29b9ebbe25039755a9e7d801795dc71aa1`，应用逐字节匹配、尾384B与下载前备份一致、核心Running。一次受限1500/1550µs动作后，phase mask=38（DRIVE/REVERSE_BRAKE/COAST均出现），有效循环25次，误差92–118 ADC，正向PA6/PB0匹配238 tick、错配0、反向0 tick；observer反馈起点约2519、范围2498–2524，未证明稳定可控停点。现象说明启动门槛修复有效，但反刹相位没有转化为可观测的反向桥输出。动作后只读core Running、active=0、arm=0、duty=0；未重复动作。证据`firmware/evidence/r01_r81b7_motion_trace_20261127/`，下载前后读回`build/board_readback/20261127_r81b7_preflash/`和`20261127_r81b7_postflash/`。**当前板R81B7安全空闲，R01未通过。**下一步按既有反转8ms dead-time和阶段器撤刹条件核查：反刹相位出现但反向tick为0；先用离板向量/源码确定请求在dead-time结束前是否撤销，再决定是否修改控制与追加测试，不重复本次动作、不加大PWM、不碰端点。

- **用户修正R01行程选择方法（2026-11-27）**：不能用固定1500↔1550µs或1000↔1500µs代表所有动作；每次测试必须按当前目标角度/实际ΔAD选择行程，并把正反方向及起止位置分别记录。用户建议先从10°–20°较大行程建立驱动、反馈、提前反刹与停点关系，再逐步减小行程寻找灵敏度基数。规格资料给出全命令范围约500–2500µs对应CYS-S3047约180°、S0100约210°；据此线性粗估10°约111/95µs，20°约222/190µs（CYS/S0100）。历史手动端点raw约281–3835，若仅作临时比例估算，10°约169–198 ADC、20°约339–395 ADC；这不是当前机构校准值。当前机构的PA4/ADC—实体角度映射未校准，故上述数字只用于确定测试档位，不可直接作为输出/刹车常数。随后按用户建议实施了约100µs量级的中间行程，记录见下条；不使用固定时长或固定切换百分比替代实际角度/ΔAD。

- **R01按角度量级正反向实测（2026-11-27，R81B8–B10）**：为解决先前固定8-count门槛不能起动，运动相位候选增加可配置PWM步幅、基准脉宽和ADC位移保护；构建器逐项核对宏值。Ubuntu构建通过，阶段器/保护回归18/18及25/25通过。B8参数100µs、175‰、80ms、180-count保护；BIN 18,496B SHA256=`b171204f650125ffe5c737efcbcef34e2db6688f7c43d098bc3bfdbfb2028c60`。under-reset写后整片SHA256=`dc4c850aad9ef3ca201aa3f96dd5b7e31d08d94c15071d6a5f2bbdb889031355`，应用匹配、保留区一致、Running。正向PA6/PB0累计705 tick，raw从2524到2553（约+29 count）；80ms截止后零duty，无反向tick。证明该方向有实际反馈响应，但位移较小。
- **B9延长正向行程**：参数100µs、250‰、500ms、180-count保护；BIN 18,504B SHA256=`3963269e1759ebbc10a1dfcd5197b3241a047f238f8ec1cf71d6047cffba4227`。under-reset写后整片SHA256=`1c233d78e5167dca71c31595409d84f4455ff23c582a6f9cbdb44c002faf0064`，应用匹配、尾384B和下载前一致、Running。起点raw/反馈约2551；位置保护时滤波反馈到约2730（+179），raw随后峰值约2779、静止约2775–2776（相对起点约+225）。正向桥1917 tick、反向仅13 tick；phase包含DRIVE/制动/COAST；VDD约3098–3120mV。命令位置与当前反馈相差约15 count，但保护触发后滑行约45 count，R01停点未通过。记录`build/board_readback/20261127_r01_angle10_post/`。
- **B10反方向回程**：依据B9观测到的停机后滑行，把ADC保护从180下调为135 count；配置250‰、500ms、1400→1500µs单次变化。BIN 18,504B SHA256=`4cef1d9b9fb740ddf189bdd66f0ce4fb751d59a4cd311496b700204c278bb168`。写后整片SHA256=`a68dbf46d9848e3dfb7251cc4fa1b6f6e2c02b802e3784bb6c26f3e8982ee3f7`，应用匹配、保留尾区一致、Running。起点raw约2777；反向桥累计1703 tick、正向4 tick；受保护动作后反馈稳定约2565–2571（约−206至−212 count），raw约2567，VDD约3100–3121mV，active=0、duty=0、core Running。相对B9前的中心raw约2551，往返残差约+16 count。方向链两边均有真实反馈变化；反向PWM已证实产生，但位置保护后仍有明显滑行，且B9/B10单次数据不足以作为通用滑行系数。估算位移约10°量级仅依规格和历史ADC端点换算，未用角度量具实测。
- **B10当时板况**：动作结束raw约2567、duty=0、active=0、核心Running；该状态随后由B11及后续候选覆盖。B8–B10确认了正反向桥输出与ADC变化符号，但当时的停车滑行仍未解决。

- **R01继续查清实际刹车链（2026-11-27，R11–R16）**：B11（250‰、500ms、100µs、135-count保护）正向桥1744 tick、反向仅4 tick；保护反馈最大约+142，raw最终约+204，仍是drive到coast滑行。B12把轨迹改为前3ms逐毫秒、随后10ms采样，得到完整约225ms阶段记录：1400/1500µs回程中，raw从2771最低至约2541，反向驱动1791 tick、正向反刹仅3 tick，保护反馈位移约142，最终raw位移约230，停后余滑约88count。离板源码核对确认：刹车缩放此前以产品速度上限而非本次实测峰速为分母，低速动作时反向请求可能小于H桥180‰换向门槛；输出相位也可能在8ms dead-time结束前释放。
- **按实测峰值定标并锁存反刹窗口**：B13按本次观测峰速重定标，但正向只出现3个反向tick，表明仅调缩放仍不足。B14增加一次24ms反刹锁存（8ms换向空档+至少16ms反向输出），并要求诊断PWM上限≥180‰。离板回归阶段/保护18/18、阶段器25/25；Ubuntu构建通过。B14回程从raw约2779到约2605（−174），正向制动385 tick、反向驱动1848 tick，位移保护反馈触发约−146，静止滑行约28；VDD约3102–3131mV。表明有效反向桥制动已建立，停点尚未达标。
- **双向验证及完整阶段轨迹**：B15正向从raw约2607到最终约2821（+214），H桥正向驱动2169 tick、反向制动193 tick；滤波反馈保护约+121，随后raw仍滑到+214、超出目标约22count，显示左右停距仍不对称。B16以相同锁存反刹回程，原始轨迹覆盖225ms：起始raw约2820，107ms首次反刹，短暂反刹后恢复驱动作补偿；175ms再次反刹并保持至速度接近0，225ms COAST。反向驱动1724 tick、正向制动697 tick；滤波反馈最大位移约151count，最终raw/滤波约2678/2679（相对起点约−142），VDD约3108–3116mV。实板已看到“驱动→刹车→补偿驱动→再刹车→coast”的组合；B16相对120-count保护门槛最终多约22count，仍未达到精确停点要求。
- **当前板况（B16）**：整片20,480B SHA256=`b4934840e841d38afcaf3390a73f1538c85e6376a3d7837e310e2da93cabcb5b`；18,636B应用与BIN逐字节匹配，尾384B与下载前一致，核心Running。只读状态raw/filtered约2678/2679、active=0、duty=0，未自动再动，离端点仍有明显余量。R01仍未通过：已证明双向桥与位置反馈对应、反刹输出及客户式两段相位能工作；剩余是正反向保护后滑行不对称、稳定停点误差、物理角度量具校准及失联保护验收。当前主要源码欠项是把诊断中验证的“实测速度定标+死-time后最短刹车保持”整理成生产闭环可复用逻辑，并加入方向性停车距离学习；然后从约10°量级逐档缩小，不触碰端点。构建/读回目录为同日`build/releases/V10.6_R01_*_20261127/`与`build/board_readback/20261127_r01_b*_*/`。
- **R11–R16固件与整片读回校验**：均为Ubuntu构建后2MHz under-reset下载，下载前后整片读回并逐字节核应用，尾384B保留区一致、核心Running。BIN SHA256/整片Flash SHA256分别为：B11 `30591ed72ad4e9699c131c891b1450a1fff68b3660605ba98a2244b5d6957658` / `f3412da3aa054da50e60c803160c24d0e498719d1e9d5132b74f1d854a166e7f`；B12 `0ee6c241cf283bf0a2eea69a62e20e5fb92999d4bacd9d289f4e61363198d4c2` / `30e584f570bf6acef80af7a1594886578f5de10a0b0de765885214f8f3595989`；B13 `075c9f792783906bd0c2faaca9c37eaca969128345bc727ae9bdf87f05d2196b` / `b59a1009c12c86a47f686fb5448bfbf5a1d04bade0a745a7c9dea74d8327e561`；B14 `0c5b500d297d59f03f66ee20572f32909e1d758cba9d046bb6ab799ace207fd6` / `43e6e9da9253501cd2015aadb6c63d5a63c27eae497574931ef63beddaea47b7`；B15 `348929d484dcce6bdc7880e0c001bb99db6855b32b405f4d61d6a108c00fb69d` / `6fc45edc12f3f8b4e7f6de6be0fcc9e3a9ba12ad264227d1e0ba38d1956a6061`；B16 `3473e92e07a988caff6f8016989fa846b487aee6b6af2bbdf380c9ef14346d6e` / `b4934840e841d38afcaf3390a73f1538c85e6376a3d7837e310e2da93cabcb5b`。对应候选及读回证据均在上列同日`build/releases/`、`build/board_readback/`目录。

- **B17小步无有效位移及B18退出原因遥测（2026-11-27）**：B17参数1500/1540µs、250‰、80-count保护、500ms截止，BIN SHA256=`37c239c5ec13ee26336b8e0ea9f7a019e67d863bb6062589cb5dbea1341e24c0`，下载后整片SHA256=`d5b051974acef316c35065439a1c33631a74f82e5248488b798af20145ac8a8f`、应用匹配、尾384B保持。边动作边SWD轮询时只得到67个正向PWM tick、raw 2677–2684，未确认位移。为定位异常，B18加了动作退出快照和R04调度丢拍计数，BIN 18,816B SHA256=`49b27eb5fd257911fd7f5c75b97a57450eaae7d54e2066c1c4223823881533b0`；下载后整片SHA256=`9ffeeaa7ab0e2f53468207b260bcaacea8406d6db5dff1f1476e2aecea7421e7`，应用匹配、尾384B与B17备份相同。首次边动作边轮询读到调度丢31 tick、单次最大10 tick；快速服务的迟到保护会直接`HBridge_Coast()`并清`customer_active`，绕过通用退出快照。该轮中断与调度保护吻合，累计计数未把丢拍时刻与退出关联，不能单凭该轮断定触发源。
- **B18脱离轮询后的完整单次轨迹**：增加`tools/read_r01_symbols_swd.py --arm-motion-phase-only`，arm后立即断开SWD；等待动作结束再单次读取板内24帧轨迹，避免调试器暂停控制循环。B18同参数下起始反馈约2770，实际驱动约80-count位置保护，反向PWM经换向死区后确实导通；有效控制循环160，累计正向计数1157（本次新增197）、反向新增1477，PA6/PB0正向脚错配0。raw/滤波反馈最终约2665/2666（−105 count），保护触发后多滑约25 count；动作阶段DRIVE→REVERSE_BRAKE→补偿DRIVE→SETTLE/COAST均出现，VDD约3116mV。退出快照reason=15（motion phase COAST），elapsed=159ms，退出反馈2693；动作完成active=0、duty=0、core Running。对照上一轮的31个累计丢拍，本次未增加丢拍，支持“动作结束后再读缓存”的采集方法。R01仍未通过：主动制动链路已实板证实，但保护后停车距离仍需继续缩短并验证双向重复性。下一档应降低位移保护到约55-count，再依实测ΔADC逐档细化；继续单次动作、arm后不轮询、不碰机械端点。

- **B19候选（2026-11-28）**：`src/app_entry.c` 在诊断动作待触发和运行期间暂停LCDM周期刷新。超过调度追赶窗口仍立即关闭H桥，并用退出原因5记录本次动作；结束、超时或故障直接返回零输出，制动保持不能覆盖超时或故障。内部命令1460/1500µs，250‰上限、55 ADC位移门槛、250ms硬截止。Ubuntu诊断及量产配置均构建通过，诊断BIN 17604B SHA256=`1c0fa766f15c02a703204a1ce09a2dbd1739453d01ccd0f0f687c6c2894d3532`。已有主机回归25/25、18/18、8/8，SWD脚本语法检查通过。

- **B19实板结果**：2MHz under-reset写后整片SHA256=`122dd51c8e0659c0860a92d474cda43ec189c326c6c31cac3262fc6cb1c0afc4`，应用与BIN一致、尾384B保留。单次arm后断开SWD，138个有效循环，动作137ms退出（reason=15），正向909/反向390个桥软件tick，累计调度丢拍保持30。起点2545，结束raw=2621（+76），比55 ADC门槛多21，最后duty=0、active=0。第一次刹车后补偿输出回到250‰。原始记录`build/board_readback/20261128_b19_postflash/motion.json`。
- **B20补偿限幅候选**：在第一次反向制动后的DRIVE阶段，按剩余目标距离和位移保护余量较小者限制补偿占空。剩余不足32 ADC时由250‰逐步收至180‰。参数与B19相同。Ubuntu构建通过，BIN 17696B SHA256=`89e85ead89fe13e512dda9d9ff05201e675a1cc68c4d54a2b98c80a934d34ce1`。

- **B20实板结果（当前板）**：2MHz under-reset写后全片SHA256=`9e6ec71a9bc1f5262cc621d82caf7d282281e68316959b4b781865042ad12d77`，应用与BIN逐字节匹配，尾384B保留。内部阶跃单次arm，期间断开SWD。起点滤波2627，末次raw 2686（约+59 ADC，比55门槛多约4）；轨迹raw最高2692。正向752/反向512个桥软件tick，动作108ms结束，reason=15，累计调度丢拍保持29。末次读取核心Running、arm=0、active=0、duty=0。轨迹为驱动→反向制动→coast，未出现制动后补偿段，故本次不能验证B20新限幅对停车误差的作用。R01仍待双向重复停点、实体角度和失联验证。原始记录`build/board_readback/20261128_b20_postflash/motion.json`。

- **B20反向补测**：整片读回仍为B20。工具新增 `--motion-phase-arm-from-us`，等指定内部PWM平台刚开始再arm，随即断开SWD，板内轨迹确认1500→1460µs方向。起点滤波2687，80ms退出时2631，末次raw 2615（净−72 ADC，比55门槛多17，退出后又滑约16）。反向驱动与正向反刹软件计数分别新增676和198，丢拍累计保持29，最终arm=0、active=0、duty=0。证据 `build/board_readback/20261128_b20_reverse_pre/motion.json`。
- **B21提前制动候选**：诊断路径按沿运动方向的观测速度估算固定8ms换向空档的位移，提前触发并锁存保护制动，提前量不超过原门槛四分之一且最多12 ADC。保留55 ADC位移门槛、250‰及250ms绝对截止。Ubuntu构建通过，BIN 17,736B SHA256=`3f3ecfa8477b5bf625602d556da138510e3d829617f4732c7e96ad9f3864006a`，现有主机回归25/25、18/18、8/8，SWD工具语法检查通过。
- **B21写后与正向验证**：2MHz under-reset整片读回SHA256=`f5e5b6b15f3d3e3d140211a6c7b0ea2cd0a2ca4f6bd0a5b68c9c6a248dbdfe25`，应用匹配、尾384B保持。1460→1500µs，起点2614、末次raw 2674（约+60 ADC，比55门槛多5），退出127ms，正向/反向软件计数951/392，累计丢拍保持30。第一次反刹后补偿段从250‰减至247‰、228‰，随后第二次反刹；B20加入的补偿限幅首次在轨迹中实测生效。当前单次结果无法分离起点、速度和预刹改动的影响。证据 `build/board_readback/20261128_b21_postflash/motion.json`。
- **B21反向与当前板况**：1500→1460µs，起点2675，最低raw 2621（最大移动54），105ms退出时反馈2622，随后回弹至末次raw 2629（净−46，距55少9）。本次反向驱动新增700 tick，正向制动新增509 tick，丢拍累计保持30。相对B21正向起点2614，往返残差约+15 ADC。B21当前核心Running、arm=0、active=0、duty=0。反向由B20的过冲转为短停，正向仍轻微过冲，说明停点还需按方向和实测速率定标。实测从不同位置起步，结果仅作方向性调参依据。证据 `build/board_readback/20261128_b21_postflash/reverse.json`。

- **B21正反向复测**：整片读回仍为B21。55 ADC档正向净+52，反向净−79，累计丢拍保持30。反向在103ms、反馈2629（起点2677）进入coast，未发反向制动，之后滑至raw 2598。速度估计一度落入停止带，退出时仍有显著后续位移。证据 `build/board_readback/b21_repeat_01/`。
- **B22停稳确认**：`src/app_entry.c` 在位移保护锁存后，以20ms内滤波位置保持在±3 ADC窗口确认停稳，窗口内零输出。若仍沿原方向移动且达到刹车条件，可恢复反刹，继续受250ms硬截止。Ubuntu构建通过，BIN 17,900B SHA256=`7af4339a695c7a016a127f3170d864692d9a5387f14725854402294c50af6d2a`。2MHz under-reset整片读回SHA256=`f4bae8b4ff1d1cf8e3043d3a96fc63c69d406b35dfd00437705eb23b614d7d35`，应用一致、尾384B保持。首对正向+52、反向−56 ADC，均反刹后退出，退出时H桥duty=0，累计丢拍保持29。原始记录 `build/board_readback/b22_test_01/`。
- **B22追加两对**：第二对+73/−73 ADC，第三对+73/−75 ADC；三对合计六次均有反刹且退出空闲，累计丢拍保持29。停稳确认能抑制单笔速度异常导致的退出，但同一55 ADC档仍有18–20 ADC超量。部分轨迹首次反向PWM导通时已在约53–56 ADC，之后仍需行程减速，不能只按换向空档预留。
- **B23候选**：提前制动按速度乘以8ms换向空档和额外8ms减速估算，最多提前位移门槛的40%。55 ADC、250‰、250ms绝对截止及B22停稳条件保持。Ubuntu构建通过，BIN 17908B SHA256=`6a19d88bdbb2c9e08eefe15761c0631fc5f467079a1e9489e83bbeb42277dded`。8ms减速余量是台架估算，需由重复轨迹校核。
- **B23实板**：应用读回匹配、尾384B保持、整片SHA256=`9330c42da209b7e6478df54df5968214978a39dd41eb3dd86c07d4f70e224288`。55 ADC档两对最终+40/−32、+68/−75 ADC，累计丢拍保持29。两次反向目标误差最大绝对值分别约39、75 ADC。排查发现原内部命令偏移只在开机时建立一次，累积停点偏差反过来改变下一次初始误差。证据 `build/board_readback/b23_test_01/`。
- **B24候选**：诊断单次arm遇到有效边沿时从当下ADC反馈重新锚定，保留PWM映射的增量，避免上一动作残差改变下一动作的请求行程。保护等待之后重新反刹前保证8ms空档。其余限幅同B23。Ubuntu构建通过，BIN 18060B SHA256=`372fbe63aa33bb3ae58d3ea7acc6c23cf205c996847d8c77c1d8903ac68bdee8`。
- **B24实板与当前板况**：整片读回SHA256=`da07b87d9c58b3f4eded782d6048aead8be98bcff630f8d0aa230749fb1b867e`，应用匹配、尾384B保持。55 ADC档三对最终+38/−45、+56/−55、+53/−56 ADC。40µs步进起始目标误差绝对值稳定在约77–79 ADC，验证每次重新锚定。各次均出现反刹、停稳确认及正常退出，累计丢拍保持30。首次追加试验未识别到DAPLink、未发arm；只读重连确认板空闲后复测通过触发检查。当前B24核心Running、arm=0、active=0、duty=0。现有主机回归25/25、18/18、8/8，量产配置构建通过。三对仍有最多17 ADC短停，55 ADC为试验保护门槛；R01仍待停点重复性、实体角度和失联验收。下一步分开提前制动条件和位移保护锁存，在保护未触发时验证有界补偿能否补足短停。证据 `build/board_readback/b24_test_01/`。

- **B24误差口径复核**：77–79 ADC是动作期间记录的最大目标偏差，包含起始位置噪声。用退出反馈加同次锁存的退出误差还原目标，六次40µs指令相对各自起点都恰好为±77 ADC。按最后一次raw复核，离完整指令目标分别差39、32、21、22、24、21 ADC。相比55 ADC保护参考，最后一次raw偏差范围为短17至多1 ADC，但板内滤波轨迹分段采到的最大位移为38/48/61/60/59/58 ADC，故不能把“最终多1”当作运动全过程峰值上限。主要原因是诊断把速度折算后的预刹距离当作锁存保护阈值，低于55即可锁存，停稳后不再向指令目标推进。六次VDD末次约3273–3276mV、双向反馈和反刹均有记录，暂无证据把这一系统差值归咎于硬件故障。轨迹时间字段为8位，fwd2在254ms后回绕成8ms，该问题影响时间判读而不影响位置字段和独立退出快照。

- **B25分离预刹与保护**：诊断控制以距离指令目标的余量预测预刹，绝对位移达到独立门槛才锁存。停稳后若仍沿原方向欠目标超过5 ADC、距保护门槛尚有超过12 ADC，则最多允许一次55ms/220‰的补偿，保留250‰总上限、300ms绝对截止和换向空档。B25使用1475↔1500µs与65 ADC保护门槛，让映射目标落在保护范围内。新增独立目标ADC和补偿/保护标志；轨迹时间使用原记录的阶段字段高位扩展，缓存不增大。Ubuntu诊断、量产配置构建通过，现有回归51项通过。诊断BIN 18,192B SHA256=`553efbbfaaecf9ea3dc13730aa27732faeb2bcfe3c7756255e6bec09943eb4e3`。整片读回SHA256=`ead739e2715deb391eb5948653f9c42f576b71159f13e8f90a42c81c8883f98d`，应用匹配，尾384B保留，核心Running。
- **B25实板结果（当前板）**：1475↔1500µs做两对单次点动，4次各自映射目标相对起点±49 ADC。正向最终raw相对目标分别+3、+2 ADC，反向分别+3、+5 ADC（反向短停）。两次反向均准入有界补偿，正向无需补偿，四次均未锁存独立65 ADC保护，累计调度丢拍保持29。各次用SWD arm后断开，动作结束读缓存；当前Running、arm=0、active=0、duty=0。此次4次raw误差绝对值≤5 ADC，证明原“预刹即永久锁存”导致的提前结束已在该诊断档解除。记录为`build/board_readback/b25_test_01/{fwd,rev,fwd2,rev2}.json`。整条R01尚需更多步幅、外部输入、实体角度及失联验收。
- **B26复测原40µs档（当前板）**：沿用B25源码，只将内部命令改为1460↔1500µs、独立位移保护100 ADC，保持250‰和300ms硬截止。Ubuntu构建通过，BIN 18,192B SHA256=`79ce96a439083f4c749d4210c6a0bc432e3a6096e94e579fe45b23b06243dcf4`；2MHz under-reset整片读回SHA256=`372d76e5311dc8437c349bf4924329e39c417de2fcc6cb589e4159bb491d1ee0`，应用匹配、尾384B保留。两对单次动作的目标均为±77 ADC；按正、反、正、反顺序，停后raw相对于目标的有符号误差为−5/+3/+6/−8 ADC，滤波误差−7/+1/+6/−7 ADC；板内滤波位移峰值67/77/85/86 ADC。第一轮正向准入补偿，四次均未锁存保护、正常coast、累计调度丢拍保持30。B24同步幅曾欠完整指令目标21–39 ADC，B26原始读数误差缩至3–8 ADC。当前B26核心Running、arm=0、active=0、duty=0。证据 `build/board_readback/b26_test_01/`。25µs和40µs可作为独立诊断基准，下一项是同档验证正式TSSOP20闭环，随后核验外部捕获及失联、实体角度。

- **正式TSSOP20闭环P01/P02基线**：沿用`Servo_Control_Update1ms()`和原PWM映射。测试入口增加250ms锚定后300ms绝对输出截止，绝对时间交给H桥ISR；活动期间暂停LCDM诊断刷新；SWD可触发后断开。写后两版均读回匹配及保留尾384B。P01 1500→1540µs，反馈锚点2590、目标2647、控制窗末次反馈2648（误差1 ADC）、峰值191‰、未触发100 ADC保护；结束实际PWM为零。测试窗后未持续采样，不能把控制窗末帧当成独立停稳读数。BIN 16,688B SHA256=`7fb8308c2e2b99c6454df9643f773cca2be66c583a903c933bf168680389af6a`，整片=`f6bee9f641f708d70b46670ddfbf869107f4e22759b2bbce1cbd7a547ef9d2b1`。P02 1550→1525µs，锚点2646、目标2610，软件给反向峰值168‰、反桥计数2683，但控制窗内滤波峰位移3 ADC、停后raw 2646，未确认动作；报告的`s_status.motor_duty`是最后一个控制样本，实际H桥`s_duty=0`。BIN 16,728B SHA256=`0d8bfbc7cc3ebbbe5b26fc0ebe5d90bc2d6fef765a7626d617c34bcb3715f7af`，整片=`335611c1014a6060c8698b954ba36e87b4e1f948221da320c08319a053401cdc`。证据`build/board_readback/r01_prod40_p01_live/`和`r01_prod25rev_p02_run/`。两次SWD连接失败因传入的UID少两位，使用写后报告中的完整UID后成功。TSSOP20生产PWM捕获模拟46/46，真实输入仍待实测。
- **P03反向起步复测**：25µs同档在正式闭环加入220‰候选助力，助力只在命令变化那一拍速度符合条件才准入。写后匹配，整片SHA256=`e24281be8794888ffe7c0be58745c9a55fe0b9bb65ff202e57146a8b9d5a5861`，尾384B保持。实测峰值163‰，滤波位移峰值2 ADC，锚点2649、目标2613，停后raw 2647。助力未生效，马达仍无可确认位移。源码中存在单拍条件不符就放弃整窗的缺陷。P04把低速判定移到命令后的65ms窗口内，反馈变化达到4 ADC或窗口截止即撤掉助力，保留250‰测试上限、65 ADC位移保护和300ms绝对截止。证据`build/board_readback/r01_prod25rev_p03/`。
- **P04反向起步验证（当前板）**：同样1550→1525µs，控制器反馈锚点2647、目标2611。反向输出峰值220‰，桥软件计数1043，控制末次反馈2606，停止后独立ADC采样2645起点至2605最终（raw目标误差6 ADC）。未触发65 ADC保护、当前Running且实际PWM为零。一次受限板测证实220‰助力能越过本次起步阻力，尚未验证同档重复性或其他负载。BIN 16,900B SHA256=`70d20714c3a729db4d58436b69a0682e17bfc75e77f3f85b8a4db8a32feda448`，2MHz under-reset写后整片SHA256=`38023ddd01842e21193d8b2c5dbfd0ee3bd13014789e5c507b8957bb01f2b70e`，应用匹配且尾384B保持。证据`build/board_readback/r01_prod25rev_p04/`。R01下一项为真实PA3 PWM捕获、按配置验证失联、实体角度及重复停点；内部注入无法覆盖这些项目。

- **正式PA3输入实测准备（当前板）**：已构建正式TSSOP20真实定时器捕获、H桥强制coast版本，BIN 16,540B SHA256=`d86702ef1a67475d6bf4aa05068898eea8398b5a8a0a426fcb9983a231f714ac`。2MHz under-reset写后整片SHA256=`3c426f0dc8c263983b69a0ce8454ad5312cf597d31ed9ab9e6d377af50652b03`，应用匹配、尾384B保持，核心Running。首次5帧和后续20帧均为edge=0、pulse=0、period=0、input_valid=0、实际duty=0，1500µs是无输入的默认值。raw 2928–2977、VDD估值3258–3273mV，反馈有变化但本轮H桥强制关闭，原因待查。SWD工具新增`--pwm-capture`只读模式，记录PA3边沿、周期、原始/锁存脉宽和控制器有效状态，语法及实板读取通过。等测得真实同地3.3V/50Hz输入后，再测下降到无输入。强制关闭版可验证捕获和失联识别，带驱动失联降级要按现存参数另验。证据`build/board_readback/r01_pa3_capture_p04/`。

- **P05正式控制重复停点**：测试入口允许SWD选择单次±8–40µs，逐次重新初始化控制与保护锚点，仍为250ms锚定、300ms绝对动作截止、250‰和100 ADC保护。每次命令触发后断开，停止后读7次raw取中位数。2MHz under-reset整片SHA256=`5b33a0342907cda99f420b7f96b0b832d8f9242321a5d130946ae3439cad268c`，应用与17,204B BIN匹配、尾384B保持；BIN SHA256=`98ae208db6ecf11578a1414500f680a17fc7db2a068c0a34b7bfa8f5e61715ab`。+40/−40/+25/−25/+25/−25µs的停点中位误差（raw减目标）为+5/−16/+3/−8/+5/−6 ADC，未触发位移保护。最明显的是反向过冲；25µs试验仍未达到一致精度。当前仅内部验证，外部PA3验收暂缓。证据`build/board_readback/r01_precision_p05/`。
- **P06内部对照候选**：在正式控制中加入一次12ms提前撤驱动。以6–12ms滤波位置差估速，在最终目标已到达斜坡输出、反馈仍朝目标走、按10ms估计滑行距离接近停止带时撤PWM，随后允许原控制接管。同档复测用于判断提前撤驱动能否减少反向过冲。Ubuntu构建通过。
- **P06实板**：两版采用相同7帧停后raw中位数。与P05同序六次，P06误差为−1/−10/−4/+4/−2/−1 ADC；25µs四次绝对误差1–4 ADC，40µs反向仍超10 ADC，均未锁存保护。BIN 17,544B SHA256=`e2260681ea0a544a54a4231eb402917401e36bf914d6bf109e20410aa7d10004`，2MHz under-reset整片SHA256=`01130ddbfb0a00413d19db71c2af3cc6acaa47ed46f21a9c374989a0400e7b51`，应用匹配、尾384B保留。证据`build/board_readback/r01_precision_p06/`。
- **P07候选**：仅对朝ADC降低、初始目标差≥48 ADC的行程，将提前撤PWM的预测窗口由10ms调至16ms，撤PWM持续由12ms调至18ms。25µs短行程约36–37 ADC，采用P06原值。参数是本板台架估算，使用两对±40µs和一对±25µs复核。Ubuntu构建通过。
- **P07实板**：±40µs两对停后raw中位误差+6/−6、+7/−6 ADC；±25µs一对为−1/+3 ADC，各次未锁存保护且停后实际PWM为零。BIN 17,556B SHA256=`c449f8e189ff26e45149e9789049d3b26c7c49fc949e8a8595e49f63b99980b0`，整片SHA256=`48e65ebc4b29ef13a28b01041ea850f9731e3a974b5bfaad4b0cce0a8f42ff21`，应用匹配、尾384B保留。证据`build/board_readback/r01_precision_p07/`。
- **P08候选**：初始目标差≥48 ADC时再保留5 ADC提前撤PWM余量，维持短步参数。SWD记录撤PWM时反馈和6–12ms估算速度，目标与最终停点仍用前述口径。Ubuntu构建通过，等待相同步幅复测。
- **P08实板（当前板）**：2MHz under-reset整片SHA256=`94d6bcc1f470c5bcd285eab2a55237bbb7eed4b3612b698a508c3f674eb2c357`，BIN 17,636B SHA256=`7685670c739ee632a4cad2d5c5a08305f5b521966cf023a62268f95bd619922c`、应用匹配、尾384B保持。±40µs两对停后raw中位误差+6/−6、+5/−5 ADC；±25µs一对−5/+6 ADC。40µs首次撤PWM时距目标21–26 ADC，观测速度约13 Q4 ADC/ms，实测峰值位移64–68 ADC；所有动作均无位移锁存且关断PWM。相比P05最大16 ADC，本批最大6 ADC；25µs仍有批间变化。量产配置构建通过，未下载。原始记录`build/board_readback/r01_precision_p08/`。
- **P08微步定位**：±12µs目标分别+17/−18 ADC，但停后raw中位数均为2571，目标误差−17/+18。峰值占空72/73‰，raw位移峰值3/5 ADC，仅与静止波动相当。说明小步目前卡在起步门槛，而非单纯停点误差。证据`r01_precision_p08/micro1.jsonl`、`micro2.jsonl`。
- **P09小步候选**：正式控制对低于24 ADC的小误差，且超过控制死带至少4 ADC时，允许220‰起步助力；窗口限55ms，滤波位移达3 ADC即撤掉助力，25/40µs起步参数未直接改动。25/40µs仍待新版本回归。Ubuntu构建通过，诊断保护65 ADC、250‰及300ms硬截止。
- **P09实板（当前板）**：2MHz under-reset整片SHA256=`9f761ac398aefcda1164d644a9716cf57a930885e71e4ed2c71cf983329fa676`，BIN 17,664B SHA256=`ba114c6ca556830823f7ddc4e66d3e9524e2c83da1e39891caef47f9e74f2963`，应用匹配、尾384B保持。±12µs两对停后raw中位误差−3/+7、−7/+17 ADC。四次峰值均220‰，前三次有可确认位移，第二次反向峰位移仅2 ADC，仍未可靠起步。各次实际PWM归零、未锁存保护、核心Running。峰值不能证明连续助力时长，后续需逐毫秒记录助力实加PWM及真实起步时刻，再调整撤助力条件；外部PWM验收继续暂缓。正式配置构建通过、未下载。证据`build/board_readback/r01_precision_p09/`。

- **P10微步起步校正**：P09目标误差只有约17–18 ADC，原近区增益只给约72–73‰。P09曾见峰值220‰而反向未动，源码会按单拍估速逐次撤/补助力，且一次无方向约束的3 ADC变化就可能终止，旧遥测无法还原连续时长。P10小步助力一次准入后维持同向输出，沿指令方向3 ADC连续两帧、到位/越过或55ms截止时撤掉。新增H桥已施加助力控制拍的累计数、连续时长和退出原因。诊断及正式配置构建通过，TSSOP20 PWM捕获离板46/46。BIN 17,912B SHA256=`dbbd139d4dfb70ecc40846d9f59d1156ccb5fcee77285d01d1071ce8b4b3c86e`，2MHz under-reset整片SHA256=`9a8dbd83b4a3eaec0d76494a6028d397040d96aa8f49e4873d796c7a0ec09d46`，应用匹配、尾384B保持。
- **P10 ±12µs复测**：三对六次都确认了与命令同向的位移，停后7帧raw中位误差按正/反/正/反/正/反为0/+6/−2/0/−1/+3 ADC。220‰助力连续53–55ms，六次均以55ms命令窗口到期撤助力，未触发65 ADC保护。一次DAPLink设时钟返回空响应发生在arm前，重连只读确认空闲再续测。当前已证实连续助力改善该机构的12µs起步重复性，但P09没有连续记录，不能断定该次失败只由软件抖动造成；三次反向中仍有一次短6 ADC。证据`build/board_readback/r01_precision_p10/`。
- **P10短程回归与当前板况**：另做±25µs一对，停后raw中位误差+6/−2 ADC，细步助力计数均为0，未触发保护。末次只读核心Running、active=0、实际PWM=0，当前P10空闲。仍优先做内部微步精度和灵敏度，暂不转外部验收。

- **3µs灵敏度目标与校正顺序**：用户以稳定3µs命令能产生可重复的同向位移为产品目标。按正式控制台架上12µs对应约17–18 ADC换算，中位附近3µs约4–5 ADC，低于当前8 ADC控制死区，也低于小步助力的8µs命令变化准入和至少12 ADC误差准入。P10停后7帧单组raw峰峰值曾到7 ADC，单笔跳变不足以证明微动。先分开输入确认、位置噪声基线和小步起步；用同一稳定基线收集零阶跃对照和±3µs重复动作，以多笔位置统计确认同向净位移，再验停点。起步可用受限助力，按本次反馈撤掉；反刹幅值、时长由实际速度和剩余距离决定，短行程避免把起步与反刹同时一律加大。长行程另考虑加速和减速距离。P10仍为空闲诊断版，本条为离板复核，未触发马达；外部输入验收暂缓。

- **R01累计灵敏度判据补充**：用户要求同向逐帧增加1µs，最迟累计3µs应确认机构同向位移，允许2µs提前动。以同一起点对照连续100个1µs与一次100µs，最终实际角度应一致；统计口径须用停稳位置，不能累加每次实际运动后偏移作为下次绝对目标。暂不切外部输入。
- **捕获与正式闭环目标离板验证**：TSSOP20正式捕获ISR以20ms帧间隔执行100个1µs递增，各命令均完整可见，连同既有用例147/147。以正式`Servo_Control_Update1ms()`和固定模拟反馈比较，累计与直达的±100µs终点目标分别同为2192/1903 ADC，+3/−3µs从中位分别映射+4/−5 ADC，11/11。此处验证目标无路径依赖，实体角度等价仍待板测。
- **P11A逐帧内部基线**：`--r01-ramp --r01-step-us ±3`以20ms间隔发绝对脉宽，固件板内记录三个阶段的实际目标。P11A写后整片SHA256=`12f20c6d329fe7ebe34fb9a4d5918944e69da4d076c040c0bb9786fa0abb901d`，17,980B应用逐字节匹配BIN SHA256=`e4c12be9e5b30d3eb6527a2f9432f0fc7dd2847b62d45e46199781cbc1d0a514`、尾384B保持。两对阶跃均完整经过1/2/3µs，目标±4/5 ADC但峰值PWM为0，实测位移只在噪声范围内。明确失败点为8 ADC死区。证据 `build/board_readback/r01_cumulative_p11a/`。
- **P12受限微步候选**：仅在正式环路的内部板测构建里，输入相对上次准入累计3–7µs，且目标方向有效和误差2–8 ADC，才允许一次220‰、最长45ms助力；同向位移2 ADC连续两拍、误差≤1 ADC或超时撤掉，仍保留16 ADC保护及300ms绝对截止。目标映射保持全量绝对脉宽。Ubuntu构建通过，准备在同一命令序列复核。
- **P12实板（当前板）**：2MHz under-reset整片SHA256=`e0e33bcf9d3c366ca0598fb1521c27a25ae850473bf821452d46966b53396964`，18,304B应用匹配BIN SHA256=`9d4399493b572bfc41bbee619b24ac86e0d46bc04be2eed0ccab9574ec9a0119`，尾384B保持。20ms逐帧累计的两对±3µs均经过1/2/3阶段；四次停后raw中位位移（相对滤波锚点）为+5/−5/+6/−3 ADC，停后raw中位误差（减目标）为+1/0/+2/+2 ADC。实际助力220‰连续45/45/45/40ms，前三次到时撤助力，末次按到位或反馈条件撤掉。四次未触发16 ADC保护，末次核心Running、active=0、实际PWM=0。与P11A峰值PWM为零对照，P12出现双向同向位移迹象；最后一组反向仅3 ADC，与已知反馈波动范围重叠，需同起点零阶跃对照及更多轮次，暂不能判定全工况3µs通过。100µs只完成正式目标等价的离板检查，实体终点未测。证据 `build/board_readback/r01_cumulative_p12/`。

- **P12零阶跃及重复对照**：同一静止位置两个9帧窗口raw中位2595/2596，窗口内峰峰值3/5 ADC。接着累计±3µs三次，停后相对上次静止raw中位净位移+5/−1/+9 ADC，均实际输出220‰、持续45ms，故本轮没有复现P11A的零驱动。第一次反向只变1 ADC，等同零阶跃差；第三次正向raw瞬时达到16 ADC保护，控制器锁止并测得停后PWM为零，软件自动取消余下测试。证据`build/board_readback/r01_p12_repeat/`。
- **P13A改进候选**：在检查反馈方向和误差前保留3µs准入请求最多12ms，避免单拍位置噪声直接消耗命令；只允许误差仍在2–8 ADC且方向一致时启动。撤助力仍看反馈或时限。正向最长40ms，反向最长55ms，均为220‰；16 ADC保护和300ms绝对截止保持。另记录首次实际送出助力时的脉宽，用于核对是否跨过3µs即按预期准入。Ubuntu构建通过。
- **P13A实测**：首个累计+3µs命令在1503µs确认有非零H桥软件输出，最长39ms、峰值220‰；raw相对锚点瞬时达到18 ADC并触发位移锁，PWM已归零，脚本取消余下动作。测试仍表明“输入到目标映射后仍被死区吃掉”可由受限助力绕开，但这一窗口过长且滑行越过16-count保护，不能通过3µs精度验收。证据`build/board_readback/r01_cumulative_p13a/test1.jsonl`。
- **P14轨迹诊断**：在最终桥输出端新增24帧/4ms轨迹，记录raw、滤波反馈和有符号实际duty，候选BIN 18,532B SHA256=`79d42fd699faed1ca6a4fdaacd06faa9f4db03e61b0e69c3c6e6f528675a3618`。2MHz under-reset写后整片SHA256=`00cbf195f662053282464a0bffcfa08826d5e81b5dc400d91e185aaf18b8e4c9`，应用逐字节匹配、尾384B保持。累计+3µs在1503µs输出220‰共35ms；轨迹显示驱动前32ms raw仅+4 count，撤PWM后到44ms继续升至约+14 count，68ms时正常闭环开始−66‰反向制动。峰值raw位移16 count触发保护，PWM归零；未继续其它方向。说明关键缺口是位置反馈/机械响应延迟使固定助力窗口过长，不能仅延长驱动解决。
- **P15短窗口候选与ADC异常**：将bench微步助力上限缩至正向16ms、反向20ms，Ubuntu构建通过，BIN 18,532B SHA256=`1e873d2a02d6f316d72f2b034f488eb22e0352f4824d09dab552ce5505655097`。下载后静止raw由P14末约2631突然报4095并稳定在4085–4091，滤波反馈约2652、VDD约3190–3201mV；active=0、duty=0。恢复P14后raw仍约4086–4091，因此未arm P15、没有进行额外马达动作。该raw跳变不随P15/P14固件变化，原因未明，不能用作位置反馈验收。
- **当前板恢复**：为保持安全台架镜像，P15/P14均已用2MHz under-reset覆盖，恢复记录内的R81B7 arm-gated安全版。20,480B整片读回SHA256=`2dffcb448b6d1ae400c82e020be25b29b9ebbe25039755a9e7d801795dc71aa1`，18,496B应用匹配BIN SHA256=`3f2b5c6eba82a4178b624d93dd458bf664c3979b569fd7139c2233c0ec41e815`，尾384B保持，core Running。当前静止duty=0；R81B7中raw仍报4095，故暂停电机验证，先查PA4模拟电压/ADC通道状态。整片读回见`build/board_readback/r01_restore_r81b7_20261129/`。
- **R01结论**：P11A的四次零驱动根因已定位到8-count反馈死区；P12/P13A/P14都记录到3µs命令下有非零软件PWM，但反馈净位移重复性不足，P13/P14有超调保护。暂不能声称3µs灵敏度通过；累计100×1µs与单次100µs实体角度等价、外部PWM下端到端响应也未验证。恢复PA4可信读数后，先做≤16ms微步窗口与滑行量的对照，再决定是否引入基于反馈速度的提前反刹。
- **2026-11-29 ADC同步读回补充**：R81B7安全镜像下只读39帧，GPIOA_MODER=`0xEBFF9795`（PA4模拟模式）、PUPDR=`0x24006828`（PA4无上下拉）、ADC_CHSELR=`0x10`（通道4）、SMPR=`5`（41.5 cycles）；raw与静止ADC_DR均为4095，VDD估值3284–3297mV。ADC空闲快照前后EOC均清零，RAM raw前后均4095，核心未暂停。证据`build/board_readback/r01_restore_r81b7_20261129/adc_registers.csv`，SHA256=`80e348c5439cb9842175123110c3130a9700b67c4682b39ae70c0b3c66760374`；报告SHA256=`cad767ea1096728f6d5b9a9626b1fa222868a98449c557d986403cc39f6c03ec`。这确认当前ADC通道/DR/RAM链一致，但没有同刻PA4焊盘电压，不能仅据此认定接线或元件故障。R81B7镜像不含LCD发送计数符号，SWD无法据本镜像判断屏幕画面；核心duty=0、未arm。
- **只读工具复用**：`tools/capture_r02_adc_registers_swd.py`现按精确ELF符号兼容检查，而非硬编码只接受SIMB2C force-coast版本；仍只读运行态GPIO/ADC寄存器，DR选项仍要求ADC disabled、CHSELR=通道4且EOC清零。此次在R81B7 exact ELF上验证成功，没有暂停CPU。


### 2026-11-29 P15–P22微步窗口调校（P23/P24前序）

- P15：+3µs下220‰/16ms，桥路软件输出存在，raw最大位移4 count，最终中位数回到锚点；窗口太短，不能判定有可靠运动。
- P17：将窗口放到220‰/26ms。一次+3µs由raw 2637至中位2644（+7）、滤波至2642（+5），接近目标2641且无保护；一次−3µs滤波约−4 count，但基线噪声约2641–2648。后续正反复测均能发220‰/26ms，但未复现滤波位移，不能通过重复性。
- P18：300‰/12ms +3µs有输出但反馈未动；P19：220‰/32ms +3µs，raw中位仅约+1.5、滤波无变化。
- P20：220‰/34ms +3µs，raw锚点2641→中位2653（+12）、滤波+11，目标2647；raw最大位移触及16-count保护并自动结束，确认开环窗口会因反馈迟滞而过冲。
- P21：改为raw位移≥3连续两次或34ms截止后进入8ms换向死区、反向100‰/8ms。+3µs锚点2655，raw峰值位移15、最终滤波+11、目标+4；没触发保护但仍超目标约7。
- P22：将raw门槛降至2并反向180‰/12ms。+3µs一次改善为raw峰值8、最终滤波+6、目标+3（超约2），无锁；但−3µs从raw锚点2670出发时静态噪声过早满足2-count门槛，输出仅17ms，未见滤波位移，raw噪声峰值10。结论是2-count门槛低于可靠静态噪声判别能力，因此P23恢复3-count连续确认。P22整片20,480B SHA256=`23f89296667d9d129b3c915a08871d6a4d9ae73802579129bb7e9a2db14a8e31`，写后应用/尾区状态见P23下载前备份报告。

### 2026-11-29 PA4断线排除及P23/P24反向微步

- **PA4线已恢复**：用户确认先前反馈线掉线。断线时R81B7读数4095与ADC_DR一致；接回后只读raw恢复到2636–2637，说明该次满量程由PA4反馈线断开造成，不是DR/RAM转换链故障。此后才继续受限动作。
- **P23超时滑行复现**：P22反向3µs试验因2-count触发落入静态噪声；P23恢复3-count连续确认，负向驱动硬上限45ms，正向34ms，占空上限220‰、位移保护16 ADC。P23整片写后读回SHA256=`88bc8fa6c8749812a4d24a83729c81346928879302bfda775378b0801d66f8ee`，18,636B应用与BIN SHA256=`5af30d6c1a69803346a79df1894c22901305d03351517469638bc366fe91eb9d`逐字节匹配，尾384B保持（SHA256=`a292bc4a1d8d3caa7dd32d1858f7d642a27373526b84cde7df8634faad708d2a`），核心Running。一次−3µs阶梯中负向220‰持续45ms，动作窗raw基本在2669–2671；超时后coast，raw随后降至约2657、相对锚点最大−11，最终滤波约2658，最大滤波位移12，未锁存。证据与备份：`build/board_readback/r01_cumulative_p23_precheck/`、`r01_cumulative_p23_postflash/`。
- **P24超时转入限时反刹**：离板只改一处：达到驱动硬上限仍未确认raw运动时，也进入现有8ms换向死区+180‰/12ms反向制动，之后结束动作。Ubuntu构建通过，源码`src/servo_control.c` SHA256=`a548b2465ef3f1e03c4caa0484501ef5a6294317d098c009e3fded46b62416ea`，BIN 18,660B SHA256=`7d8c19f198cfa8c7b54b7b216306f4cc753dad877b1fd646869145c0f2449fa3`。P24整片写后读回SHA256=`35681e72c29162dee001fe5e79054ce8148f82095d2f7baf01281f567f061a8e`，应用匹配、尾384B保持，核心Running。
- **P24唯一一次−3µs结果**：锚点raw约2662、滤波2661，内部阶梯目标为2659/2658/2656。负向220‰驱动45ms；随后coast约8ms，再以反向180‰制动约12ms。制动确实运行，但raw最大位移达到−16并触发位置保护锁存；滤波最大位移约−13，末次raw约2651、滤波反馈约2648，末态active=0、duty=0、锁存原因2、核心Running、VDD约3269mV。证据可复查于`build/board_readback/r01_cumulative_p24_precheck/`、`r01_cumulative_p24_postflash/`及当轮SWD轨迹。保护有效，但相对约−5 ADC目标仍多走约8 ADC；不能宣称微步通过。
- **P25提前反刹（当前板况，覆盖P24）**：依据P24轨迹把负向驱动硬截止从45ms提前至38ms；3-count连续raw确认、220‰驱动、8ms换向死区、180‰/12ms反刹及16-count位置保护均保持。Ubuntu构建通过，源码`src/servo_control.c` SHA256=`d18a5235f8773915f038315db26d30be89ad223cf4650f842dcbee157d9f0587`，BIN 18,660B SHA256=`9bcd2f66e9936304968b9e5830af698dccb9236f9b1cacc90abe83208a0c206a`。P25 under-reset下载后整片SHA256=`a74b72a68a79da62722d05776971c766ea4bc46db9ece635ff52a7b4f3e60800`，18,660B应用匹配、尾384B保持，核心Running。单次−3µs阶梯目标2649/2648/2646，锚点raw约2649、filtered约2650；raw连续达到3-count后停止同向驱动，trace显示反向180‰制动约12ms。raw最大位移−13、滤波最大位移14，未触发16-count锁存；末次raw约2637、filtered约2638，目标约2646，最终超出目标约8 ADC。末态active=0、duty=0、motion lock=0、VDD约3269mV。证据与备份：`build/board_readback/r01_cumulative_p25_precheck/`、`r01_cumulative_p25_postflash/`。这比P24的16-count锁存改善，但目标精度仍失败。
- **P26扩大幅度模型，120ms截止**：按用户建议不再只盯3µs，先测试内部1500→1600µs（+100µs），占空上限180‰、硬截止120ms、相对起点200-count保护。Ubuntu BIN 18,188B SHA256=`6061b5776d2dc8d33f5b727583593b938b915e36bf6265b7d4aebe3a5eeaa866`；under-reset下载后整片SHA256=`83e49c9df90026a342eb2874dbd0bbcab6cd6edd3a52f3e0bdb539e994d7dfb8`，应用匹配、尾384B保持。一次arm后120ms超时，过程只到feedback约2666（起点2637），退出error约164 ADC，没有进入完整刹车阶段；随后滑行峰值约+52 ADC，仍在保护内。duty=0、核心Running。证明100µs命令与反馈有关联，但120ms不足以形成完整大行程模型。
- **P27延长同一大幅度模型窗口（当前板）**：只把硬截止延至400ms，100µs命令、180‰占空和200-count位置保护不变。Ubuntu BIN 18,192B SHA256=`8a99d72996a286feb22d5fb585bed6950c8a41b00c7f0cfea6ddc53d7ca807c3`；写后整片SHA256=`db18da24e7f6b0b93560880e0b877877b4f43c9fde4de29d37d60759141c415e`，应用逐字节匹配、尾384B保持。起点feedback约2682，目标2875（+193）；轨迹中正向PWM 2631 tick、反向PWM 320 tick，PA6/PB0高电平计数各1065、错配0。feedback峰值2882（约+200），终点2881，约比目标多6–7 ADC；position stop flag=2确认200-count保护触发，退出在400ms硬截止，之后phase=COAST、duty=0。raw/feedback及24帧轨迹已存`firmware/evidence/r01_model_100us_guard200_20261129/model_trace.json`（SHA256=`6d8d5410a40502b16c3f8cf4b01318b12186c293673b4f96c1ebb3ed078a72b5`）。这是有用的大幅度加速/反刹样本，但只做了一次，且保护门槛与硬截止都触发，不能算R01或停点通过。
- **P28收窄至50µs（当前板，正向）**：按P27模型把命令幅度减半，1500→1550µs；180‰、120-count保护、350ms硬截止。Ubuntu BIN 18,192B SHA256=`7debb719d28e8c84ca295db2f1fd1530e5cabeacd9d8ebaf6292ef2f4b93e871`；写后整片SHA256=`cdd69483d73024ad16b7b0cad211fd91b790e32469764b0917ddb3d9b555f86e`，应用匹配、尾384B保持。起点feedback约2881，目标2977（+96）；peak feedback约2973（+92），结束反馈约2968，稍后稳定约2972（净+91），目标误差约5 ADC。正向PWM1811 tick、反向PWM162 tick，PA6/PB0高计数一致、错配0；position guard未触发，350ms硬截止后active=0/duty=0，核心Running，VDD约3267mV。轨迹归档`firmware/evidence/r01_model_50us_guard120_20261129/model_trace.json`（SHA256=`b7aaa8451ec3b331e25cd5c9ed32d1f517bc5723d1c25d514fbfc0e078d7db9a`）。方向说明：P28仍是ADC增加的正向动作，不是回程。它与P27的单次大步结果显示命令幅度减半后位移约减半，但尚未重复验证。
- **P29继续收窄至25µs（当前板，正向）**：1500→1525µs，180‰、64-count保护、250ms截止。Ubuntu BIN 18,188B SHA256=`bc5273b8e529b6fc5f19bf36359744286326821f33ac4c5aa02c6f2af3168555`；写后整片SHA256=`1a3e2d445fd598e8248f85f5a09dcb2ffd12f0c84f1a4a5e8c2fee4484526559`，应用匹配、尾384B保持。起点feedback约2971，目标3019（+48）；最大反馈约3017（+46），最终raw/feedback约3017，停点误差约2 ADC。正向PWM1200 tick、反向102 tick，PA6/PB0计数一致、错配0；stop flag=1表示经过一次补偿，未触发位置保护，250ms截止后active=0、duty=0，核心Running，VDD约3267mV。轨迹`firmware/evidence/r01_model_25us_guard64_20261129/model_trace.json`（SHA256=`c90ebef532d10a9095c31e5a5dbad8048180d90c50cce7c7e64d43de88644494`）。
- **P30缩至20µs，200ms结果（当前板）**：1500→1520µs，180‰、48-count保护、200ms截止。Ubuntu BIN 18,188B SHA256=`7c5366873a3395eda590637e4237dd171bf55cb644673bafaec9456fa4044ebf`；写后整片SHA256=`8e768ba7b3f4fb585ba65a9ac9044e223fa5d93e7bb42798d9ad11bb134cce1f`，应用匹配、尾384B保持。起点feedback约3016，目标3054（+38）；200ms时feedback约3031（净+15），误差约23 ADC。正向PWM1055 tick、反向0、PA6/PB0高计数一致、错配0；位置保护未触发，轨迹只经历DRIVE和SETTLE，未进入反向制动，之后超时coast、duty=0、核心Running。证据`firmware/evidence/r01_model_20us_guard48_20261129/model_trace.json`（SHA256=`48bfce7161dfefff965e778c10222670220f18d283a879370f3d0069c2d952fb`）。该轮未到目标，不能跟P25的单次停点结果直接比较。
- **P31保持20µs并延长至300ms（当前板）**：其他条件不变（180‰、48-count位置保护），只把截止从200ms加到300ms。Ubuntu BIN 18,192B SHA256=`53e84350de1615629f244719d3ecd2a476ea72d8ec66ed9a8509b0063678466f`；写后整片SHA256=`6af26c60fc4c940ce5f6e6968a24dd713c8204aa9eb8d7765ad061be243a3545`，应用匹配、尾384B保持。起点feedback约3032、目标3070（+38）；峰值约3044（+12），终值约3041（+9），误差约29 ADC。正向PWM1649 tick、反向0，PA6/PB0一致无错配；300ms时序超时，未触发位置保护且未进入反向刹车，最后duty=0/coast、核心Running。轨迹`firmware/evidence/r01_model_20us_guard48_300ms_20261129/model_trace.json`（SHA256=`aa097fcba319d465f9c406184e15e08c3d38ca3785e999a119c7b9b7d0a977f9`）。与P30相较，延长100ms只增加约6 ADC，说明不能靠单纯加时长解决。
- **P32/P33微步刹车间隔对照（当前板况，2026-11-29）**：针对P24/P25约8-count目标却出现约8-count余程，先只把测试固件的微步反向换向空档由8ms改为4ms；不改变产品默认值。P32候选BIN 18,668B SHA256=`fd0d3044a8c8e60b5e1480e99f17de53384218a9747cff42adb98980352b4ecf`。一次−3µs阶梯仍以−220‰驱动38ms、随后4ms coast，再+180‰约8ms；raw最大偏移5 count，最终约−1 count，未确认起步。故缩短空档本身没有证明改善，且38ms窗口可能不足以与P23/P24作同位比较。
- **P33延长到45ms的唯一一次−3µs测试（当前板）**：仅将负向驱动截止恢复45ms，4ms换向空档、220‰起步、180‰反刹12ms及16-count保护不变。BIN 18,668B SHA256=`23c755ddff8a70e0551a8120fe1a2b51046724e59b13ec50bc79372e013dfa28`；2MHz under-reset写入后整片20,480B SHA256=`fd8cd1282bf0c3e41a36bcda60f09fc4bf843901cf596c5fe7dfe0310c549f17`，应用逐字节匹配，应用后1812B与下载前相同。基线raw/反馈约3039/3039，命令1500→1497µs，目标3033（约−6 count）。trace确认−220‰约0–45ms、换向空档4ms、+180‰反刹约52–60ms；随后零输出。raw过程约3035–3040，最大相对锚点偏移6 count；最终signed滤波位移约−1 count，误差约−4 count。核心Running，active=0、duty=0、motion lock=0，VDD约3267–3269mV。说明PWM方向/时序确实执行，4ms方案下反馈只出现与噪声相当的微小净变化；45ms仍未证实可靠的3µs起步，R01不通过。轨迹与读回记录：`firmware/evidence/r01_micro4_pause_20261129/`、`build/board_readback/r01_micro4_45_postflash/`。
- **P34短起步增力并提前确认（当前板）**：在显式arm的台架候选中，前12ms上限300‰，之后220‰；运动检测从raw同向≥3-count×2拍改为≥2-count×3拍，位置保护仍16 count、换向空档4ms、反刹180‰/12ms。Ubuntu构建通过，BIN 18,712B SHA256=`35e479e7c5587872a08b2492ebb92c550fdcdd9d49619e296446aa4beedfe299`；2MHz under-reset下载读回整片SHA256=`ad9a338e63b37dd69cc12a8f335166aa1136c5d0c8221d012a1219dcd4c2f1f4`，应用匹配，应用后区域与下载前相同，核心Running。单次−3µs阶梯的目标变化约−5至−6 count；轨迹确认起步−300‰ 8ms、随后−220‰至约24ms、coast后+180‰反刹约12ms。raw最大相对位移11，滤波位移−9，最终相对目标过冲约4 count；未触发16-count保护，结束active=0/duty=0，无锁存，VDD约3262–3269mV。相较P33无确认位移，此轮证明短促增力可克服本次位置的静摩擦，提前检测把过冲约从7降至4 count，但单次结果尚非重复性验收。读回：`build/board_readback/r01_micro_early_brake_prearm/`；轨迹留在本次SWD采样记录。
- **P35再提前运动门槛（当前板况）**：将raw同向≥2-count的确认从3拍减为2拍，16-count硬保护、300‰/12ms起步boost、220‰跟随、4ms换向空档和180‰反向12ms不变。BIN 18,712B SHA256=`8e5207c2d7520cba94b91d42b2187ec1b73a879b183c5fdfb7818351e06a02ac`；2MHz under-reset整片读回SHA256=`65853a0f7535b32afa10a5bd21a56bf6c0e0a4918050e26ff260dfc80f9f8c5e`，应用匹配、应用后区域与下载前一致。单次−3µs目标约−5 count；raw在28ms检测时约−2 count，开始反向输出后仍继续移动，raw最大偏移达到16、滤波最大偏移13，位置保护原因2锁止。最终反馈约3003、目标3011、误差+8，核心Running、duty=0、active=0、VDD约3267mV。提早一拍仍未抵消响应滞后；该轮有保护触发，微步停点不通过。读回与备份在`build/board_readback/r01_micro_earliest_precheck/`和`r01_micro_earliest_postflash/`，压缩轨迹在相邻evidence JSON。
- **P36提高反向制动力、收紧保护（当前板况）**：起步300‰→跟随220‰，raw同向≥2-count×2拍触发，4ms换向空档，反向制动300‰/12ms，硬保护收紧至8 count。BIN 18,592B SHA256=`75c37b36e04bf174bf67cfddfab0e4b1d845bc956052d593a43f672ee217d2ac`；2MHz under-reset读回整片SHA256=`f0a9db85cd55ea1ed8d815f3fc8aefccd14e1ec147dfed96b2ec57d02b4fbcd7`，应用匹配、尾部与预读相同。−3µs一次测试滤波位移−6、目标误差约1 ADC；raw达到8-count保护并锁止，最大滤波位移6，未超保护，核心Running/duty=0、VDD 3267–3269mV。说明高制动力能把滤波停点拉到目标附近，但raw保护仍触发，单次且不能判微步通过。
- **P37反方向配对（当前板况）**：同一P36镜像复位后只把命令改为+3µs。300‰起步、220‰跟随及300‰反向制动，raw峰值仅3 count、滤波净变化约−1 count；以超时结束，未锁止，目标误差约5 ADC，未证实+3µs起步。核心Running、输出duty=0、VDD 3267–3271mV。它与P36的−3µs形成方向不对称证据，不能把P36单向命中目标当作双向通过。镜像/读回证据在`build/releases/V10.6_R01_MICRO_BRAKE300_GUARD8_20261129/`及`build/board_readback/r01_brake300_postflash/`，压缩测量在`firmware/evidence/r01_micro4_pause_20261129/microstep_pause_comparison.json`。
- **P38仅提高未起步方向幅度（当前板况）**：对+3µs方向短时breakaway上限提高至350‰，跟随220‰、反向制动300‰、8-count保护不变。Ubuntu构建通过，BIN 18,724B SHA256=`ce93ccfcf21315db25446bc2f79eafbf4ea0debe5b48f3c92c2f8b3e4a451d92`；2MHz under-reset整片读回SHA256=`f79ed0c8fe859f2b7061a46422373ad469f6bb84bdc3323268980aae2059fd51`，应用匹配且应用后区域与下载前一致。单次+3µs仅捕获到一帧，raw峰值位移11并触发位置保护原因2；滤波最大变化约1，目标误差约3，未建立稳定动作/停点。核心Running、PWM=0、VDD约3262–3271mV。350‰并未解决正向低幅控制，反而触发raw保护；停止加大幅度。当前板P38已自动保护停机，活动/输出均为0。下载前备份`build/board_readback/r01_dir350_precheck/`，写后读回`build/board_readback/r01_dir350_postflash/`。
- **P38保护触发根因复核**：锁存快照为anchor raw=2997、触发raw=3008（+11），同一时刻filtered feedback=2997、相对anchor约0；后续raw回到约2996。故P38的11-count raw越限是孤立采样尖峰，不是已确认的机械位移。此前P36 raw达到8而filtered最终正好接近目标，也需按raw/filtered差异谨慎解释。
- **P39 raw独立采样去抖**：R01诊断raw保护改成必须连续两次、且来自不同raw ADC采样时间戳的越限；filtered位移保护仍立即生效。BIN 18,792B SHA256=`3cfbf75dd8164ba0592aee8fbd6e6d14994578ae47195e934fa1c25ca0544b69`；2MHz under-reset整片SHA256=`e5813fc81a327cc2969132645d904b04aa0461e36ec8b9cb4e1e1e679bba54aa`，应用匹配、应用后区域保持。+3µs测试未因孤立raw尖峰锁存；raw峰值变化8，但filtered峰值仅2、末态净位移0。`fine_exit=1`仍表示raw门槛造成提前刹车，故去抖只修正了硬保护误报，尚未修正运动判定误报。核心Running、active=0、duty=0、VDD 3265–3267mV。证据已并入micro-step JSON。
- **当前判断与推进**：大行程能驱动并取得反馈：100µs约+200-count（一次触发保护）、50µs约+91、25µs约+46且误差约2 ADC；客户式主动反刹也已在B14/B16实板出现。P36/P37说明两向低幅响应不同；P38的raw保护确为孤立尖峰。P39去抖后不再误锁，但同一raw尖峰仍通过raw两拍门槛误判成运动，过早结束起步，filtered净位移为0。下一版把“运动确认”改为依据相对起点的filtered反馈、在不同ADC采样时刻连续确认；raw只作为即时采样异常/超限辅证，filtered硬保护保持生效。当前P39板核心Running、active=0、duty=0、无锁存；不继续加大占空。R01仍未整项通过，缺双向3µs可重复性、实体100×1µs等角度、双向精确停点/角度误差和外部PWM端到端验收。

- **P40–P44控制逻辑收敛（2026-11-29）**：P40让诊断停止后仍持续更新ADC滤波，避免用冻结反馈误判停点；运动确认改看不同采样时刻的滤波值。P42–P43确认8-count保护触发时要完成有限反刹再锁止。复核发现旧逻辑把“已确认开始移动”误当成“已到目标”，导致过早进入刹车；P44已拆分两者：起步确认只结束kick，之后继续220‰跟随直到目标/超时，再执行反向制动。实测+3µs时滤波位移约+8，停后稳定在目标附近；同镜像−3µs则反刹300‰过强，停后相对目标约+5。两方向响应不对称，不能用单一制动强度。
- **P45实板结果（负向反刹220‰）**：保留P44跟随到目标逻辑，仅把负向行程的反刹上限从300‰降至220‰。基线raw/filter约3047；1500→1497µs目标约3041。起步−300‰ 8ms、随后−220‰跟随32ms，再+220‰反刹约12ms；滤波位移约−9 ADC，目标误差约−3 ADC，raw最大偏移约13，8-count保护锁止并coast。说明220‰反刹偏弱，过目标后仍有残余位移。P45 BIN SHA256=`b727034c1936f3a78de30b177c3f83ac7f2c6d4f5465de95f9bfe55f5d7587c2`。
- **P46夹值实板结果（当前板）**：仅将负向反刹上限从220‰调至260‰，正向反刹保持300‰；Ubuntu构建通过，BIN 18,908B SHA256=`48e80e01465bdc7663a5aac7800836c3c8089283142c52585a983925eaa4003f`。2MHz under-reset下载后整片读回20,480B，SHA256=`180a61385e83a3ae8012acf0814dadb97158abda425fee89ef2d3e42d91b3348`，应用区逐字节匹配BIN，核心Running。下载后基线raw约3037、filtered约3038；一次1500→1497µs内部阶梯，目标约3032。轨迹记录−300‰起步8ms、−220‰跟随约28ms、+260‰反刹约12ms；滤波相对位移−6 ADC，锁止反馈3031、目标3032、误差+1；raw峰值偏移12，8-count位置保护锁止后duty=0、active=0，VDD约3265–3267mV。此结果把负向反刹夹到目标附近，但只有一次，raw保护触发且尚无同版重复/正向配对，R01仍未通过。当前板为P46且静止coast；证据为`build/board_readback/r01_brake260_postflash/report.json`及本轮SWD摘要。下一步在同版、同保护条件下先测+3µs，再复测−3µs；未通过前不放宽保护、不碰机械端点。
- **P46/P47方向响应和幅度复核**：P46 +3µs在34ms上限滤波净位移0；P47延长到45ms后出现约+10位移并触发保护。但复查构建manifest和实测`duty_abs_max`发现P47–P50编译上限均为320‰；因此代码里330/350‰的breakaway参数实际都被封顶为320‰，不能当作不同幅度的有效比较。该记录更正了先前按源码常量推断的幅度描述。
- **P48–P50到位确认复核**：P48/P49/P50正向kick请求值分别330/330/330‰，但实测峰值均为320‰；差异主要来自45ms时限、反刹及到位确认。P49轨迹中滤波反馈首次进入目标±1 count即启动反刹，之后仍因惯性越程；P50改为两个不同ADC采样时刻确认。P50两次+3µs分别移动约+7和+8 ADC，目标约+3，误差约−3和−4；−3µs移−4、误差约−1。说明正向有重复响应，但仍需校准停点。
- **P51有效330‰幅度双向重复（当前板）**：构建上限350‰，正向breakaway请求330‰真实输出；正向反刹320‰、负向反刹260‰、220‰跟随、双样本到位确认、8-count保护。Ubuntu构建通过，BIN 18,932B SHA256=`0e393b6e640c36dbad0153c0ced16f1fc1e3e36a7063f31e5c6d543887e96036`。2MHz under-reset整片读回20,480B SHA256=`1591f39c335dc3ff8bafe643ca857062473709be3f8299898ffe82cdc804c7e6`，应用逐字节匹配、核心Running。两次+3µs滤波位移+5/+7 ADC，目标约+3，锁止误差−1/−3；两次−3µs位移−5/−6 ADC，目标约−5，误差0/+1。四次raw保护后均active=0/duty=0，VDD约3265–3271mV。各方向两次位移差1–2 ADC，初步重复性不错；但正向停点仍有约3 ADC误差，且没有验证逐个1µs输入边沿的中间响应与100µs等效总角度，R01未通过。当前P51保护锁止并coast；读回/运行证据`build/board_readback/r01_effective_kick330_repeat_postflash/`及P51 SWD摘要。下一步保持P51限幅，先明确逐个1µs增加到3µs的命令/反馈时序，再做累计微步与单次大步角度等价验证，不碰端点。

## R01 换向空档与停点复核

使用 P51 的 4 ms 板内轨迹，时间以第三个 1 µs 增量为零点。原始 ADC 和滤波 ADC 分别列出，SWD 软件占空记录用于定位制动时段。

| 镜像和方向 | 目标 ADC | 首次记录正推已停 | 首次记录反向 PWM | 停后滤波 ADC |
|---|---:|---|---|---|
| P51 −3 µs | 3084 | 48 ms，原始 3087，滤波 3088 | 52 ms，原始 3080，滤波 3086 | 3081 |
| P51 +3 µs | 3084 | 48 ms，原始 3082，滤波 3082 | 52 ms，原始 3084，滤波 3083 | 3087–3089 |
| 42 ms 候选 +3 µs | 3091 | 32 ms，原始 3090，滤波 3090 | 36 ms，原始 3097，滤波 3092 | 3101–3102 |

P51 两次均由驱动超时启动制动。候选只把正向驱动上限从 45 ms 改为 42 ms，实测在约 32 ms 已进入制动，因此没测到 42 ms 上限的效果。候选正向原始 ADC 在首个反刹记录点已经越过目标 6 个计数。后续应对齐原始与滤波确认的时差和反向输出时机，验证能否提前收推力，使动作靠正常控制停稳。保持现有位移与占空限制。

当前板为 `V10.6_R01_POSITIVE_EARLY42`，已 2 MHz under-reset 下载并核对 20,480 B 读回。应用 18,936 B 与 BIN 匹配，尾 384 B 与 P51 读回一致。BIN SHA256 `31350aedc52aeedd269fbe1c599c5eba52057ef5d7c8980493df1566bd367e77`，整片 SHA256 `3dadb60405587a90dd7c0fcf443b7bf4e8421ce2a491dfcb4cffd20fcda65fdd`。末次读回核心运行，保护原因 3，active=0，duty=0。详见 [板内轨迹](../firmware/evidence/r01_micro4_pause_20261129/stopping_trace_comparison.json)。

## R01 正向预刹实测

`src/servo_control.c` 的台架诊断在起步 8 ms 后，使用新采样的原始 ADC 和滤波位移共同判断正向预刹。原始 ADC 距目标不超过 1 个计数、滤波位置已向目标移动至少 1 个计数时，结束正推并进入原反刹流程。驱动上限恢复 45 ms，位移保护仍为 8 个计数。按照 4 ms 记录离线回放，规则在 P51 正向样本的 44 ms 和 42 ms 候选正向样本的 20 ms 首次满足。

| 内部累计命令 | 停正推 / 首次记录反向占空 | 目标 ADC | 停稳滤波 ADC | 保护 |
|---|---|---:|---:|---|
| +3 µs 第一次 | 20 / 24 ms | 3106 | 3109–3110 | 原始 ADC |
| +3 µs 第二次 | 28 / 32 ms | 3112 | 3114–3117 | 原始 ADC |
| −3 µs 对照 | 48 / 52 ms | 3111 | 3097–3099 | 原始及滤波 ADC |

正向两轮均以预刹退出码 5 进入反刹，终点未见稳定改善。反向由原驱动超时进入制动，从 52 ms 到 60 ms，原始 ADC 从 3110 继续降到 3102，最后稳定约 3097–3099。占空是请求记录，PWM 中断计数是累计软件计数，需按时间对齐才能区分反刹导通延迟与导通后的滑行。后续先记录 1 ms 的位移和桥中断导通时序，再决定改制动时机或制动量。

`V10.6_R01_RAW_PREBRAKE` 构建通过，BIN 18,972 B，SHA256 `453efa69f1cd3dc6ce52e6a746d14468a09ed30f27fc6223da3e937b1574b749`。2 MHz under-reset 下载，20,480 B 整片 SHA256 `d1b6686477ddc8d2264545887b9f12b1c06a1884002c67d256cc5a45e109bd48`，应用匹配，尾 384 B 与下载前一致。三次单步均结束，当前核心运行、保护原因 3、active=0、duty=0。R01 暂未通过。见 [台架记录](../firmware/evidence/r01_micro4_pause_20261129/raw_prebrake.json)。

## R01 静态 ADC 噪声与微步对照

P51同一诊断镜像下，先在电机零输出时分四组采集80帧，再触发四次+3µs微步。静态raw总范围3097–3102，滤波范围3097–3099，raw中位数各组3097–3098，滤波中位数3098。VDD估值约3250–3273mV，采样期间duty始终为零。

| +3 µs轮次 | 动作中raw最大变化 | 滤波变化 | 停后结果 | 判断 |
|---|---:|---:|---|---|
| 1 | +4 | 峰值+1 | raw/filter回到3097附近 | 与静态噪声相符，不能算确认转动 |
| 2 | +14 | 停后+11 | 停后约3113，触发保护 | 超出静态噪声范围，存在真实位移或持续漂移 |
| 3 | +8 | 停后+3 | 约3115，未锁止 | 比静态滤波范围大约1 count，结论不确定 |
| 4 | +8 | 停后+6 | 约3121，触发保护 | 高于静态范围，存在真实位移或持续漂移 |

这组结果回答了“越出的 ADC 会不会是噪声”：有些raw瞬时尖峰确实像噪声，但并非全部。raw单点峰值不作位移结论。滤波停后保持超出静态范围的变化才算候选真实移动，仍要重复确认。四轮响应从0到11 counts，说明起步和停点重复性不足。完整采样见 `firmware/evidence/r01_micro4_pause_20261129/noise_adc_repeat.json`。

当前板核心Running、active=0、duty=0。R01仍未通过。后续采集先保留静态基线，再以1 ms记录raw、滤波值、目标和PWM桥脚中断导通计数，对齐反刹输出与停后位移，按超过静态噪声的稳定滤波变化评价动作。

## R01 VDD与ADC静态配对复核

TSSOP20固件和板级初始化已明确PA0给电位器供电，ADC以同一MCU VDDA为参考。该接法是比例式测量，raw ADC代表电位器电压占激励电压的比例。MCU VDD/VDDA整体变化时，电位器输出和ADC参考同比变化，理论上位置码应基本不变；因此不能把VDD同步变化作为位置ADC的补偿系数，也不能仅因ADC与VDD同时波动就把ADC变化判成位置噪声。

P51零输出状态采集60帧，每帧记录raw ADC、滤波ADC、VDD估值及各自采样时间戳，位置ADC与最近VDD样本相差≤35ms。VDD范围3250–3273mV，raw ADC范围3119–3125，滤波ADC范围3121–3123。Pearson相关系数为VDD/raw −0.057、VDD/filtered +0.015，静态数据未见明显VDD耦合。该结果符合比例式输入的预期，但只覆盖静止状态，尚未量到电机负载下的快速供电变化。若负载时位置码与VDD同向变化，应先检查实际PA0激励、VDDA和地弹/采样时序，再判断是否为机械位移；不应直接套用VDD比例校正。原始逐帧数据见`firmware/evidence/r01_micro4_pause_20261129/vdd_adc_static_paired.json`。R01仍未通过。

## 2026-11-29 高频VDD配对微步诊断 B1

- 针对旧轨迹每4ms采ADC、VDD却约每20ms更新的缺口，新增微步轨迹VDD与样本年龄字段，并在本诊断镜像中启用`SERVO_ADC_VDD_EACH_DIAG_BATCH=1`：每次四点位置ADC批次之前刷新VREFINT/VDD。仅诊断镜像改变采样频率，位置闭环仍按PA0与VDDA比例式原始ADC运行，不乘VDD系数。`src/app_entry.c`与`tools/read_r01_symbols_swd.py`同步更新。
- Ubuntu构建通过，BIN 19,452B SHA256=`0a38feca7ce58e1633716779e2cdb7e5b5c0f59b4997f2d46c9cb736477201fd`。下载前板为`V10.6_R01_RAW_PREBRAKE`，整片20,480B SHA256=`d1b6686477ddc8d2264545887b9f12b1c06a1884002c67d256cc5a45e109bd48`。under-reset下载后整片SHA256=`7175fafaa4e6a6aecc8882dc3d6e490810b87b3f088af7e4cf17e3ee20889690`，应用与BIN匹配、尾384B与下载前一致，核心Running。测试前active=0、duty=0，无自动动作。
- 先做一次+3µs、再−3µs、再+3µs；占空上限350‰，单次位移保护8 ADC，均为一次性动作并自动coast。三轮轨迹逐点含时间、raw、滤波、signed duty、VDD与VDD样本年龄（毫秒）。VDD每批次刷新，轨迹年龄均为0ms（表示同一HAL毫秒，不代表零微秒偏差）。
- 第一轮+3µs：目标3126，raw范围3121–3128，VDD 3258–3271mV，raw最大锚点位移7，末态raw/filtered约3123、未锁。第二轮−3µs：目标3117，raw范围3110–3125，VDD 3262–3271mV；raw最大位移12，滤波位移7，位置保护锁止（reason 2），末态active=0/duty=0。第三轮+3µs：目标3113，raw范围3109–3122，VDD 3265–3273mV；最大raw位移12，保护锁止（reason 3），随后active=0/duty=0。
- **VDD关联结论**：将VDD更新缩短到每批后，三次动作内可见9–15mV的VDD变化。ADC变化没有稳定的同向比例关系：两次+3µs逐点Pearson相关分别约−0.043和+0.141；−3µs轮同时发生真实反馈移动与反刹，相关值受位置变化混杂，不用于因果判定。raw/滤波变化超过静止基线时，VDD仍在窄范围内变化；现有数据不支持从位置ADC中按VDD比例扣除。以raw约3120计算，盲用`raw×VDD/3300`会因13mV变化引入约12-count修正，足以抵消真实3µs行程，因此禁止这样补偿。
- 这轮完成了高频同步采样路径和三次受限关联检查，**没有证明VDD噪声已影响或完全不影响ADC，也没有解决微步响应过冲；R01仍未通过**。剩余限制：配对年龄记录到毫秒，无法分辨同一毫秒内的先后；内部VREFINT不能捕捉小于毫秒的供电/地弹瞬态。证据`firmware/evidence/r01_micro4_pause_20261129/vdd_paired_active_b1.json`。B1第三轮触发保护后active=0/duty=0；之后B2/B3均未触发马达动作，当前板况见下节。

## 2026-11-29 停机ADC子样本与采样时间对照 B2/B3

- 为排除SWD逐字段读取造成的“拼批”，`tools/read_r01_symbols_swd.py`增加`--adc-snapshot`：仅在核心Running、生产动作未激活且`duty=0`时，通过固件已有snapshot request/ack冻结一批四点ADC/VDD诊断字段，并复核奇偶序列锁。B1/B2/B3共采集24个一致批次/条件；数据见`firmware/evidence/r01_micro4_pause_20261129/post_stop_subsamples_b1.jsonl`、`post_stop_subsamples_b2.jsonl`、`post_stop_subsamples_long239.jsonl`。
- **B1每批刷新VDD，41.5-cycle ADC**：停机24批的四个单次ADC子样本跨度中位6、最大146 count；去掉最高/最低后的raw范围3120–3126、与VDD相关约+0.020。VDD 3250–3271mV。极端单次样本没有等量进入raw聚合值。
- **B2正常20ms VDD间隔，41.5-cycle ADC**：四点跨度中位6、最大80 count，24批中16批跨度>4、7批≥8；去极值raw范围3119–3123、VDD 3267–3273mV、相关约−0.214。相较B1尖峰仍存在，故“每批VREFINT切换”不是唯一来源。
- **B3正常VDD间隔，239.5-cycle长采样**：四点跨度中位仍为6，但最大值从B2的80降到40 count；跨度≥8由7/24降到5/24。去极值raw范围3121–3129、VDD 3258–3269mV、相关约−0.123。四次转换首末时间跨度由约201µs增至约304µs。长采样减小了最大尖峰，说明输入建立/采样时间可能是部分原因，但剩余尖峰和稳定变化尚未解释；不能据此宣称已修复。
- **变化原因目前分成两类**：停机时单次转换有大尖峰，但四点去极值raw和滤波稳定在约3121–3125，说明尖峰主要被现有聚合拒绝。B1动作中+3µs最后一轮在同向跟随阶段raw约3109–3110，变化集中在反向制动阶段并停机后保持到约3121–3122；VDD只在3265–3273mV间变化。该持久反馈偏移最符合制动导致的真实机械越程，而非VDD共同波动；仍需视作强证据而非独立角度仪器确认。R01停点/重复性仍失败。
- **当前板况**：B3长采样诊断固件。构建BIN 19,344B SHA256=`f52915a073f24368c2659b2afb7cdfd1e1cf7968b0f1fb05815b88fa39e4ea78`；under-reset写后整片SHA256=`a56481eeee839ef53a8bd76d71dde57b4f207ec3a6bc85526cbf4783d3aec51f`，应用匹配、尾384B保持、核心Running。静止子样本采完后active=0、duty=0；没有在B2/B3下触发马达。
- **下一步**：在同一机械静止位置对照41.5/239.5-cycle原始单样本与聚合输出，评估长采样是否能进一步降低尖峰；若不能，再查ADC输入阻抗/PA4 RC和电源地噪声路径。微步控制先针对已观察到的刹车越程优化，不能把该位移当作VDD误差补偿。

## 2026-11-29 LCDM暂停与静态ADC尖峰对照 B4

- B4在41.5-cycle、正常VDD刷新间隔下增加诊断标志，可在核心Running且active=0/duty=0时暂停R01状态页UART字段更新；采集脚本通过SWD设置标志并在退出时清零。只读冻结24批同批子样本，没有马达动作。构建BIN 19,360B SHA256=`af1669773e6d1c576c58c7b87498b7afbfbc83e48c153a3e6b2a67bc0d977ce5`；写后整片SHA256=`d60c491257a1a355395dcbdb20a8130a82f1f65a4ddfe25cb335bef79de3aeb9`，应用匹配、尾384B保持、核心Running。
- B4四点子样本跨度中位7、最大11 count，去极值raw 3121–3125，VDD 3262–3271mV。采集期间`s_tjc_tx_cmd_count`前后均50；B2未暂停时也均为50。因此B2/B4对照期间没有观察到LCDM UART命令发送，最大跨度80→11不能归因于暂停LCDM，样本数量也不足以把差异认定为硬件改善。原始快照`firmware/evidence/r01_micro4_pause_20261129/post_stop_subsamples_lcd_paused.jsonl`。
- **根因判断更新**：暂停屏幕通讯没有解释当前静态单次ADC尖峰；239.5-cycle长采样使最大尖峰降低，但仍有残余，输入建立/PA4模拟路径是待继续验证的部分原因。普冉参考手册说明ADC采样时间应按输入源阻抗选择；B3的部分改善与此相符，但不是单独定因。[PY32F002A参考手册](https://www.puyasemi.com/download_path/%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C/MCU%20%E5%BE%AE%E5%A4%84%E7%90%86%E5%99%A8/PY32F002A_Reference_Manual_V1.4.pdf)。B1动作中持续到停机后的约12-count位移集中在反向制动窗，最符合实际制动越程；VDD没有同步幅度或方向关系。当前板为B4，采样退出后`g_r01_adc_pause_lcd_refresh=0`、`active=0`、`duty=0`，页面通讯状态恢复。

## 2026-11-29 B5：反向制动间隔缩短与 +3 µs 单步

- B4之后只改变显式armed台架动作的反向间隔/制动窗口：4ms改为2ms；生产默认参数、最大duty 350‰、单步+3µs、8-count位移保护均不变。构建集成首轮曾漏传宏定义，产物与B4完全相同；发现后修复Makefile传参并重新构建，错误产物未下载。有效B5 BIN 19,360B，SHA256=`ea24959d93eecf67e36c8971328199f278d54907effe8efe388f17398a0c69cc`。under-reset写后20,480B整片SHA256=`91cc8da842f68b83c05c1e6345d425b6a5bc10baa57390ff560bddbef041f5f1`，应用匹配BIN、尾384B保持，核心Running。
- 只armed一次+3µs后读取24点轨迹：锚点raw/filter=3122，目标3126；前推占空先+330再+220‰，约28ms结束正推，随后反向−320‰，约44ms退出。raw峰值3130（相对锚点+8）触发raw位移保护reason 2；filtered最大位移+6，锁止误差−2，最终active=0、duty=0、raw=3128、filtered=3127。目标只比锚点高4 count，滤波停点比目标多约1 count；仍超出允许的单步保护轨迹，R01不通过。与B1相比并未获得明确改善，2ms设置不足以解决越程。
- 同步轨迹VDD估值动作段约3265–3271mV，raw约3121升至3129；VDD样本时间分辨率为毫秒，位置同时变化，不能从这一次动作拟合电源影响。PA0供电与VDDA共参考时属于比例式ADC，不能盲目按`raw×VDD`修正；当前证据也不足以排除PA0输出压降、地弹或短时供电差异。必须把同刻PA0激励/VDDA与ADC同步电压作为独立电气量再分离，不能把raw变化直接算成VDD噪声或机械位移。
- 轨迹及状态快照：`firmware/evidence/r01_reverse_pause2_b5_20261129/post_action.json`。当前板保持B5、核心Running、active=0、duty=0；没有自动重试。
- 对B5的24点raw轨迹离线回放：只把门限从目标−1改为目标−3仍会等到28ms，因为原逻辑还要求滤波位移先达到+1；因此该单纯门限改法已判为无效，不作为修复结论。
- B6改为台架专用的2-of-3 fresh raw预刹资格：最近3批中至少2批raw同时达到目标−3且相对该步raw锚点前进≥1 count；要求采样年龄更新、至少运行8ms，避免一个孤立样本触发。用B5实测轨迹离线回放，首次资格在24ms（原滤波确认在28ms），预计正推提前4ms；输出上限、制动窗口、8-count保护均不变。此回放仅验证判据触发时序，不预测机械最终停点。
- 本机GCC 15.2虽存在，但裸机C库`stdint.h`缺失，完整本机构建在编译阶段失败；未安装或改动系统。尚未在Ubuntu工具链构建，未下载、未触发B6。当前实板仍是B5，active=0、duty=0。下一次正式验证前先Ubuntu构建与manifest核对，再只触发一次+3µs；若仍锁止，停止改软件PWM参数，改用PA0激励、VDDA与PA4同步电压测量分离电气漂移与真实位置变化。


## 2026-11-30 B6台架预刹判据离板回归

- 将2-of-3 raw窗口投票提取为`inc/r01_raw_prebrake_vote.h`，供显式armed R01微步路径复用；按每批新鲜raw更新，单次孤立样本不会触发。B5的实测轨迹回放在24ms触发，较原滤波到+1 count的28ms提前4ms；最多提前4ms是基于B5数据的离线判据结果，不代表已验证机械停点。
- 新增`tools/r01_host_sim/test_raw_prebrake_vote.c`，C99 `-Wall -Wextra -Werror`三项回归全部通过：B5轨迹触发时刻、单个尖峰不触发、2/3资格成立。修改后的`servo_control.c`通过Clang语法检查。
- 完整固件仍未构建：Mac ARM GCC缺少newlib标准头，裸机Clang也缺HAL依赖的标准库头；没有安装工具或更改系统。未下载/未动作，当前板仍B5、active=0、duty=0。B6尚不能算构建通过或R01通过；下一步需用项目Ubuntu工具链构建、复核manifest和BIN，再做一次受限+3µs轨迹，比较预刹时刻、保护原因、raw/filtered最终误差及VDD。


## 2026-11-30 B6正反向实板复核与B7判据

- B6按Ubuntu工具链构建通过，BIN 19,444B SHA256=`10d55869c9d38dcd1582f6398cf75b80d06966493ccd8441635bb91a6efb9708`。下载前整片为B5，SHA256=`91cc8da842f68b83c05c1e6345d425b6a5bc10baa57390ff560bddbef041f5f1`；2MHz under-reset下载后20,480B整片SHA256=`f82412645fc0920ea86a334e3f61226c5123c7e8b4edffe30e35e7b72299ed76`，19,444B应用逐字节匹配、尾384B未变，核心Running。
- B6仅做+3µs一次：锚点raw/filter 2065，目标2069；正推+330‰起步、+220‰跟随，28ms采样点转为−320‰反向制动。最大滤波位移+6、raw峰值+8，raw保护reason 2；桥计数正向341、反向200，终态raw/filter约2071/2072，active=0、duty=0。停点仍比目标约多2–3 count，R01未通过。VDD动作中3228–3241mV，回到约3241mV后raw仍比起点高约6 count，说明VDD变化不能解释全部偏移；PA0/VDDA短瞬态仍需独立电气量确认。
- 同版只做−3µs一次：锚点raw/filter 2076，目标2071；反向−300‰起步、−220‰跟随，到36ms进入0占空，后续+260‰制动。raw最大位移−12、filtered最大−8，保护reason 3；桥计数正向504、反向626，最终raw/filter约2064/2065，active=0、duty=0。负向越程明显大于正向；R01未通过。VDD由约3230mV降至3215mV再回到3230mV，位置偏移仍保留约−12 raw count，不能归因于VDD单项。动作快照在`build/board_readback/20261130_after_b6/b6_post_action.json`和`b6_negative_post_action.json`，整片读回在`build/board_readback/20261130_after_b6/`。
- B7源码只扩展预刹方向性：用同一个“近目标3count、两批/三批新鲜raw、最少前进1count”的门槛镜像到负方向；幅度、相位、2ms换向间隔、8-count保护都不变。B6负向轨迹离线回放预计28ms预刹，较B6原代码36ms目标到达后才制动提前约8ms；C99主机回归5/5通过，覆盖B5正向轨迹、B6负向轨迹、方向镜像、单次尖峰抑制。该离线时序回放不代表机械停点结果。
- **当前板况**：B6负向测试保护锁止后核心Running、active=0、duty=0；未再次动作。B7仍需Ubuntu构建、manifest核对后才可下载；下一轮只复测−3µs，判断提前预刹能否把负向停点收近目标。若raw保护仍明显早于filtered停点，下一步复用已验证的三点中值/保护思路，而非继续盲目加大刹车。


## 2026-11-30 B7双向实测及B8急跃迁候选

- B7使用Ubuntu构建BIN 19,460B SHA256=`bd26ba9877bddc2d9b7bea841fd3208b1d1ac1532ab7f4417952c3a4eaba9276`。下载前整片B6 SHA256=`f82412645fc0920ea86a334e3f61226c5123c7e8b4edffe30e35e7b72299ed76`；2MHz under-reset下载后整片SHA256=`8044538cf5e6c338d84ed1d788c73c172c8ab9b7eac74bf34769ee0db2f3450d`，应用匹配、尾384B保持、核心Running。
- B7两次−3µs：第一轮锚点2065、目标2060，停后raw/filter=2059/2059（目标误差约−1），raw峰值8、filtered峰值7，raw保护锁止；第二轮锚点2060、目标2055，停后raw/filter=2056/2055，峰值raw7/filter5，未锁止。负向终点重复差约1count，较B6负向约6count过冲有改善。
- B7一次+3µs：锚点2055、目标2059；raw在24ms仍2055，28ms跃至2061（一次批次+6），此时仍输出+220‰，32ms才切换−320‰。停后raw/filter=2066/2066，目标外约7count，raw/filter峰值+12/+8，保护reason3。正向尚未解决，说明“单纯2-of-3投票”遇到突发位移时仍晚一拍。动作段VDD约3222–3228mV，回到起点附近电压后反馈仍比锚点高约11count，不能归因于VDD单独变化。
- B8仅在台架微步路径加入急跃迁分支：单个新鲜raw批次相对动作锚点沿目标方向跃迁≥6count、且已进入目标前3count范围时，立即进入有限反刹；一般小变化仍用2-of-3投票。B7正向轨迹离线回放会在28ms跃迁样本处触发，不再多等到32ms；C99回归7/7通过，其中含方向镜像、孤立尖峰、5count跳变、B5/B6/B7轨迹。该回放仅证明分支时序，不预测最终机械停点。
- **当前板况**：B7正向保护锁止后核心Running、active=0、duty=0；raw/filter约2066，位置仍在中间区。B8源码已完成但尚未Ubuntu构建；下一步构建后复核manifest/BIN，再做一次受限+3µs。当前R01仍未通过；重点是压低正向停点误差并完成逐1µs累加与单次等效输入的角度对照。

## 2026-11-30 B8急跃迁预刹实板结果

- B8在Ubuntu工具链构建通过，BIN 19,528B SHA256=`5473b79d4fbe4b2f483feb33e7d14793e5bedefbfe88a3dfb5a4a33d3ac8e3f0`。下载前已备份B7整片；2MHz under-reset下载后20,480B读回SHA256=`1039c445779dd101d833b7c15576cc660b3a2b801871374e9f370b11c0dd2a58`，BIN应用前缀逐字节匹配，尾384B与B7备份一致，核心Running。
- 只做一次+3µs受限动作：锚点raw=2065、目标=2069。20ms采样时raw从约2065跃至2071，固件同一轨迹样本已转为−320‰制动；B7同类跃迁当时仍正推、到32ms才反刹。B8停稳raw/filter约2066/2068，滤波目标误差+1；raw最大位移+9、滤波最大+7，没有锁止，动作结束active=0、duty=0。相较B7终点误差约+7，单次结果明显收敛，但raw峰值仍高于8-count名义门槛附近，需重复检验安全余量与停点一致性。
- 动作过程VDD约3226–3230mV，结束采样VDD估值3215mV（不同采样时刻/源，不能据此计算补偿）；本次反馈响应不能简单归因于VDD。当前没有独立示波器/电压计PA0/VDDA/PA4同步波形，未做电气补偿。
- 主机回归7/7通过：B5/B6/B7轨迹回放、6-count急跃迁、5-count抑制、方向镜像、单点尖峰与2-of-3普通投票。板上摘要见`firmware/evidence/r01_b8_rapid_prebrake_20261130/positive_plus3_summary.json`，下载前后读回见`build/board_readback/20261130_before_b8/`、`build/board_readback/20261130_after_b8/`。
- **结论：R01仍未通过。** B8只完成一次正向+3µs，不能证明重复性；原始峰值仍接近/略过保护阈值，负向未在B8复测，逐个+1µs累加与一次性等效行程也未验证。当前板B8，核心Running、active=0、duty=0，位置在中段；下一步先只读确认稳定，再重复一次+3µs，比较原始/滤波轨迹、停点与VDD；不扩大步长、不碰端点。
- 随后在动作结束、核心Running且active=0/duty=0时又做一次相同+3µs重复性检查。锚点raw=2071、目标=2075；反向制动开始附近raw=2073，随后仍升至raw峰值2080（相对锚点+9），滤波峰值+6。raw保护reason 2锁止，末态raw/filter=2075/2077，锁止时滤波误差−2，桥请求 duty=0。轨迹显示：进入反向输出后位置仍继续沿原方向变化约7 counts；提前触发预刹本身没有缩短这段停距，且第二轮比第一轮更早触发保护。逐点快照保存在`firmware/evidence/r01_b8_rapid_prebrake_20261130/positive_plus3_repeat_summary.json`。
- **B8复测结论**：两轮+3µs均产生清晰位移且末态接近目标，但一轮raw峰+9，另一轮触发raw保护；停点和保护行为不重复，R01未通过。数据支持“检测/切换更早仍不足以消除制动后惯性或有效反向扭矩建立延迟”，但MCU轨迹只记录软件占空请求与PWM中断累计，不能证明PA端波形或H桥实际电流/扭矩。当前板仍B8，核心Running、active=0、duty=0，锁止原因2；停止进一步电机动作。后续先离板梳理反向切换路径与参数，再决定需要的单次低风险波形/电气观测；不能靠继续提前raw阈值或增大占空来猜测。

## 2026-11-30 B9毫秒级PWM/反馈时间链

- 为分辨“反向占空请求”与实际PWM时序，R01诊断轨迹改为1ms采样，并记录raw/滤波ADC、VDD/年龄、请求duty及正反桥PWM ISR有效tick的有符号差。为满足1536B栈保留，B9诊断镜像事件环缩至1条；功能逻辑和B8同参数。SWD解码器与Ubuntu构建器/Makefile增加显式`R01_HIGH_RES_TRACE`配置。Ubuntu构建通过，BIN 19,572B SHA256=`7a15f93911eab3f78d1ba248eb3825a074f330bb3cf30e51ca98c1572cc1d353`。
- 下载前板为B8，整片20,480B SHA256=`1039c445779dd101d833b7c15576cc660b3a2b801871374e9f370b11c0dd2a58`；2MHz under-reset下载后读回SHA256=`1585272b55eee8bddedc01c61e1202c5945315ae196bc2bf91b324ab7b24d3e1`，应用匹配、尾384B保持，核心Running。无自动动作。
- B9首轮+3µs：锚点raw/filter约2078/2077，目标2082；raw瞬时峰+5但最终raw/filter仅+1/+1，滤波峰+2，未锁止。累计桥计数正向242、反向201个20µs ISR tick。逐毫秒轨迹显示反向请求前先输出coast，约2ms换向间隔后反向tick增加；VDD 3226–3230mV。此轮位移不足以排除静态噪声，不能算可靠响应。
- B9同参数第二轮：锚点2078、目标2082；raw峰+11、滤波峰+6，最终raw/filter=2083/2083，raw保护reason2锁止。1ms轨迹显示正向请求经历330‰起步、220‰维持；约21ms切入coast，反向PWM随后建立，但反馈仍沿原方向继续移动。VDD约3226–3230mV。相同配置、相邻起始位置下，两轮结果从滤波+1变为+5并保护锁止，说明起步/制动对位置负载或摩擦状态敏感；VDD稳定区间不足以解释差异。证据`firmware/evidence/r01_b9_1ms_trace_20261130/`。
- **当前板况**：B9，核心Running、active=0、duty=0，第二轮锁止reason2，raw/filter约2083，仍在行程中段。B9只增加诊断采样，未改变动作策略；R01未通过。下一步基于此重复性证据，试验更短的起步能量包络（先4ms 330‰、短暂coast，再以受限220‰脉冲观察）；保留350‰峰值、8-count保护和单次动作限制。开始新动作前需确认目标仍在当前轴位置前方，避免用错误方向或大于微步的目标复位。

## 2026-11-30 B10分段起步/制动复测

- B10仅改变受限台架微步能量时序：正向起步330‰ 4ms，coast 4ms；未确认反馈运动时，220‰按4ms通、4ms coast脉冲，运动确认后改连续220‰。350‰峰值、8-count保护、2ms方向切换和550ms硬截止不变。增加`0µs`动作入口用于以当前反馈重新锚定1500µs；实测该入口duty全程为0，不驱动机构。
- C99离板回归10/10通过，包含既有raw预刹轨迹和分段脉冲包络边界。Ubuntu构建通过，BIN 19,564B SHA256=`435352c33041467bbc183c9a2b285363a050a00c9be0ac5f1984115972de022d`。下载前B9整片SHA256=`1585272b55eee8bddedc01c61e1202c5945315ae196bc2bf91b324ab7b24d3e1`；2MHz under-reset下载后整片SHA256=`3291f3fe216cb103a7abd776bb70b1e8368e33964ce4217970e07c962f7e0662`，BIN匹配、尾384B不变，核心Running。
- 首轮+3µs：锚点raw/filter约2087/2087，目标约2091。24ms高分辨率轨迹显示先4ms kick，再4ms coast、220‰脉冲；反馈变化较慢。后续15帧静止读数raw2090–2091、filtered2091，末态相对锚点约+4，达到目标量级，未锁止，active=0/duty=0。VDD静置样本范围3215–3232mV。此轮算作一次有效响应，但尚未通过重复性。
- 第二轮同样+3µs：锚点2090、目标2094。预刹后13ms请求−320‰反向；反向请求持续，raw最终偏移−9、filtered偏移−5，触发raw保护reason2。其后15帧静止读数raw2082–2088、filtered稳定2085，锁止持续、active=0/duty=0；VDD 3211–3235mV。第二轮反向过冲，说明B10的正向分段起步改善了首轮停点，但固定反向制动窗口仍会在不同动作状态下过量。
- **当前板况及结论**：B10，核心Running、active=0、duty=0、保护锁止reason2，位置仍在中段。R01未通过；正向单步尚未重复一致。下一版只调整台架制动窗口：反向有效PWM限为短脉冲，随后coast观察至现有14ms窗口结束；不改起步脉冲、占空峰值、位置保护或命令步长。之后仅做一次+3µs验证，比较制动后位移与锁止状态。
- B9/B10逐毫秒与静置证据分别在`firmware/evidence/r01_b9_1ms_trace_20261130/`和`firmware/evidence/r01_b10_pulsed_breakaway_20261130/`。

## 2026-11-30 B11短反向脉冲实测

- B11保留B10起步包络，只把反向驱动从换向等待后连续至窗口结束改为4ms脉冲，余下窗口coast观察。C99回归11/11通过，Ubuntu构建通过。BIN 19,568B SHA256=`af9987351a22a9b6f1891e36696750560e18fa6e5c30c9568df1a376c41de991`。下载前B10整片SHA256=`3291f3fe216cb103a7abd776bb70b1e8368e33964ce4217970e07c962f7e0662`；2MHz under-reset下载后整片SHA256=`365b6d7dca81d5217afd37f7f42637fdd40cc43ad6d6e12ace1d069473731e84`，应用匹配、尾384B保持，核心Running。
- 仅做一次受限+3µs：锚点约2087、目标约2091；正向raw峰3、滤波峰1，终态raw/filter=2086/2086（相对锚点约−1），未锁止，active=0、duty=0。15帧后静态raw范围2085–2088、滤波稳定2086，VDD 3235–3243mV。正向PWM活动计数累计244、反向74，明显低于B10两轮反向累计约200，但本轮位移不足以通过3µs响应要求。
- **结论：**4ms反向有效脉冲避免了B10的反向过冲，却制动力不足/未形成目标位移；当前结果不能算通过。当前B11核心Running、active=0、duty=0、无位置锁止，机构在中段。下一步反向窗口取中间值8ms（2ms方向等待后约6ms实际反向请求），起步脉冲与限幅不变，只做一次+3µs。证据在`firmware/evidence/r01_b11_short_brake_20261130/`。

## 2026-11-30 B12中间制动窗口及raw噪声触发定位

- B12反向窗口设为方向等待后8ms，其余与B11相同。C99离板回归11/11通过，Ubuntu构建通过，BIN 19,568B SHA256=`8819f5b512070190ce1176d9cef8b0dcf1d4fdc4ca087af6358dba6b8a9c50c1`。下载前B11整片SHA256=`365b6d7dca81d5217afd37f7f42637fdd40cc43ad6d6e12ace1d069473731e84`；2MHz under-reset下载后整片SHA256=`3fad90cf52b458337ac713680b829b278e4fb8e704e8d4301cefcd4da47ab20e`，应用匹配、尾384B保持，核心Running。
- 仅做一次+3µs：锚点raw/filter约2088/2087、目标约2091；raw峰+4，滤波峰+1，终态raw/filter约2087/2086，未锁止。正反桥累计tick 150/133，动作自动结束active=0/duty=0。15帧静置滤波稳定2086（锚点−1），VDD 3230–3241mV，没有可确认目标位移。此轮不能算通过。
- **定位**：轨迹中约17ms raw=2090（相对锚点+3）、滤波仍约2087（无净位移）；18ms raw=2088（+1）、滤波仍未确认移动；约20ms已请求反向。软件`fine_exit=5`表明raw预刹投票触发，而滤波位移峰值仅1，达不到` s_r01_micro_motion_seen`的连续2-count确认条件。raw在静态噪声范围内靠近目标时可以提前触发反推，抵消尚未确认的微步动作。逐毫秒数据在`firmware/evidence/r01_b12_medium_brake_20261130/positive_plus3_summary.json`。
- **当前板况与下一步**：B12核心Running、active=0、duty=0、无锁止，位置中段。B13只增加预刹门控：须先由滤波反馈确认至少2-count持续运动，raw投票/急跃迁才可触发制动；8ms反向窗口、4ms/4ms起步脉冲、350‰峰值及8-count保护保持不变。仅做一次+3µs，核对是否先出现滤波运动、再制动，避免raw静态噪声误触发。

## 2026-11-30 B13滤波门控双次结果

- B13在raw预刹投票及急跃迁判据前加入“滤波反馈已连续确认沿目标方向至少2-count位移”门槛；其余沿用B12。C99回归12/12通过，Ubuntu构建通过。BIN 19,560B SHA256=`cf7c52caae061c6cb06ed32ad80ec7b41934c3f3c4a905ab2e1a18f2db3f11ca`。下载前B12整片SHA256=`3fad90cf52b458337ac713680b829b278e4fb8e704e8d4301cefcd4da47ab20e`；2MHz under-reset下载后整片SHA256=`d53569a5ce01d4fd0b6c5502e22bd55eba5fa736e04e47a1ecca4d395642b602`，应用匹配、尾384B保持，核心Running。
- 首次+3µs：锚点滤波2087、目标2091；滤波稳定到2091（+4），静态15帧保持目标，raw最终+5，raw峰+9/滤波峰+6，未锁止，active=0/duty=0。退出原因为45ms驱动超时，而非提前raw预刹。VDD静态范围3228–3243mV。此轮达到命令映射目标量级。
- 第二次同样+3µs：锚点2093、目标2097；滤波最终2094，仅+1，静态15帧滤波稳定2094；raw峰+4/滤波峰+1，未锁止，active=0/duty=0，退出原因为驱动超时。预刹噪声门控生效，但响应未重复。
- **结论及下一步**：两轮结果分别+4和+1 counts，尚不能通过3µs灵敏度/重复性。失败轮显示220‰间歇逼近脉冲可能无法克服位置相关静摩擦。B14只在滤波尚未确认运动且持续脉冲后提高逼近脉冲到260‰；确认运动后回到220‰，330‰ kick、8ms反向窗口、350‰总峰值和8-count保护均不变。只做一次+3µs核对，防止无反馈时持续加力。
- B13逐毫秒和静置证据：`firmware/evidence/r01_b13_filter_gated_prebrake_20261130/`。


## 2026-11-30 B14三次重复性与B15保守档候选

- B14在同一中段以1500µs锚定后，对1503µs做三次1µs阶梯。前两次分别稳定在锚点+3与+5 ADC（目标+4），未锁止；第三次raw峰值+11、滤波峰值+7，触发raw位移保护reason 2，最终静态滤波约锚点+7，active=0、duty=0。三次响应的波形和结果均已保存于`firmware/evidence/r01_b14_adaptive_breakaway_20261130/positive_plus3{_repeat,_third}_summary.json`及对应静态JSONL。
- 第三次轨迹显示先330‰短kick，随后220‰脉冲与coast；滤波确认实际沿目标方向运动后才开放raw预刹，仍发生+11-count越程。因此不是B12式静态raw尖峰误触发，而是反馈/制动延迟和动作能量变化导致的停距不一致。同期VDD约3215–3239mV，无证据把这次越程归因于VDD。
- **结论：R01仍未通过。** B14前两次接近目标、第三次超过8-count保护，重复性不合格；不再用同一档连续试。B15仅把“持续未确认运动”后的间歇逼近幅度从260‰收至240‰，其他B14时序、350‰总峰值、8-count保护和方向等待均不变。主机C99回归13/13通过，Ubuntu构建通过，BIN 19,212B SHA256=`aae522c7097b7e0d5e8168592051aa38c488161fd5e3f5a9b14933fa466f97b3`，产物位于`build/releases/V10.6_R01_ADAPTIVE_BREAKAWAY_B15R1_20261130/`。
- 构建命令首次因显式使能参数不满足仓库10µs编译门槛而被拒绝，未下载；按默认步长重建成功。B15尚未下载或实测，当前仿真板仍B14，整片SHA256=`09c8653e7dddb57692154b28b7af52f76ae83a318ad8ed5dfc87f92976cf9ba0`，已锁止、active=0、duty=0。此次未再触发动作。后续需先根据B15低幅候选进行一次受限+3µs判定；若再次越程，停止调脉冲幅度，转向实测PA6/PB0与PA1/PA2换向波形、PWM有效tick/实际桥电流，区分软件PWM请求与制动力建立延迟。


## 2026-12-01 B15下载核对与动作前安全停止

- 下载前DAPLink可见；2MHz SWD整片读回确认板上为B14，20,480B SHA256=`09c8653e7dddb57692154b28b7af52f76ae83a318ad8ed5dfc87f92976cf9ba0`，与前一轮记录一致。Ubuntu under-reset下载B15成功，核心Running。写后整片读回20,480B SHA256=`0ae8326ce221cd9a5e64b5f855985b7f3c6c5072938656b6c98a3078f77c43dc`；19,212B应用逐字节匹配BIN（SHA256=`aae522c7097b7e0d5e8168592051aa38c488161fd5e3f5a9b14933fa466f97b3`），最后384B保留区与下载前一致。
- 动作前SWD读取6帧：核心Running、R01 active=0、duty=0、正反桥tick均为0；位置raw 4081–4083、滤波4082，VDD 3154–3158mV；输入valid=0。该ADC接近满量程，且超出此前机构两端约276–3835的已报告范围；与B14动作前约2100 count明显不一致。该不一致可能来自PA4/电位器供电或参考连接、ADC采样/固件状态、或机构位置变化，现有SWD数据不能区分。
- **安全决定：未触发B15 +3µs动作。** 当前板为B15，核心Running、active=0、duty=0。先核实PA4对GND的电压及PA0电位器供电/共地，并确认机构仍位于可控中段；反馈恢复到有效范围、外部命令/内部测试输入状态有效后再考虑动作。证据`firmware/evidence/r01_b15_preflight_20261201/`。B15尚无运动实测，因此R01仍未通过。


## 2026-12-01 PA4补焊后B15复核

- 用户补焊PA4后，第一次只读仍见raw约2154、滤波反馈旧值4080：软件滤波保留了焊接前满量程状态。未动作；再次用同一B15候选做under-reset下载/复位，raw与滤波随后一致为2154，VDD约3137mV，active=0、duty=0。B15代码、BIN未变；此前已核实写入应用匹配及尾384B保留。
- 首次单次+3µs阶梯：锚点2154，目标[2155,2156,2158]；滤波最大+4、静置最终+2，raw瞬时峰值+10；未达到两次raw新鲜样本锁止条件，无位置锁存，动作结束active=0、duty=0。VDD静态范围3127–3141mV。只说明这次有反馈响应，停点距目标约2 count。
- 第二次同样+3µs：锚点2158，目标[2159,2160,2162]；raw峰值+21、滤波最大+14，保护reason 3（filtered与raw保护），停稳滤波约+13，相对目标越过约11 count。锁止快照误差−9；VDD约3150–3162mV。当前板仍B15，核心Running、active=0、duty=0、保护锁止reason3。
- **结论：R01未通过，停止本轮运动测试。** 两轮虽同样+3µs，停点分别+2与+13，动作重复性差；第二次保护成功停机，说明生效路径仍有较大越程。raw/滤波、停点、桥计数和VDD证据见`firmware/evidence/r01_b15_preflight_20261201/`。后续先离板分析B15的45ms未到位超时路径和迟发脱离静摩擦后累积驱动；在调整策略、离板回归与风险审查前，不再触发+3µs或加大动作。补焊后raw反馈恢复正常，今天不需要用户再焊线或转机构。

- B16离板控制变化（不改变生产默认逻辑）：在滤波确认至少2-count真实同向运动后，先coast观测4ms，再改用220‰、4ms开/4ms停脉冲；B15未确认运动阶段的330‰起步和220/240‰限能脉冲、350‰上限、8-count保护均保留。该改动针对“滤波确认滞后后仍持续220‰”这一可从B15控制路径确认的能量累积风险。C99回归13/13通过，Ubuntu构建通过；B16 BIN 19,244B SHA256=`048464a66c25d07ae3b603264ce0d8a6e0fbed78b5acde3a2079cc44f25550f1`，在`build/releases/V10.6_R01_OBSERVE_AFTER_MOTION_B16_20261201/`，**未下载**。当前板仍B15；无进一步动作。B16是否能降低越程必须实板验证，不作通过声明。


## 2026-12-01 B16运动确认后coast候选实板结果

- B16按B15基础配置加入“滤波确认运动后coast 4ms，再220‰ 4ms开/4ms停”。2MHz under-reset下载前B15整片SHA256=`0ae8326ce221cd9a5e64b5f855985b7f3c6c5072938656b6c98a3078f77c43dc`；下载后20,480B整片SHA256=`92c77ab91e8c7964a9a1327964bc6f830ffbb68affd4f5aa33081fd978db5adc`，19,244B应用与B16 BIN匹配、尾384B保持，核心Running。
- 动作前raw约2170–2173、滤波2176、active=0、duty=0。一次+3µs阶梯锚点2174、目标[2175,2176,2178]；raw峰值偏移17，滤波最大偏移7。退出标志`fine_exit=2`为45ms动作超时，而非到位；随后raw保护reason2锁止。静置12帧raw 2172–2177、滤波稳定2169（相对锚点−5，方向已反），active=0、duty=0；VDD动作/静置约3127–3143mV。轨迹及状态在`firmware/evidence/r01_b16_motion_observe_20261201/`。
- **定位结论：B16新加的“运动确认后coast观察”分支未被这轮轨迹触发。** 滤波器未能在45ms内连续确认两次≥2-count同向运动，超时分支仍执行固定反向制动；raw随后达到保护门槛并出现反向停点。故这次不能用来评价B16新分支，也不能通过R01。它揭示了更直接的问题：无可靠速度/位移确认时，超时仍固定反推，可能造成反向越程。当前板B16、核心Running、active=0、duty=0、reason2锁止；停止动作。
- 下一步离板修正“45ms超时且从未确认运动”路径为立即终止本次测试并coast；只有已确认运动或观测到可靠同向速度时才进入反向制动。保持8-count保护，并先做主机回归/Ubuntu构建；新候选未经审查不再下载。


## 2026-12-01 B17无运动超时coast实测

- B17新增“45ms到期且未确认滤波运动→结束测试并coast”，其他路径沿用B16。C99回归14/14，Ubuntu构建通过，BIN 19,268B SHA256=`4e9404b1565a64eb07c9f4b912a2e62c4ea7269d7bc3f7717629679058ee20d8`。B16下载前整片SHA256=`92c77ab91e8c7964a9a1327964bc6f830ffbb68affd4f5aa33081fd978db5adc`；B17 under-reset下载后整片SHA256=`0ae409d76e2a87da8e652df32fc676520c7cbb66a4bef4ea14eb0a7ef68d267f`，应用匹配、尾384B保持。
- 一次+3µs：锚点2177、目标[2178,2179,2181]；raw峰+14，滤波峰+4；`fine_exit=1`、锁止reason2，说明raw双样本保护在45ms超时前触发，因此B17的无运动超时coast分支未被执行。反向保护输出后滤波停点为锚点−2，raw停点+2，目标+4未达到。停后12帧active=0、duty=0；VDD约3133–3145mV。数据在`firmware/evidence/r01_b17_timeout_coast_20261201/`。
- **结论：R01仍未通过。** B17未验证超时分支，但证实只要raw guard先触发，当前控制仍会在滤波运动未确认时反向驱动，并导致反馈越过锚点到反方向。B18候选将raw-only保护与filtered保护分开：filtered位移达到8 count仍沿用限能反刹；只有raw guard而滤波未确认运动时，立即coast并锁止，不盲目反向。B18先做主机回归及Ubuntu构建，当前板B17、active=0、duty=0、reason2锁止；本轮停止实板动作。


## 2026-12-01 B18 raw-only coast与B19单次动作闭环修正

- **B18实测**：区分raw-only与filtered位移保护；raw-only且滤波未确认运动时coast锁止。BIN 19,280B SHA256=`debb588d60dbd6abd2fbcc0a76ed494e20f94b7c8f740059856131eab1a3dec9`；下载前B17整片=`0ae409d76e2a87da8e652df32fc676520c7cbb66a4bef4ea14eb0a7ef68d267f`，B18下载后整片=`d985859989d70d001667ed01a44b5f5e0ccabba2f6b13324457491dc63051d56`，应用匹配、尾384B保持。一次+3µs锚点2179、目标2183；滤波峰+6后停在−6，raw峰+9；45ms超时、reason2保护、active=0、duty=0。VDD约3125–3143mV。未通过。
- B18日志同时指出：保护或制动状态结束后，如果测试仍保持active，代码可能继续落入常规PID计算，使单次诊断动作再次输出PWM。B19在无运动超时和有限制动窗结束时都关闭one-shot并立即返回coast/HOLD，阻断常规PID同周期重新加力；B18 raw-only coast与8-count滤波保护保留。C99回归15/15，Ubuntu构建通过。
- **B19实板**：下载前B18整片SHA256=`d985859989d70d001667ed01a44b5f5e0ccabba2f6b13324457491dc63051d56`；under-reset下载后整片SHA256=`98c283cf805f4c409de10453915b0a023c81bbcaad120205bc947f1ad5e8fba2`，BIN 19,316B SHA256=`222315211b894efd569e08774167be80aef063c1b458b5f2e27f5550d1506c8a`应用匹配、尾384B保持。
- B19 +3µs两次：锚点/目标差+4 count，最终滤波位移分别+7与+3，raw峰分别+13与+8；两次方向正确、无保护锁止。B19 −3µs两次：目标分别约−5 count，最终滤波位移−5与−3；第一轮无锁止，第二轮raw峰−9触发reason2 coast锁止。四轮VDD约3125–3145mV，停后active=0/duty=0。证据见`firmware/evidence/r01_b19_bilateral_steps_20261201/`。
- **结论：R01仍未通过。** 当前确认正反方向的+3/−3µs命令均能引起正确方向反馈；但端点差异在2–4 count，正向两轮停点差4 count，反向第二轮触发raw保护。raw瞬时峰达到8–13 count，限制了精度判断。未验证100×1µs累计与一次性100µs等效，也未完成速度/角度校准。当前板为B19，核心Running、active=0、duty=0、第二轮反向reason2锁止。停止电机动作；下一步先用现有四份轨迹拟合正反向能量/反馈滞后与保护触发关系，再确定是否需要新的硬件采样证据或更窄的单步控制候选。

- **B19三次/方向统计补充**：正向+3µs三轮滤波停点+7、+3、0 ADC（目标+4）；反向−3µs三轮为−5、−3、0 ADC（目标约−5）。两方向均仅2/3轮达到有效位移，第三轮都45ms超时无净位移，R01明确未通过。成功轮raw峰8–13 count，未动作轮raw峰5 count，提示位置相关静摩擦脱离和反馈滞后是当前主要线索，但尚非确定根因。
- 六条逐毫秒轨迹的24ms观察窗内，VDD跨度2–14mV；raw ADC/VDD相关系数方向随动作变化，约−0.18至+0.40，滤波相关也没有固定方向。成功和未动作都出现在相近VDD范围，现有数据不支持以VDD变化单独解释间歇响应，也不足以拟合补偿系数。PA0/VDDA的快速负载瞬态仍未用独立示波器电压波形排除。计算使用轨迹列1/2与列4（raw、filtered、VDD），不含PWM duty列。详细数据在`firmware/evidence/r01_b19_bilateral_steps_20261201/`。

### B19六轮轨迹的离线核对

- 六轮轨迹均记录到方向正确的控制软件占空请求：正向为+330‰起步、随后+220‰间歇输出；反向为−330‰起步、随后−220‰间歇输出。板内正反桥ISR增量也与请求方向一致，因此“命令进入控制器并走到H桥软件输出计数”已有证据；这些变量仍不是PA脚电压/占空波形的独立电气测量。
- 反馈时序是主要疑点：起步与各段驱动期间，滤波ADC多维持锚点附近，raw ADC有数个count的短跳变。位移成功的轮次，反馈通常在若干驱动/滑行段后才越过锚点；无位移两轮raw最大偏移约5 count，随后45ms超时coast。数据支持“脱离静摩擦具有位置相关性，反馈确认晚于部分驱动能量输入”的假设，但样本不足以排除齿轮间隙、负载差或采样相位影响。
- 按逐毫秒轨迹归一方向计算，raw首次同向偏移≥1 count为0–5ms；滤波反馈首次同向偏移≥1 count为19ms、21ms或观察窗内未出现，达到≥2 count则仅一轮在8ms出现、一轮在22ms出现，其余四轮未出现。每轮约12ms有非零duty请求；软件正/反桥计数净增量约142–177 tick。此计数证实软件路径执行，不等于PA焊盘电气测量。微步的3µs目标仅映射约4–5 ADC，因此当前滤波确认门槛和延迟可能已经接近/超过目标位移量。
- 一轮+3µs在末段raw升高后进入反向制动，另一轮−3µs达到raw-only保护并coast锁止。保护限制了继续输出，却使微步目标有时未达到；不能仅提高脉冲能量或放宽保护来追求通过。
- **下一步仅做离板工作**：按现有逐毫秒轨迹重算各脉冲段累计正/反桥tick、raw/滤波首次同向越过1/2-count的时刻及保护触发时刻；据此审查raw-only门槛能否采用“方向一致、连续新鲜样本”确认，以及超时前如何避免固定反推。形成可复核候选并完成回归后再决定是否下载。当前无需用户操作，板保持B19静止、active=0、duty=0。

### 2026-12-01 B20–B27：R01微步原始反馈确认与短制动

- B20把板内微步轨迹扩为46×5（elapsed/raw/filtered/signed duty/VDD），以覆盖45ms动作窗；单次+3µs没有确认位移（raw最大6、滤波最大1），24ms非零输出、峰值330‰后超时coast。B21新增H桥PWM tick对应PA脚IDR读回计数；正向一次+3µs最终滤波+5、误差−1；反向一次−3µs无位移。各路GPIO读回与PWM tick一致，但这只是MCU焊盘输入寄存器读回，不等于示波器波形。
- B22将未确认运动时的后段脉冲从240‰改260‰，−3µs仍无动作（raw最大8、滤波2）。B23将起步kick由4ms加至6ms，raw峰约14、滤波2；B24改为5ms，滤波峰8、raw14并在预刹退出。B25诊断滤波shift=2比默认shift=3更易超调（raw15、滤波11），产品默认值未改。六条轨迹离板重放6/6区分已知无动作和动作样本，促成B26加入方向一致、2-of-3 raw位移确认。
- B26单次−3µs raw瞬时位移峰8、滤波最大2；轨迹显示8ms counterdrive期间位移回到起点附近并继续，故B27只对目标行程≤8 ADC的微步把反向counterdrive缩到2ms，较大行程仍为8ms，并保留4ms coast尾段、8-count位置限制和45ms动作超时。C99回归18/18，Ubuntu构建通过；BIN 19,576B，SHA256=`744a357b6bf778aa382f4142332c67d551c04858e715d7c40d6ffa16499d8f66`。
- B27经2MHz under-reset下载。读回整片SHA256=`c8ba9880c25c61b5207ecb5d6a680f822efcf38a7a04fefbdd5bdf1476e16db2`；19,576B应用逐字节匹配BIN，应用末尾之后的保留数据与B26一致，核心Running。一次有效−3µs轨迹共33样本：起始filtered=2146、目标=2141，raw出现短暂反向偏移后越过目标方向；反向counterdrive阶段结束后coast。退出锁存反馈2145、raw2142、error−4、bridge duty=0；观测窗raw最大位移约8、滤波最大位移2。正反桥GPIO tick读回计数一致（mismatch=0）。逐帧数据见`firmware/evidence/r01_b27_short_counterdrive_20261201/posttest_snapshot.json`；该计数不是外部探头测得的PA脚波形。
- 同次上电尝试第二次arm时，诊断的一次性防重入锁拒绝重复动作，桥计数/锁存时间没有更新，因此不计作第二轮结果。当前板为B27、核心Running、active=0、duty=0。B27比B26少见长时间反向回推，但单次结果滤波反馈未确认稳定到位；R01仍未通过。
- 后续需要在不放宽单步幅度和保护门槛的前提下，安排受控复位后同条件重复−3µs，以获得至少多轮轨迹；先用静止raw噪声窗确定方向一致阈值，再对齐raw/filtered与制动时刻。未完成重复性前，不把2ms短制动参数定为产品值，也不做更大行程或端点动作。
- **受控重复补充（同一B27镜像）**：同次上电重复arm被一次性锁拒绝，故通过under-reset重新下载同一B27以复位诊断锁；整片再次读回SHA256=`c8ba9880c25c61b5207ecb5d6a680f822efcf38a7a04fefbdd5bdf1476e16db2`、应用匹配，后续两次均重新读到`arm_before=0`。
- 三次−3µs的anchor/目标约为2146→2141、2141→2136、2135→2130 ADC。首轮raw保护先退出（reason2），锁存误差−4；后两轮均fine_exit=5，进入counterdrive，目标附近滤波轨迹分别约到2136和2131。动作后只读反馈有继续变化，因此不能只以预刹轨迹末点代表最终停点。正反向桥IDR/tick mismatch均为0，首轮trace显示raw噪声/短跳与方向确认竞争，保护会提前结束；后两轮短反刹有助于停在目标附近但仍需稳定停点复测。
- 镜像+3µs一次：anchor=2124、raw anchor=2125、递增目标2125/2126/2128；峰值滤波位移6、raw位移11，fine_exit=5，轨迹记录到反向制动，最大输出330‰。动作后读数仍偏移，不能视作稳定到位。四轮VDD范围约3125–3160mV，未见足以拟合补偿的成对重复关系。
- 单次读取保存于`posttest_snapshot.json`、`repeat_after_reset_snapshot.json`、`repeat3_snapshot.json`和`plus3_snapshot.json`。结论仍为R01未通过：控制器确有双向动作与ADC响应，但目标仅约4–5 count时raw/filtered判定、保护与停后变化互相影响，重复精度不足。下一步应先离线核对四轨迹中的raw guard触发时刻、counterdrive有效窗口及停后ADC变化，再提出单一可证伪的修订并用受控复位重复验证；不增加步长、不触碰端点。
- **B28离板候选（尚未下载）**：四轮中B27第一次−3µs的生产锚点raw=2150，而微步轨迹首帧raw=2145，差5 count，足以接近8-count raw guard；另三轮anchor与首帧差约1 count。当前启动锚点各取单次raw样本，因此增加只用于TSSOP20 R01诊断的三点raw滚动中值，分别供生产诊断anchor和微步anchor使用；方向门槛、8-count保护、动作强度与时限不变。新增`R01RawMedian3`回归，C99 19/19通过，Ubuntu构建通过，BIN SHA256见`build/releases/V10.6_R01_B28_MEDIAN_RAW_ANCHOR_20261201/manifest.json`。当前板仍为B27；候选待受限−3µs验证，不能称为已修复。
- **B28实板结果**：under-reset下载后整片SHA256=`eca171f6d226fcdc4133c9730d1c3516f66d269014b39fb65b26fe00eb3106d8`；19,980B应用逐字节匹配，BIN SHA256=`9370e7e1c8b2f6dc31d02bbd50e75c73e6b67b373a7cdd943ee55de3f6584820`，应用尾部之后及最后384B均与下载前一致。第一次−3µs目标约−5 ADC，raw峰位移10、滤波峰5，fine_exit=5；第二次同条件目标约−5，raw峰13、滤波峰5，fine_exit=5。两次均未触发raw guard lock，且后一次trace滤波反馈到目标；但第一轮trace末点残差约4 ADC，第二轮峰值raw偏移大，动作后低频读数仍有变化。运行时VDD约3110–3158mV（首轮）、3129–3147mV（复测）；不足以支持补偿拟合。两次轨迹分别为`firmware/evidence/r01_b28_median_anchor_20261201/minus3_snapshot.json`和`minus3_repeat2_snapshot.json`。当前板B28、核心Running、active=0、duty=0。中值锚点减少了B27的提前raw guard现象，但R01仍未通过。
- **B28轨迹中的VDD关联复核**：按同一帧raw ADC与VDD估值计算，首轮全轨迹Pearson r约+0.007、仅coast样本约−0.115；第二轮全轨迹约−0.558、coast样本约−0.617。相关方向/幅度不一致，且每轮样本少、VDD估值有台阶更新，动作和VDD又同时变化；这只能作为同步观测线索，不能据此声称VDD是raw变化原因或启用补偿。继续保持raw/VDD逐帧并列记录。
- **B28直接步进对照**：累计−3µs（1µs逐级到−3）两轮目标约−5 count，轨迹filtered峰位移5、raw峰10/13；直接−3µs一次目标约−5，filtered峰位移8、raw峰15，显示更大超调；直接+3µs一次filtered峰位移1、raw峰5，没有确认到动作。因起始位置不同，这不是严格同起点等效试验，但已足以说明现有响应表现路径依赖，累计与单步等效要求未通过。相应轨迹在`direct_minus3_snapshot.json`、`direct_plus3_snapshot.json`。
- **读数口径修正**：测试结束后应用主循环只继续更新ADC滤波器，不再更新冻结的`ServoStatus.feedback_adc`。读取工具已改为`filtered_feedback_min_max`读取实时`s_filtered`，另列`control_status_feedback_min_max`状态快照。直接+3µs后实时`s_filtered`=2119–2120，raw=2117–2120，而status快照仍2103；因此不再把status旧值误报成停后位置变化。实时后读记录为`direct_plus3_postread.json`和`direct_plus3_post_action_summary.json`。当前B28仍active=0、duty=0。
- **B28下一步**：离线对齐两轮raw峰、filtered prebrake、反向输出与停后raw变化；继续沿用8-count保护、≤350‰/45ms边界，不扩大步长。之后复测正向重复性，再比较1µs×3累计和单次3µs的停点一致性。B28属于诊断候选，不把本轮结果推广为产品参数。
- **B29实板直接−3µs（轨迹被发现截短）**：B29读回整片SHA256=`061bacb6120f65b291bd154d8e6061aba95bf896b92f53dae5212253091705ba`；19,980B应用与BIN SHA256=`154447a11b6eb090f98217cd7d09bc136e9444bd95d4ccb43f26b47de5b6170e`匹配，保留区一致。直接−3µs单步的telemetry显示filtered最大位移3、raw最大位移13、fine_exit=5、active=0/duty=0；但B29轨迹只有8帧，且起点为命令改变后40ms（elapsed=290而命令在250ms改变），漏掉此前动作，因此不能据此判定动作全过程。证据`firmware/evidence/r01_b29_direct_trace_20261201/direct_minus3_snapshot.json`。
- **B30离板采集修订（待上板）**：只把轨迹记录起点从elapsed=290ms提前到250ms，以46×5记录覆盖完整45ms动作窗；控制逻辑不变。C99 19/19、Python语法检查、Ubuntu构建通过；BIN SHA256见`build/releases/V10.6_R01_B30_TRACE_FROM_COMMAND_20261201/manifest.json`。当前板仍B29；需用B30重抓直接−3µs轨迹，不能把B29截短轨迹外推。
- **B30实板完整路径轨迹**：2MHz under-reset下载；整片SHA256=`dff1569fab9ed2451620b9ee02c232998599fb8da6d4e6faae0997520ae6a518`，19,972B应用匹配BIN SHA256=`cdac2157f781f9d6e1cc0e39ffa68ea50171d9da53ceb69d8331ece0daa09fd9`，最终384B保留区一致。第一次直接−3µs：anchor/目标约2104→2099，trace34帧，filtered峰位移3、raw峰11，fine_exit=5，PA IDR/tick mismatch=0。复位后第二次相同直接−3µs：anchor/目标约2102→2097，trace46帧，filtered峰仅1、raw峰4，fine_exit=2超时，实际未确认位移；正反向桥tick为reverse371/forward0。镜像直接+3µs一次：anchor/目标约2099→2103，trace46帧，filtered峰5、raw峰10，fine_exit=5，记录到反向制动；bridge tick reverse76/forward318、mismatch=0。所有动作结束active=0、duty=0。证据位于`firmware/evidence/r01_b30_command_start_trace_20261201/`。
- **R01结论更新**：完整trace揭示直接−3µs同方向重复两轮结果一轮动约3、一轮45ms无可确认位移；镜像+3µs一轮到目标附近。B28累加−3µs两轮均有目标附近滤波响应，但同起点严格AB与机械角度仍未测。方向输出链路和ADC响应已被多轮软件/焊盘寄存器证据支持，R01因重复性、路径等效、停点精度未通过。当前板B30、核心Running、active=0、duty=0；不再扩大驱动，先对照完整轨迹找方向/位置差异，再定下一项受限校准。
- **B31候选（尚未下载）**：B30相同直接−3µs有一轮raw仅4/filtered1 count、45ms超时。保留5ms/330‰起步、8-count guard、45ms硬截止和4ms/4ms脉冲；仅在首个5ms起步及4ms coast后仍没有方向一致raw运动确认时，加一次1ms/330‰短kick，然后coast，再进入原有间歇逼近。该增量限制了额外能量，只针对未脱离样本；C99 20/20、Ubuntu构建通过。BIN SHA256见`build/releases/V10.6_R01_B31_ADAPTIVE_KICK_20261201/manifest.json`。当前板仍B30，待同条件直接−3µs验证。

- **B31实测补记**：under-reset下载后板上两次直接−3µs，锚点分别2086和2076；两次filtered峰值位移均为−2 count，raw峰分别5和7 count，均`fine_exit=5`，动作结束active=0、duty=0、未锁止。B31 +3µs坡道动作记录峰值filtered+7/raw+14，但旧窗口只覆盖前段，不能据它评价完整制动。B31说明追加1ms kick没有让反向直接步进稳定达到约−5-count映射目标；控制变化未通过重复性验收。三份快照在`firmware/evidence/r01_b31_adaptive_kick_20261201/`。

- **B32采集窗口与下载核验**：控制逻辑未改，仅把坡道轨迹起点设为命令最终档290ms，覆盖最终3µs动作；直接阶跃仍从250ms记录。主机C99回归20/20，Ubuntu构建通过，BIN 20,000B SHA256=`7d04dca263a89764820aaed4d0f1ec23ecf946fbf89c996e2df311d9e6d2ddea`。B31下载前整片SHA256=`a19aac24b2ce254222ee0d54b2104ab1e4c6b41059098c0cab78d49f00672e71`；2MHz under-reset下载B32后整片SHA256=`898bc5b2970d7ccf3e2d5fe87744013ddd013965d333f67acdc43125230493ff`，应用逐字节匹配BIN，尾384B保持，核心Running。
- **B32同板动作对照**：+3µs三档坡道一次的anchor=2083、target=2087，动作中filtered峰+5/raw峰+10；复测anchor=2074、target=2078，动作中filtered峰+7/raw峰+14，最终动作遥测+7，fine_exit=5。之后约7.3秒只读样本仍显示live filtered=2088、raw=2087–2090（相对anchor分别+14、+13至+16），VDD仅3141–3145mV，active=0/duty=0、无锁止。这表明单次动作结束后的静态位置仍继续偏离动作期记录；由于未在动作后立即连续采样，不能把整段差值都归为惯性滑行，但停点精度明确不合格。
- −3µs三档坡道一次：anchor=2088、mapped target=2083，filtered峰值位移1、raw峰3，`fine_exit=2`（45ms超时），未锁止。随后同板直接−3µs一次：新anchor=2074，动作中filtered净位移−3、raw净位移−4，峰值filtered3/raw6，`fine_exit=5`；结束后8个低频样本filtered=2071–2073、raw=2071–2074，active=0、duty=0、VDD 3125–3152mV。直接步进能响应而坡道反向未响应，证实当前微步结果依赖输入路径/起始状态，不能以方向链路正常替代重复性验收。快照见`firmware/evidence/r01_b32_full_ramp_trace_20261201/`。
- **结论与当前状态**：R01仍未通过。正向坡道出现目标+4后动作中+5至+7、后读最高约+14；反向坡道无位移超时，而同板直接反向步进达到−3。下一步先对齐B32完整轨迹的起步脉冲、raw确认、滤波确认、反刹与动作后反馈，重点解决坡道方向差异和one-shot后停点漂移；保持8-count动作保护、≤350‰、45ms限制，不扩大步长、不碰端点。板留在B32，核心Running、active=0、duty=0。

- **B33候选（离板通过，待一次正向验证）**：B32在相同微步距离下显示方向差异：正ADC方向+3µs坡道反向制动后停后读数仍较锚点偏+14；反ADC方向直接−3µs停在−3滤波/−4 raw，反向坡道未脱离。只将≤8-count的正ADC方向反刹窗从2ms加至3ms；反向、较大行程、起步脉冲、350‰峰值、8-count guard与45ms截止不变。新增方向时长回归，C99 `-Wall -Wextra -Werror` 20/20通过，Ubuntu构建通过；BIN 20,028B SHA256=`91922d290fad9f89fa29ddf88220e14fd795b0811068c5a9da7084ca180c9112`，归档`build/releases/V10.6_R01_B33_POSITIVE_BRAKE_1MS_20261201/`。当前板仍B32、active=0、duty=0；只安排一次中段+3µs验证，检查动作期及停后位移是否回到映射目标附近。

- **B33下载与读回**：下载前B32整片SHA256=`898bc5b2970d7ccf3e2d5fe87744013ddd013965d333f67acdc43125230493ff`。2MHz under-reset写入B33后整片SHA256=`8c78b7dde782e1a2cf6154ac28e3f4def4f5193aa20a8d1abf54424053fa8e10`；20,028B应用逐字节匹配BIN，尾384B与下载前一致，核心Running。动作前5帧只读：filtered约2088、raw 2085–2089、VDD 3131–3141mV，active=0、duty=0。
- **B33正向验证**：首次+3µs三档坡道anchor=2088、target=2092；动作中filtered峰+5、raw峰+12，fine_exit=5；停后8帧filtered=2093–2094（+5/+6），raw=2091–2095，VDD=3131–3147mV。随后直接+3µs，anchor=2094、target=2098，动作中filtered峰+3、raw峰+8；停后filtered=2100–2101（+6/+7）、raw=2098–2102，VDD=3129–3147mV。再做+3坡道复测，anchor=2093、target=2097，动作峰filtered+4/raw+8；停后6帧filtered=2100–2101（+7/+8）、raw=2101–2107，VDD=3129–3141mV。三轮均fine_exit=5，未锁止，动作结束active=0、duty=0。与B32停后+14相比，增加1ms正向微步反刹后两次坡道最终偏差缩至+1…+4 ADC，但复测间仍相差约2–3 count。
- **B33反向回程验证**：从约2100 ADC位置做两次−3µs坡道，mapped target约−5 count。第一轮动作中filtered最大位移1/raw峰6，停后filtered=2093–2094，即−6/−7；第二轮anchor=2101，动作中filtered最大位移2/raw峰7，停后filtered=2093–2096，即−5…−8。两轮fine_exit=5、未锁止、active=0、duty=0，VDD约3129–3145mV。此前B32在另一位置出现−3µs坡道45ms未起步，说明位置/路径依赖尚未消除。所有快照和停后摘要在`firmware/evidence/r01_b33_positive_brake_20261201/`。
- **B33结论及当前板况**：正反向命令均产生方向一致的反馈变化；正向小行程多1ms反刹显著降低B32观察到的停后偏移，反向保持2ms也在本次两轮达到目标附近。但正向重复停点仍差约2–3 ADC，反向有0–3 ADC过冲；三种输入路径不是同起点严格AB，实体角度精度和1µs逐步累计/直接3µs等效仍未验。R01未通过。当前板B33，整片SHA256=`8c78b7dde782e1a2cf6154ac28e3f4def4f5193aa20a8d1abf54424053fa8e10`，核心Running、active=0、duty=0。下一步先离线对齐B33完整动作轨迹的raw确认、反刹起点、反刹窗和停后读数；不再盲目增加脉冲/刹车时长，端点仍留最后。

- **B33时序离线核对**：正向坡道三轮首个反向制动输出出现时，filtered相对锚点约+2 ADC，之后动作末帧约+2…+4，低频停后分别到+5…+8；负向两轮开始正向反刹时filtered约−1，停后到−5…−8。逐毫秒raw有±数count跳变，现有轨迹未标注该行是否为新的ADC采样批次，因此无法可靠地区分“真实速度已建立”与同一批raw被重复读取，也不能用每行差分拟合制动距离。
- **B34离板采集修订（不改控制）**：在微步轨迹elapsed字段中保留低8位动作时间，并把raw ADC样本tick低8位打包到高8位；动作窗短于256ms，可据相邻行准确标记新鲜raw批次而不增加RAM或改变控制。C99回归20/20、Python语法检查、Ubuntu构建通过；BIN 20,044B SHA256=`4fdde49ab0a9c26f401354ae0b3ab9a2aa90c4b9bc5a6f1cd745fffa2c199df6`，归档`build/releases/V10.6_R01_B34_RAW_SAMPLE_TRACE_20261201/`。当前板仍B33、active=0、duty=0；待under-reset下载后仅抓一轮+3µs坡道，分析raw确认、反刹起点和停后漂移对应的真实采样批次。
- **B34实板时序证据**：B33下载前整片SHA256=`8c78b7dde782e1a2cf6154ac28e3f4def4f5193aa20a8d1abf54424053fa8e10`；B34 under-reset下载后整片SHA256=`4c98956267ef2e84354833b35750d5e33b16ea45ee39a1966f623443eb0e70a4`，20,044B应用匹配BIN、尾384B保持、核心Running。一次+3µs坡道anchor=2095、target=2099；row0打包的raw sample tick每毫秒递增，证实本轮raw样本新鲜且不是重复读取。elapsed=38ms raw位移已+5；elapsed=41ms raw+7、filtered+2；反向−320‰ PWM到elapsed=42ms才出现。源码核对表明prebrake时2ms反向等待调用`HBridge_Brake()`，而该函数当前实现就是`HBridge_Coast()`；即目标+4附近判定后，机构还要经历2ms无驱动滑行才有反向输出。停后6帧filtered=2103–2104（相对anchor+8/+9），raw=2103–2105（+8…+10），VDD=3129–3147mV。证据`firmware/evidence/r01_b34_raw_sample_trace_20261201/`。这是目前最明确的正向微步停点误差来源。
- **B35候选（待下载）**：只把显式R01诊断换向空档由2ms减到1ms；保持正向微步反刹3ms、反向微步反刹2ms、起步/逼近脉冲、350‰峰值、8-count保护和45ms截止不变。该1ms仍保留换向间隔，不改H桥硬件PWM或产品默认参数。先完成同条件+3µs坡道单轮，比较reverse PWM首个tick、raw/filtered峰和停后值，再决定是否保留。当前板B34，active=0、duty=0。
- **B35实板结果**：under-reset下载后，20,044B应用逐字节匹配B35 BIN（SHA256=`57b90e29851d182b2499bd48c69bea7eee4e5f8c3a9b749127280dc87b5affce`），20,480B整片读回SHA256=`e464956698f70a2a16ee95705fbd92402367cb6aedce4e1983c0fb6050491005`，末384B与下载前一致，核心Running。仅执行一次+3µs坡道：anchor=2103、target=2107；反向−320‰输出于trace elapsed=21ms首次出现，较B34的42ms提前；动作trace filtered峰+4、raw峰+14，结束时快照filtered=2107（+4）、raw位移+7。停后连续8次live读取filtered=2116（相对anchor +13），raw=2114–2119，VDD=3131–3147mV，active=0、duty=0。缩短换向空档没有改善停点，停后偏差反而大于B34的+8/+9；故B35参数不保留。证据`firmware/evidence/r01_b35_reverse_gap_20261201/`。当前板B35，核心Running且coast。
- **B35对照后的控制判断**：轨迹中正向PWM与反向PWM之间存在无驱动段；源码的`HBridge_Brake()`实际等于`HBridge_Coast()`，所以缩短pause只是提前启动反向PWM，无法消除机械惯性。B35停后偏差增加，不能据单轮断定反刹窗口本身的最优值。下一轮将恢复2ms pause，只将正向≤8-count微步counterdrive由3ms增至4ms，作为单变量诊断；但B35停点相对1500映射目标已偏约13 ADC，超过本诊断8-count适用范围，先只做离板构建/回归并保存板况，不在当前偏置下arm新动作。需在回到有效中心误差≤8 count的条件后再做单轮对照；不得通过更大脉宽跳过此门槛。
- **B36实板验证**：恢复2ms换向pause，正向≤8-count微步counterdrive为4ms，反向仍2ms。under-reset下载后整片SHA256=`714e004da189ac1a11f93799a41be5be720df926cbf8c16ddcc1b790e0ade11d`，20,044B应用匹配BIN SHA256=`2f15b52ebe550df1f3cdbb531427b8399018997014dbabc26349d1ab7e5d1bb2`，尾384B保持、核心Running。两次+3µs坡道：anchor分别2117/2119，target分别+4；两轮动作期filtered峰均+4、raw峰均+7、fine_exit=5；停后8帧分别为+2…+3及+4 ADC，active=0、duty=0。正向微步停点重复性显著改善，但仍需反向对照及同起点累计/直接路径等效。
- **B36反向快速 coast 轨迹**：为修复旧SWD全量快照约1.8秒延迟，新加`tools/read_r01_symbols_swd.py --watch-r01-ms`，在一次+/-3µs坡道期间以约28–30ms间隔读取连续RAM块中的tick、raw、filtered、target、duty和active；该模式只读、不暂停核心。一次−3µs坡道在约324ms时active转为0，退出帧filtered约−4 ADC、目标约−6；H桥duty=0后约0.5秒，filtered继续下降至约−12…−13 count并稳定，raw约−12…−14。旧完整snapshot在测试后近2秒才开始，之前只报告累积结果，没能分开动作期和coast后滑行。证据`firmware/evidence/r01_b36_counterdrive4_20261201/minus3_fast_watch.jsonl`。这确认剩余主要偏差是负向动作结束后的惯性滑行。
- **B37离板候选**：保留正向4ms（B36两次+3已复现改善）；只将负向≤8-count微步counterdrive由2ms增至3ms，以对冲B36快速轨迹确认的coast后负向滑行。2ms换向pause、350‰峰值、8-count位置保护、45ms硬截止及所有大行程参数不变。C99主机回归20/20，Ubuntu构建通过；BIN 20,044B SHA256=`ec2fd92c8d2d7a8940296a1d96afd3fb5b6d69c2cbbe76c24131aa56e6a531b0`，归档`build/releases/V10.6_R01_B37_BIDIRECTIONAL_MICRO_BRAKE_20261201/`。
- **B37下载和双轮负向快速监测**：2MHz under-reset下载；整片SHA256=`d09456a76994839f5aacd6430472c037a3c5ecc27fd467107ec3c5d8cb29df9d`，20,044B应用匹配BIN，尾384B保持，核心Running。新增读取器以约28–30ms间隔采样tick/raw/filtered/target/duty/active，不暂停核心。两次−3µs坡道anchor分别2090、2089，mapped target分别2086、2085；动作active结束时filtered分别2090、2089。首轮约2秒后live filtered仍约2089（比target高3）；第二轮在后续约4–5秒读取中稳定到2085（等于target），raw约2083–2085，active=0、duty=0。第二轮动作期filtered最大位移仅1 count、raw峰11，说明raw/滤波时序和负向动作强度仍不充分一致。相比B36负向的coast后约−13 ADC偏移，B37减少了过冲；但首轮残差、数秒settle和跨位置重复性仍未解决，**R01未通过**。证据`firmware/evidence/r01_b37_negative_brake3_20261201/`；当前板B37、核心Running、active=0、duty=0。
- **B37同区域正向回程**：负向点动作后复位同一B37镜像，做+3µs坡道。anchor=2085、target=2090；动作active结束约317ms时filtered=2091，duty=0。快速监视后续3秒及8帧低速复读均稳定raw=2091–2094、filtered=2092，较target高2 ADC，active=0、duty=0。正向运动响应明确，但与负向目标相比有约2-count停点差，显示同区域双向小步仍有方向不对称。对应`plus3_return_fast_watch.jsonl`、`plus3_return_quiet_read.jsonl`。**R01仍未通过**：角度标定、同起点重复精度、累计1µs与直接3µs路径等效及失联保护未验；当前板B37核心Running，active=0、duty=0。
- **B37负向复测后的再次回程**：确认动作标志归零、duty=0后，在同一板上再执行一次受限−3µs坡道。anchor=2093，目标序列2091→2090→2088；快速监视期间有11帧active，动作占空峰值为−220‰，结束后active=0。结束阶段raw/filtered主要落在2088–2094；有一次raw孤立跳到2165而filtered仅到2098，属于未被滤波确认的瞬态样本，不计为真实位移。后续静止8帧raw=2088–2089、filtered=2088–2089，稳定在目标0–1 ADC内；软件记录的最大filtered锚点位移2 count、raw位移4 count。相较此前B37负向的慢响应，本轮命中目标；但这不单独证明实体角度精度或跨轮可重复性。当前仍B37、核心Running、active=0、duty=0。证据`firmware/evidence/r01_b37_negative_brake3_20261201/minus3_cycle2_fast_watch.jsonl`、`minus3_cycle2_snapshot.json`、`minus3_cycle2_quiet.jsonl`。**R01仍未通过**；下一步应利用这组瞬态样本对照原始ADC采样批次，完成多次同起点双向重复性与累计路径等效核对，不扩大行程。
- **R01验收判据收敛（用户确认，2026-12-01）**：小步1–3µs只要求确认有运动，不要求逐步精确命中固定角度/ADC增量；主要等效性比较改为同一起点、同方向下累计100µs与单次100µs的最终角度/位置变化。停点稳定滤波误差0–1 ADC可接受；孤立raw尖峰按异常样本过滤，不单独判失败。B37最新0–1 ADC结果满足停点精度示例，小步运动历史证据已有，但累计100µs与直接100µs尚无同板对照，失联保护验收也需对照需求记录确认，因此当前不宣称R01整体通过。经审查，现有B37 ±3µs专用单次诊断入口不能执行100µs两路对照；下一步先准备受限生产路径对照，不再为每个小步追逐ADC精确值，也不触及端点。

- **2026-12-01 累计100µs测试诊断修正**：首个R01 staircase候选只走到+5µs便退出。定位为微步生产控制的“45ms未确认运动”安全退出；第二版仅修正该分支后，又在+35µs处因“微步完成反刹即关闭整轮one-shot”退出。两次动作均在150‰输出上限、240 ADC硬限内，未触发位移锁；首轮无显著位移，第二轮反馈最大约+43 ADC。R3诊断固件只对显式arm的staircase改变行为：单段超时/完成后coast，继续累计，整轮由回中、总超时或240-count保护结束；生产默认路径不变。另修正Ubuntu builder中`--production-loop-r01-test`与`--r01-explicit-arm`互斥校验错误。R3构建成功，BIN 19,920B SHA256=`c50e79b5d5eb3bdca5860ec07deaab9c222d6881d24674ab3c5aba42184fa370`。
- **R01累计100µs同板轨迹（R3）**：2MHz under-reset下载后实测内部输入从1500逐级每20ms增加1µs，达到1600µs，保持800ms，再回1500；stage=100、result=3（测试回中完成）、active=0，核心Running。起始anchor=2131；累计过程中最大滤波位移135 ADC、最大raw位移195 ADC，未触及240-count界限，最大软件duty=150‰。回中后软件反馈状态在8帧中保持相对anchor约+6 ADC，raw最终差值+2；raw峰195、filtered峰值位移135，不能把峰值raw直接认作孤立噪声。VDD 3139–3145mV。此次确认“累计命令能完整执行并回中”，但最终残差+6不满足0–1 ADC标准。证据`firmware/evidence/r01_100us_path_compare_20261201/cumulative100_r3_watch.jsonl`、`cumulative100_r3_snapshot.json`、`cumulative100_r3_settle.json`。
- **直接100µs对照（R2/R3）**：R2全符号快照从锚点2100输入一次1500→1600µs；最大滤波位移170 ADC，最终feedback=2268、target=2244、error=−24 ADC，状态仍为DRIVE。R3把固定保持时间延到4s，但当时快速读取器按`uwTick`地址硬编码偏移读取连续RAM；LTO/链接布局会改变全局变量位置，因此该轮快速读取中的raw/filter/status数值作废，不能声称4秒后仍有−23 ADC误差。已把快速读取器改为按ELF符号地址分别读取。R2有效证据已足以表明单次路径在1.8s切断时尚未稳定；R3无有效终点ADC快照，不作等效比较。累计与单次路径的有效同条件等效性仍未通过。
- **反向恢复动作复核**：直接R3结束后，显式请求反向100µs，软件记录PA1/PA2反向PWM约46,960个高电平tick；滤波反馈最大变化5 ADC，raw瞬时跨度36 ADC，随后反馈仍约2257–2258，未确认恢复位移。该结果与此前R2负向100µs可回移的轨迹不一致。当前板为R3直接路径诊断镜像，完整读回20,480B SHA256=`c29a126b638196d19627fbdf6516bee66f118844b10e64d66cf063b4141825b1`；应用19,996B逐字节匹配BIN（SHA256=`b441e06e39c5411c981f6054b37358ae84426f090c8a79f95d85ae56b7585733`），尾384B与下载前相同，核心Running，测试active=0、H桥实际duty=0。此异常说明目前不能继续假定“已请求反向PWM就等于机构确实反向运动”；先核对软件GPIO/定时器映射和ADC真实采样/滤波路径，厘清原因后再做下一次受限动作。当前R01仍未通过。证据目录`firmware/evidence/r01_100us_path_compare_20261201/`及`build/board_readback/20261201_r01_direct_r3_posttest/`。
- **离板复核和当前板况**：Ubuntu R4 cumulative候选BIN 19,920B SHA256=`c50e79b5d5eb3bdca5860ec07deaab9c222d6881d24674ab3c5aba42184fa370`；direct候选BIN 20,036B SHA256=`3796f63ce7bed4f1f62835832468e3f252edc6ebb01b6258012f5db5ea15f6ef`，均构建通过、未下载。R01 PWM输入捕获主机回归四个pin profile各147/147通过；LCDM源映射/小步HOLD抽取回归28/28通过。检查器原先未匹配新增的`!motion_phase_override`保护条件，已同步更新，不改固件逻辑。旧快速读取器把`uwTick`后的连续RAM当作固定结构，LTO下字段偏移不稳定；新读取器改按ELF符号地址读取。当前板仍是direct R3测试镜像，核心Running、active=0、HBridge实际duty=0；4帧只读稳定采集raw=2257–2258、filtered=2257–2258、VDD=3131–3145mV。此前反向测试IDR pad计数PA1/PA2均匹配、mismatch=0，但这只是MCU脚状态，不是外部H桥端电压证据。负向运行约4.25s、150‰上限后滤波反馈最大变化5 ADC、未确认机构位移；在查明该次无随动原因前不继续加大或重复电机动作。证据同目录`current_coast_snapshot.json`、`pwm_capture_host.json/`和`r01_source_check_v2/`；当前镜像读回见`build/board_readback/20261201_r01_direct_r3_posttest/`。

## 2026-12-02 恢复后的只读核对与源码审查

- 当前仍为direct R3显式arm诊断镜像，整片SHA256与12月1日读回一致。8帧只读采样：核心Running、状态NO_SIGNAL（当前无外部PWM输入）、active=0、HBridge duty=0；raw 2264–2269、filtered 2265–2268、VDD 3192–3207mV。没有新的电机动作。
- 源码审查：大步目标最初误差>24 ADC时，fine-breakaway资格在命令边沿一次性置false，接近目标后不重新资格化；R2直接100µs终点误差24 ADC时close段计算输出约78‰。诊断输出限幅150‰又在堵转保护检查之后，参数默认stall threshold为500‰，所以显式诊断的限幅PWM未被该默认门槛覆盖。这说明测试模式需要独立的近目标摩擦补偿和基于一段时间内滤波位移的无进展停机；尚未证明这是反向测试失动的唯一根因。
- 下一步先完善上述测试专用控制/保护并做离板回归；与机构是否实际运动相关的观测仍待用户确认。确认之前不重复反向100µs，也不提高占空比。R01仍未通过。

## 2026-12-02 R5E近目标补偿候选（未下载）

- 离板把显式arm直达测试的近目标fine-kick重新资格化：命令开始时误差较大、原kick耗尽后，首次稳定进入死区外且不超过24 ADC的范围时，重新启动一次fine kick。只作用于R01 production-loop直达诊断；不作用于staircase、center-return或生产默认构建。目的是检查R2约24-count残差是否与近目标输出不足有关，不代表已确认根因。
- 尝试添加800ms滤波位移无进展锁止，但该实现使RAM多8B并造成Flash超限；已撤下，没有进入候选。当前候选仍依赖原有240-count位置锁、显式arm及1.8秒动作时限。诊断限幅150‰仍位于既有堵转门槛之后，此保护缺口未修。
- Ubuntu候选`V10.6_R01_100US_DIRECT_R5E_NEAR_KICK_20261202`构建通过，关闭TJC触摸接收以满足芯片Flash容量，LCD发送保留；BIN 19,108B，SHA256=`b29b92fc223de9a15bde6432142d60c920271eb8a50dae49cdb687d3bff4bacc`，ELF SHA256=`2d0d8ed3e8c06ee4d1b41400f405aa967161a6e724b9783925c80d0b4185ad43`。candidate有150‰最大占空、240-count位置锁、显式SWD arm和1.8秒直达时限。未下载、未实板验证。
- 离板回归：R01映射/锁存源抽取29/29通过；速度观察器回归20/20通过。后者不覆盖新近目标kick，尚无专门状态机测试。R5E构建成功后未做Flash/整片下载读回。当前板仍R3，core Running、active=0、duty=0。R01继续未通过。
- 构建过程曾因候选新增状态变量造成RAM超限8B；精简后仍超Flash 44B。关闭此显式arm/SWD测试不需要的TJC RX后，R5E链接通过。失败构建产物未用于下载。测试完成后如重新下载，需先核实板上机械位置和ADC反馈稳定，再执行同起点的直接/累计100µs对照；不得据GPIO pad计数判断机构运动。

## 2026-12-02 R5E至R9累计100µs实板核对

- R5E direct +100µs（起点2267 ADC，150‰）：最终滤波约2409、目标约2411，误差约−2；反向−100µs最终约2255、目标约2254，回到原起点约−12 ADC。相同候选+10µs未移动（滤波最大3、raw峰20），近目标fine-kick未解决小命令死区。数据来自本轮SWD汇总；桥计数只表示软件侧状态。
- R6累计100µs测试曾在端点保持后自动返回1500µs，因此不能与单次端点位置直接比较；回中停后约−8 ADC。为消除这一混淆，增加`SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT`和构建器`--r01-staircase-hold-endpoint`：确认到位后coast停在累计端点。R7/R8构建和板测验证该路径。
- R7累计+100µs，150‰、240-count保护、800ms端点保持：起点2246，终点滤波2311–2313，稳定位移+65 ADC，目标约+143 ADC；达到三次反馈确认后停机，剩余约78 ADC。R8保持相同方向、步进和限幅，将端点保持延至3s：起点2314，滤波变化−1 ADC、raw孤立峰值50 ADC、未确认运动；达到时限后coast。R7/R8动作存在明显重现差异，不能把软件桥tick视为物理波形或位移证据。
- R9后追加的只读快照核实：累计34,690个正向on-slot中，MCU GPIO IDR在每个slot都读到PA6=1、PB0=1，pad mismatch=0；按固件方向表，PA1/PA2也保持低。它把问题范围收窄到MCU逻辑状态之后，但仍不是示波器/电机端电气证据。
- 源码对比标签`v9.5-internal-pwm-stable`：当前R9仍使用同一H桥组合——正向PA6+PB0、反向PA1+PA2；20µs TIM16节拍的软件PWM，默认周期1000µs。R9 manifest启用TSSOP20调试引脚且未启用force-coast。对比未发现正反引脚组合或timer tick映射改变；这只能排除源码映射差异，不能代替实测焊盘波形。
- R9端点保持选项只影响显式arm阶梯诊断，不改变产品默认。R9的MCU IDR快照将问题缩到累计阶梯响应；随后R10已用受限正反向直达动作确认H桥可带动机构并产生方向一致的ADC变化。波形形状/电气质量仍可用示波器检查，但当前R01的主要未解项是累计微步路径与直达路径不等效。

## 2026-12-02 R10直达正反向100µs实测

- 用户指出可用受限正反转及ADC变化先验证H桥实动，不必先接示波器。R10在R9板况基础上构建并under-reset下载：显式单次100µs命令，最大150‰，滤波位置保护160 ADC，1.8s动作窗、5s总截止。BIN 19,108B SHA256=`8cf609c1134f707073e4ccd596d6786469f7e340ef13df012dfdf0863d7edf6b`；整片20,480B SHA256=`c39b6b98ddcc9a64261aaad972430e7b37a3e58669baef490fd3925ee4623362`，应用逐字节匹配、尾384B保持，核心Running。
- 正向+100µs（1500→1600）：起点raw约2315，目标约2475；raw峰2512（+197），滤波位移触及160-count保护，reason=1后停机。静置raw 2469–2471、滤波2469–2470，距目标约5 ADC。PWM软件最大150‰；正向输出时PA6/PB0的MCU IDR均读高，pad mismatch=0。保护停机后active=0、duty=0。
- 反向−100µs（从约2470起，目标1400）：raw/滤波最终约2313，滤波净位移−157 ADC、峰值−158，raw峰−171；未锁止，测试时限结束后active=0、duty=0。两方向结果与命令方向一致；正反往返起点约2315、终点约2313，净差−2 ADC。证据`firmware/evidence/r01_r10_direct_100_20261202/`。
- 结论：**受限直达正反转已确认能带动机构并产生方向一致的ADC反馈，不需要示波器来证明这项基本功能。**R01整体仍未通过。R10直达+100µs的稳定滤波位移约+155；R12累计+100µs稳定滤波位移约+96，但起点分别约2315和2287，且位置保护分别为160和220 ADC、测试时限不同，不能据此判定两种路径不等效。此前R9累计测试未确认明显反馈变化；跨次结果重现性也未建立。
- 诊断读取器复核发现：`tools/read_r01_symbols_swd.py`曾按固定`ServoStatus`字节偏移解码。R10/R12快照中的所谓`status_feedback`出现0/48，而`status_error`出现150、`status_duty`为1；这些分别符合错位读取到误差、实际占空及`input_valid`的特征，不能用来解释目标跟随。读取器现已按两种ARM enum宽度候选布局并结合输入、误差恒等式和实际duty做合理性评分，同时输出所选布局；旧trace字段需要按该错位理解，raw、filtered、独立`duty`、命令和stage字段仍可用。
- R11/R12对照也纠正了一个无效源码假设：先前改动的`lcdm_servo_loop_update_fast()`属于`SERVO_ENABLE_LCDM_RUNTIME_UI_TEST`分支，而R10/R11/R12构建未启用该分支，所以这项“1–2µs不重启相位”改动不可能解释板上结果；已撤销该无效差异。R11在160-count保护配置下触发自动回程，不能作为端点比较；R12改用220-count保护后累计输入达到1600µs并端点保持，稳定raw约2383–2386、filtered约2383–2385（相对起点约+96），结果码6，active=0、duty=0。R12整片SHA256=`72d023232388302c394feb50d9118cf24861e0d640ec9e52a51ac2b868e34f8d`；应用与BIN匹配、尾384B保持、核心Running。证据`firmware/evidence/r01_r10_direct_100_20261202/r11_cumulative_phasefix_fast_watch.jsonl`、`r12_cumulative_phasefix_guard220_fast_watch.jsonl`。
- 下一步：用修正后的状态解码器做同一机械起点、同一方向、同一保护/超时条件的累计100µs与单次100µs成对比较；记录每条路径的原始ADC、滤波ADC、VDD、真实控制目标、误差、signed duty及阶段。当前板为R12，raw约2383–2386、filtered约2383–2385、active=0、duty=0；本轮未继续驱动，也无需接示波器。

## 2026-12-02/03 R23受限反向回位复查

- **候选与下载**：R23沿用TSSOP20 LCDM显式arm直达诊断，反向命令上限150‰、位置保护220 ADC、总超时7秒、单次直接保持5秒；未自动动作。Ubuntu构建BIN 18,952B，SHA256=`127c7fafc6b09fa00cd68075fba03ee23379639ee25411527a74abc2f3be0fc`。2MHz under-reset下载后整片读回SHA256=`5b2c8c8a62ea54c9d28d75d01a62b8230324e152672e077af412b4b3b7b789a7`；20,480B读回中应用与BIN逐字节匹配，尾384B保持。板版本字符串仍为`P50 V10.6R13LCD`，核心Running。
- **动作记录**：起始raw/filtered约2408 ADC。依次显式arm −32、−50、−100µs，每轮最大控制请求均为反向−150‰，没有触发位置锁。三轮60Hz左右快照的raw合并范围2405–2410，filtered范围2404–2413；每轮结束active=0、duty=0。最后−100µs目标约2263 ADC、最后有效状态快照误差−144；raw仍约2408、filtered约2408。动作期间ADC没有可确认的同向位移。VDD全程约3162–3207mV；数据和完整帧保存在`build/releases/V10.6_R01_DIRECT_REPOSITION_GUARD220_D150_R23_20261202/watch*.jsonl`。
- **停后复核**：用户暂停后未再触发动作。DAPLink短暂不可见，随后恢复；整片读回hash仍与R23一致。只读3帧确认core Running、active=0、软件duty=0、raw=2403–2404、filtered=2404、VDD=3195–3207mV。位置较动作前仅约−4 ADC，故三轮动作均不计作有效机构运动。当前仍是R23诊断镜像，板安全静止。
- **判断边界与下一步**：R23只说明反向命令尚未得到可辨识反馈，不足以判定反向链路失败。R10曾在另一位置、另一候选的−100µs测试中实现约−157 ADC位移；R23此前移除了直达动作前的`Servo_Control_Init()`调用，因此曾把初始化差异列为假设。R24恢复该调用后反向−50µs仍无反馈，所以初始化差异本身未能解释反向结果。

## 2026-12-03 R24初始化对照与换向死区更正

- **R24源码/构建**：恢复R18直达诊断在显式arm前调用的`Servo_Control_Init()`；测试保护、限幅、位置锁、控制算法和产品默认路径不变。R24 Ubuntu构建通过，BIN 19,120B，SHA256=`d7a386f3a91818193e9447f42b70d8470326c278ffb79f6c5dacc6ce4abf0317`；2MHz under-reset下载后整片20,480B读回SHA256=`bb981ceaaa67c913d87fe84565ba1bab25dda477b922060445670c75d44e0aca`，应用逐字节匹配、尾384B保持、核心Running。下载后及每轮动作结束均确认active=0、duty=0。
- **R24反向−50µs**：从raw/filtered约2402–2403起步，反馈最大仅约±4 ADC；raw范围2400–2408、filtered 2401–2404，未确认反向运动。恢复`Servo_Control_Init()`未让这一轮反向响应出现，因此初始化差异不足以解释R23三轮无位移。
- **R24正向+50µs**：相同镜像、同150‰限幅下raw由约2402升至峰值2474，filtered峰约2472；停后raw/filtered约2469–2470，目标约2475、状态误差约+5，active=0、duty=0。正向这轮确认了约+67 ADC的反馈变化。
- **换向回程−50µs**：从+50µs已建立的正向位置约2469、目标约2397，控制器请求−150‰，但本轮raw/filtered仍约2466–2471/2467–2470。按用户指出的规格口径，这首先属于“反向消隙/死区尚未确认结束”，不能当作反向灵敏度失败，也不能据此判定H桥反向链路坏。此轮不计入1–3µs灵敏度数据。由于这段命令已横跨1550→1500µs且没有观察到反向运动，需把“消隙未结束”作为待验证状态，不能反推死区仍在规格3–8/6–12µs内。
- **测量规则修订**：S0100反向单步死区3–8µs、CYS-S3047死区6–12µs已在开发规格中列明。后续换向先单独记录命令输入差和消隙行程，只有出现连续、方向一致的滤波反馈后才重新置锚点、开始计灵敏度；累计100µs与单次100µs两组都从相同方向完成消隙后比较。raw孤立尖峰忽略。此次明确规则已写入`docs/servo_development_design_spec.md`。
- **当前板况与结论**：R24运行中，最近只读raw约2469–2471、filtered约2468–2469、VDD约3186–3199mV，active=0、duty=0。R24 BIN SHA256=`d7a386f3a91818193e9447f42b70d8470326c278ffb79f6c5dacc6ce4abf0317`；读回及+50/−50逐帧日志在该release与`build/board_readback/20261203_r24_init50_postflash/`。R01未通过：当前只确认这次正向运动，换向消隙未完成，故还没有开始有效的反向灵敏度测量。下一步按该规则从连续运动中换向，单独找到并记录消隙行程；确认开始反向运动后重置锚点，再采微步灵敏度；不扩大范围、不碰端点。

## 2026-12-03 R25–R30反向消隙与死区后灵敏度

- **R25换向消隙扫描**：1600µs锚点，−1µs/20ms至−12µs，末端保持500ms；限幅150‰、位置保护220 ADC、总超时7秒。BIN 18,964B SHA256=`6ebdd72de410077efdc7703d1752207ddea7926f2151e6dbc511829c9ace4aac`；under-reset下载后整片SHA256=`849da513f5c2429de7e8f9be357290a0fa3963e4d6e8b5feebca93dbde653e5a`，应用匹配、尾384B保持。最终stage12/result7；raw净−2、filtered净0、raw孤立峰16；结束active=0、duty=0。按死区规则只记“≤12µs未确认反向移动”，不记灵敏度失败。
- **R26B候选新增运动起点自动停**：三次新鲜滤波反馈出现方向一致≥1 ADC后coast。BIN 19,128B SHA256=`15973822bc2d4a008d3f923d8d06c3c982901dd1782a2532ec64cd71d5824765`；整片读回SHA256=`79b8b141aed047226e400b75bdf534452be2048d0191e2f21adaf87bcaab5444`，应用匹配、尾384B保持。1600µs锚点下stage3（1597µs）result8：raw相对基线−2、filtered−1、确认样本3；测试后active=0、duty=0。此为1-count边界候选，需要排除锚点偏差和静态噪声，不能直接当产品死区值。
- **R27假触发及修复**：R27改用1597µs锚点后，控制器启动时在首个PWM输出之前已有−1 filtered ADC锚点差，旧检测误报stage1/result8；读回active=0、duty=0，reverse tick未增加，确认不是机构运动。R28停止条件因此增加两项：先观察到非零H桥软件输出；反馈需连续3个新鲜滤波样本方向一致，且raw变化不得反向矛盾。该修正只用于显式arm诊断。
- **R28死区后反向运动候选**：1597µs锚点后每20ms减1µs、最多−12µs，3个确认样本后coast；150‰/220-count保护不变。BIN 19,164B SHA256=`d64452c66fcbe535d06a5948f9fa18196f9c2935216fd86d8ff8e26459327b5d`；整片SHA256=`e5ae543cba1b426b20ee8af2ed9b05f22ad249adb1490b4200e12139f2c103fb`，应用匹配、尾384B保持。stage7（约1590µs）出现raw净−5、filtered净−1且三次新鲜样本同向，reverse tick=316（6.32ms的20µs时间槽），之后active=0、duty=0。孤立raw峰33不作为行程；这一轮符合换向后首次运动候选，前7µs反向消隙行程单独记，不计灵敏度。
- **R29/R30死区后3µs连续微步**：以R28检测到运动的1590µs作为锚点，R29继续−1µs×3：BIN 19,164B SHA256=`1614dd63ba15b9dbd8760d32da3a0540c71953ff7ab476f97464df6ffbdc7a86`，整片SHA256=`5cb32315b10aff7c574c85c3393ff5cf7d513e78a7bbea6e7806a885837f4a62`，raw净−2、filtered−1、三次确认、reverse tick45；随后R30以1587µs继续同向−1µs×3：BIN 19,160B SHA256=`7ed3035723107dd3329b9e4b59cc67a72fd3ff0aa85c9fcf731ff632a10d7ce4`，整片SHA256=`c40fa500e1d4cb4201947c85511652dcef9e628568ad73c6d47982690fc27b17`，raw净−2、filtered−1、三次确认、reverse tick43。两版应用匹配且尾384B保持；每轮结束active=0、duty=0。R29/R30只支持“死区候选后再累计3µs可得到约1-count同向反馈”的初步灵敏度证据，1-count结果仍贴近噪声界，尚未通过重复性或等效验收。
- **当前板况**：R30运行中、core Running、active=0、duty=0；最近raw约2468–2470、filtered约2469、VDD约3186–3195mV。PA脚/电机端没有独立电气波形测量，本组测试仅以闭环状态与ADC反馈判断运动；未触碰端点。
- **下一步**：重复同方向死区后3µs动作，确认滤波位移可重复；再做同一位置、同方向下累计3×1µs与直接3µs对照。必须从已完成换向消隙的方向起点开始；过渡消隙量独立记录，不算灵敏度。随后再回到R01核心累计100µs与单次100µs等效测试。当前R01仍未通过。

## 2026-12-03 R30同镜像同方向复测

- 动作前只读确认：R30镜像核心Running、active=0、duty=0，raw=2471、filtered=2470、VDD=3186–3192mV；板仍为此前核对过的R30读回镜像，无重新下载。
- 用户确认换向时先有齿轮机构死区：本轮与R28/R29/R30的反向测试同方向，没有再次反向，故不计入死区行程。显式arm后从已编译锚点1587µs进入1584µs目标，最大软件限幅150‰，已有220-count保护；测试专用“3个新鲜滤波样本同向且已出现输出后自动coast”条件生效。
- 新增同镜像复测：raw锚点2468，stage3后raw净变化−2、滤波净变化−1，raw峰偏移4；软件反向PWM tick由此前累计43增至78（本次增量35），PWM脚状态寄存器无不一致。三个新鲜样本确认后active清零并coast；1.2秒观察余段均active=0、duty=0。停后raw=2468、filtered=2469、VDD=3188mV，核心Running。
- 该复测与R29、R30已有结果方向一致，补强“消隙后小步可引出微小反馈变化”的支持性证据；但滤波净变化仍只有1 count、接近噪声界，且输入路径仍是累计1µs阶梯，不等于单次3µs的对照，不判灵敏度通过。raw孤立变化不替代滤波确认。
- 当前板况仍R30，active=0、duty=0；软件桥计数只证明MCU侧控制状态，不代表测得电机端波形。证据：`firmware/evidence/r01_r30_same_image_repeat_20261203/summary.json`。下一步需做同方向、同起点的累计3×1µs与单次3µs比较；两者均须先处于已消隙状态。R01整体未通过。

## 2026-12-03 R31单次3µs重复与R32起步窗候选

- **R31构建及写板**：新增仅供显式arm 1–3µs直达灵敏度诊断的编译门槛，不改变产品默认路径。Ubuntu构建BIN 19,104B，SHA256=`7f3e7487ea276c9c4d67026df4b5b255a2334eccdafbf0e16f9aa493e2005247`。触摸RX关闭以适应Flash容量，LCD TX仍启用；最大占空150‰、动作100ms、位置保护220 ADC、锚点1587µs。under-reset写入前完整备份R30 hash=`c40fa500e1d4cb4201947c85511652dcef9e628568ad73c6d47982690fc27b17`；写后整片SHA256=`028055f4b3660c26be184d9dfe016de29425331a160d238948fc90618a17f848`，应用与BIN匹配、尾384B与备份一致、核心Running。触摸RX开启的首轮构建因Flash超36B失败，没有生成镜像、未下载；关闭触摸RX后构建通过。
- **R31同方向单次−3µs两次**：每次显式arm后先以1587µs锚定当前位置，再在100ms内切至1584µs；没有反向动作，故不引入机械换向死区。两轮均出现22个非零反向PWM控制样本、峰值−150‰；第一轮滤波范围2467–2469、相对锚点最大2 ADC，raw最大5；第二轮滤波范围2467–2468、滤波最大1 ADC，raw最大6。两轮微步阶段均以`fine_exit=2`超时结束，未确认方向一致位移；结束active=0、duty=0。raw尖峰未被持续滤波响应支持，不计作真实位移；单次3µs未通过运动确认。
- **R32候选（已构建、未下载）**：只将显式arm 1–3µs直达诊断的breakaway起步窗由45ms延至60ms，并把该诊断命令窗由100ms延至150ms；最大150‰及220-count位移保护不变，产品路径仍保留45ms。Ubuntu构建通过，BIN 19,104B SHA256=`c5009afdc8b59e034a517b2c21ad7b0db56e301534e7e707e9404987c1eb4ada`。当前板仍R31，核心Running、active=0、duty=0。该候选只用于确认同方向时增加15ms受限起步能量能否建立连续反馈；若无运动证据，不再盲目加大。
- 镜像、配置及重复测试摘要见`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`。R01未通过；下一步先备份R31并核对后，在同方向测试R32一次，不做端点动作。

## 2026-12-03 R32延长起步窗结果与R33小幅度扫描候选

- **R32下载核验**：R31下载前整片SHA256=`028055f4b3660c26be184d9dfe016de29425331a160d238948fc90618a17f848`；R32 under-reset下载后整片SHA256=`4ac71c9fd2bc21d05c6ce2b7417d4a19a1e5e0c9534dffac86a5163320397d4e`，19,104B应用与BIN逐字节匹配、尾384B与R31备份一致，核心Running。复位后只读raw约2466–2470、filtered约2467、VDD 3182–3192mV，active=0、duty=0。
- **R32同方向−3µs**：锚点1587µs→1584µs，breakaway窗60ms、动作窗150ms、峰值−150‰，位移保护220 ADC。输出30个非零控制样本；滤波范围2467–2468、相对锚点最大1 ADC，raw最大5 ADC；`fine_exit=2`，未确认连续同向反馈，最后active=0、duty=0，VDD约3188mV。比R31增加15ms没有建立可确认运动；本轮同方向未换向，不能归因于机构反向死区。
- **R33候选（已构建、未下载）**：按“逐渐增加输入幅度找起步点”仅把单次负向输入从3µs增至5µs；breakaway仍60ms、动作窗150ms、峰值150‰、位置保护220 ADC、锚点1587µs均不变。构建允许1–7µs仅用于显式arm特性量测，产品路径未改。Ubuntu构建BIN 19,104B SHA256=`885cef887eb66ce54ded65d7b4d4043791746271d8f762d000110635017679ea`。当前板仍R32，core Running、active=0、duty=0；下一步同向单次−5µs确认反馈是否超过噪声界，不做换向和端点动作。
- R32/R33摘要合并在`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`。R01仍未通过；单次−3µs响应未确认，累计路径只属近噪声边界候选。

## 2026-12-03 R33单次−5µs与R34小幅增扭候选

- **R33下载/测试**：R32下载前整片SHA256=`4ac71c9fd2bc21d05c6ce2b7417d4a19a1e5e0c9534dffac86a5163320397d4e`。R33 under-reset下载后整片SHA256=`8a92bca2922c818d8344ad6abb0283bc3e1f44b6109b0a82a2086e7586f9f3b4`，19,104B应用匹配BIN、尾384B保持、核心Running。显式arm单次−5µs，150‰限幅、60ms breakaway、150ms动作窗、220-count保护；30个非零PWM控制样本，滤波范围2467–2469、相对锚点最大1 ADC，raw最大5 ADC，`fine_exit=2`未确认运动，动作结束active=0、duty=0。没有发生换向。
- **R34候选（已构建、未下载）**：R33在5µs输入与60ms起步窗下仍没有滤波确认。R34只把这一专用诊断的占空上限从150‰增加到160‰（小幅+10‰），5µs输入、60ms起步、150ms动作窗和220-count保护不变；不改变产品默认。Ubuntu构建通过，BIN 19,104B SHA256=`0f8d45ac1267e0b6ba8f7491dd9354b9757ab304cf7002bbec4d2ceceed37207`。当前板仍R33，active=0、duty=0；下一步备份后同方向测一次，验证反馈是否建立，若未建立则停止增大并复查诊断起步/反馈逻辑。

## 2026-12-03 R34占空微增结果与R35候选

- **R34实板结果**：R33下载前整片SHA256=`8a92bca2922c818d8344ad6abb0283bc3e1f44b6109b0a82a2086e7586f9f3b4`；R34 under-reset写后整片SHA256=`bd4016c7be5a5cde712f127d9986f749efc8a3d0501bc674ba67596659b07aeb`，19,104B应用匹配BIN，尾384B与备份一致、核心Running。显式arm同方向−5µs，160‰峰值、60ms起步窗、150ms动作窗、220-count保护；30个非零PWM控制样本，filtered范围2467–2468、相对锚点最大1 ADC，raw最大5 ADC，`fine_exit=2`未确认运动；动作后active=0、duty=0。+10‰没有让位置反馈越过确认条件。
- **R35候选（已构建、未下载）**：输入仍为−5µs，起步窗60ms、动作窗150ms、保护220 ADC均不变；仅把诊断占空再提高20‰至180‰。Ubuntu构建通过，BIN 19,104B SHA256=`3bf6ddcd0f921378ca2ecef27f147496c42d4503d9c49c6a43f60a3cb1725eea`。不改产品默认值。当前板仍R34、核心Running、active=0、duty=0；备份后仅做一次同方向验证。若R35仍无滤波位移，停止上调PWM，转查诊断脉冲门控和机械/电气证据。

## 2026-12-03 R35门控时序复核与R36候选

- **R35实板结果**：R34下载前整片SHA256=`bd4016c7be5a5cde712f127d9986f749efc8a3d0501bc674ba67596659b07aeb`；R35 under-reset下载后整片SHA256=`c19b598be8bb527bbea8edd5971b95780e1584058dda2f6814c9eda35b147a77`，19,104B应用匹配BIN、尾384B保持、核心Running。单次同方向−5µs，180‰限幅、60ms起步、150ms动作窗、220-count保护；30个非零控制样本，H桥reverse tick=303，以20µs/tick计约6.06ms累计桥导通；filtered仅2468–2469（最大偏移1 ADC），raw最大偏移3 ADC，`fine_exit=2`未确认位移，结束active=0、duty=0。
- **时序发现**：breakaway窗口60ms并非持续上电60ms。`R01BreakawayPulse_GetDuty()`预设首段330‰，后续220/260‰脉冲且有coast间隔；诊断总限幅180‰把首段截低，整轮实际桥导通仅约6ms。该受限能量不足以确认微步运动，不能据此判定机构死区或反向硬件故障。已停止继续加宽时间。
- **R36候选（已构建、未下载）**：沿用同一脉冲/间歇门控，让诊断限幅达到代码既有的220‰有界脉冲值；单次−5µs、60ms尝试窗、150ms动作窗和220-count保护不变。首段330‰仍被限制在220‰，产品默认不变。Ubuntu构建通过，BIN 19,104B SHA256=`17299643d38dc074d56cff8e7492760e92cbbbad9b4227b2d8fcfb8d64ddc9aa`。当前板R35、core Running、active=0、duty=0；下一步备份后同方向做一次；若仍无滤波确认，暂停所有PWM加量，检查H桥实际门控/起步状态机。

## 2026-12-03 R36/R37同向起步门控核查

- **R36实板结果**：R35下载前整片SHA256=`c19b598be8bb527bbea8edd5971b95780e1584058dda2f6814c9eda35b147a77`；R36 under-reset写后整片SHA256=`c0ba20a4f7f5a038fa8e6a9860262ca3386a116932b36011fa3eae1978277a5f`，19,104B应用匹配BIN、尾384B保持、核心Running。显式arm同方向−5µs，220‰上限、60ms尝试窗、150ms动作窗、220-count保护；30个非零控制样本，reverse tick=382，即约7.64ms桥导通槽；PA1/PA2 MCU侧高电平计数均382、两脚计数差0。filtered最大锚点位移2 ADC、raw最大4 ADC，`fine_exit=2`，结束active=0、duty=0。由此可确认软件PWM请求及MCU侧两路门控一致，但位置反馈没有确认运动；该结果不能单独证明板外焊盘波形或机械动作。
- **R37 8µs分界测试**：Ubuntu构建BIN 19,104B SHA256=`0729f0097a52fca91a2b4272b79d1908e09d1fa97c018789b60d56d971087eaa`。R36下载前整片SHA如上；R37下载后整片SHA256=`cca7017f809dc0f036bf5d6b77b732747a93c1a127aa4b983b1d24eec543e98b`，应用逐字节匹配BIN、尾384B保持、core Running。显式arm输入−8µs，同方向、220‰限幅、220-count保护；快速采样显示命令1587→1579µs、目标约2457、误差约−10 ADC，软件signed duty峰值约−68‰，随后动作结束active=0、duty=0。全程filtered约2467–2468，最大滤波位移2 ADC、raw最大位移5 ADC，未确认运动。
- **源码解释**：8µs正好落在`delta_us >= 8`分支，退出1–7µs微步资格逻辑，交给常规闭环。该轮与此前−3/−5µs诊断不同，但仍未建立方向一致反馈；不能将其称为完成消隙或灵敏度通过。已确认同一方向持续测试、期间没有换向，所以本轮没有新增换向死区。
- **R38候选（待实板）**：为进一步隔离8µs分支门槛，构建普通闭环显式arm单次−10µs；150‰限幅、220-count位置保护、1587µs锚点、150ms直接保持及显式触发均保留，未启用1–8µs专用微步分支。Ubuntu构建BIN 19,104B SHA256=`825a2e0c6fbae77873ae0dfaed4b00b32c67215f237f1b95f3920bd9c0dcb821`。这只是受限的起步诊断，不改变产品默认。当前R37板core Running、active=0、duty=0；下一步备份后同方向单次触发，查看PWM实际门控计数与raw/filtered反馈，再决定是否有必要做电气波形核验。
- **R38同向−10µs实板结果**：R37备份整片SHA256=`cca7017f809dc0f036bf5d6b77b732747a93c1a127aa4b983b1d24eec543e98b`；under-reset写后整片SHA256=`7a88530418dc4ab26bf916c1eac51bc51e418c996a577b36fcf825e0204d7aa4`，19,104B应用匹配BIN、尾384B保持、core Running。显式arm输入1587→1577µs，位置保护220 ADC、诊断上限150‰；监控峰值signed duty约−69‰，事后累计反向桥tick为818（约16.36ms的20µs导通槽，计数为本次镜像运行累计值）。raw约2466–2468、filtered约2467–2468，锚点最大滤波位移2 ADC、raw最大4 ADC；无方向一致移动确认，测试自动回中并coast，后续只读active=0、duty=0。VDD约3182–3188mV。
- **输出上限核对与解释**：R38事后`g_r01_prod_max_abs_duty=150`，说明诊断确实到达150‰限幅；负向H桥MCU侧累计计数增加，但位置反馈没有越过噪声确认门槛。R37的−8µs峰值约−68‰、R38的−10µs峰值约−69‰，小目标误差产生的常规控制量几乎相同。不能据此断言PWM完全未输出；也不能仅凭软件tick断言板外电压或机构确实运动。
- **R39候选（待实板）**：继续同方向诊断，单次输入−20µs；仍用普通闭环、150‰限幅、220-count位置保护和1587µs锚点。计划通过稍大的同向误差找到本位置/负载下首次可观察运动的输入量；没有方向反转，故不重复计算机械消隙。候选BIN与板况待记录。

## 2026-12-03 R39/R40同向起步幅度确认

- **R39同向−20µs结果**：R38下载前整片SHA256=`7a88530418dc4ab26bf916c1eac51bc51e418c996a577b36fcf825e0204d7aa4`；R39 under-reset下载后整片SHA256=`2c43cd20baabacc00a197df912bd4b34414fae9d0c1b86cbca7711769e3a02a0`，19,104B应用匹配BIN、尾384B保持、核心Running。单次同向−20µs、150‰限幅、220-count保护；目标约2438、动作期误差约−28 ADC，峰值duty−150‰。反馈约raw2465–2467、filtered2466–2467，最大滤波锚点位移2 ADC、raw最大约9 ADC（含瞬态范围）；无连续方向一致滤波移动，自动coast，active=0、duty=0。VDD约3184–3188mV。该次没有换向，故不增加死区行程。
- **R40同向−50µs结果**：R39下载前整片SHA256=`2c43cd20baabacc00a197df912bd4b34414fae9d0c1b86cbca7711769e3a02a0`；R40 under-reset下载后整片SHA256=`26a43c985d689c31c01ba19ec842678a9214889238bda65fd2f3c6af2a1a5cd9`，19,104B应用匹配BIN、尾384B保持、核心Running。单次同向−50µs，150‰限幅、220-count保护；目标约2396、动作误差约−71 ADC，峰值duty−150‰。反向桥on-tick=1182，PA1/PA2 MCU侧GPIO-IDR均读高1182次、错配0。raw约2465–2469、filtered约2466–2468，最大滤波锚点位移2 ADC、raw最大约9 ADC；没有反馈确认运动。测试后active=0、duty=0，VDD约3182–3195mV。
- **结论和当前板况**：R37/R38/R39/R40的同向−8/−10/−20/−50µs命令都未建立稳定方向一致位移；R38/R39/R40的限幅请求达到150‰，R40 MCU侧H桥两脚计数一致。由软件和MCU侧引脚观测可排除“命令没有进入反向PWM控制路径”，但没有示波器证据可声称外部焊盘电压已被独立测量，也没有机构位移证据。此前R28约7µs换向后起步只作为一个带噪声候选，不把后续无位移测试强行称为灵敏度失败。当前R40、核心Running、active=0、duty=0。
- **R41候选（待实板）**：为遵循先建立明显运动再收窄的办法，继续同方向到−65µs，即1522µs；保持150‰限幅、220-count保护、150ms动作窗口、1587µs锚点和显式arm。命令仍高于1500µs中立，不跨中位。构建、读回及动作结果待记录。确认运动后立即coast并重新置灵敏度锚点；动作无反馈时不判死区范围、不称R01通过。

## 2026-12-03 R41–R45 同向起步与死区后灵敏度检查

- **R41 −65µs、R42 −80µs（150‰）**：两轮均未触碰端点，动作后active=0、duty=0。R41 BIN SHA256=`6b5ebf93d39b89f83c4746036a9413544470146f5dc3819dce54cf95f9bcf9b7`，整片SHA256=`8bf6e1782a5d30708ac52a6bcf08f88bf42fadb9b73703a090870f7244565d1b`；反向MCU侧PA1/PA2 IDR高计数均1178、错配0，filtered最大偏移2 ADC、raw最大5。R42 BIN SHA256=`2499b7f486ce4b30658b4b4b451e0e0cf13a8690b0e66bb7faa30d40f3264d6a`，整片SHA256=`375515fe188aac1e721ffb8801667aa1e19b229fef46cb5edb1663f9e22f164d`；反向tick及两脚IDR高计数均1184、错配0，filtered最大偏移1 ADC、raw最大6。均没有方向一致运动确认。
- **R43 −80µs、180‰**：R42基线整片SHA=`375515fe188aac1e721ffb8801667aa1e19b229fef46cb5edb1663f9e22f164d`；R43 BIN SHA=`8c46b86cbb9dec7310e29bd2f010f503466c26326c778cd6543bd9b37e6cbf6e`，写后整片SHA=`e180105bc7fd115545dc76836a3dfffb1785738a0dc1d76e9f04c253df86b47b`，应用匹配、尾384B保持。duty峰值−180‰；raw约2465–2467、filtered约2466–2468，仍未确认移动。限幅上调30‰本身未起步。
- **R44 −80µs、220‰：确认同向运动及coast后滑行**：R43下载前整片SHA=`e180105bc7fd115545dc76836a3dfffb1785738a0dc1d76e9f04c253df86b47b`；R44 BIN SHA=`60cf709f6e037323095e45721bd620e5e3a3b9a148ea76cbb798ee1ed71dfabe`，写后整片SHA=`39612e7f8f91a0c498b65e369853934b454bf9a739de3858707c837318416197`，19,104B应用匹配、尾384B保持、core Running。动作目标约2352 ADC；开始raw/filtered约2467。PWM峰值−220‰，动作中锚点filtered最大位移57 ADC、动作结束状态位移−54 ADC；随后桥coast，静置12帧/约10.6秒的raw稳定2338–2341、filtered稳定2339–2340，即相对动作前约−127/−127 ADC，最终比目标低约12–14 ADC。位移未触及每轮220-count保护，但显示直接测试结束coast会在关驱动后继续明显滑行；不再重复−80µs大步。R44期间无反向命令，本段不计任何新的换向死区。
- **R45 运动后同方向−3µs微步**：R44停稳位置raw约2338–2339、filtered2340作为新锚点。R45 BIN SHA=`69dffec79da9e05f56506d5bea66d12832ced0a151128788fea986ca41a4b4ff`；R44备份整片SHA=`39612e7f8f91a0c498b65e369853934b454bf9a739de3858707c837318416197`，R45写后整片SHA=`a0c768ddc8db4d55e332b3f27018678158e1e9929a49dfc775c02ddd1a0ab326`，应用匹配、尾384B保持。显式arm同方向−3µs，微步脉冲上限220‰；反向tick=379，PA1/PA2 IDR高计数相同、错配0。filtered约2340–2341，最大锚点位移2 ADC；raw最大位移7 ADC。未达到连续同向滤波确认，`fine_exit=2`，动作后active=0、duty=0。R01规定的死区后3µs可动要求本轮仍未证实；但这是从R44已发生同向运动后的新锚点开始，测试中没有反转，不应归因于新死区。
- **下一步R46**：做同一起点的累计−1µs×3µs与直接−3µs对照中的累计路径；采用显式arm、1µs/20ms阶梯、3µs终点、movement-confirm后立即coast，220‰限幅与220-count保护。为观察首个移动并压低拖尾，自动确认后立即停；R46构建和参数将另行记录。若未出现连续同向滤波确认，记录为“累计3µs未确认运动”，不得标成反向消隙，因为本段未换向。

## 2026-12-03 R46累计3µs同向确认（重复两次）

- **构建与下载**：在显式arm阶梯诊断中启用“达到同向滤波运动确认即coast”，只允许该stop-on-motion staircase使用220‰上限；不改变产品默认。R46参数为锚点1587µs、累计−1µs×3、每级20ms、终点保持100ms、220‰限幅、220-count硬保护。Ubuntu构建BIN 19,148B SHA256=`817f373841d5d8e7e2f4fb72632a2e32bc21b4452c1ec51860b7692285fd059d`。R45下载前整片SHA256=`a0c768ddc8db4d55e332b3f27018678158e1e9929a49dfc775c02ddd1a0ab326`；R46 under-reset写后整片SHA256=`8081be2cca5c1a406b59431cc0b3aa289ee795fd7c2f3d0860073ebe75fa4fcb`，19,148B应用匹配BIN、尾384B保持、core Running。
- **第1轮**：基线raw约2338，阶梯到stage3/−3µs后`result=8`，由3个新鲜方向一致滤波样本触发自动coast。signed filtered变化−1 ADC、raw净变化−1 ADC；raw最大瞬态变化15 count（不当作运动量），filtered最大锚点偏移2 ADC。反向PWM tick=229，PA1/PA2 MCU侧IDR高计数匹配、错配0；峰值duty220‰；动作结束active=0、duty=0。
- **同镜像复测**：不重新下载、不换向，重新arm同一累计−1µs×3。基线raw约2341，再次`result=8`、3个新鲜同向滤波确认；signed filtered净变化−1 ADC、raw净变化−1 ADC、raw峰值变化3 count；reverse tick=350，两脚计数一致、错配0，峰值duty220‰，动作后active=0、duty=0。VDD约3174–3190mV。
- **结论**：在R44已产生同向移动、R46从停稳新锚点起步且没有反转的条件下，累计3µs出现两次一致的最小1-count滤波位移并触发确认。可将“累计3µs后能动”记为此方向/位置的重复通过；这不是整机R01通过，也不等同于逐步角度精准。R45直接−3µs在相近位置有净−1滤波计数但未触发其较严格的微步判定，因此单次与累计3µs的检出路径差异仍需复核。下一步应在同一方向、同一停稳起点重新比较直接3µs与累计3µs；其后再做规格要求的累计100µs与单次100µs终点等效。


## 2026-12-03 R48同向单次−3µs对照

- **判定口径**：从R44确认的同向移动以后，R45、R46、R48的动作方向都保持一致，没有发生方向反转；本轮不计齿轮换向死区。
- **候选与下载**：R48仅用于单次−3µs显式arm对照：锚点1587µs、目标1584µs、220‰限幅、220 ADC位移保护，锚点250ms、单次保持100ms；关闭TJC触摸接收以适应Flash，LCD发送保留。Ubuntu构建BIN 19,104B，SHA256=`f6f39e8baa40efa7eb808ae2046cb01bd79e085d1929ea545255b42268ea19f2`。2MHz under-reset下载后完整读回20,480B SHA256=`61e29de325789ba51e587d0273b3c1a574cd53e0922a593be9929ba11a3233f8`，前19,104B与BIN逐字节匹配，末384B与此前R46镜像一致；core Running。
- **实测**：起始raw约2341、filtered约2339。命令已变为1584µs、目标约2336ADC；单次窗内有23个非零PWM样本，reverse tick累计202，PA1/PA2 MCU侧计数一致、错配0。快速观测raw约2339–2341，filtered约2340–2341，没有连续的方向一致滤波位移；测试自动coast后active=0、duty=0，VDD约3180–3182mV。raw最大锚点偏移曾到40 count，但未被滤波持续响应支持，按尖峰噪声排除，不计运动。
- **结论**：R48单次−3µs本轮没有确认灵敏度；R46累计−1µs×3虽然两次都触发固件的3样本确认，净滤波变化仅−1 ADC。两种路径结果冲突且处于ADC 1-count边界，故累计3µs暂记“软件运动判定重复触发”，不能据此宣称实体运动已通过，也不能说明单次路径等效。当前板R48，core Running、active=0、duty=0，raw/filter约2340/2340。下一步先把累计路径做一次带完整停后静置采样的重复，观察净变化是否稳定保留；仍然保持同方向，不重新消隙、不扩大输入。
- 过程摘要和状态见`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`；完整Flash读回见`build/board_readback/20261203_r48_postflash/`。


## 2026-12-03 R47–R50死区后微步确认口径复核

- **R47累计−3µs第三次复测**：沿用R46镜像、同方向、无机械换向；stage3后`result=7`，没有达到1-count运动确认。之后20帧/约20秒coast只读raw=2337–2344、filtered=2339–2341，滤波静态跨度2 ADC，基线2341。PWM限幅220‰，反向桥tick=281，PA1/PA2 MCU侧计数相等、错配0；active=0、duty=0。结果说明R46前两次−1-count触发处于静态噪声边界，累计3µs尚不能判真实可动。
- **R48单次−3µs对照**：前段已记录。仍为同方向，没有新增换向死区；command目标误差约−4 ADC、存在PWM控制样本，但反馈未出现持续方向一致变化。
- **R49配置审计失误及数据限定**：候选manifest请求3-count门槛，但编译命令和Makefile没有定义该参数，板上实际使用默认1-count阈值。R49在累计8µs时返回`result=8`、滤波净差−1；因此它只能作为默认阈值1的观测，不能作3-count门槛证据。已在Makefile加入参数传递，并在构建器中加入编译日志强校验；无新增生产默认行为。R49读回整片SHA256=`98106284f55065ddd6c05ab38748e36a7dadd36e0723e0daef731fe7b4a260d4`，BIN应用匹配、尾384B保持。
- **R50修正门槛后的累计−8µs**：构建命令已实际含`SERVO_R01_TEST_MOTION_CONFIRM_ADC=3U`，构建器核对通过；BIN SHA256=`ec26f852370c5fa5113dce03168fd0bbc5dce3cb956a3fb1a8289ecbd2a7a59b`。下载前R49整片SHA256=`98106284f55065ddd6c05ab38748e36a7dadd36e0723e0daef731fe7b4a260d4`；under-reset下载后整片SHA256=`48820ef71b4d51e7bf6285c57026fc2d542f66afb9d7f445e2f9baf36262a485`，19,156B应用匹配、尾384B保持、core Running。每20ms增加1µs，最多−8µs，终点保持100ms；220‰限幅、220-count保护，三次新鲜滤波样本均须至少方向一致3 ADC才确认并立即coast。
- **R50结果**：到stage8/−8µs仍返回`result=7`、confirm count=0；coast后raw约2338–2344、filtered约2339–2341，相对基线的滤波差−1，未确认运动。动作中MCU侧正桥计数181、反桥计数773；每组对应脚计数匹配、错配0。最大占空220‰，非零控制样本142；结束active=0、duty=0，VDD约3154–3186mV。桥计数是MCU侧状态，不能等同于电机端电压。此轮同方向，无齿轮换向死区。
- **结论/下一步**：门槛1下4次累计−3µs观测为3次触发、1次未触发；静止滤波跨度2 ADC，所以这些1-count触发不作实际运动证据。单次−3µs未确认；正确配置的累计−8µs也未出现≥3-count位移。R01仍未通过。下一步应先分析PWM脉冲分布与控制器近目标退出条件，避免只增大输入或限幅；在当前同向位置继续同方向微步，保持220-count保护、出现≥3-count持续反馈即coast，不反向、不碰端点。当前板R50、active=0、duty=0。
- 证据：`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`；R49/R50完整读回分别位于`build/board_readback/20261203_r49_before_r50/`、`build/board_readback/20261203_r50_postflash/`。


## 2026-12-03 R51同向起步与R52死区后单次−3µs复测

- **R51参数与映像**：沿用已修复并经编译日志确认的3-count运动阈值；累计−1µs×12、每级20ms、终点保持100ms；显式arm、220‰限幅、220-count硬保护，3个新鲜滤波样本达到方向一致≥3 ADC即自动coast。Ubuntu BIN 19,156B SHA256=`1f6c97215f849bb67aba977cebf1336e470d7304898bac128e1639988fadba34`。R50下载前整片SHA256=`48820ef71b4d51e7bf6285c57026fc2d542f66afb9d7f445e2f9baf36262a485`；under-reset下载后整片SHA256=`497e7892c9fc742ed15ba73630167faacf870f11cab3b0f73e0a11aca889766d`，BIN应用匹配、尾384B保持，core Running。
- **R51结果**：从raw约2339开始，阶梯到1575µs/−12µs，stage12、`result=8`、确认数3；coast后约20秒只读滤波2327–2329 ADC（相对控制锚点−4），raw约2326–2330（净−7、峰值10）。峰值占空220‰、非零样本147；MCU侧正桥tick83、反桥tick1166，各对应两脚计数相同、错配0。结束active=0、duty=0，VDD约3166–3184mV。3-count同向变化在停驱后仍保留，确认此处已从静止摩擦起步并出现运动。整段命令方向没有反转，不记入齿轮换向死区。
- **R52死区后单次−3µs复测**：在R51已确认的同向运动之后，单次−3µs先做一轮，再在不换向且重新锚定后重复一轮。重复轮起始raw/filter约2325/2327，命令1587→1584µs，目标2323；`g_r01_prod_signed_displacement_adc=-3`，raw signed displacement−2，最大滤波锚点位移3 ADC。`fine_exit=5`（运动确认后的预刹），`micro_first_pwm_us=1584`，微步PWM样本37、最长连续7ms、峰值220‰；动作后active=0、duty=0。20帧coast后filtered约2321–2325，方向与命令一致。桥脚IDR计数PA1/PA2均739、PA6/PB0均120、错配0；这是MCU侧计数。R52下载前R51整片SHA256=`497e7892c9fc742ed15ba73630167faacf870f11cab3b0f73e0a11aca889766d`；R52 BIN SHA=`f6f39e8baa40efa7eb808ae2046cb01bd79e085d1929ea545255b42268ea19f2`，写后整片SHA=`61e29de325789ba51e587d0273b3c1a574cd53e0922a593be9929ba11a3233f8`，应用匹配、尾384B保持。两次动作都与此前起步方向相同，没有新增反向消隙。
- **结论**：累计−12µs把系统从静止摩擦状态带入可观测同向运动；运动已建立后，单次−3µs至少在复测轮出现−3滤波ADC位移并进入运动确认预刹，支持“死区后单次3µs能动”在这个方向/位置通过。R51的累计阶梯中早期−1到−8µs没有达到3-count噪声门槛，故不能据此判断它们各自不动或扩大死区。累计3µs在同一运动锚点尚未复验；累计100µs与单次100µs等角度要求仍未通过，R01整体未通过。
- 证据摘要：`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`；R51/R52整片读回位于`build/board_readback/20261203_r51_postflash/`、`build/board_readback/20261203_r52_postflash/`。


## 2026-12-03 R53/R54累计−3µs路径对照

- **测试前提**：R51在同方向累计−12µs后已确认起步；R52随后单次−3µs复测出现方向一致反馈。因此R53/R54均从同方向、运动已建立区域重新锚定，没有做机械方向反转，不包含换向消隙。
- **R53累计−1µs×3，45ms起步窗**：锚点raw约2325，stage3，结果7、motion confirm=0；coast后滤波净变化0、raw净−1、filtered约2319–2325，滤波锚点最大偏移1。微步首PWM输入1584µs，`fine_exit=2`、微步PWM样本22、最长连续5ms；峰值220‰，reverse tick=275，PA1/PA2计数匹配，active=0、duty=0。BIN SHA=`ae930f6a3b31026ea30ece7d3503d8f67223f60258eb888276228f44e781bb88`；写后整片SHA=`96afa4eacd0dea76272038118d87c1d2d3e6c382ce302e142cdb69f7d0e98e0a`，应用匹配、尾384B保持。累计小步已进入微步PWM分支，但45ms后没有确认运动。
- **R54累计−1µs×3，诊断窗延到60ms**：除专用显式arm阶梯测试的微步起步窗从45ms改成60ms外，其余条件相同；阈值3 ADC、1µs/20ms阶梯、220‰及220-count保护不变。构建日志核实宏`SERVO_R01_TEST_STAIRCASE_MICRO_60MS=1`和确认阈值3均实际传给编译器。BIN SHA=`aa310ad675f72cdc2ea341fe2e665d8e178ed096690339a39d69354b146ee942`；R53下载前整片SHA=`96afa4eacd0dea76272038118d87c1d2d3e6c382ce302e142cdb69f7d0e98e0a`；写后整片SHA=`236aecae0530542ecb2e907266d8ec95f1254aefd7acfe0d5746d7b0effac089`，应用匹配、尾384B保持、core Running。到stage3/1584µs仍是`result=7`、确认0；`fine_exit=2`，PWM样本从22增到30，但最长连续仍5ms；滤波位移0、raw净+1，reverse tick=391，两脚计数一致，结束coast。延长15ms没有让累计路径起步。
- **结论和下一步**：R52单次−3µs在已建立同向运动后出现−3滤波ADC及运动后预刹；R53/R54累计−3µs未出现超过噪声阈值的反馈。两路径尚未等效，主要差异已缩到输入阶梯后微步PWM脉冲数/连续脉宽（R52直接路径复测37样本、最长7ms；累计路径30样本、最长5ms）及命令稳定时序。下一步把阶梯每级停留从20ms增到100ms，保持累计总量3µs和3-count门槛不变，查看输入资格/微步启动是否需要更长稳定时间；同方向，运动确认即coast。R01仍未通过。
- 当前板R54、core Running、active=0、duty=0；证据已追加至`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`。

## 2026-12-03 R55累计−3µs与死区判定口径

- **R55测试条件**：累计−1µs×3，每级停留100ms；运动确认门槛3 ADC；显式arm单次测试；微步诊断窗60ms；占空上限220‰、位移保护220 ADC。构建日志确认`SERVO_R01_TEST_MOTION_CONFIRM_ADC=3U`、`SERVO_R01_TEST_STAIRCASE_MICRO_60MS=1`及`SERVO_R01_TEST_DWELL_MS=100U`均实际传入。BIN 19,156B SHA256=`5e23c459bdece363cbac2eba5e6514d13a2ef9f0be09d3e62d8757af5f1a16e8`；下载前R54整片SHA256=`236aecae0530542ecb2e907266d8ec95f1254aefd7acfe0d5746d7b0effac089`；under-reset下载后20,480B整片SHA256=`0f8ecd32bda61136598dadca088629ff9c5c1775c3b2a05023c3d2e079a506b2`，应用逐字节匹配BIN、尾384B保持、core Running。
- **R55结果**：到stage3仍为`result=7`、确认样本0；测试后只读快照反馈raw 2322–2323、滤波2322–2324，锚点滤波偏移+1、raw净位移0，最大raw瞬时偏移6。微步PWM样本30、最长连续5ms、reverse bridge tick=390，PA1/PA2 MCU侧计数相同，错配0；最高220‰。结束active=0、duty=0；VDD 3166–3180mV。延长每级停留至100ms没有让累计3µs通过3-count运动确认。
- **机械换向死区与灵敏度口径（按用户更正）**：机械方向反转后，先记录输入方向改变到反馈确认持续进入新方向之间的命令量/反馈变化，这段属于换向消隙/死区，不纳入灵敏度。确认新方向运动后重新置反馈锚点；之后才测死区后的1–3µs可动性，以及累计100µs与单次100µs终点等效。此前R47–R55的外部命令阶梯均未改变方向，因此不能当作换向死区测量；其中固件主动制动有反向桥PWM计数，但电气反向制动不等于已量得齿轮机械死区。只有同步反馈记录能界定实际机械换向及重新吃合时刻。
- **结论/下一步**：当前累计−3µs路径在R53/R54/R55均未确认≥3-count持续位移；R52单次−3µs在同向起步后有一次复测通过。两条路径尚不等效，不能归因于机械换向死区，因为没有做外部命令反转和死区后重新置锚。下一轮应在有界、可观察行程内安排一次受控方向反转：分别标记反转前锚点、反转命令变化量、首个持续新方向反馈、重新置锚点；先量死区，再从新锚点做累计/单次同方向小步对照。保持±220 ADC保护；确认新方向运动即coast，若读数不连续或方向不符立即停止。之后再做累计100µs与单次100µs的同起点比较。R01仍未通过。
- 当前板R55、core Running、active=0、duty=0。R55只读快照复核4帧一致，运动计数稳定；记录位于`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`及`build/board_readback/20261203_r55_postflash/`。

## 2026-12-03 R56受限反向消隙扫描

- **候选和下载**：为从已确认的负ADC运动方向切到正ADC方向，R56B从1500µs锚点开始，以+1µs/100ms递增，最多+20µs；3个新鲜反馈样本各自达到方向一致≥3 ADC即coast，最长4秒；占空上限220‰、位移硬保护220 ADC、微步窗60ms、方向切换保护4ms。LCD触摸RX关闭以满足Flash空间。首个构建因RX代码导致Flash超56B，未下载；关闭RX后构建通过。BIN 19,128B SHA256=`5186a1549596e87cb41c07d53f951e2cd56d9e0f04df89a64280def64f28502f`。下载前R55整片SHA256=`0f8ecd32bda61136598dadca088629ff9c5c1775c3b2a05023c3d2e079a506b2`；under-reset下载后整片SHA256=`c00e0d5bf5c986c7d77057bc9fd5100a8a763a7dc069a08620fb3eee31a4fab5`，20,480B读回中应用匹配BIN、尾384B保持、core Running。
- **R56反向结果**：从raw锚点2321 ADC开始，递增至第11级（命令1511µs，累计反向+11µs）时得到3次方向一致反馈确认，自动coast。触发时滤波位移+5 ADC、raw +13 ADC；峰值占空220‰，非零PWM计数584，正桥tick=2976且PA6/PB0两路计数一致，反桥tick=0。测试结束active=0、duty=0，未触及±220 ADC保护。R56只证明在本次历史和工况下，反向命令累计不超过11µs时已出现可确认的位置反馈；由于过滤阈值、采样/制动延迟及此前反向制动脉冲影响，不能把11µs当成精确纯机械齿隙。
- **coast后位置和新锚点**：随后12帧/约14.3秒只读反馈raw=2335–2338、filtered=2336–2337，稳定在本轮锚点2321上方约15–16 ADC；VDD=3166–3180mV。可将settled feedback约2336 ADC作为下一灵敏度诊断的重新锚点，并将诊断输入锚点设为1511µs；此前R56切换后的3-count确认段作为换向消隙，不纳入小步灵敏度统计。当前R56板core Running、active=0、duty=0。
- **下一步**：在该已确认的新方向运动侧，用1511µs重设反馈锚点，先比较累计+1µs×3与单次+3µs，保护和输出限值不变；每次动作后等coast位置稳定，再以稳定终点比较。随后再完成同一起点累计100µs与单次100µs的核心等效验收。此处测得的是带ADC/控制确认延迟的操作性换向死区上界，不等同纯齿隙角度。
- 证据摘要：`firmware/evidence/r01_r30_r32_deadzone_sensitivity_20261203/summary.json`；读回位于`build/board_readback/20261203_r56_postflash/`，下载前备份位于`build/board_readback/20261203_r55_before_r56/`。

## 2026-12-05 R101近目标脉冲诊断与R102判定

- **R101候选/下载**：仅显式arm的R01诊断启用近目标脉冲包络和速度门控，产品默认参数不变；PWM硬上限180‰、目标步进−80µs、±212 ADC位移保护、6秒硬超时。BIN SHA256=`92df534c5c1a6ca89f83e2783c6d2385a8a82e736e4fd9e91842b1f78966485e`；under-reset整片读回SHA256=`997baf37b51e6b97e4ae06c26ddde1055807f00838f666e88a718e566ccf3e13`，应用匹配、384B保留区未变，core Running。
- **实板结果**：测试前稳定锚点约2442 ADC。目标2326（误差−115）；4.5秒诊断内filtered约2440–2442，raw样本约2438–2446，最大滤波位移2 ADC、raw位移7 ADC；反桥累计tick 44,993、正桥0，软件峰值−180‰。结束active=0、duty=0、core Running，VDD约3063–3090mV，无位移保护触发。没有确认机械位移；状态帧的旧目标/误差字段仍显示动作请求值，不能当作实时PWM，最终硬件输出已归零。
- **解释**：脉冲门控没有运行到近目标区，因为起点到目标仍差115 ADC；R101本轮只能证明该起点/负载下−180‰没有产生可检出的反馈位移，不能评价近目标抑振算法。R99/R100较低起点出现位移，提示起步门槛可能依位置/负载变化，不能简单归因于刷新或ADC噪声。
- **下一步候选R102**：先确认当前板仍为R101且反馈稳定、duty=0；若成立，只把显式诊断峰值从180‰增至200‰，保留−80µs命令、1-count诊断死区、165‰近目标脉冲、120‰反刹、±212 ADC保护和6秒超时。动作时同步监控反馈/桥输出；达到保护、方向异常或不能读到新鲜反馈立即停止。若200‰仍无位移，不继续盲目加大，转为对照R99/R100位置和供电/负载差异。R01仍未通过。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r101_after_direct_minus80_20261205.jsonl`（SHA256=`ada5f2782d58be73783c3d408e1d55bf857c7934c6c76b407bb1d28417239b84`）；release目录`build/releases/V10.6_R101_DIRECT_MAX180_DEADBAND1_CLOSEPULSE165_20261205/`。

## 2026-12-05 R102提高起步限幅后的单次−80µs

- **候选与写入**：只把R101诊断峰值从180‰提高到200‰；close boost 165‰、counterdrive 120‰、诊断deadband 1 count、±212 ADC位置保护、绝对锚点2405±212、6秒超时均保持。BIN 19,328B，SHA256=`2c2d28811041fb3ccb8243545fc5fa6b4c356e8c7dded48f27e94278216b7e53`。下载前R101整片SHA256=`997baf37b51e6b97e4ae06c26ddde1055807f00838f666e88a718e566ccf3e13`；under-reset写后整片SHA256=`1f41a26de00b0ad2707310831b128344ecf4454bdb93026d9931b4da0954ff10`，20,480B读回的应用逐字节匹配BIN，尾384B与下载前一致，core Running。
- **起点与动作**：只读基线滤波2441–2443 ADC，raw2439–2446，VDD估值3069–3086mV；active=0、duty=0。显式arm保护接受实际锚点2443（期望2442、容差8）。单次命令−80µs，目标2326；测试自行结束并coast。
- **反馈结果**：最终滤波2326–2327、raw2325–2328，净滤波位移−117 ADC，最终目标误差约0–1 ADC。动作期间最大滤波位移149 ADC、raw位移157 ADC，即曾越过目标约32 ADC再由反向PWM修正。软件最大占空200‰；PWM轨迹包括近目标脉冲与反向修正，MCU侧正/反桥tick分别10840/3333、对应桥臂脚计数匹配；最终active=0、duty=0、锁存原因0，core Running。VDD估值3063–3088mV。
- **结论**：R102比R101在该起点建立了可观测运动，并在一次单向−80µs命令后稳定到目标±1 ADC；它同时暴露约32-count动态过冲，靠脉冲/反向修正才停稳。只能判定“本位置、本次单次−80µs终点响应通过”，不能外推到其他位置、换向、100µs路径等效或R01整体。下一步优先用现有累计100µs与直接100µs记录核实起点、方向、映射和停稳口径；需要新增动作时在同向、受限行程内做严格配对，不在当前停点立即反向。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r102_post_test_symbols_20261205.jsonl`（SHA256=`cb3179df64aed948ec2168791b03e2ce20bda2b99c09657285b105605c88d483`）；`firmware/evidence/r01_eq100_pair_20261204/r101_after_direct_minus80_20261205.jsonl`；读回与备份位于`build/board_readback/20261205_r102_postflash/`、`build/board_readback/20261205_r101_before_r102/`；release目录`build/releases/V10.6_R102_DIRECT_MAX200_DEADBAND1_CLOSEPULSE165_20261205/`。
- **当前板**：R102，core Running、active=0、duty=0，稳定反馈约2326 ADC。

## 2026-12-05 R103同方向−3µs灵敏度诊断

- **工具/边界修正**：R102后要在反馈2326 ADC处沿已经建立的负向继续测−3µs；该反馈对应锚点约1432µs，但构建器及`src/servo_control.c`编译检查把锚点错误限制在1500–1600µs。将两处边界统一改为项目已定日常范围600–2400µs。R103仅使用诊断显式arm，保留200‰上限、±212 ADC位置保护、6秒硬超时；未改生产默认控制参数。Ubuntu构建通过，BIN 19,324B SHA256=`b3112827a91ee542f1eff5e22a0b252af99cdee903a24572a2d0ea7044f50df6`。
- **下载核对**：下载前板为R102、全片SHA256=`1f41a26de00b0ad2707310831b128344ecf4454bdb93026d9931b4da0954ff10`；under-reset写后整片SHA256=`b0a5e821e3920db2122cb55b20455b48a1aaa09dc3b6fe0a41a443d20693d25f`，应用与R103 BIN逐字节匹配、尾384B保持、core Running。复位后稳定raw/filtered约2326–2327，active=0、duty=0。
- **−3µs结果**：以1432µs/2327 ADC为锚点，单次输入变为1429µs，目标2323（目标差约−4 ADC）。固件短脉冲峰值165‰、最长连续5ms；最终filtered约2327–2328，净filtered位移−1 ADC、filtered最大锚点偏移7；raw最大偏移50但净位移−1，未被滤波反馈确认。动作结束active=0、duty=0、锁存原因0，VDD约3061–3088mV。状态帧的动作误差−3是停机前保留值，不代表停机后仍有输出。
- **方向/死区校正与结论**：R102微轨迹最后一次非零输出为正向修正脉冲，而R103命令为负向；因此R103是反向后的消隙尝试，不能归类为“已消隙后同方向3µs灵敏度失败”。R103未确认新方向反馈；raw最大偏移50、filtered最大偏移7，不算已确认的新向位移。R104保持同一负向命令并提高近目标脉冲至200‰、有效动作窗1秒；其反馈仍未确认方向性位移（filtered净+1、raw净+5），这说明当前累计−3µs后仍未取得新方向运动确认，但不能把它说成精确的机械齿隙量。下一步R105沿负向累计−1µs阶梯，最多−12µs，三次方向一致≥3 ADC即coast并重新置锚；保持±212 ADC保护。新方向确认后再做死区后的1–3µs灵敏度。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r103_post_test_symbols_20261205.jsonl`（SHA256=`6b52fb88e376b38de56bef11cfc33b8bad059534b1d5caf96f9c5990e5a3048c`）；读回`build/board_readback/20261205_r103_postflash/`；release目录`build/releases/V10.6_R103B_MICRO_MINUS3_FROM_1432_MAX200_20261205/`。
- **当前板**：R103，core Running、active=0、duty=0，滤波反馈约2327–2328 ADC。

## 2026-12-05 R104反向后消隙复测

- **候选/下载**：以R103为基础，仅把诊断近目标脉冲上限增至200‰、将命令保持窗缩为1,000ms（锚点预留1,000ms，总动作窗约2秒）；峰值200‰、deadband1、±212 ADC位置保护保持。BIN 19,316B SHA256=`fc7355d10f8d5d13f4df0bb4b449de166fceabba0327af923e7cc7209c3db5d9`；under-reset写后整片SHA256=`44ba0245fadf738db5a36431f6da4d2d0005b17d1dcee6eb1d31a04cb0c79508`，应用匹配、384B尾区保持、core Running。
- **结果**：从复位后2326–2327 ADC稳定锚点开始，输入1432→1429µs，目标约2322–2323 ADC；峰值请求200‰，反桥累计tick 5,160、正桥0，PA1/PA2计数相等。稳定filtered约2325–2328，净filtered位移+1、最大filtered偏移4；raw净+5、最大raw偏移33。没有三次方向一致的≥3-count新向反馈；测试结束active=0、duty=0、锁存0，VDD约3059–3088mV。
- **结论/下一步**：R103/R104都是R102正向末段修正脉冲后的负向反转消隙过程，合计只执行到−3µs，仍没有确认新方向运动。raw尖峰没有持续filtered对应，不记作真实位移，也不视作已经通过。R105继续相同方向，每级−1µs/100ms、最多累计−12µs；达到三次连续方向一致≥3 ADC反馈立即coast、记录死区上界并以稳定反馈重置锚点；硬保护±212 ADC、超时6秒。新方向确认前不测试灵敏度，也不再反向。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r104_post_test_symbols_20261205.jsonl`；候选`build/releases/V10.6_R104_MICRO_MINUS3_BOOST200_1S_20261205/`；读回`build/board_readback/20261205_r104_postflash/`。
- **当前板**：R104，core Running、active=0、duty=0，稳定反馈约2326–2327 ADC。

## 2026-12-05 R105累计反向扫描首级反馈

- **构建/下载**：只做反向消隙诊断，锚点1432µs；每级−1µs、100ms间隔、最多−12µs；三次新鲜滤波样本连续达到方向一致≥3 ADC后立即coast，采用60ms微步控制窗。占空峰值200‰、±212 ADC位移保护、绝对参考2405、6秒硬截止。Ubuntu构建通过，BIN 18,312B SHA256=`42598ee3ffe8537a85bebeb43c1299b31e040b8bd8e4eaf7f2581a6ef94d96ff`。under-reset写后整片SHA256=`3f269fd7b06411a75c37691517741a707ff765c7f254be6cd83f8a8f133ed9a1`，应用匹配、尾384B保持，core Running。
- **结果**：arm前filtered约2327–2328 ADC，active=0、duty=0。测试在第1级即触发（输入1431µs，累计−1µs），结果码8、确认3；触发时raw相对阶梯基线−1，filtered相对运动锚点−3，峰值raw偏移33。测试自动coast，未继续到−12µs；最大滤波位移4 ADC，最终filtered约2327–2329、raw约2324–2329，最终相对运动锚点约+1 ADC，VDD约3040–3082mV。动作计数正桥14、反桥36 tick，两组桥臂计数相配；最终active=0、duty=0、锁存原因0。
- **解释与下一步**：R102近目标最后有反向修正，因此R103/R104是命令反转后的消隙尝试；R105沿负向累计后首次出现三样本方向性反馈，提供“负向反转后动作侧已开始响应”的短暂证据，但coast后的稳定位移只有约+1 ADC，尚不能作为稳定新锚点或正式死区边界。不中断负向，只在稳定反馈约2328–2329处重新建立1433µs附近基线，下一轮做死区后的单次−3µs；若停稳仍回到原位，则继续同向、有限增量，不反向，不把raw孤峰计作位移。后续仍须完成累计/直接100µs配对。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r105_post_test_symbols_20261205.jsonl`（SHA256=`9e291acc20f90d21f54b5764b4bfcdcfa86ff85c1a206d778fe162eba1498872`）；读回`build/board_readback/20261205_r105_postflash/`；release目录`build/releases/V10.6_R105_BACKLASH_MINUS12_SCAN_20261205/`。
- **当前板**：R105，core Running、active=0、duty=0，反馈稳定约2327–2329 ADC。

## 2026-12-05 R106同向−3µs短步复测

- **候选/下载**：R105后保持负向，基准1433µs，单次−3µs；峰值200‰、近目标脉冲200‰、1-count诊断死区、动作1秒/预锚1秒、±212 ADC保护、6秒硬截止。BIN 19,324B SHA256=`307f7fbb95ca8b18686485907a0d1e87b27d4d4731df8170439cc66261d0e996`；under-reset写后整片SHA256=`e740b887b1f95cc499918f7cc9e5ed37820b8019ae178ee6593f6abef7483573`，应用匹配、尾384B保持、core Running。
- **结果**：arm前反馈2326–2327 ADC，active=0、duty=0；保护接受反馈2328（期望2327、容差8）。输入1433→1430µs，目标约2323 ADC。动作最大滤波偏移2 ADC、净滤波位移−1；raw最大偏移23、净raw位移0。峰值请求200‰，反桥tick=5450、正桥0；三路状态读到的最终active=0、duty=0、core Running，VDD估值3061–3086mV。
- **结论/下一步**：R106在R105短暂方向反馈后沿同一负向做单次−3µs，仍未留下可确认的稳态位移；不把它单独记作机械灵敏度失败，因为R105 coast后的稳态变化仅约+1 ADC，起点尚未形成稳定新锚点。下一步R107沿负向累计−1µs×12、每级100ms，不在第一组瞬态样本处立即停止；终点保持1秒后coast，检查是否形成稳定新向位置。行程输入仅12µs，输出上限200‰、±212 ADC保护、6秒截止；若保护或方向异常立即coast。若稳定反馈移动，则以该位置重置锚点再做单次/累计−3µs；否则根据完整轨迹判断是否仍处于换向间隙。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r106_post_test_symbols_20261205.jsonl`；读回`build/board_readback/20261205_r106_postflash/`；release目录`build/releases/V10.6_R106_MICRO_MINUS3_AFTER_REV_20261205/`。
- **当前板**：R106，core Running、active=0、duty=0，稳定反馈约2326–2327 ADC。

## 2026-12-05 R107累计−3µs端点保持

- **候选/下载**：累计−1µs×3，每级100ms；基准1433µs、终点1430µs并保持1秒后coast。近目标/最大PWM均200‰，counterdrive幅度120‰，诊断deadband1；±212 ADC保护，绝对参考2405，6秒硬截止。保留默认微步反驱时长。BIN 18,292B SHA256=`e9e214f6f1b10dee325f1e02195007069188bd2353a8908078c548325f19ed35`；under-reset写后整片SHA256=`17a09323642ad45f4462260eca9a2b6ffd8d8ca33b5c76296b86501ceab8b9dc`，应用匹配、尾384B保持、core Running。
- **结果**：arm起点raw约2327、filtered2327–2328；扫到stage3/累计−3µs，结果码6，动作期曾有3次方向一致反馈确认；raw阶梯终值+2、峰值偏移44，filtered阶梯终值0、峰值偏移6。12帧/约10秒coast复核raw2326–2330、filtered2327–2328，未保留可区分的稳定负向位移。峰值请求200‰，反桥tick=6878、正桥0；最终active=0、duty=0、锁存0，VDD约3059–3088mV。
- **结论/下一步**：累计−3µs确实触发方向性反馈，但默认反刹后稳态位置回到锚点附近；因此不能只凭动作期确认判灵敏度通过。既往R60/R61资料显示1ms微步反刹下单次及累计+3µs可留下更明显稳定位移。R108保持全部输入、占空和保护相同，只把显式诊断微步反驱从默认值缩短到1ms，复测累计−3µs并比较coast终点；不增加PWM或行程。R01仍未通过。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r107_post_test_symbols_20261205.jsonl`（SHA256=`8b25d4d81844ea158f8cd830073e9cfed31c726f8f926c060b9d3267a0fd2669`）；读回`build/board_readback/20261205_r107_postflash/`；release目录`build/releases/V10.6_R107_CUMULATIVE_MINUS3_20261205/`。
- **当前板**：R107，core Running、active=0、duty=0，稳定反馈2327–2328 ADC。

## 2026-12-06 R108–R113微步链路复核

- **R108/R111构建复盘**：R108配置虽写了1ms微步反驱，但其BIN与R107完全相同；R111编译日志出现60ms/1ms宏后，BIN仍与R107相同。根因分三层：builder曾把60ms宏错误嵌套在stop-on-motion分支；Makefile也只在该分支输出宏；即使宏进入编译，`Servo_Control`仍以`!SERVO_R01_TEST_STAIRCASE`排除阶梯微步路径。已修正三处，并让显式1–3µs端点保持诊断在有界条件下启用路径。产品默认路径未开放。R108/R111均不作为有效行为测试。
- **R112构建/下载**：Ubuntu构建日志确认`SERVO_R01_TEST_STAIRCASE_MICRO_60MS=1`及`SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS=1`。BIN 19,288B，SHA256=`6cb22f53f4efd6a945dc046c7350f4dcbe0dd77d5dbe8553c57b81df0915843f`；2MHz under-reset下载，20,480B读回SHA256=`c739c35f1146b3b9d80a13e40b16396fed832e484d96a42137ffb5809151f8f2`，应用匹配、保留尾区未变、core Running。
- **R112运行结果与新根因**：基线filtered 2315–2317、VDD 3094–3114mV、duty=0。累计−1µs×3到stage3、结果6、反馈确认3；但`fine_exit=4`、`micro_first_pwm_us=0`，说明微步阶段未启动；final raw/filtered净位移约−1 ADC，最大滤波位移2、raw最大5，正/反桥tick 32/6049。代码复核发现微步启动条件同时要求`abs_error<=deadband_count`且同方向误差`>=2`，两条件互斥。该轮不能用于评估1ms反刹。
- **R113定点修正**：移除互斥的deadband上限条件，保留显式R01诊断、有效目标一致及同向误差至少2 ADC的门槛。Ubuntu构建通过；BIN 19,280B，SHA256=`0db5494a4972ab705a2a6111f2c0505fc498cce6da95511c5e7f490644881c2e`。下载后20,480B读回SHA256=`06f86f707e1a286ff4ce89e8614f24a47250e51c1fce7d8a2e8c37ca287715d5`，应用匹配、最后384B保留区相同、core Running。
- **R113受限实测**：六帧基线filtered 2315–2316，active=0、duty=0；基线保护接受2316。累计−1µs×3运行至stage3、结果6、确认3；`micro_first_pwm_us=1430`、`fine_exit=2`（60ms启动窗到时）、最大占空200‰、fine PWM最长连续5ms；反桥6830 tick、正桥0，PA1/PA2计数一致且无pad mismatch。动作后raw/filtered净位移均0 ADC，最大filtered偏移1、raw最大6；active=0、duty=0、core Running，VDD估值3100–3118mV。微步现在确实执行，但在该方向/起点/200‰下没有留下可测位置变化；R01仍未通过。
- **证据**：R112基线`firmware/evidence/r01_eq100_pair_20261204/r112_preflash_baseline_20261206.jsonl`（SHA256=`5f13a582612838d7fce0b3077c657b979a16d8114a303ddb173c28fc7e0fb314`）；R112动作`.../r112_post_test_symbols_20261206.jsonl`（SHA256=`c23a53081585d0f6642d389f4e6f23714a664361dc78f6623a3e68071ca8fe6e`）；R113动作`.../r113_post_test_symbols_20261206.jsonl`（SHA256=`f3498713c0f631c830654ff91148b7c5d7227c0f8a28ccb33f48b8f4b1988c7e`），R113基线为`.../r113_prearm_baseline_20261206.jsonl`。R112/R113读回及下载前备份分别在`build/board_readback/20261206_r112_{preflash,postflash}/`和`20261206_r113_postflash/`；R112/R113构建分别在`build/releases/V10.6_R112_MICRO60_COUNTER1_CUMMINUS3_20261205/`、`V10.6_R113_MICRO_START_FIX_CUMMINUS3_20261206/`。
- **当前板与下一档**：R113，core Running、active=0、duty=0，反馈约2314–2317 ADC。下一轮保持−3µs输入、1ms反驱、60ms窗及所有保护不变，仅将PWM上限/近目标boost从200‰调至220‰，并把相对位置硬限收紧至32 ADC；若仍无净位移则先审查微步PWM连续时间和实际输出时序，不继续盲目加大行程。

## 2026-12-06 R114–R115窄限幅复测

- **R114保护配置错误及结果**：把相对位移限值从212收紧到32 ADC时，绝对锚点仍留在旧值2405；当前实测基线2316，二者差89 ADC。arm后固件立即以motion lock reason=1锁止，状态active=0、duty=0，PA6/PB0与PA1/PA2计数均为0，没有实际电机输出。该次不作为驱动失败或灵敏度结果。BIN 19,220B SHA256=`8ed2fba4f8d6ad45ae62b895d396b494222602b4464c72ad7449f66ed8c3560c`；下载后整片SHA256=`614b2ac71f48edf3e0702e99178c6a770d58d5d0dbe8d37c156fc2ea3ce7b908`，应用匹配、尾384B保持、core Running。修正为绝对锚点取本轮基线2316。
- **R115同向−3µs、220‰**：编译/manifest确认绝对锚点2316、相对位移保护32 ADC、max/close boost 220‰、counterdrive120‰、1ms反驱、60ms微步窗、6秒截止。BIN 19,220B SHA256=`03acef2bb11a9770b0c6daf72d6e17e5855c6cb61829075aaf7cf68666832101`；2MHz under-reset下载后20,480B整片SHA256=`e944e75789af607d83f1ba6995c16cdce11e89cda761ed964b85a43ea43be581`，应用匹配、尾384B保持、core Running。
- **R115实测**：六帧filtered基线2315–2316；arm保护接受2315。累计−1µs×3至1430µs，stage3/结果6/确认3。微步启动标记1430µs，`fine_exit=2`（60ms窗到时）；max duty220‰、fine PWM样本535、最长连续5ms；反桥6877 tick、正桥0，PA1/PA2一致且无pad mismatch。稳态raw/filtered分别约2314–2318/2315–2316，raw最终相对锚点−3、filtered−1 ADC，最大raw偏移8、最大滤波偏移2；active=0、duty=0、motion lock=0、VDD估值3078–3118mV。没有达到稳定可分辨的新位置，R01仍未通过。
- **证据及当前板**：R114 arm结果`firmware/evidence/r01_eq100_pair_20261204/r114_post_test_symbols_20261206.jsonl`（SHA256=`9b3ef76f919e0ab782a5311bceef5d75a9a6c20f444a89a1a222d9af92fc9f40`）；R115基线`.../r115_postflash_baseline_20261206.jsonl`；R115动作`.../r115_post_test_symbols_20261206.jsonl`（SHA256=`4a5915de8d68ca7bbb3a079a761173171a2efb22389499e4d6b3b5b23fc66b39`）。读回分别在`build/board_readback/20261206_r114_postflash/`、`20261206_r115_postflash/`。当前板R115、core Running、active=0、duty=0，反馈约2315–2316 ADC。下轮只把驱动/近目标上限由220‰增加到240‰，其余微步条件不变，32 ADC相对保护和绝对锚点2316保持；若仍无稳定位移，停下加幅，检查PWM有效导通/机械换向消隙的具体轨迹。

## 2026-12-06 R116同向−3µs响应跨过32-count提前返回门槛

- **候选/下载**：max duty/close boost 240‰，绝对锚点2316、相对位置保护32 ADC，1ms反驱、60ms微步窗；1–3µs端点保持、6秒截止。为允许240‰仅在显式限幅阶梯诊断放宽构建门槛：builder/Makefile要求step=1、range≤3µs、position≤32 ADC、绝对锚点有效、timeout≤6秒。BIN 19,220B SHA256=`d9f02cb1b280b28f5f7232a9ed63322884af2606852fcd0cb079c3369f2ca3b3`；under-reset下载后整片SHA256=`da7ebdda92163bf18cd0892ca41ec783ead592d49fd3cd95a8e78e9dc05efb62`，应用匹配、尾384B保留、core Running。
- **基线与结果**：filtered基线2315–2316；保护接受2315。累计−1µs×3到1430µs，结果3、confirm=0，说明安全提前返回而非端点验收成功。滤波反馈最大相对偏移21 ADC，动作后净−7 ADC；raw最大偏移25、净−2；raw/filtered终值分别约2311–2313/2311–2312。H桥最大duty240‰，PA1/PA2反桥1776 tick、PA6/PB0正桥559 tick，各桥臂计数相符、无pad mismatch；active=0、duty=0、motion lock=0、VDD估值3098–3121mV。测试结束的sweep结果3来自32-count保护对应的16-count提前返回阈值触发后回到近锚点区域；因此这不能算作最终3µs端点精度通过，但明确显示240‰时3µs命令触发了明显运动并超过预期小步包络，随后由保护返回。
- **阶段结论/下一步**：20‰增加（220→240‰）使反馈从无可辨位移跳到峰值21 ADC，说明起步/静摩擦阈值附近呈明显非线性；现阶段不再加大占空。下一轮从R116当前停点重新取稳定锚点，保持240‰、1ms反驱和32 ADC保护不变，仅缩短60ms启动窗，减少小命令运动期累积过量；通过标准仍看稳定净位移和命令方向，不能把峰值或保护返回当作通过。
- **证据及当前板**：基线`firmware/evidence/r01_eq100_pair_20261204/r116_postflash_baseline_20261206.jsonl`；动作`.../r116_post_test_symbols_20261206.jsonl`（SHA256=`0d2ab1e4d3269dbd2dc118413fd8cbe82e1de9d389cd4971e293ca97a02ae8ea`）；读回`build/board_readback/20261206_r116_postflash/`。当前板R116B，core Running、active=0、duty=0，反馈约2311–2313 ADC。

## 2026-12-06 R117缩短微步驱动窗

- **修改与构建**：将阶梯微步诊断的“启用”与“驱动窗长度”拆开，新增受构建器/Makefile双重约束的20–60ms窗参数；生产默认仍为45ms，原60ms诊断入口保持兼容。R117仅把微步窗从60ms改为45ms，240‰输出上限、1ms反驱、1–3µs阶梯、32-count相对保护、绝对锚点、6秒超时不变。Ubuntu构建通过，关闭未使用的LCD触摸RX以匹配R116台架镜像并满足Flash容量；BIN 19,220B，SHA256=`67db5c987f404e6914e406946364e1d45ac6d91dd0bd135a940764e6c0b4eda2`。有RX的首轮候选超Flash 204B、已拒绝且未下载。产物`build/releases/V10.6_R117B_MICRO240_WINDOW45_GUARD32_ANCHOR2312_20261206/`，manifest确认窗45ms、锚点2312、最大占空240‰。
- **下载前基线**：R116完整读回已存`build/board_readback/20261206_r116_postflash/`，全片SHA256=`da7ebdda92163bf18cd0892ca41ec783ead592d49fd3cd95a8e78e9dc05efb62`。本轮新增SWD只读12帧/10秒，核心Running、active=0、duty=0；raw 2310–2313、filtered 2311–2313、VDD估值3098–3118mV。R117绝对保护锚点取2312，arm容差设为2 ADC。
- **下载/动作结果**：写前整片SHA256=`da7ebdda92163bf18cd0892ca41ec783ead592d49fd3cd95a8e78e9dc05efb62`；2MHz under-reset下载后整片SHA256=`1f8d609b0ebf62b6bcf7e53948225a890e4d19191a566a618a8a90abb9165a51`，19,220B应用逐字节匹配、应用末端至Flash末尾内容保持，core Running。arm前8帧raw 2311–2313、filtered 2311–2312、VDD 3102–3120mV、duty=0；arm守卫接受2312。累计−1µs×3至1430µs，45ms微步窗超时退出码2，阶段到3后反馈保护执行自动返回（结果码3）；max duty240‰，最长连续fine PWM 5ms，bridge正/反tick分别1109/1874，桥臂计数相等、pad mismatch=0。watch期间raw/filtered范围2296–2324/2295–2323；软件锁存最大锚点位移18 ADC、最大raw锚点位移34 ADC。动作后12帧静止raw 2317–2322、filtered 2319–2321，中位约2320，相对2312锚点约+8 ADC，方向反于目标；最终active=0、duty=0、motion lock=0、core Running，VDD 3078–3121mV。R117未通过；45ms窗仅把滤波峰值由R116的21降至18，仍触发提前返回且停点反向偏移。
- **证据及后续**：写前备份`build/board_readback/20261206_r117_preflash/`，写后读回`build/board_readback/20261206_r117_postflash/`；基线`firmware/evidence/r01_eq100_pair_20261204/r117_prearm_baseline_20261206.jsonl`（SHA256=`062b7ee02d46bd74da851ca8e6aef65cdca1675ac97898cfd1f25c5e6314f63d`），arm/动作窗`.../r117_post_test_symbols_20261206.jsonl`（SHA256=`371699316f461842086ebec231980c37b6088409f5e3488f7500ed7732274498`），静止复核`.../r117_postcoast_symbols_20261206.jsonl`（SHA256=`1ba5163af9d414caf91ebe5421bf3d638579302f682daaad5e34813130b8e99c`）。下一轮只把窗缩至30ms、保持240‰与其他保护，按当前稳定反馈约2320重新定锚；若仍保护回退或反向停点，不再延长/加幅，改查微步刹车时序及raw确认与filtered终点不一致。
- **当前板**：R117，core Running、active=0、duty=0，稳定反馈约2319–2321 ADC。

## 2026-12-06 R118微步窗30ms

- **构建/下载**：在R117诊断基础上只把微步驱动窗从45ms减至30ms；240‰上限、1ms反驱、1–3µs阶梯、32-count绝对/相对保护、6秒超时均保持。BIN 19,220B SHA256=`d0a5b989be5af9a660671c902de1b12d0895c4034a48b2e69d0e81519c042aa7`。写前R117整片SHA256=`1f8d609b0ebf62b6bcf7e53948225a890e4d19191a566a618a8a90abb9165a51`；2MHz under-reset写后整片SHA256=`5cd55e4c57f65373dbc7e8b6c5119e8eb677b8d568a06516d37e136de3271261`，应用逐字节匹配、尾部保持、core Running。manifest核实window=30ms、anchor=2320、max duty=240‰、位置保护32 ADC、关闭未使用触摸RX。
- **R118一次动作**：动作前8帧raw2317–2322、filtered2319–2321、VDD3094–3114mV、duty0；arm守卫接受2320。−1µs×3至1430µs后，watch raw2310–2327、filtered2310–2329；同一滤波位移锁存峰值16 ADC，达到位置保护提前回退门槛。动作最终自动返回并coast，结果码3表示回到锚点容差内，不是端点保持成功；fine exit=4、fine PWM样本165、最长连续5ms，正/反桥tick 593/1686，PA6/PB0及PA1/PA2匹配、pad mismatch=0，max duty240‰，active0、duty0、core Running。动作后12帧raw2311–2314、filtered2312–2313；较动作前filtered中位2320净移约−8 ADC，方向与1433→1430µs映射一致。该方向响应有实测支持，但动作曾触发保护并发生反刹回摆，不能据此判R01整体通过。
- **结论/复测**：将60→45→30ms后，滤波峰值偏移21→18→16 ADC；30ms本轮在停稳后保留了约−8 ADC同向变化，说明死区后3µs命令可带来可测反馈位移，作为R01灵敏度子项的单次方向性证据。由于动作触及保护门槛且仅一轮，下一步使用同一R118镜像、在当前稳定位置重置只读arm基线后同向重复一次；不加占空、不延长窗。重复性通过后再处理累计/直接100µs等效及停点控制。R01整体仍未通过。
- **证据及当前板**：写前/后读回`build/board_readback/20261206_r118_preflash/`、`20261206_r118_postflash/`；动作前`firmware/evidence/r01_eq100_pair_20261204/r118_prearm_baseline_20261206.jsonl`（SHA256=`16d62fe5393f7398756655c52cfb8541993d6fcba70479cf4a47c70660673ddf`），动作`.../r118_post_test_symbols_20261206.jsonl`（SHA256=`db5cca6c1f6db5d38daeedac5151df7641eab76aaea112ee4769ffe9d494896f`），停稳复核`.../r118_postcoast_symbols_20261206.jsonl`（SHA256=`ac36eab97433988384fc8ae7c53819e604753a4033faf42b05588445dbab3de5`）。当前板R118，core Running、active0、duty0，filtered约2312–2313 ADC。
- **R118重复尝试无效原因**：第二次arm守卫测得filtered=2313 ADC（期望2312、容差2），但固件全局`g_r01_prod_anchor_adc`仍是首轮2320；本轮峰值位移30 ADC、raw瞬时峰值104 ADC，coast后filtered约2318–2320，不能作为同起点重复性数据。当前R118程序仅在非staircase arm分支调用`Servo_Control_Init()`，故staircase重复arm没有清除`s_r01_prod_anchor_seeded`等控制状态。源码`src/app_entry.c`已加显式staircase arm前先coast并重置控制器/反馈锚点；R118板未包含此修复。R01仍未通过。下一候选需构建并在同一镜像下验证两次arm锚点均等于各自实时稳定反馈，之后的动作数据才可比较。

## 2026-12-06 R119重复arm锚点修复与−3µs两轮结果

- **源码修复/构建/下载**：显式arm的受限staircase每次开始前先coast并调用`Servo_Control_Init()`，清除上次的控制状态/锚点种子；arm后由当前反馈重新建立位移锚点。仅诊断显式arm生效。Ubuntu构建通过，BIN 19,372B SHA256=`e08ad4fc89effb31f125fd4dd00fdea00e3c9bd1ae9451b25544588337cebdbd`；30ms窗、240‰、1ms微反驱、4ms诊断换向暂停、32-count保护及6秒截止保持。写前R118全片SHA256=`5cd55e4c57f65373dbc7e8b6c5119e8eb677b8d568a06516d37e136de3271261`；under-reset写后全片SHA256=`66e75e2b49d0cd77cae4bf44e24cd3abc22bde6e04a7ba9c3dd94fc2a76f4d9d`，应用匹配、尾部保留、core Running。
- **第一轮**：arm守卫2319通过，重置后`g_r01_prod_anchor_adc=2319`与live反馈相符。−1µs×3到1430µs，stage3/结果6（3个端点确认后coast），fine_exit=5、max duty240‰、微PWM最长连续5ms；H桥正/反tick=428/1196、桥臂匹配。停稳filtered2312–2313，相对锚点约−6至−7 ADC，方向正确；滤波最大位移6 ADC、锁停0，raw最大偏移41（未有同幅filtered响应），active0、duty0、core Running。此轮给出死区后3µs有效运动的强证据。
- **第二轮（已修复锚点）**：arm守卫2312通过，`g_r01_prod_anchor_adc=2312`，证明锚点重置生效。同样−3µs、240‰/30ms窗，滤波峰值位移23 ADC，stage3/结果3为触发回退后coast；max duty240‰、正/反tick=1570/4679、pad mismatch=0。停稳filtered2318–2319，较本轮锚点反向约+6 ADC。第一轮与第二轮停点方向不同，微小改变机械起点后重复性未达标；R01整体未通过。两轮差异提示换向期间4ms测试暂停与参数制动可能叠加，R120仅将诊断换向暂停减为0ms以隔离这一因素；仍保持1ms微反驱、240‰、30ms窗、32-count保护，不提高输出或行程。
- **证据/当前板**：写前/后读回`build/board_readback/20261206_r119_preflash/`、`20261206_r119_postflash/`；基线`firmware/evidence/r01_eq100_pair_20261204/r119_prearm_baseline_20261206.jsonl`（SHA256=`44ef70300cacdb38913d37af8c42e7525550679ac8c15b245c29ad324bf3c6d7`）；第一轮`.../r119_post_test_symbols_20261206.jsonl`（SHA256=`0b04f601a77251d700826d296dec37d71925ff26f089cc27e0ee525083420fef`）及`.../r119_postcoast_symbols_20261206.jsonl`（SHA256=`43073986e58c8b21720a31204ad00099269098525209ff7604e1c7dc19cdff7b`）；第二轮`.../r119_repeat2_post_test_symbols_20261206.jsonl`（SHA256=`7b8c6849be84efed18ef6758a1f0aac8982157d4481e33bf33a0926adf0348c2`）及`.../r119_repeat2_postcoast_symbols_20261206.jsonl`（SHA256=`034bd22e364d940a31e5532808306956019390b13591cc252fc8aac6edcd4428`）。当前板R119，core Running、active0、duty0，filtered约2318–2319 ADC。

## 2026-12-06 R120诊断换向暂停0ms

- **构建/下载**：沿用R119每次显式arm重置锚点修复；只将诊断换向暂停从4ms降至0ms，1ms微反驱、30ms微步窗、240‰峰值、32-count保护及6秒截止保持。Ubuntu构建通过，BIN 19,372B SHA256=`061fff8390d72cba251502d92008ee13880553fbb94562d592a2190cf0648f79`。写前R119全片SHA256=`66e75e2b49d0cd77cae4bf44e24cd3abc22bde6e04a7ba9c3dd94fc2a76f4d9d`；2MHz under-reset写后全片SHA256=`ed99bfd39d11ed238ed7968f9df9a0a1ab5a8374a2cb760e090d1bdaf7e748f8`，应用逐字节匹配、尾部保留、core Running。manifest核实pause=0ms/counterdrive=1ms/window=30ms/max duty=240‰/guard=32 ADC。
- **第一轮**：动作前raw2316–2319、filtered2317–2319、VDD3102–3118mV、duty0；arm守卫接受2318，重置后`g_r01_prod_anchor_adc=2318`。stage3/结果3（位移门槛后自动返回并coast），fine_exit=2、最长连续fine PWM 6ms，max duty240‰；正/反桥tick=956/3765、pad mismatch0。watch raw2314–2321、filtered2312–2320；锁存最大滤波位移18 ADC，最大raw位移54；12帧停稳raw2314–2318、filtered2316–2317，较锚点净−1至−2 ADC，方向大体正确但未稳定保留完整小步位移。active0、duty0、lock0、core Running，VDD3102–3114mV。测试窗0ms后，终点比R119第二轮更接近命令方向，但仍越过16-count保护回退门槛；只能作为刹车时序线索，不是R01通过。
- **结论/下一步**：R119在4ms暂停的第二轮停点反向约+6 ADC；R120取消暂停后，本轮停点接近起点并略向命令方向−1至−2 ADC，峰值仍18 ADC。样本各一，起点也有变化，不能据此确认因果。用同一R120镜像再复测一次；若仍在16-count门槛回退，停止继续微步扫参，转为查清反向阶段的实际持续时间及微步到位判定为何在30ms到时前未能确认运动。R01整体仍未通过。
- **证据及当前板**：写前/后读回`build/board_readback/20261206_r120_preflash/`、`20261206_r120_postflash/`；基线`firmware/evidence/r01_eq100_pair_20261204/r120_prearm_baseline_20261206.jsonl`（SHA256=`800a98c48a515e4d5c8ca27c8bdc011ec1744ae10c036944b155b556bbe3b829`）；动作`.../r120_post_test_symbols_20261206.jsonl`（SHA256=`08431da03ee6a1551d90a43926acc3c39c21bac14c473337c5f45b32f34076f8`）；静止复核`.../r120_postcoast_symbols_20261206.jsonl`（SHA256=`6b762c176efa6e38d7012baab521c7d085a93ea7b9a5b393e9e349a15fd8344f`）。当前板R120，core Running、active0、duty0，filtered约2316–2317 ADC。
- **同镜像复测与回程根因（R120第二轮）**：arm基线filtered=2316，守卫基准2318±2通过；控制器锚点重置为2316。第二轮结果3，fine_exit=2（30ms微步窗到期），峰值滤波位移16 ADC、方向位移−6 ADC，raw峰值偏移21、动作末raw位移−4；正/反桥tick=1565/4936，最大占空240‰，pad mismatch=0。随后12帧coast复核filtered=2318–2322（相对锚点+2至+6）、raw=2317–2322，active=0、duty=0。动作前后净位移不能按“已精准停在目标”解释。
- **代码核实**：`src/app_entry.c`把32-count总行程保护收紧为16-count回程触发线（`position_limit - 16`）；达到后将测试脉宽从1430µs切回1433µs，并等位移回到raw≤5/filtered≤8 ADC后置结果3、coast。因此R120的结果3是夹具保护回程完成，并非微步端点到位。动作滤波峰值确有命令方向位移，随后被保护回程抵消；这解释最终停点接近锚点。下一轮使用现有stop-on-motion诊断：新鲜滤波样本连续3次达到命令方向1 ADC就立即coast，同时保留32-count绝对保护、240‰上限和6秒超时，直接捕获首段方向动作，不再把受保护回程混进终点测量。R01整体仍未通过。
- **证据及当前板**：第二轮动作`firmware/evidence/r01_eq100_pair_20261204/r120_repeat2_post_test_symbols_20261206.jsonl`（SHA256=`54059a20645af58dbf1698b45cb37e79f5e4825fbaf249684d1e18891a1e5e2f`），停稳复核`.../r120_repeat2_postcoast_symbols_20261206.jsonl`（SHA256=`e0de055f971a06c1ca6fba9bb680d45d25c57bf28e6b1a0e03f4d25f37f12718`）。当前板R120，core Running、active0、duty0，coast后filtered约2318–2322 ADC。

## 2026-12-06 R121B方向确认后coast诊断

- **R120重复结果与源码判读**：arm滤波基线2316，控制器锚点2316；30ms窗口到期，动作滤波位移峰值16 ADC、动作末位移−6 ADC，raw峰值21、动作末raw位移−4。测试器按32-count限位的16-count提前回程线，把命令从1430µs恢复到1433µs，结果3表示保护回程后coast。停稳filtered 2318–2322，相对锚点+2至+6。R120重复仍不能验收3µs终点重复性。
- **R121B目的及构建**：为分离首段位移与夹具自动回程，启用已有`STOP_ON_MOTION`阶梯模式：沿1433→1430µs递减；滤波反馈连续3个新鲜样本各自达到命令ADC方向至少1 count后立即coast。30ms微步窗、240‰占空上限、32-count位移保护、2320绝对锚点、6秒截止、0ms诊断暂停、1ms诊断微反驱不变。RX关闭以保持与R120的屏幕固件配置和Flash空间。Ubuntu构建通过，BIN 19,552B SHA256=`de4459a075a27ea417a2e5361c8a4d240d020a70697b8d2a10d3b5be46992d57`。写前R120整片SHA256=`ed99bfd39d11ed238ed7968f9df9a0a1ab5a8374a2cb760e090d1bdaf7e748f8`；R121B under-reset下载后整片SHA256=`ef312d3dd25193c5cc1ade0b9850f90548f2d424b8f9379b834628c7617d1578`，应用与BIN逐字节匹配、尾928B保留、core Running。
- **受限动作结果**：动作前filtered2319–2320、raw2316–2321、VDD3100–3116mV、active0、duty0。arm守卫接受2320，重置后生产锚点2319。诊断阶段stage3、结果8（stop-on-motion三样本确认并coast），方向确认数3；确认时滤波位移−4 ADC、raw相对基线−7，测试期间滤波位移峰值23（峰值变量按raw基线记录）、最大 duty240‰、fine PWM最长7ms、正/反桥tick=0/1005；active0、duty0、core Running。12帧coast后raw2302–2306、filtered2303–2305，较arm滤波起点2320约−15至−17 ADC。
- **结论**：这轮明确证明死区后−3µs路径达到连续方向性滤波确认；也证明“确认后直接coast”并非精确停点，确认点后还发生约11–13 ADC的继续位移。此偏移不是R120保护回程，因为R121B结果8直接coast、未运行结果3回程；它更符合惯性滑行/执行器继续转动，但本轮没有细密的确认瞬间后轨迹，不能定量拆分机械惯性与反馈滤波延迟。R01仍未通过：本轮检查的是诊断coast，不是客户闭环的受控刹车/稳定终点；1–3µs响应重复性及0–1 ADC终点仍待验证。当前板R121B，停稳raw约2302–2306、filtered约2303–2305，active0、duty0。为避免在当前起点再沿同方向把位置推近32-count保护边界，下一步先检查受控反刹是否能在stop-on-motion确认时安全接管；不直接重复coast动作。
- **证据**：写前整片备份`build/board_readback/20261206_r121_preflash_verified/before.bin`；写后读回`build/board_readback/20261206_r121b_postflash/before.bin`。基线`firmware/evidence/r01_eq100_pair_20261204/r121b_prearm_baseline_20261206.jsonl`（SHA256=`476e706beb995d8abeccc7900bb0f8224236c054a699bb1501a21ead35d17997`）；动作`.../r121b_post_test_symbols_20261206.jsonl`（SHA256=`8d73d7d79acaf7f33d550b128345a864af43633f2ba5dedbc5571068cb5c39fd`）；停稳`.../r121b_postcoast_symbols_20261206.jsonl`（SHA256=`0a343bdce64fa27e36ab852f0a1908fefc75b640a2bb3677f888a02f7fcb4949`）。

## 2026-12-03 R57–R61死区后+3µs对照与反刹时长诊断

- **R57累计+1µs×3，默认微步反刹**：在R56反向反馈稳定后重置锚点，+1µs/100ms至stage3；阈值3 ADC、220‰、±220 ADC保护。BIN SHA=`7a9616064b8d5dbcda2c546b65e446c5f33b560d9ef4cbe877b063f96e8f844f`；R56整片=`c00e0d5bf5c986c7d77057bc9fd5100a8a763a7dc069a08620fb3eee31a4fab5`；下载后整片=`f0ca6e66abbe283b33702ffedbc2eda6d39f254cd21e00f5fb999c34858dc508`，应用匹配、尾384B保持。运行结果8、三次确认，触发瞬间filtered +5 ADC；停稳12帧/14.4秒后filtered 2337–2339，较测试锚点2337仅0–2 count。说明即时运动阈值会触发，但标准反刹下停点没有稳定保留3-count位移，不能判累计3µs通过。
- **R58单次+3µs，默认微步反刹**：在同一新方向直接+3µs；BIN SHA=`620de0b452bc9ef91e7a9439024395afe4102cba55a8d6aa1b841f57e4bc7d62`；下载后整片=`123db5e521825d382ad63d628d413008d73c60431bfd1fba73a403c98104133f`，应用匹配、尾384B保持。`fine_exit=5`，滤波最大偏移2、raw最大7；PA6/PB0正桥184 tick、PA1/PA2反刹95 tick，停稳反馈仍约2337–2339。标准反刹下单次3µs未留下可区分的稳定终点。
- **R59单次+10µs，标准闭环**：BIN SHA=`5fec959d933ccb1ca5a5f4a4c339babfe3a9aef6b9f25e8e145eb67a6a5b0c9b`；下载后整片=`6290983abfbd313a9424c6b471fa4736770fd5e62e7fda9518430dfc7daf06f5`，应用匹配、尾384B保持。峰值滤波位移33 ADC、raw瞬时峰值105，正桥359 tick、反桥53 tick；但停稳12帧后反馈约2339–2340，只较锚点2338高1–2 ADC。不能以瞬时峰值算作终点位移。
- **诊断性改动**：新增`SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS`，仅在显式arm的TSSOP20诊断构建可覆盖微步反刹时长，产品默认不变；构建器只允许该选项用于显式微步诊断并核对编译日志。此项用于验证R57–R59的小步位移是否被较长反刹抵消。
- **R60单次+3µs，反刹限为1ms**：BIN SHA=`382c38aa1fc60e5e3a40cd67c3759f9c4184d075959d38c95978374420fa45bd`；下载后整片=`8ce0ab873b70c99375dd84dc31353cc86a64100c87ab347489c09d42327d66d5`，应用匹配、尾384B保持。三次同方向、不同停稳起点复测；停稳位移分别约+5–6、+1–4、+7–9 ADC（后两次起点由前一次终点继续前移）。每次方向一致，active=0、duty=0；第三次结束raw/filtered约2362–2369/2362–2364，测试锚点2355。故1ms反刹下可观察到死区后单次+3µs运动，但重复位移散布较大，尚不能当作产品默认通过。第三轮46个同步诊断样本raw/VDD范围2351–2357/3160–3176mV，相关系数raw −0.062、filtered −0.449；样本短且未独立测PA4/VDD，不能由此宣布VDD影响已解决。
- **R61累计+1µs×3，反刹限为1ms**：BIN SHA=`d43284d16f52c0eabc9f7b2788502a787b8c8cdb140e4bb72fab47487361a742`；下载后整片=`e8ea731ca8710b65a243a7e50ecb5c58210dfe4c0bde2dd3f0bfe6696b48e42f`，应用匹配、尾384B保持。锚点2347 ADC，stage3/结果8/确认3；停稳12帧后filtered 2353–2355，保留+6–8 ADC，raw范围2353–2357。正桥184 tick、反刹41 tick，PA6/PB0和PA1/PA2 MCU计数分别一致，峰值220‰，VDD 3154–3174mV，active=0、duty=0。累计+3µs在此诊断设定和方向下出现稳定位移。
- **阶段结论**：反向命令由R56在累计+11µs时得到新方向运动确认；在该新方向下，R60单次+3µs多次有正向稳定位移，R61累计+1×3留下+6–8 ADC。标准反刹设置下R57–R59更容易出现“运动期有峰值、coast停点回到起点附近”；缩短诊断微步反刹后稳定位移增加，提示刹车时长是主要可调因素之一（因果仍需重复配对确认）。R01的3µs子项得到方向性支持，但诊断反刹覆盖尚未合入生产控制，重复性、0–1 ADC停点误差及同起点累计100µs/单次100µs等效仍未验收，故R01整体未通过。
- 当前板R60B，core Running、active=0、duty=0；当前稳定filtered约2362–2364。读回与候选归档位于`build/board_readback/20261203_r56_postflash/`至`20261203_r61_postflash/`及对应release目录。

## 2026-12-06 R122–R126：停动反刹修正与3µs阶梯响应

- **R122B/C、R123复盘**：新增诊断专用stop-on-motion反向制动窗，产品默认仍为0ms。源码检查先后发现并修正两点：inactive主循环不得提前coast取消反刹；反刹截止时间必须用新鲜`HAL_GetTick()`计算，不能用主循环缓存tick。R122B只下载后未动作；R122C和R123仍只记录约2个反向有效tick，说明当时的截止时序/窗口没有形成有效制动。源码修复在`src/app_entry.c`，构建器/Makefile增加受限的`--r01-stop-brake-ms`选项。
- **R124（1ms反刹）**：BIN 19,612B SHA256=`d2b19e5b450dd4c5d990b637a71fd56898504e81d4eb644665551ed3388ee139`。下载后整片SHA256=`bd90b80819243675001109d2d36c86fe217cadd342ec77ca79aef354353dec77`，应用匹配、尾384B保持、core Running。arm基线2316，+1µs方向变化经3个新鲜样本确认；滤波峰值1 ADC、raw峰值4 ADC、结果8，reverse tick累计仍仅2。说明1ms反刹不足以量化制动后的停点；R01未通过。
- **R125（4ms反刹，两次单步复测）**：Ubuntu构建BIN 19,672B SHA256=`7dd554d0011b3d20abacc93b7c429382889f38a3941ab9ebbb9cb90768dae9dc`，manifest为1–3µs阶梯、stop-on-motion确认1 ADC、反刹120‰×4ms、最大驱动240‰、位置保护32 ADC、绝对锚点2320、硬超时6s。第一次基线2317，结果8/确认3，滤波位移峰值2、raw峰值8；反向桥有效20 tick，PA1/PA2相等、错配0。停稳filtered约2320–2321（相对基线+3至+4）。第二次实际arm基线2319，确认3；raw位移最终+6、滤波停稳约+1，反向桥再增加20 tick、错配0。两轮显示受控反刹已实际接管，净位移仍有差异；不作为重复性或停点精度通过。
- **R125下载失误与恢复记录**：曾误用`servo_swd_ssh.py flash`进行attach写入，pyOCD报目标未暂停，后续整片只读显示Flash头部被擦除且核心Lockup。立即停止动作，并使用已备份R124 ELF通过`download_py32_ubuntu.sh`的2MHz under-reset流程恢复；恢复后整片读回SHA256重新为R124的`bd90b80819243675001109d2d36c86fe217cadd342ec77ca79aef354353dec77`、core Running。随后才用under-reset流程下载R125。今后写Flash只用under-reset脚本；`servo_swd_ssh.py`仅作只读备份，绝不用于flash。R125写后读回SHA256=`6e89ad5b90909b7692b2b4e752a0be1c5b68c74a86b91161b0f2b1dc87380dc9`，19,672B应用匹配BIN，尾384B相对写前不变，core Running。
- **R126（累计到3 ADC才停止）**：相对R125只把运动确认门槛设为3 ADC，反刹仍120‰×4ms，其余保护和方向不变。BIN 19,672B SHA256=`b7d3d91715deed3cecb27aa0b92dd90ba60335ac6bca4497f963e53ec1e9eb5f`；under-reset下载后全片SHA256=`e4065177d8decc646dd0a41a92883974525fd4c8d3ec55c5a07c7fa2c34c3a19`，应用匹配、尾384B保持、core Running。arm起点filtered=2320；结果8且三样本确认；活动期raw峰值偏移24，动作时filtered位移约5；桥forward/reverse累计分别318/132 tick，PA6/PB0与PA1/PA2计数各自相同、pad mismatch=0。约10秒静止复核raw=2327–2330、filtered=2329–2331，较起点约+9至+11 ADC；active=0、duty=0、core Running，VDD估值约3110–3116mV。该结果证明累计+3µs能够触发同向反馈变化，但当前反刹/滤波/惯性组合停点过冲，且仅单方向单轮；不满足0–1 ADC停点要求，不证明双向重复性，也不证明100µs累计/直达等效。R01仍未通过。
- **证据与当前板况**：R124动作`r124_post_test_symbols_20261206.jsonl` SHA=`10363675bc1900a2b504b6507f4be5e7666806a8a3256c5cc96bfa4381e52f92`；R125两轮摘要/静止复核分别见`r125_post_test_summary_20261206.json`、`r125_postcoast_summary_20261206.json`、`r125_repeat2_post_test_summary_20261206.json`、`r125_repeat2_postcoast_summary_20261206.json`；R126动作/静止摘要及最终单帧见`r126_post_test_summary_20261206.json`、`r126_postcoast_summary_20261206.json`、`r126_final_state_20261206.json`（SHA=`95d4458f14401c864083663fe12f2ffc0a33b2b55d40a5c28019ad8fc8e25969`）。当前板R126，core Running、active=0、duty=0，raw=2331、filtered=2330，距离绝对锚点2320约+10 ADC。下一步禁止继续沿增加方向靠近保护线；应从此稳定位置向相反方向做一个同样受限的3µs响应检查，方向死区只计入起动过程，不当作灵敏度结果。之后再调制动时长/占空以缩短停点残差，最后重新做累计100µs与直达100µs同起点配对。
- **R127方向反转测试（更新当前板况）**：从R126稳定点filtered约2331向递减方向运行，配置3个新鲜样本×3 ADC确认、120‰反刹4ms、240‰最大驱动、32 ADC保护、锚点2320。BIN 19,664B SHA256=`b6a028ffa7d6a044957fa47d55b6cfc52a76d2e0a199ebcaf44909375b9b4b3e`；写后整片SHA256=`e75c8b59eb9c365693a6000cbdef86a807407a327d001d84947bd0022406e0d1`，应用匹配、尾384B保持、core Running。stage3、结果8、确认数3；活动期filtered范围约2315–2332、raw最大偏移约39，H桥reverse增量472 ticks、counterdrive forward增量208 ticks，PA6/PB0与PA1/PA2计数分别一致、pad mismatch=0。约10秒停稳后filtered 2314–2316，较arm基线2331约−15至−17 ADC；最终单帧raw=2316、filtered=2316、duty=0、active=0、core Running、VDD约3112mV。此为换向后的首段，死区和起动被包含在3µs阶梯内，故不能当作死区后灵敏度通过；终点越过固定中心锚点约4 ADC，4ms反刹仍没有达到0–1 ADC停点精度。测试后没有继续向该方向运行。
- **R127证据**：写前/后读回`build/board_readback/20261206_r127_preflash/`、`20261206_r127_postflash_verified/`；动作`firmware/evidence/r01_eq100_pair_20261204/r127_post_test_summary_20261206.json` SHA=`bf35c91af58920bbac1c229d27f3a644cf1f9ff45011d4b7e828a43b29cbb330`；停稳`r127_postcoast_summary_20261206.json` SHA=`691f14ed33b2cbca5c1dda97509af0201c7b6a5c266ac5a58338c7bc452d1527`；最终只读状态`r127_final_state_20261206.json` SHA=`45f07a0a18602ea873d3a287b9c76f0e6ec75195d083f960b9dd0ee27cecacec`。当前板R127，core Running、active=0、duty=0、raw=filtered=2316；停止继续反向动作。后续用R56/R60既有“先消除换向死区、再同向测+3µs”证据对照，并从R126/R127的变化时序分析预刹提前量；不要再把一次换向扫动同时当死区和灵敏度结论。
- **R128同向3µs阶梯（换向死区已由前一动作走过）**：相对R127只将绝对锚点重设为2316并保持递减方向；3个新鲜滤波样本各需至少3 ADC，120‰反刹4ms、240‰驱动上限、32 ADC保护不变。BIN 19,664B SHA256=`a527ccccb86fae3ef60e12617bbc106ccb713d3bd58d4e152484531ae9245770`；under-reset下载后全片SHA256=`580f2f056006037754db9fa42b78687adef3c6918cf6094f8989dfd205488886`，应用匹配、尾384B保持、core Running。arm基线filtered=2317，结果8、确认3、在stage2达到动作确认；反桥增量585 tick、正向制动增量205 tick，两对桥脚一致、pad mismatch=0。停稳filtered约2309（相对arm约−8 ADC），raw约2308，VDD约3110mV；最终`active=0`、`duty=0`、core Running。由于R127已在递减方向完成换向段，这轮属于换向死区之后的小脉宽动作，支持该方向累计3µs范围内可获得反馈变化；但停点偏移约8 ADC，未达到0–1 ADC，且重复次数不足，因此只记方向性证据，不判灵敏度/停点或R01通过。
- **R128证据与当前板**：读回`build/board_readback/20261206_r128_preflash/`、`20261206_r128_postflash_verified/`；动作`firmware/evidence/r01_eq100_pair_20261204/r128_post_test_summary_20261206.json` SHA=`f16017696a4fe31b5d2b93ff892666733309599e3ef1b2a3c43b2e3d30c558ca`；停稳`r128_postcoast_summary_20261206.json` SHA=`19ee39393027ed5edd148ca856cbbde3b61602d90cb45c0e36ae611ca99d09c2`；最终状态`r128_final_state_20261206.json` SHA=`68f76e6ac1a8cba11a94020249d7fd20247b6ed093169175cde3fc4bb23d695a`。当前板R128，core Running、active=0、duty=0、raw=2308、filtered=2309，锚点2316下约7 ADC。停止继续递减方向动作；下一步复用客户三组LOGICDATA的提前减速/主动刹车思路，先把stop-on-motion诊断改成基于实测速度提前刹车，再做受限方向配对，避免把过冲重复施加到齿轮。

## 2026-12-06 R129同方向确认阈值A/B

- **构建/下载**：保持R128的递减方向、120‰反刹4ms、240‰最大驱动、32 ADC保护、6秒截止，只将反馈确认门槛从3 ADC改为1 ADC；绝对锚点设为当前读数2309。BIN 19,664B SHA256=`b17729e3dac1c86593a38c07664f4277cfb5b496120ede3900d994b0658820f1`。写前全片SHA=`580f2f056006037754db9fa42b78687adef3c6918cf6094f8989dfd205488886`；under-reset写后整片SHA=`76e16024351aa399699c0256e736ddc905c4ea40f5a228771ec43780dbb01786`，应用匹配、尾384B保持、core Running。
- **首轮**：arm基线filtered=2308；结果8、确认3、到stage2即识别运动；滤波最大锚点位移1 ADC，raw峰值14 ADC。12帧静止后filtered=2307–2308（−1至0 ADC），raw=2306–2309；桥反向增量73 tick、反向制动forward增量21 tick，PA1/PA2和PA6/PB0分别匹配、错配0。单轮结果显示较早确认能把终点留在±1 ADC内，但必须复测。
- **同镜像复测失败**：第二轮arm同样从filtered约2308开始；stage3/result7（源代码含义：达到三步端点保持期后仍未获得3次运动确认，因此coast），确认数0，滤波锚点最大位移5 ADC、raw峰值33 ADC。工具发出停止请求后回读`active=0`、`duty=0`、core Running；raw=2309、filtered=2308、VDD=3102mV。停稳摘要显示raw=2306–2311、filtered=2307–2309。该轮无灵敏度通过，证明R129首轮0–1 ADC结果不可重复；第二轮停止前短暂出现较大的raw尖峰，但最终无持续偏移。
- **结论与当前板**：确认阈值1 ADC在相同方向同镜像下出现一次漂亮停点、一次未确认运动，故不能作为R01通过。两轮还表明只比较最终ADC会漏掉raw尖峰或“窗口内未确认”的失败。当前板R129，core Running、active=0、duty=0、raw=2309、filtered=2308，VDD估值3102mV。停止继续arm；下一步先修复/扩充阶梯诊断轨迹，记录每档命令、采样时刻、raw/filtered、duty及反刹起止，再判断是死区、噪声、执行器响应还是诊断窗口状态机导致不重复。R01整体仍未通过。
- **证据**：R129写前/后读回`build/board_readback/20261206_r129_preflash/`、`20261206_r129_postflash_verified/`；首轮`r129_post_test_summary_20261206.json` SHA=`6e516a483c433ee0a81a28ca9c9532e50d2454d015679d0c5b7b131984c6caf6`及静止`r129_postcoast_summary_20261206.json` SHA=`64bcfe3b3e46f6bfd2b0e17f5899d037e43eb87888aaab5c2d0b1298506b9947`；复测`r129_repeat2_post_test_summary_20261206.json` SHA=`e910e939c585085f22a543bc161c57d5689fc35f918aebf48f39a958eaa10cc3`、停止后`r129_repeat2_poststop_summary_20261206.json` SHA=`67d5ccc74e7102aff98126f613df523b4bca00132d751ebba74cd769994ec7f3`；最终状态`r129_final_state_20261206.json` SHA=`73932bb2908ce03b916fcebb78f35a8a5ef1e54b188b89f0f4c0dc185a586bf5`。

## 2026-12-06 R130–R133保护返回异常诊断与受限复测

- **R130/R131异常结果复核**：R130、R131均报告stage2/result3，但对应摘要显示桥PWM ticks=0、filtered反馈变化不超过约1 ADC；这些记录不算马达动作或R01通过。R131还出现了“结果称已回中但全程零桥输出”的矛盾。源码复核发现阶梯位置限位确认与stop-on-motion确认竞争更新同一`last_feedback_ms`时间戳，位置保护可能跳过新鲜ADC样本；仅靠既有汇总无法解释旧固件为何进入result3，因此旧轮次仍标记为诊断异常，不能倒推为真实动作。
- **R132诊断锁存**：加入限位触发时的filtered/raw位移、ADC采样时间与valid锁存，并扩展`tools/read_r01_symbols_swd.py`读取。Ubuntu构建通过，BIN SHA256=`460ad0a93e51ccf9a91908b8cdad3a982d7d7049083e7f0015934af0c59f277c`。写前R131整片SHA=`e1818bfdfafe48ef18ffaf83442aed0520c14b207b916751d94da8a91e053b9e`；R132 under-reset写后整片SHA=`d86888ec16553400d88b189449c2bf9b5224b40effa49ba80b84a9f6041b7278`，应用匹配、尾384B保留、core Running。R132只读基线filtered约2307–2309、VDD 3102–3114mV、duty=0；未触发动作即被源码审查发现共享时间戳缺陷，因此不把R132作为有效行为测试。
- **R133修复与构建**：位置保护改用独立的`s_r01_test_sweep_limit_last_sample_ms`，保留两次新鲜样本确认；锁存字段和受限配置不变。配置为递减方向1433→1430µs、1µs每档、每档100ms、端点保持1000ms、stop-on-motion确认1 ADC×3个新鲜样本、反刹120‰×4ms、最大duty 240‰、绝对锚点2309±3 ADC、相对位置保护32 ADC、总截止6s。Ubuntu构建通过（text19616/data124/bss2428）；BIN 19,740B SHA256=`6d3c0d7cec24445e7d7790fc86d1925cf554b0d978d3378f5f1fb60e0c5e2f8c`。写前R132整片SHA=`d86888ec16553400d88b189449c2bf9b5224b40effa49ba80b84a9f6041b7278`；R133 under-reset写后20,480B SHA=`8d912b7044aa8eedaa734fd4dc6951a7fd0bda9432c13cab9636acc57e52e007`，整片读回verified、候选版本字符串正确、尾384B保留、core Running。
- **R133第一轮**：arm基线filtered=2308，raw约2305–2310，VDD 3094–3120mV。结果8、运动确认3；reverse bridge累计54 tick、forward制动20 tick，PA1/PA2及PA6/PB0配对相等、pad mismatch=0；最高duty 240‰。raw/filtered最大锚点位移分别约1/1 ADC，最终signed反馈约−1 ADC，结束active=0、duty=0、core Running。
- **R133同配置复测**：再次以2308±3 ADC arm，结果仍为8、确认3；reverse 498 tick、forward制动40 tick，四路配对仍一致且mismatch=0，最高duty 240‰。filtered最终仍约−1 ADC、最大filtered位移1 ADC；raw最大位移约5 ADC，raw峰值相对anchor最大25 ADC。结束active=0、duty=0、core Running。两轮净位置反馈相近，但反向PWM累计相差约9倍，且第二轮raw尖峰明显更大，当前不能把约1 ADC终点变化与实际位移/噪声完全区分，也不能认定重复性通过。
- **结论与后续**：时间戳竞争是源码确认的保护采样缺陷；R133两轮均可实际输出受限H桥并进入运动确认，说明R130/R131零输出不应再归因于桥路硬件。但两轮驱动tick离散、raw瞬态偏大，要求仍未全部通过。下一项保存R133的逐帧遥测并核查PWM起止时刻与同步VDD/ADC，再从已消隙方向重复3µs响应；之后再做同起点累计100µs与直达100µs配对。本轮没有要求用户按键或观察示波器。当前板R133，停在coast，active=0、duty=0。

## 2026-12-06 R134–R139动作轨迹与确认延迟对照

- **R134/R135轨迹**：R134将现有46行微步轨迹缓冲复用于阶梯诊断，每20ms记录raw ADC、控制滤波反馈、signed duty、VDD和紧凑时间戳；R135补上arm时清空计数。使用同一受限配置和2309锚点。R135构建BIN SHA=`dc43bfb94c834cd5ce56187da22372ee9c30c2cbb0e2629479b5b3ce5e0439f6`；写前R133全片SHA=`8d912b7044aa8eedaa734fd4dc6951a7fd0bda9432c13cab9636acc57e52e007`，写后R135全片SHA=`8339b0b62ea19d055bf886074522e13965f0bacc28d1395774e3f67d01b7f628`，readback verified、尾384B保持、core Running。
+- **R135一次−1µs动作**：1433→1432µs的首档即触发result8；最高duty240‰，reverse 492 tick、forward制动20 tick，确认3。动作后30帧raw稳定在2283–2287、filtered 2284–2287，相对2307基线约−20至−24 ADC；同期VDD估值3080–3120mV。轨迹在动作前260ms的raw/filtered大致仍在2306–2309，说明状态快照结束时控制器反馈已 stale；后续停后采样才看到约20-count位置偏移。此结果表明不能只看测试退出瞬间的`ServoStatus`，coast后反馈仍会变化。轨迹JSON SHA=`141b75bab2da50e79e50c53f09d4eb3fb6e9e617c34fc027eb5478dcc4d80787`。
+- **R137同阈值复测**：为适应停后实测位置，将绝对保护锚点调到2287 ADC，其他保护不变；1 ADC×3个新鲜样本确认。Ubuntu构建通过；BIN SHA=`1dccc0248498564b4b33d1a9ef22cc94362607611165b39fae1ce0b331bcf13c`；R135写前全片SHA=`8339b0b62ea19d055bf886074522e13965f0bacc28d1395774e3f67d01b7f628`，R137写后整片SHA=`d7a847c18f0ad3d179280a75f4880646d2a2939faa0fee1f4d7c7cc506636fbf`，readback verified、尾384B保持。arm基线约2286，result8/确认3，命令首档1432µs；reverse62、forward制动20 tick，最大滤波/ raw位移约1 ADC，停后反馈接近基线。结果与R135同阈值但停点相差约20 ADC，显示小信号响应不重复或受启动/负载时序影响，R01不通过。摘要SHA=`74c7fd7818be151643a2e5d31f9dffb24343fd43cb0353e8a98bcce9c61cda57`。
+- **R138 3 ADC×3样本**：锚点2285，递减1µs台阶，首次动作在1432µs、最终到1430µs后确认；result8，reverse1829 tick、forward制动20 tick，驱动样本142、最高240‰。运行期filtered峰值越程约13 ADC、raw峰值约58；停后filtered约2274–2275（相对2285约−10至−11 ADC），raw 2272–2275；VDD 3100–3112mV，core Running、active0、duty0。Ubuntu BIN SHA=`6a7c3e873597519f8b2b66600f3809b74d9d42ef707d4ed57d4ad1b07b2bc5a5`；写后整片SHA=`c2bd4480770b1f514fcce6fad921539555b658305d0905187edf47671699f2d2`，应用匹配、尾384B保持。此轮确认方向性响应，但停点偏差太大。
+- **R139确认样本数对照**：保持3 ADC门槛、只将新鲜样本数3改为1；构建工具/Makefile/固件增加可显式配置的确认样本数，默认仍为3。以当前稳定位置2275±3 arm；result8在stage2触发，reverse530 tick、forward brake20 tick、最高240‰。滤波位移峰值3 ADC、raw最大8、peak delta19；停后raw2270、filtered2269，相对arm基线2276约−6/−7 ADC；VDD3094–3120mV。Ubuntu BIN SHA=`d06208885392ba910138816c1aa4eb444e585e870ac9be7944438694f94c422d`；写后整片SHA=`15ac2f485043260f368e6d283409387d6b09839384e344c476f31a74e91bc2c4`，应用匹配、尾384B保持、core Running。较R138停点改善约3 ADC，但仍未达0–1 ADC，且只单轮。
+- **总体判断与当前板**：R137/R138/R139表明死区已消除的递减方向3µs内能出现可确认反馈变化；但R135与R137同向近似配置一次停后移动约20 ADC、一次几乎回基线，R138/R139停点又相差约3 ADC，重复性和精度均未通过。trace还显示PWM累计量在相似动作间从62、492到530、1829 tick，差异过大；R01不能标记通过。R01控制需要按客户LOGICDATA加入速度相关的提前减速/主动制动和停后残差补偿，不能仅在确认到3 ADC后立刻撤销闭环。当前板R139，core Running、active=0、duty=0、raw约2270、filtered约2269、coast；机械位移窗口仍在绝对锚点2285的±32 ADC内。

## 2026-12-06 R140/R141零PWM误触发根因定位与修复

- **R140锁存证据**：在R139约2271 ADC位置、绝对锚点2285±32 ADC下重复受限配置；R140结果仍为stage2/result3，但四路桥tick全为0。新增锁存字段记录`limit_trip_valid=1`、filtered位移=2270、raw位移=+5、触发sample_ms=25108。相同帧反馈约2270–2272；因此2270不是实际位移，而是保护把绝对反馈当成相对位移。R140 BIN SHA=`d5127d6b74943f7b9373baddc6c49920767feb7c161720f581cd9375589479ad`；写后整片SHA=`84ecb1e0e68e6935be5f8b597e68d8c3f2745ce71bca02645e82d1e956978ff1`。证据`r140_false_limit_trip_20261206.json`。
+- **根因/源码修正**：阶梯监控以`g_r01_prod_anchor_adc`计算filtered位移，但该生产锚点要等首次闭环更新才初始化；监控先运行时值仍为0，引发误触发。R141在显式arm时锁存已初始化的filtered反馈基线，并始终用该基线算测试位移；同时运动确认和位置保护各自使用独立ADC采样时间戳。原先R130/R131 result3零PWM正是诊断程序基线不初始化造成，不能算动作。
+- **R141构建/下载**：阈值3 ADC、确认1个新鲜样本、递减1µs台阶、4ms反刹、120‰反刹duty、240‰最大duty、绝对锚点2285及32 ADC相对保护保持。Ubuntu构建通过，BIN SHA=`f604aaf67894becb4b1c2c673967323a5bc528942e0ca1733ebb31c90fa5fa29`。写前R140整片SHA=`84ecb1e0e68e6935be5f8b597e68d8c3f2745ce71bca02645e82d1e956978ff1`；under-reset写后整片SHA=`24789a7e1b53076bb201477163d25dc960ccfbba5db83a0e9ab3f0d6ff2084b2`，读回verified、尾384B保留、core Running。
+- **R141实测**：稳定arm基线raw/filtered约2272 ADC，首档1432µs即有反馈方向响应；到stage3记录result8、motion confirm=1，limit_trip_valid=0，说明没有再被零基线误触发。驱动reverse1251 tick、forward制动20 tick，max duty240‰；控制滤波峰值位移约4 ADC、raw峰值6、peak delta13。停后raw2262、filtered2265，较arm滤波基线约−7 ADC；VDD估值3096–3120mV。active=0、duty=0、core Running。确认缺陷修复且有实际受限PWM/反馈响应，但停点仍超0–1 ADC，R01不通过。证据`r141_baseline_fix_run_20261206.json`及读回`build/board_readback/20261206_r141_postflash_verified/`。
+- **当前工作结论**：误触发根因已消除。当前阻塞转为单向响应后的控制量/制动严重离散和约7-count停点偏差；下一轮只调整短时反刹强度或提前量，保持±32 ADC保护并以R141停后位置重新核对。不能把R141的局部方向响应当作R01整体通过。

## 2026-12-06 R142反刹时间A/B

- 相对R141仅将反刹窗口4ms增至8ms，反刹duty仍120‰、运动门槛3 ADC/单个新鲜样本、最大驱动240‰、绝对锚点2285及32 ADC保护不变。Ubuntu构建通过，BIN SHA=`9ecd74d8b02de1c3c1aaef6264cba7477ed2544b8483b7cde5d5331d37c33f1a`；写前R141整片SHA=`24789a7e1b53076bb201477163d25dc960ccfbba5db83a0e9ab3f0d6ff2084b2`，写后整片SHA=`1dac0e9fc4f240e28cd5c8739bc838b9da060da33d9f23557d4ce8813c9c29bf`，读回verified、尾384B保持、core Running。
- arm基线raw/filtered约2263，1432µs首档后stage3/result8，反向驱动793 tick、正向反刹44 tick（相比R141的1251/20 tick），最大duty240‰；滤波最大位移约9 ADC、raw峰值47 ADC，停后raw2252/filtered2254，即净filtered位移−9 ADC；VDD 3100–3116mV。active=0、duty=0、core Running。
- 将反刹时长翻倍后，正向桥tick约增加一倍，但停点没有改善（R141约−7，本轮约−9）；高raw瞬态与真实动作仍混杂，现有20ms缓存VDD不能对齐瞬态。该A/B否定了“只延长反刹窗口即可修正停点”的假设，R01仍未通过。证据`firmware/evidence/r01_eq100_pair_20261204/r142_brake8ms_run_20261206.json`。当前板R142已coast，raw约2252、filtered约2254，距离保护锚点2285约31 ADC，暂不再向递减方向测试；下一轮先做只读波形/同步VDD方案并准备朝锚点方向受限复位。

## 2026-12-06 R143速度相关反刹候选

- 基于R142 A/B，诊断停止段由固定反向占空/固定时长改为使用已有`LcdmCustomerBrake_ScaleDuty()`按最近ADC反馈速度缩放反刹；速度进入停止带后提前coast，8ms仍为硬截止，±32-count位置保护保留。起始反刹在确认时立即输出，避免多等一个主循环tick。动作后继续沿用已有轨迹缓存；当前没有增加RAM缓冲。
- Ubuntu构建通过，最终候选`build/releases/V10.6_R143K_VELOCITY_STOP_BRAKE_20261206/`，BIN 20,092B，SHA256=`242cf0729bad40c78823b8bee4fd8949fa4adc63bb02d153aa189c763ea6d2b8`；构建清单中的`src/app_entry.c`哈希与当前源码一致。stop-on-motion后把已有46帧轨迹缓存改为1ms采样，覆盖反刹和停后约46ms的raw/filter/duty/VDD估值。已有R01 jog控制器host回归以`-Wall -Wextra -Werror`通过；它不覆盖新诊断路径，故本候选只完成构建核对，尚未实板验证。
- **当前板仍为R142**，没有下载或新动作；raw约2252、filtered约2254，距软件锚点2285约−31 ADC。R143使用与R142相同的递减方向和绝对锚点，不能在当前反馈位置直接运行，否则新arm的相对保护虽会重置、机械位置却仍靠近旧保护边界。需先从当前coast状态朝锚点方向受限复位，并重新读取稳定位置，再决定是否下载/arm。R01仍未通过。

## 2026-12-06 R144–R146受限FWD复位与停刹过冲

- **R144第一次受限点动**：为把R142约2252–2254 ADC的位置朝旧锚点2285安全移回，R144使用TSSOP20触摸点动诊断，正向(FWD)150‰、单次位置限8 ADC、驱动上限20ms、总截止80ms。写后完整Flash 20,480B、SHA256=`942eed27785f20b91ce341fa021b0dafe5a822097b2664231d25c260ce04acde`，应用匹配BIN、尾384B保持、core Running。SWD注入一次FWD触摸事件后桥计数有变化，反馈约2253→2254 ADC，幅度不足以确认有效移位；active=0、duty=0。结果来自当轮SWD快照，未单独落JSONL。
- **R145点动窗口A/B**：只提高到200‰、最大驱动35ms，其余8 ADC局部限位与80ms硬截止不变。Ubuntu BIN 15,372B，SHA256=`ce3f32a3ad514624afd7aa67addc14d00e7306511208624412f8491fb619e5e7`。写后Flash SHA256=`a6d20f36bb6cfbaf3f31c1769025bd7bbbb86b24f6159c67d9577d22e23f2fca`，20,480B读回验证、应用匹配、尾384B与R144保持、core Running。单次FWD事件原始轨迹近2255 ADC，最终raw约2252 ADC；35ms窗口内没有可重复同向位移证据。读缓存的50帧raw/filter/VDD恒定值只是缓存状态，不是50次新鲜ADC转换，不能用于噪声或VDD相关性结论。证据`r145_fwd_jog_20261206.jsonl`、`r145_static_sync_20261206.jsonl`。
- **R146有限提高占空后首次得到明确方向响应，但停点失败**：将编译器诊断上限开放到300‰（仅bench touch-jog配置），本次实际250‰；8 ADC局部位置限位、35ms驱动上限、80ms总截止保持。Ubuntu BIN 15,372B SHA256=`4fa75f849c76b6c020e7bfda34cf8d32e848f022741aebdcb6accabfa63d7e51`。写后整片SHA256=`65d7af6397afcfe7ef5bb165912a9bd7bbbb86b24f6159c67d9577d22e23f2fca`，20,480B读回verified、应用逐字节匹配、尾384B未变、core Running。动作前raw/filter约2254/2254；FWD段PA6/PB0软件计数一致，之后反向制动计数增加，结束duty=0、active=0。1ms驱动段raw约2251–2257；触发位置保护后在稀疏采样中记录到反向−100‰制动，后续coast raw升至峰值约2282并稳定在2276–2278，较起点+22 ADC；方向链路（FWD→ADC增加）得到一次清楚支持，但+8 ADC局部目标过冲约14 ADC，不能通过停点要求。动作结束时`s_filtered`仍为2254、未跟随raw 2278，表明此诊断分支的标准滤波状态未同步；R01控制/诊断不能把这个陈旧缓存当成动作后反馈。轨迹证据`firmware/evidence/r01_eq100_pair_20261204/r146_fwd_jog_20261206.jsonl`。
- **当前板况及后续**：R146仍在板上，core Running、active=0、duty=0，最新raw约2278、filtered缓存2254、VDD估值3112mV；相对旧锚点2285约−7 ADC。没有继续点动，也没有碰端点。R145与R146都说明20% duty/短驱动不足以确认稳定动作，而250‰/35ms能带来方向正确的明显运动，但该诊断的速度停止判据在稀疏轨迹下低估了停后位移。先修复诊断反馈状态同步、以1ms采样贯穿刹车和coast尾段，并将速度停止改为连续新鲜样本确认；之后以当前安全位置为新局部基线做一次受限复测。R143仍是未下载的另一条生产控制诊断候选。R01整体未通过。

## 2026-12-06 R147–R150刹车轨迹与VDD同步复核

- **R147/R147B诊断改进**：触摸点动控制器现在要求3个新鲜低速样本后coast；撤销单个低速估计造成的提前结束。轨迹从稀疏尾采改为46帧、2ms间隔，并新增独立点动滤波反馈与目标遥测，压缩每帧字段以保持RAM/栈预算。主机回归以`-Wall -Wextra -Werror`通过；R147第一次46×16字节构建因栈余量不足失败，改成46×12字节后R147B链接通过（text/data/BSS=15,264/124/2,900B）。R147B BIN SHA256=`47217f47eb90eee40f96e97adf3328c57a0420d4fe0e5f48a15f36f899ee0614`；写后全片SHA256=`6eeb8ef387c3ea7f5aece73ca908369616ad9f0bc9cd00ac66a613829c9273f4`，应用匹配、尾384B保持、core Running。
- **R147B一次REV结果**：起点点动滤波反馈约2275 ADC、目标2267；REV 250‰、35ms驱动上限。至约34ms仍未出现超过噪声的滤波位移，随后按驱动超时进入coast；正向桥计数0、反向442。coast原始ADC出现大跳变，最大约2370，但点动滤波缓存保持2275，无法把这些raw尖峰当作机构位移。样本没有VDD同步字段，因而未能判断瞬态与供电的关系。证据`firmware/evidence/r01_eq100_pair_20261204/r147b_rev_jog_20261206.jsonl`。
- **R148 VDD配对实测**：新增`ADC_Feedback_RefreshVdd()`仅用于诊断轨迹；每2ms点动轨迹读取位置raw后刷新VREFINT并记VDD及样本年龄，采用VREFINT 15µs稳定等待，不把VDD乘入位置闭环。R148 BIN 15,592B SHA256=`8eaff14e7201ff542e23cb629d80149155e68dfe542c50189de8206851a6941d`；整片SHA256=`3a0500ae62f22f8c3a005804462e2af5e84b2ae0f8547c8822f52dd75b7e2e7c`，应用匹配、尾384B保持、core Running。
- R148一次REV 250‰/35ms实测：配对有效45点raw 2216–2299、VDD 3094–3120mV，Pearson相关+0.123；反馈由约2244降至约2225，反向桥416 tick、正向制动75 tick，方向与ADC符号一致。大raw尖峰与VDD峰值不一致，短样本不支持按VDD比例修正raw尖峰，也不能证明所有负载下VDD影响为零。点动目标8 count，最终约−19 count，过冲约11；R01仍未通过。证据`r148_rev_vddsync_20261206.jsonl`。
- **R149构建宏漏传，不能作为24-count测试**：编译器/板上目标遥测显示本轮实际目标只有8 count。原因是构建manifest已记录`SERVO_R01_TOUCH_JOG_TARGET_STEP_ADC=24`，但Makefile未把该变量转换成C宏；因此R149虽manifest参数写24，真实板上target相对anchor仅+8。该轮FWD反馈最终约+12 ADC，只能作为8-count配置的响应证据，不是24-count行程结果。已在Makefile加入默认值与`C_DEFS`传递，并以R150编译日志核实实际`-D...TARGET_STEP_ADC=24`。同时修正VDD样本年龄在tick边界时的无符号下溢显示。
- **R150真24-count FWD曲线**：250‰、目标步长24 ADC、局部保护32 ADC、驱动45ms、硬截止100ms。BIN 15,596B SHA256=`0b226a3fad4389b902537e277b232ab70621dc448b7979bd47a88eb8448d56a7`；写后整片SHA256=`fd85fa7fbfc3fe9adcf6a377156ba2a5526c6899a34a62d110d4dbf06970be51`，读回verified、应用匹配、尾384B保持、core Running。动作前raw/filter=2250、VDD=3110mV；编译及遥测目标=2274。驱动约38ms后进入−120‰反刹，随后按3个低速样本coast；点动反馈峰值约2300，最终锁存约2267（目标误差−7），raw范围2246–2309；正向桥468 tick、反向16 tick。46个同步点raw/VDD相关系数−0.059，VDD 3092–3118mV；此次大ADC变化仍没有相应VDD比例变化。测试说明目标已正确编译并形成双桥响应，但高速越过目标、制动回摆/噪声仍导致最终误差超限；R01未通过。证据`r150_fwd24_vddsync_20261206.jsonl`。
- **当前板/下一步**：当前R150已coast，core Running、active=0、duty=0；最新raw约2279、点动滤波反馈约2267、目标2274。两方向FWD→ADC增加、REV→ADC减少已有受限动作的方向性证据；VDD同步数据未显示它能解释raw尖峰。当前阻塞是启动死区后速度快速上升、目标越过后短反刹不足/反馈滤波与停点回摆；先以R150连续轨迹分析原始每2ms的驱动—刹车相位，再调整提前刹车距离和速度系数。不可把R149的manifest参数当作真实24-count测试。R01整体仍未通过。

## 2026-12-06 R151–R161受限24-count点动与刹车整定

- **遥测修复**：R152的点动控制器停机后`g_r01_touch_jog_feedback_adc`冻结在最后一次闭环样本，曾把冻结值误读成停点；已在`src/app_entry.c`改为停后继续记录新鲜raw ADC并更新该值。点动轨迹由约90ms延至180ms（固定46×12B、4ms采样），用于区分驱动/反刹与停后滑行。VDD仍同步采样，但不参与位置补偿。R161另在反向速度估计连续3个新鲜样本成立后才确认已反转；host jog regression通过，Ubuntu构建通过。
- **参数试验结果（目标步长均24 ADC、位移保护32 ADC、硬截止100ms；误差用停后轨迹末段7点raw中位数减目标）**：R152 brake lead6、250‰驱动/120‰反刹，FWD误差+8、REV误差−3（仅90ms尾迹）；R153 lead12但反刹基值仍120‰，FWD误差+23。R154 lead12、反刹基值250‰、最低100‰：FWD误差−5；反向首轮（紧接FWD）误差−1；同向REV后两轮分别0与−15。R155延长最大反刹至40ms，REV误差−14；R156最低反刹升至200‰，误差−8；R157 lead18误差+14（欠行）；R158 lead14误差−12；R159驱动/反刹基值200/160‰误差+11；R160驱动/反刹基值225/180‰首轮误差−1，第二轮+22（近乎未走完）。R161加入3样本反转确认后两轮仍为+7、+9。误差散布远大于0–1 ADC要求，不能用单轮恰好命中代替重复性验收。
- **判读**：有限点动复现FWD使ADC增加、REV使ADC减少；反向首轮包含机构消隙，不计作灵敏度。R152–R161同步VDD约3.07–3.13V，raw短时尖峰不随VDD成比例变化，当前不支持以VDD系数修正。多轮停点差异和长尾回摆仍未解释；R01不通过，尚未完成死区后的3µs重复响应、0–1 ADC稳定停点、累计100µs与单次100µs同起点等效。
- **当前板况**：R161已2MHz under-reset下载；20,480B整片SHA256=`38cafe588718da52db9333129bc2f340c5d9e8dcd5bce707fe026a4f5fee15cf`，15,612B应用与BIN SHA256=`41c45709756c0a88057cc396513f17c9ead7de49fc363b2f05191b358010c57b`逐字节匹配，尾384B保持、core Running。最终只读状态active=0、duty=0、raw=2023、VDD=3108mV；无动作保持。证据在`firmware/evidence/r01_eq100_pair_20261204/r152_*`至`r161_*_20261206.jsonl`。
- **下一步**：先以R161最新轨迹复核反转确认是否确实去掉单点速度尖峰早退；再从现有`SERVO_Control`生产微步流程验证死区后的累计3µs与直接3µs，期间分别记录raw、filtered、VDD及刹车双桥计数。24-count触摸点动数据只用于整定，不算作PWM灵敏度验收。端点不触碰。
# 2026-12-07 R188–R192：同次清隙后+3µs响应复测

- **测法修正**：跨镜像重新下载会让桥路coast并丢失齿面预载，不能把“预载后换固件再测”当作清隙后灵敏度。R183起改成单一显式arm固件内先+10µs预载，再无停机地转入+3µs测量；阶段轨迹从+3µs相位开始记录。R181/R182因跨镜像预载丢失作废；R183/R184/R185/R186/R187分别暴露轨迹起点偏晚、初始命令/反馈不匹配或+3阶段没有独立输出等问题，均不作为成功重复。
- **R188、R191、R192三轮同条件有效复测**：+10µs预载40ms、+3µs测量100ms、微步反刹1ms、占空上限260‰、位置保护±32 ADC、1秒硬截止。三轮+3阶段滤波反馈分别约+6、+7、+7 ADC，方向一致。R192从arm反馈2659开始；对齐相位轨迹滤波值2661→2668，正桥503 tick、反刹47 tick；raw峰值位移16不作为位置变化判据。停稳后filtered约2678、命令目标约2677，active=0、duty=0，core Running，VDD约3215–3226mV。由此将“同方向清隙后，+3µs能产生方向一致反馈变化”记为重复支持子项。
- **终点口径复核**：R192的SWD状态快照保存了动作结束时的旧反馈2668，不能把它当作停稳位置。动作后新鲜滤波反馈稳定在2676–2681，最新约2678；当前输入1670µs对应目标约2677，故停稳残差约1 ADC。R192这一轮达到停点门槛，但不证明跨轮/双向重复精度。
- **R192镜像与验证**：BIN 19,112B SHA256=`d46c05f05897ca9849378dc0f90a24905a0eaaa63d095777109e3e8c3df16d1d`；写前R191整片SHA256=`fb57d806565386836d1fd2d54c6b9468e000278883d7b030adc6471ae2b64204`；2MHz under-reset写后整片SHA256=`24e2ae242b2cf75d4e941cd19dc2dd68c6b0fa44d280aa57bee7357fee73455b`，应用逐字节匹配、尾384B保持。证据摘要：`firmware/evidence/r01_eq100_pair_20261204/r188_r192_preload_micro3_20261207.json`。
- **下一项**：针对100µs直达/累计路径约5–6 ADC的终点残差，解析R193C/R195阶段轨迹并整定提前减速/反刹；随后以同方向、尽量同起点复测停点和路径等效。每轮后确认active=0、duty=0并读新鲜稳定反馈；机械端点不触碰。

# 2026-12-07 R193C–R195：100µs直达与累计路径近匹配对照

- **R193C直达+100µs**：Ubuntu构建BIN 19,248B，SHA256=`b3c7945ec782fd83ccb6a4e4815b5863347e18c3d0edda319f3615ca6efd6640`。R192写前整片=`24e2ae242b2cf75d4e941cd19dc2dd68c6b0fa44d280aa57bee7357fee73455b`；under-reset写后整片=`d14991d7f50efbb2e4c2c984a37a45d828e321bb269bfc7e8e84522e3baa3d94`，应用匹配、尾384B保持。基线filtered=2678；30秒读数2824–2829，目标约2822，位移约+149 ADC、稳定误差约+5。峰值滤波位移176、raw峰199；正/反桥2210/1251 tick，最大占空220‰，VDD 3213–3230mV；core Running、active=0、duty=0。
- **R194逐1µs累计−100µs回程**：用于返回同一方向测试区域，不计入+100µs等效组。基线2825；100级递减后，滤波反馈相对基线−138 ADC、峰值−146；停稳回到2682–2685。占空220‰、保护±212 ADC、端点保持1500ms、硬截止6秒；无保护锁止，core Running、active=0、duty=0。
- **R195逐1µs累计+100µs**：BIN 18,600B SHA256=`4f22847c703924a1264d10e83a8a2bd8873d556488ab50406e3d77a0bff12756`。R194写前整片=`54b4adfa2d172b785389e5fab3d611cb71026b034e0e9df07cf07d49e7c84c85`；under-reset写后整片=`b5107b0916129b1cf746c1d25d4d7e1668cc6396135438903518111fa5a009f3`，应用匹配、尾384B保持。基线filtered=2683；累计100级每级20ms，端点保持1500ms；30秒读数2830–2835，对应位移约+149至+152 ADC，目标约2829、稳定误差约+6。正/反桥8625/1410 tick，最大占空220‰，VDD 3222–3243mV；active=0、duty=0。
- **阶段结论**：直达与累计路径的位移差约0–3 ADC，表现接近；两组实际起点相差5 ADC，尚非严格同起点验收。两路径均比0–1 ADC稳定停点容差多约4–5 count。此轮支持“100µs累计总行程接近单次100µs”，但需缩小起点差后复核；终点精准性仍需改进，故R01整体未通过。
- **当前板况与证据**：当前R195，整片20,480B SHA256=`b5107b0916129b1cf746c1d25d4d7e1668cc6396135438903518111fa5a009f3`，18,600B应用与BIN匹配、尾384B保持、core Running；最新filtered=2835、VDD约3222–3243mV、active=0、duty=0。完整镜像读回位于`build/board_readback/20261207_r195_postflash/`；R188–R192子项记录见`firmware/evidence/r01_eq100_pair_20261204/r188_r192_preload_micro3_20261207.json`。

# 2026-12-08 R199/R200：复锚与速度门槛诊断

- **SSH/板况接续**：Ubuntu账户为`andrew`；错误地把`andrewlau`当远端账户曾导致SSH拒绝。使用`andrew@10.211.55.4`恢复连接，未改动密钥或电脑设置。R198D后新鲜ADC反馈从约3310变为2220–2222，故R199以3310为期望基线时被SWD arm互锁拒绝，未触发PWM。只读数据确认当前core Running、active=0、duty=0，raw/filtered约2222，外部输入无效；VDD估计约3.17V。
- **R199下载及保护拒绝**：R199将主动反刹lead从48提高到56 ADC，保持最大占空180‰、位置保护±212 ADC、6秒截止。Ubuntu构建通过，BIN 19,492B SHA256=`dbce4c356da558665896da2680d40ec75f0f783dffabb6663e42f9c68ba9783e`。写前整片SHA256=`aadd5c5a33238eab09ea2af74b46ea071f68ae0c7e1f8b7567c9b4158ed11466`；写后整片SHA256=`d796f14dc7c45e2491d53bc41225177386179c32164ac48c2b39e1570adea629`，应用匹配BIN、尾384B保持。候选锚点仍为旧位置3312；SWD arm看到反馈2222、差1088而安全拒绝。未动作，R199不算运动测试。
- **R200重新锚定**：根据反馈稳定值2221–2223，基于默认映射选1620µs作为基准（默认映射目标约2221），将绝对保护锚点改为2222。R200 BIN 19,496B SHA256=`56e09e69765912387433c83c0e762384e9ab5365f33b16205a627d75839f57c0`；写前R199整片SHA256=`d796f14dc7c45e2491d53bc41225177386179c32164ac48c2b39e1570adea629`，写后整片SHA256=`eb65759b82047fdb21826d2d904079cf504217fb5a098afd786a68cff3ce06a2`，应用逐字节匹配、尾384B保持、core Running。
- **R200单次+100µs**：稳定arm基线2222，目标约2367；最大占空180‰、主动刹车lead56 ADC、位置保护±212、6秒截止。测试实际产生正桥2381 tick、反桥28 tick，四路PWM脚位计数无不匹配，最高占空180‰。停后raw 2390–2394、filtered 2392–2393，目标残差约+25 ADC；保护未触发，core Running、active=0、duty=0。近目标记录的速度估值`precoast_velocity_q4=8`，而触发及维持条件均为严格`>8`，因此主动刹车没有及时介入；这解释了R200过冲。R01仍未通过。
- **诊断修正/下一步**：仅诊断宏启用时，把主动反刹速度门槛从`>8`改为`>4` Q4；产品默认关闭该代码路径。将从当前停点raw/filtered约2392、朝较低命令方向做一次受限100µs单步，以±180 ADC保护验证新门槛；目标映射约2248，理论行程约144 ADC。当前板R200已coast，未再次触发；后续版本需按此当前实测位置锚定。
- **证据与镜像**：R199/R200构建位于`V10.6_R199_ACTIVEBRAKE56_DUTY180_20261207/`、`V10.6_R200_ACTIVEBRAKE56_ANCHOR2222_20261208/`。读回镜像分别在`build/board_readback/20261207_r199_preflash_ok/`、`20261207_r199_postflash/`及`20261208_r200_postflash/`。原始基线、arm拒绝、R200 watch、15组停稳采样和最终符号见`firmware/evidence/r01_eq100_pair_20261204/r199_*_20261207.json*`与`r200_*_20261208.json*`。

- **R201反向返回测试**：因R200结束在2392附近，用当前反馈重新构建锚点2392/脉宽1738µs，反向100µs目标2247，主动刹车lead56 ADC，速度阈值>4 Q4，限幅180‰，相对保护180 ADC，超时6秒。BIN 19,496B SHA256=`5c92ccc021bde155533a463cdbbfe486c2b958c4b81c8a9ea61dca4896e58362`；写前整片=`eb65759b82047fdb21826d2d904079cf504217fb5a098afd786a68cff3ce06a2`，写后=`206e6e9ae8fa203253a362d89e1b2a43bb33ec1769e60113b7a275ead8b59945`，应用匹配、尾384B保留、core Running。arm基线2392通过；反向桥2438 tick、正向制动27 tick，无脚位计数不匹配。停后12次新鲜采样raw2213–2216、filtered2214–2215；测试目标2247，最终低约32 ADC；active=0、duty=0、VDD约3170–3178mV。说明单一低速样本门槛仍会过早撤销制动。
- **R202源码改进**：诊断反刹启动阈值维持>4 Q4；反向驱动不再在第一个低速估算样本出现时释放，而是需三个不同raw ADC采样时刻连续落入±4 Q4速度带；若反馈速度反向超过4 Q4则立即停止反刹。只在显式诊断宏启用的路径生效。当前R201停稳位置约2215、active=0、duty=0；R202将以锚点2215/脉宽1615µs、正向100µs、限幅180‰及±180 ADC保护验证该去抖制动窗口，尚未下载/运行。
- **R202结果及R200–R202参数纠正**：R202已下载并实测：当前稳定raw/filtered约2383，目标2359，停点约+24 ADC；FWD/REV桥tick为2299/26，无脚位不匹配，active=0、duty=0。复核build manifest发现R200/R201/R202实际`DIRECT_HOLD_MS=300`，而R196/R198D为1500ms；短保持导致测试在300ms后结束并撤销内部脉冲，不能把其残差归因于刹车算法，也不是与R198D同条件A/B。之前“低速阈值/三样本造成停点”的推断撤回，速度门槛改动仍待同条件验证。下一轮显式传入`--r01-direct-hold-ms 1500`，保持动作直到闭环有足够时间收敛。
- **R203同条件长保持结果**：显式设置`DIRECT_HOLD_MS=1500`后，从基线filtered2383、基准1732µs执行+100µs，目标2528。BIN 19,572B SHA256=`9b4d0d8819509274280cd634bbdc6802cea633f40f5f14a5f1964a6e50f96c18`；写前R202整片=`11ae2883a16e9c4d5e170e2b9a25370afc84d4ddfaacb227e6afe4e52061a152`，写后=`768970b9983834d40fe37dc398f02f4f73a969a74cfa1754cc55884580be02d3`，应用匹配、尾384B保持、core Running。15秒停稳trace raw2535–2538、filtered2536–2537，目标2528，偏差+7至+9；FWD/REV桥2327/825 tick，最大180‰、无脚位不匹配，VDD3170–3176mV。轨迹约1.1–1.2秒出现−66‰回正输出，但目标误差进入约8-count默认死区后撤销；R01仍未通过。
- **R204死区1实测**：基线filtered约2537、锚点脉宽1837µs，反向−100µs目标约2392；诊断死区1 ADC、主动刹车lead56/速度>4 Q4/连续3个低速raw样本、DIRECT_HOLD_MS=1500、占空上限180‰、±180 ADC及6秒截止。BIN 19,492B SHA256=`adc6235ca9941a5937434c5e074426077da9fc3b187a8c94205eb52dcb9e477e`；写前整片=`768970b9983834d40fe37dc398f02f4f73a969a74cfa1754cc55884580be02d3`，写后=`8e18214c13baccfc73daf19f79a6f0a1ba30c518a387d426874bef85dda9f1b5`，应用匹配、尾384B保留、core Running。12次停稳raw2384–2391、filtered2385–2386，目标约2392，误差−6至−7 ADC；FWD/REV桥4677/2587 tick、无脚位计数不匹配，VDD3162–3174mV，active=0、duty=0。死区1不足以弥补单次测试在1500ms时截止的问题。
- **R205长保持结果**：基线filtered2386、锚点脉宽1734µs，正向+100µs目标约2531，死区1、close boost默认关闭、主动刹车参数不变；DIRECT_HOLD_MS=4000、cap180‰、位置保护±180 ADC、6秒截止。BIN 19,488B SHA256=`96dd9191be95fee6d920607351157678e890fd53c89bbf91cf8190ac0e6ac9a2`；写前R204整片=`8e18214c13baccfc73daf19f79a6f0a1ba30c518a387d426874bef85dda9f1b5`，写后=`68fd6a31aa0d88384706cc59e7f37da780479bf10e7b7c0eb708b7a8154a0178`，应用匹配、尾384B保持、core Running。轨迹从误差+54进入+8后，控制器持续请求−72‰约3秒，raw/filtered仍停在2547–2552 / 2548–2549，目标2531，停点约+17 ADC；反向桥14747 tick、正向2447 tick、脚位计数一致。细小位置误差下−72‰低于本位置的静摩擦启动门槛，不能移动；R01仍未通过。
- **R206小反向回正**：当前基线raw/filtered约2548，脉宽锚点1846µs，反向−12µs对应目标约2531（约−17 ADC）；死区1、DIRECT_HOLD_MS=3000、close-range breakaway上限150‰、最大占空180‰、相对保护32 ADC、6秒截止。BIN 19,344B SHA256=`7878e12138d04b5163834b9c67f56d801f911da00a17cb55098aac1f5e1caeea`；写前R205整片=`68fd6a31aa0d88384706cc59e7f37da780479bf10e7b7c0eb708b7a8154a0178`，写后=`8a6ca4c8f51b3688d65ce10f8c63904add9a8bb254852cd3f46ee91bf6e44922`，应用匹配、尾384B保持、core Running。arm基线2548通过，反桥累计13185 tick、正桥0、最高150‰、脚位计数匹配；12次停稳raw2547–2550、filtered2548–2549，反馈没有可确认位移。该尝试发生在刚完成大幅正向动作后的反向起步阶段，属于反向机构死区/静摩擦确认，不计入死区后的3µs灵敏度失败。
- **R207清隙结果**：基线filtered约2548，反向−30µs目标约2506，max duty220‰、close boost220‰、DIRECT_HOLD_MS=1500、deadband1、绝对锚2548、±32 ADC保护、6秒截止。BIN 19,252B SHA256=`da7ed1ae02bc71c7b760e157a0a53413077f511d06c493ded33aa91fbd3c33db`；写前R206整片=`8a6ca4c8f51b3688d65ce10f8c63904add9a8bb254852cd3f46ee91bf6e44922`，写后=`2f081c0ee14a9720c854c9558642b770ac509526be3939c34c4994e350a5779c`，应用匹配、尾384B保持、core Running。反向桥1247 tick、正向0、最大220‰、无脚位不匹配；相对位移触发保护约−33 ADC后自动coast。新鲜停稳filtered2507–2508、目标约2506，残差+1至+2 ADC；VDD3197–3209mV、active0/duty0。证实较大反向步进可跨过起步死区并接近目标；尚不等于死区后的3µs子项通过。
- **R208结果**：反向预载−10µs只保持40ms，随即接−3µs、最大占空220‰。arm基线raw/filtered约2507，桥反向501 tick、正向0、脚位计数匹配；微步轨迹在前5个采样仍为−220‰，随后归零。最终控制反馈约2490（相对基线−17），SWD后续raw/filtered约2466/2465；控制周期锁存的最大raw位移66、filtered位移17，停后继续滑行/反馈变化，故此轮不能把位移归因于−3µs，R01不通过。VDD约3166–3172mV，没有与反馈偏移同步的明显变化。R208 BIN SHA=`306fb3801dc9be2ceea4be44dc7950289b174c2ace5b06b6efb62c4918a5a4c3`，整片读回SHA=`8e0a6dc46477732ed3395c41fed10eddaef9b988b800873e04a06e5a24ff70c1`，20,480B读回应用区匹配、尾384B与R207基线一致、core Running。证据`firmware/evidence/r01_eq100_pair_20261204/r208_post_action_symbols_20261208.jsonl`及`build/board_readback/20261208_r208_postflash.bin/`。
- **R209结果及微步提前结束根因**：R209在反馈2464–2465 ADC处arm，参数为预载−6µs/500ms、后续−3µs/100ms、max duty150‰、位置限±24 ADC。运行记录显示输入先到1812µs（−6），`g_r01_prod_micro_first_pwm_us=1812`、micro `fine_exit=2`，随后测试已coast；所以−6本身被控制器按“<8µs微步”启动一次性诊断并结束整轮，后续−3没有执行。桥reverse/forward累计272/32 tick；滤波相对锚点最大3 ADC、raw瞬时最大25 ADC，双样本内侧raw保护未锁存；停后raw/filtered约2463–2465，VDD约3172mV。R209不构成−3µs实测，R01仍未通过。Ubuntu构建通过，BIN SHA=`fab5bafc1e4e65021a678d590ec51048bf15eb383943872b8a514b6414ea40ea`；写前R208整片SHA=`8e0a6dc46477732ed3395c41fed10eddaef9b988b800873e04a06e5a24ff70c1`，写后=`84eced96151a78de4eb883e498b84f451bd94fe26ba5b31949fabf7d1299b4d2`，应用逐字节匹配、尾384B与R208一致、core Running。证据`r209_watch_20261208.jsonl`、`r209_post_watch_symbols_20261208.jsonl`、`r209_post_test_trace_20261208.jsonl`及`build/board_readback/20261208_r209_postflash/`。
- **raw保护修复实板结果**：R209 raw最大偏移25 ADC但没有两次新鲜样本确认、滤波最大位移仅3 ADC，保护未误触；桥最终coast。保护编译/实板执行未显示误锁，但没有制造到其保护阈值的有效动作，因此仍未完成保护边界验收。
- **下一步R210**：保持raw双样本提前保护、±24 ADC硬限、150‰限幅；将预载设为−8µs（达到控制器`>=8µs`门槛，走正常闭环定位而不提前启动微步一次性测试），保持500ms，再同方向−3µs测100ms。以当前2464–2465 ADC重新作arm基线。只有确认−8阶段结束后再观测的−3阶段raw/filtered和桥计数，才能用于灵敏度判定；若raw提前保护或反馈漂移越限，立即coast。
- **R210结果**：基线2464–2465 ADC；−8µs预载500ms后，−3µs微步阶段确实执行，首个微步脉宽1807µs。最大占空150‰，reverse/forward桥累计2438/38 tick，PA1/PA2脚位一致、无计数不匹配；micro细调驱动约55ms后因未确认到位移而退出（fine_exit=2）。控制滤波最大相对位移8 ADC、停后净位移约+1 ADC；raw瞬时最大偏移51 ADC，但持续样本/滤波均未确认对应位移，轨迹中出现孤立raw尖峰2515、滤波仅到2471；VDD约3143–3172mV，没有与尖峰同步的大幅变化。结果说明低占空下有PWM但未克服静摩擦，−3µs仍未通过。BIN SHA=`69ae523a856d1893f31a7722fa89e68854f20b3a82f285f7b6b9761a80746ff5`；写前R209整片SHA=`84eced96151a78de4eb883e498b84f451bd94fe26ba5b31949fabf7d1299b4d2`，写后=`cafe59000e24cd176702ceb2b2567007493a10298e6e9d53c434aa725cc9a716`，应用匹配、尾384B与R209一致、core Running。证据`r210_watch_20261208.jsonl`、`r210_post_test_symbols_20261208.jsonl`、`build/board_readback/20261208_r210_postflash/`。
- **下一步R211**：当前coast，反馈约2464–2465 ADC。维持预载−8µs/500ms、后续−3µs/100ms、raw双样本内侧保护及±24 ADC硬限；将最大和近程推力上限从150提高至220‰，使同一微步条件有足够的静摩擦突破能力。先确认−8µs预载未触raw保护，再按轨迹确认−3µs窗口是否产生持续位移；达到保护线即coast，不扩大位置范围。
- **R211结果**：arm反馈2465 ADC；预载−8µs后进入−3µs（首个微步命令1807µs）。max/close boost 220‰、±24 ADC保护；反向累计3412 tick、正向0，脚位计数匹配。微步驱动最长连续5ms，最大filtered位移2 ADC、raw最大5 ADC，净位移约0 ADC，`fine_exit=2`（时间窗内未确认移动）；active0/duty0，VDD约3186–3197mV。说明即使220‰峰值也未在该位置克服静摩擦，R01仍未通过。BIN SHA=`8581b29cba8b470813501d5d9603f1791453f44669f14eeb483d86f2eb2ec923`；写前R210整片=`cafe59000e24cd176702ceb2b2567007493a10298e6e9d53c434aa725cc9a716`，写后=`73505aee439be3ccabfbc00cd08a6cc694cf1a65bb28c93b276aeef41f3cd217`，应用匹配、尾384B一致、core Running。证据`r211_watch_20261208.jsonl`、`r211_post_test_symbols_20261208.jsonl`、`build/board_readback/20261208_r211_postflash/`。
- **下一步R212**：R211微步实际PWM上限为220‰且连续脉冲短；维持−8µs预载500ms、−3µs100ms、内侧raw双样本保护及±24 ADC行程限，将微步最大占空升至260‰、近程推力保持220‰（方向反刹仍限220‰）。此值仍低于此前造成齿轮风险的350‰诊断脉冲。只有出现两次新鲜反馈方向变化且停点仍在保护范围内，才继续缩小参数；否则停机分析驱动脉冲/机械摩擦，不继续增大占空或行程。
- **R212结果**：基线2465 ADC，−8µs预载500ms后−3µs测量。最大duty260‰，微步细调PWM最长连续5ms；reverse/forward tick=3519/0，filtered位移峰值3 ADC、停后净位移约−2 ADC，raw峰值偏移23 ADC但没有连续反馈确认，`fine_exit=2`。VDD约3186–3192mV，active0/duty0。把峰值从220提高至260‰没有产生可确认位移；R01仍未通过。BIN SHA=`1d9adfca052b4379178ef5dcb978975478f5674a20d021fbf2051dc547df0df5`；写前R211整片=`73505aee439be3ccabfbc00cd08a6cc694cf1a65bb28c93b276aeef41f3cd217`，写后=`342fa15024fe5424424cbd7bb34264612ae1ab34016265c404bdf55ad83d5e92`，应用匹配、尾384B一致、core Running。证据`r212_watch_20261208.jsonl`、`r212_post_test_symbols_20261208.jsonl`、`build/board_readback/20261208_r212_postflash/`。
- **R213方法改进**：R212已确认高峰值但每个初始短脉冲仅5ms，机械未确认起步。`src/servo_control.c`和`tools/build_v10_ubuntu.py`/`Makefile`新增仅显式arm直接微步诊断可用的`SERVO_R01_TEST_MICRO_KICK_MS`，最大10ms；默认0保持原行为。设置10ms时仅延长首次无运动确认的正/反推力窗口，仍受最大260‰、raw双样本16 ADC提前保护、±24 ADC硬限和总超时约束，随后恢复原有burst/coast节奏。源码与参数范围已静态核对；R213待构建及实板验证。
- **R213结果**：首次arm被只读基线门槛拒绝（2464→2467，差3 ADC），未动作；8帧后基线稳定在2465–2467并重试。10ms连续kick确实启用（`fine_pwm_longest_ms=10`），峰值260‰，reverse/forward累计3683/47 tick；filtered峰值位移3 ADC、停后净位移0，raw峰值14 ADC，`fine_exit=2`，VDD约3164–3172mV。提高初始连续推力至10ms仍未产生可确认移动，R01不通过。BIN SHA=`48067b38f24724f91420379613b0b0bc4f11e68de2166f529935b41cc84fd96d`；写前R212整片=`342fa15024fe5424424cbd7bb34264612ae1ab34016265c404bdf55ad83d5e92`，写后=`3b0dbcdea54577ae3536c1f21bcf31f24869c5c1df66a7d93e40d340fc8e4ce3`，应用匹配、尾384B一致、core Running。证据`r213_watch_20261208.jsonl`、`r213_post_test_symbols_20261208.jsonl`、`build/board_readback/20261208_r213_postflash/`。
- **R214方法改进**：R213显示峰值有力但60ms微步窗口仍无移动。`SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS`新增仅显式arm诊断可调的60–250ms参数，默认60ms不变；超过60ms需同时满足明确arm、绝对锚点、±32 ADC内保护、max duty≤260‰、direct hold覆盖微步窗口与≤6s总超时。延长的是微步阶段内既有kick/coast节奏，不提高峰值。对应`src/servo_control.c`、构建脚本与Makefile均已修改；Ubuntu构建通过。
- **R214结果（归因修正）**：在反馈约2466 ADC处先−8µs预载；watch轨迹显示输入1810µs时目标已降至2454，且反向duty−220‰已启动，之后输入转到1807µs（再−3µs），raw/filtered下降至约2439/2440。微步阶段reverse/forward ticks=4551/10，`fine_exit=5`表示进入预刹；控制记录最大filtered位移10、raw位移27，停后净位移约−26 ADC，超过旧绝对锚点保护约2 ADC。由于−8µs预载本身已触发目标变化和PWM，R214不能把位移单独归因于−3µs输入；它只证明−8µs指令能产生负向输出和反馈变化，且停车控制未通过。VDD约3158–3172mV。BIN SHA=`ece8a69e902ca0a0f4052d9604a18c02c01705a3002ea1f8d0f45812f9ae021a`；写前R213整片=`3b0dbcdea54577ae3536c1f21bcf31f24869c5c1df66a7d93e40d340fc8e4ce3`，写后=`978ad2330779518efdce39494fef66d96dcb33ac825327bd19b38a47e90866ec`，应用匹配、尾384B一致、core Running。证据`r214_watch_20261208.jsonl`、`r214_post_test_symbols_20261208.jsonl`、`build/board_readback/20261208_r214_postflash/`。
- **下一步R215**：当前coast稳定在2439–2441 ADC。把新诊断锚点设为2440，以相反方向做+8µs预载500ms，再+3µs微步；峰值260‰、初始kick10ms、窗口250ms、near boost220‰、位置硬限±24ADC，raw双样本内侧保护继续；微步反刹窗口从1ms增至8ms。目的为验证相反方向3µs在消除方向死区后也能带来反馈变化，并增加预刹后制动时间以减少R214滑行。若raw提前线或±24硬限介入，立即coast；不再扩大角度。
- **R215结果（归因修正）**：当前板由R214方向反向测试；以2440锚定，先+8µs预载500ms再+3µs。轨迹中+8µs输入1826已把目标从2440改到2451并输出220‰正向PWM，raw/filtered从约2440变到2450/2449，故预载本身已带来约10-count反馈变化；后续+3µs目标2456时，驱动/惯性继续使反馈越过目标，停后约2471，净位移约+30 ADC，超过±24保护约6 count。正/反桥tick=1431/225，VDD约3158–3172mV。R215不能证明“单独+3µs灵敏度”，只证明整段(+8后+3)有方向正确的位移且停止过冲。证据`r215_watch_20261208.jsonl`、`r215_post_test_symbols_20261208.jsonl`及`build/board_readback/20261208_r215_postflash/`。
- **R216下一步**：R215轨迹表明微步预刹条件`remaining_along <= 3 ADC`启动过晚；即使8ms反向刹车仍有约6-count越界。将只对显式arm微步诊断增加可配置的预刹提前量，计划先设10 ADC（默认行为保持3 ADC），保持260‰峰值、±24 ADC硬限、8ms反刹、同方向+8µs消隙预载及新鲜位置锚定。目标是在运动确认后更早启动同一反向制动；若提前量落在尚未消隙的静摩擦区或结果仍越界，则停止继续加大推力，按轨迹重算制动距离。之后必须在单向停点可控前，才恢复累计100µs与一次100µs等效性验证。R01整体仍未通过。
- **R216源码改动（待构建）**：在`inc/r01_raw_prebrake_vote.h`增加微步raw预刹lead参数，默认仍为3 ADC；`src/servo_control.c`将诊断上限约束为16 ADC；`Makefile`与`tools/build_v10_ubuntu.py`增加`--r01-micro-prebrake-lead-adc`并限制非默认值只能用于显式arm、绝对锚定、位置限≤32 ADC、峰值≤260‰、超时≤6s的直接微步诊断。只调整微步预刹触发位置，未改量产默认和输出强度。下一步构建R216，核实编译命令及manifest，再决定是否under-reset下载。
- **R216构建问题复核**：链接溢出均为Flash 256B、RAM 24B。对比R215 manifest发现本次命令漏带`--disable-tjc-rx`，默认打开触摸RX使固件变大；关闭轨迹并未改变溢出，故不是有效修复。新预刹宏与signed距离比较也已显式转为`int32_t`，保持越过目标时负距离语义。按R215相同的RX关闭配置重建，同时保留高分辨率轨迹。未下载、未动作。
- **R216构建与下载**：按R215相同的TSSOP20 LCDM/RX关闭配置构建成功，BIN 19,284B SHA256=`a12e2874e18ae330d5d7d2c29b3b7bedb294b170a8ff1b2ff0c2f4f176d88092`，显式微步预刹lead=10 ADC；其余保持260‰峰值、±24 ADC位置限、8ms反刹、+8µs预载500ms和+3µs微步。2MHz under-reset写入后20,480B全片SHA256=`d35c9c41ce4483371bb885d8374477e6faf2e5e7c64ec742b9c3dc9cae47fac2`，应用与BIN逐字节匹配，尾384B与写前R215一致，SP/PC有效且core Running。写前R215整片SHA256=`e6f28ed9ccd499f80cde88e57272cd651ecf59cbb35c027b87c51ecac04765e3`。
- **R216受保护试验结果**：以2470锚点arm后，固定+8µs预载把输入从1838推到1846，期间保护原因2（raw内侧保护）锁停，状态仍core Running且active=0、duty=0；+3µs阶段没有执行。锁存快照滤波反馈2485（相对锚点+15）、raw2500（+30）；观察期raw异常最大偏移143，filtered最大偏移21，后续静止raw/filtered约2467–2473。FWD/REV tick=1155/36，证实预载期间已有正向输出和少量保护刹车。R216未验证3µs，也未超出±24的滤波硬限；异常raw触发后锁停符合当前安全逻辑。证据`r216_post_test_symbols_20261208.jsonl`及`build/board_readback/20261208_r216d_postflash/`。板上R216仍core Running、active=0、duty=0、保护锁存。
- **R217下一步**：取消会移动机构的固定+8µs预载；当前正向桥已在R215/R216经历同方向动作，因此不切换方向。以最新静止raw/filtered重设锚点，基线命令选取与该ADC映射相符的1838µs，直接单次+3µs；保留±24ADC硬限、raw保护、220‰峰值及10ADC提前预刹/8ms反刹（无预载直接微步arm的构建上限为220‰）。这样才能把反馈变化归因到单独+3µs，并避免把消隙预载混进灵敏度结果。之后再按用户定义的“死区不计，方向已建立后累计100µs≈一次100µs”做等效性对照。R01整体仍未通过。
- **R217构建及写后基线复核**：无预载直接+3µs候选构建通过，BIN SHA256=`d84c9bfd05ec764ada755c24149433b094f6868682f3fe0ec82b8dae074b3c2e`；2MHz under-reset下载并读回20,480B，全片SHA256=`b8aec08c4108c5fedde770b79f0f37816c4ff9c0bc1db829494dae0d2521cd65`，19,284B应用匹配、尾384B保留、core Running。当前候选未arm，active=0、duty=0、四桥tick=0。6帧读数raw2464–2469、filtered2465–2467、VDD3158–3174mV；因此基准由原计划2470/1838再精确调整为filtered锚点2467/基准命令1836µs，避免初始3–5 count误差触发与微步无关的纠偏。R217从未动作；下一版R217B仅调整锚点/基准命令，仍直接+3µs、无预载，准备构建下载。
- **R217B独立+3µs微步结果**：锚点2467 ADC、基准1836µs，直接输入1839µs（+3µs），无+8µs预载。watch显示目标从2467到2471；动作后8帧反馈raw范围2470–2472、filtered范围2471–2473，控制侧signed位移+3、滤波最大位移+4、raw瞬态最大+11；无位置锁，core Running、active=0、duty=0。正向/反向H桥tick=421/136，PA6/PB0与PA1/PA2各自计数一致；最大duty220‰，VDD3162–3174mV。动作引起正确方向的反馈变化且停在±24 ADC保护范围内，故“方向已建立时单独+3µs能动”这一子项本轮通过；还需同向重复及反向经死区辨识后的独立+3µs验证，R01整体尚未通过，累计100µs与一次100µs等效性未测。证据`r217b_watch_20261208.jsonl`、`r217b_post_test_symbols_20261208.jsonl`及`build/board_readback/20261208_r217b_postflash/`。BIN SHA256=`62e473621ba7cb8869777a3e65cdedc598826e7b886e4eccb371b0d2d4f301e1`；写后整片SHA256=`9c839a03259fd6c226a6ca4e68a265cff089356bd659000262a1b23b9154900f`，应用匹配、尾384B保持。
- **R218同向重复结果**：以2471 ADC/1839µs为锚点，再独立+3µs到1842µs，无预载。目标ADC增加2 count；动作后raw 2472–2476、filtered 2472–2474，控制侧signed位移+3、filtered最大+5、raw瞬态最大+19；正/反桥tick=270/260、两组IO计数一致，峰值220‰，无位置锁，active=0、duty=0，VDD3162–3172mV。第二次独立+3µs仍产生正向ADC变化并留在±24限位内，同向灵敏度子项现有2次受限成功证据；R01仍未整体通过，反向死区后的独立+3和100µs等效性尚未完成。BIN SHA256=`e962779f81d89a10a4dbab079cdfb581c514fad78b43afbd3a8b316031df4ea5`；写后全片SHA256=`e9dda10a89ba74625f91628f4f470d49593d8242f253d2fbeb735afe8fb0fb75`，应用匹配、尾384B保留。证据`r218_watch_20261208.jsonl`、`r218_post_test_symbols_20261208.jsonl`及`build/board_readback/20261208_r218_postflash/`。
- **R219反向死区扫描计划**：当前反馈raw约2472–2476、filtered2472–2474，按2473 ADC/1842µs锚定；用已有显式arm staircase功能向递减方向每100ms减1µs，最多扫描8µs，出现3个新鲜且方向一致的filtered ADC样本变化1 count即coast并锁存。峰值220‰、±24ADC总保护、6s硬超时，不反向主动刹车。此轮只量化反向死区并把反馈变化发生时的输入阶数记录下来；确认反向方向已接合后，下一候选从该位置再递减3µs，单独验反向微步。用户要求排除死区后再评灵敏度，不能把死区行程计入失败或灵敏度角度。R01整体仍未通过。
- **R219反向死区扫描结果**：Ubuntu BIN 18,924B SHA256=`1c8ca50623da4c22837a39fda01e0b0388c3cad24053f8627b23c0180db2846e`；under-reset后全片20,480B SHA256=`7e85e9f56d8efacd3bc84a348863157c47d4440df54cb441e4ceee92bba84db0`，应用匹配、尾384B保留、core Running。arm基线2473 ADC；方向递减每100ms走1µs，stage6时命令从1842到1836µs（累计−6µs），检测到3个新鲜样本的filtered−1ADC后结果8即停止；反向桥累计114 tick，正向0，峰值duty220‰。停后raw/filtered回到约2472–2474/2471–2473，位置锁未触发；摘要raw峰值偏移22但确认时raw净delta为0，说明仅有一count滤波位移且未留下清晰净位置差。故反向死区的信号边界暂记为约5–6µs，但受1-count阈值/静止噪声限制，不能作为精确死区定值。证据`r219_backlash_scan_20261208.jsonl`、`r219_post_scan_symbols_20261208.jsonl`、`build/board_readback/20261208_r219_postflash/`。下一步从最新基线直接反向−3µs独立测量；该动作建立在这次递减扫描之后，且不计扫描死区行程。
- **R220反向单步候选构建**：为执行直接−3µs测试，修正`tools/build_v10_ubuntu.py`和`Makefile`的直接微步参数校验，使其接受有符号±1..8µs（原先只放行正数，硬件与控制器本身支持signed方向）。候选沿用R219摸到的反向方向，不再加预载；以最新基线2473 ADC/1842µs作为锚点，−3µs命令、10ADC预刹提前量、220‰峰值、±24ADC保护、8ms反刹。源码已改，R220构建待进行；当前板R219已coast、active=0、duty=0。
- **R220构建校验补充**：第一次构建在Builder的通用1..100µs校验处拒绝了负步长；已同步改为仅在direct-micro模式接受signed 1..8µs，其它测试仍只接受原正步长范围。未下载、未动作；重新构建R220。
- **R220编译期门槛补充**：重新构建时`src/app_entry.c`还存在一个只允许正1..8µs的预处理门槛；已改为直接微步接受−8..−1或+1..+8，非微步仍保持10..100。继续重建验证整条配置链。
- **R220B反向−3µs结果**：签名直接微步候选构建成功，BIN 19,284B SHA256=`b36723e79d74a9e427ec7a364ba13e73ba8f38a5331c56329513d5f22787bc1e`；under-reset下载后全片20,480B SHA256=`30f85423b56cafc82bc36710c6dcadd9c9df6e447f3e77735b84c1672521e0c8`，应用匹配、尾384B保留、core Running。基线2473 ADC/1842µs，直接−3µs到1839µs；控制记录位移−1 ADC，滤波范围2467–2469、控制状态反馈2473，位置锁0；raw瞬态最大偏移20但raw净signed值+1，不作为可信方向位移。反向桥585 tick、正向刹车283 tick，脚位映射计数匹配，峰值220‰，active=0、duty=0、VDD3160–3172mV。方向与输出正确，反馈出现−1 count，处于噪声容差边界；先记为反向微步“待重复”，不能单凭此轮判通过。证据`r220b_watch_20261208.jsonl`、`r220b_post_test_symbols_20261208.jsonl`及`build/board_readback/20261208_r220b_postflash/`。
- **R221反向复测计划**：当前反馈最新滤波约2467–2469 ADC，负向方向已由R219扫描与R220动作建立。以2468 ADC/1839µs作新锚点，无预载再单独−3µs；保留10ADC预刹、8ms反刹、220‰峰值和±24ADC保护，核对第二次停后filtered净变化是否仍≤−1 ADC且 raw尖峰不作为通过依据。之后再推进100µs累积与单次等效对照。
- **R221锚点修正**：R221镜像下载后、未arm前的新鲜采样显示filtered 2472–2474，故2468/1839设置偏低4–6 ADC，可能让预备段自行回正。R221未动作；将改为2473 ADC/1842µs锚点后构建R221B，再执行−3µs同向复测。当前板R221 core Running，active=0、duty=0、桥tick=0。
- **R221B反向重复结果**：按R220B完全相同的镜像参数（锚点2473 ADC/1842µs，直接−3µs、无预载），under-reset后全片SHA256=`30f85423b56cafc82bc36710c6dcadd9c9df6e447f3e77735b84c1672521e0c8`，应用匹配、尾384B保留、core Running。该镜像在前两次同向−3动作中未出现稳定位移；第三次arm后，raw与filtered均最终signed−3 ADC，最大滤波位移3、raw最大偏移5；反向桥501 tick、正向制动241 tick，峰值220‰，无位置锁，active=0、duty=0，VDD3156–3176mV。说明同方向重复施加后终于出现明确的负向反馈；由于前两次动作可能已逐步带过机构死区/静摩擦，这不是完全独立的单次重复通过，而是反向−3µs运动得到首次清晰确认，重复性仍待在新锚点复测。证据`r221b_watch_20261208.jsonl`、`r221b_repeat2_watch_20261208.jsonl`、`r221b_post_test_symbols_20261208.jsonl`及`build/board_readback/20261208_r221b_postflash_retry2m/`。
- **R222下一步**：R221B停点filtered约2469–2472，选新锚点2470 ADC/基准1840µs，继续同方向独立−3µs、无预载，10ADC提前预刹、8ms反刹、220‰峰值、±24ADC保护不变。目标确认负向反馈变化可在新基线上重复；若稳定变化仍仅0–1 count，继续区分输出/死区/反馈噪声，不用raw尖峰定结论。之后开始累计−100与直接−100等效对照，R01整体仍未通过。

- **R222负向−3µs重测**：实际静止反馈已落在2467–2472 ADC；使用新候选锚点2468 ADC/1839µs。BIN 19,196B SHA256=`9fff625b9afe2f45b8edae2a45b57b49884960bf907c6517a4d0a88cec83d57b`。下载前全片SHA256=`30f85423b56cafc82bc36710c6dcadd9c9df6e447f3e77735b84c1672521e0c8`；下载后整片SHA256=`17c0d8fd4eb116f7aa0a81e49287eab30fa082d2b215f3d4ac71d7eaa80ebba4`，应用与BIN逐字节匹配、尾384B与下载前相同、core Running。一次arm因两次基线反馈2469→2472超过稳定门槛而被拒，未动作；后续三次受限arm均在基线容差内。−3µs输入由1839降到1836，桥计数持续增加，峰值220‰、active最终清零、无位置锁；三次结果的滤波净位移约−3、−2、0 ADC，raw有+4/−1/0的净变化且尖峰最高48/44/4，不能把raw尖峰当位移。结论：负向桥输出映射正确，但孤立−3µs越过死区后的反馈重复性仍未达到稳定验收。证据`r222_repeat_watch_20261208.jsonl`、`r222_repeat2_watch_20261208.jsonl`、`r222_repeat3_watch_20261208.jsonl`及`build/board_readback/20261208_r222_postflash/`。当前板在第三次后coast，core Running、active=0、duty=0，反馈约2468–2469 ADC。
- **R223分段死区后灵敏度候选**：依据R219递减扫描的约5–6µs死区线索，配置从1839µs先递减6µs并保持400ms，再额外递减3µs并保持300ms；其余保持10ADC预刹、8ms反刹、220‰峰值、±24ADC保护。目的是分开观察预置越死区的响应与后续−3µs的净反馈，避免把反向死区计入灵敏度。Ubuntu构建通过，BIN SHA256及板上结果待本轮写后校验和实测后补录；R01仍未通过。
- **R223结果与诊断修正**：R223 arm 的 `arm_uwTick` 记录显示固件在命令输入约1833µs预置段后约435ms已退出one-shot，未进入预期650ms后的独立1830µs测量段；预置命令被R01微步逻辑当成完整单次动作并触发提前coast，故该轮不能判定−3µs。为支持规范的“先越反向死区，再测灵敏度”，`src/servo_control.c`仅在显式direct-micro诊断且启用非零预置段时，将预置脉宽设为新的微步参考并让限幅闭环执行预置；后续−3µs变化作为独立one-shot微步测量。其它生产配置与默认控制路径不变。另在`tools/read_r01_symbols_swd.py`中记录arm前uwTick及各快照相对arm elapsed，语法检查通过，便于区分动作阶段；该工具只读/触发监控改动不改变固件输出。R223 BIN SHA256=`1f59cbd81084dea70555df4538525fcceef595cec41a9e141453fb7951f64f50`，应用已与读回匹配；全片SHA256=`38d046c349a1fab31f44ae886ce55036f3e6f24ea2697fa3b252f180c50f2685`，末尾384B保持。R223受限预置期间raw相对锚点尖峰至37、滤波最大位移5；最终active=0、duty=0、未报告位置锁。证据`r223_watch_retry_20261208.jsonl`、`r223_watch_timing_20261208.jsonl`、`r223_post_trace_20261208.jsonl`与`build/board_readback/20261208_r223_postflash/`。
- **R224分段测试结果**：下载前全片SHA256=`38d046c349a1fab31f44ae886ce55036f3e6f24ea2697fa3b252f180c50f2685`；下载后20KB全片SHA256=`3880be11dbd8675dc45f37544c5ebb55975b263b9cfc10f83b57a18753e15a32`，19,252B应用匹配BIN、尾384B保持、core Running。arm基线filtered2471 ADC。时序快照确认−6µs预置命令1833µs、限幅PID duty约−66/−67‰；随后独立−3µs命令到1830µs，目标约2458、误差−13ADC。测量微步轨迹确实启动，反向duty可到−220‰，随后coast/制动；反向H桥累计1641 tick、正向制动120 tick，PA1/PA2与PA6/PB0映射计数一致。停后filtered约2471、净位移约0ADC，最大滤波偏移7；raw出现单帧2410尖峰（raw相对最大约61），末端raw净变化+1，不能作为位移。故“分段程序已走到−3测量段”通过，实体−3µs方向响应仍未通过；未触发位置锁，最终active=0、duty=0。证据`r224_watch_timing_20261208.jsonl`、`r224_posttrace_20261208.jsonl`和`build/board_readback/20261208_r224_postflash/`。R224 BIN SHA256=`9b9971ff0af7eee486b68b6176615e84007734a22e9818b4455e741ffe8b3244`，全片SHA256见上。
- **R225反向1µs阶梯结果**：BIN 19,008B SHA256=`5e31c728189f10a9e170ab4961163fef80c05c462d3bf632ce448c59a7fb6855`。下载前整片=`3880be11dbd8675dc45f37544c5ebb55975b263b9cfc10f83b57a18753e15a32`；下载后整片=`616d9103fb152eefad6616346f9135f6ad75d31afb8795c519802766c015d8fc`，应用完全匹配、尾384B保持、core Running。稳定arm基线filtered约2470 ADC/1839µs。脉宽每100ms减1µs，到第13级1826µs时结果8停止：相对阶梯raw基线2466，净raw−10、确认时filtered同向−2连续3个新鲜样本、阶梯最终filtered净−6；停止后进一步回弹/滑移，后续fresh filtered读数2448–2450。全程≤220‰，反向桥累计3087 tick、正向制动28 tick，PA1/PA2与PA6/PB0映射计数匹配；未触发±24ADC位置锁，结果8后active=0、duty=0。累计−13µs才出现可靠的同向滤波位移；这给出从该起点测得的反向起动输入增量，不应直接等同纯机械backlash定值。证据`r225_watch_timing_20261208.jsonl`、`r225_posttrace_20261208.jsonl`及`build/board_readback/20261208_r225_postflash/`。
- **R226反向−3µs结果及对照纠正**：下载前全片=`616d9103fb152eefad6616346f9135f6ad75d31afb8795c519802766c015d8fc`；下载后20KB全片=`dadef6fe75f23739b772f4dfff11a5f4537eabf7ae692bc457cbf4ffea7ecfff`，19,196B应用匹配BIN、尾384B保持、core Running。基线2448 ADC、pulse1826µs；直接命令1823µs，记录到反向桥390 tick、PWM峰值220‰，微步trace 26帧；结果为微步窗口到期且无确认运动（fine_exit=2），净filtered位移约0，raw峰值仅3，active=0/duty=0，无位置锁。复核manifest发现本次误用0ms初始kick和60ms窗口；而已通过的正向R217/R218使用10ms kick和250ms窗口。故R226强度不足，不能拿来判定反向3µs能力；这项配置差异纠正，不归咎于ADC或硬件。证据`r226_watch_20261208.jsonl`、`r226_posttrace_20261208.jsonl`和`build/board_readback/20261208_r226_postflash/`。
- **R227反向−3µs复测与方法纠正**：候选已下载并完成三次同向受限动作；读回全片SHA256=`9d140e00352be539ace25ee0c8792e94c585d9e7f7077a8b9b2573a70575705f`，应用与19,208B BIN（SHA256=`64634d5c95be577e90e87ae23b3f675d45deb5b6cd6077dbeca107415402fa99`）匹配、尾384B保留。三轮均运行10ms kick/250ms窗口/10ADC预刹/8ms反刹，220‰峰值、±24ADC保护；末轮锚点2449 ADC，−3µs后记录反向桥761 tick、正向桥413 tick，最大滤波位移5/raw瞬态14，最终filtered/raw约2443（相对锚点净变化约−6，但控制器锁存signed displacement为+3），状态active=0、duty=0、无位置锁。首轮与次轮结束反馈分别约净0/−1 ADC及−1/−3 raw，第三轮方向不一致，故−3µs重复性不通过。R227只证明软件确有两向桥输出，不能把异常净位移归因成“电机方向错”或VDD噪音。
- **方法复盘与下一步门槛**：我犯的错误是把“正向+3µs成功”简单镜像成反向−3µs对照，没有遵守用户明确的“方向切换死区先排除，再计灵敏度”。R225记录反向阶梯累计−13µs才出现连续同向滤波变化；R224的−6µs预载不足以替代这个实测清隙量。R227直接在已coast的锚点测−3µs，方向状态不受控，不能作为死区后的灵敏度验收。当前不再做同条件重复刷写；下一轮若继续，只做一组分阶段诊断：同方向−13µs建立运动并确认反馈方向，停稳重新锚定后再做独立−3µs；任一阶段方向不符或反馈达到±24ADC立即coast。若该组仍不能稳定得到至少同向可辨位移，则暂停R01参数搜索，归因转到“PWM能量/机械预载或反馈采样链”调查，不再逐个盲改参数。证据`r227_watch_20261208.jsonl`、`r227_repeat2_watch_20261208.jsonl`、`r227_repeat3_watch_20261208.jsonl`、`r227_repeat3_posttrace_20261208.jsonl`及`build/board_readback/20261208_r227_postflash/`。当前板已coast，core Running、active=0、duty=0；R01仍未通过。

# 2026-12-07 R196–R197：近目标能量与惯性过冲检查

- **R196整体限幅180‰**：BIN 19,248B SHA256=`10f345e6d2477626495bfa5091af26566687ccf64d9123f5ff954654ff050003`；R195写前整片=`b5107b0916129b1cf746c1d25d4d7e1668cc6396135438903518111fa5a009f3`，写后=`ce4cd90cc2e079904b6dcdd5aa82ad0f46100ed304006316b839b16bc8cf0660`，应用匹配、尾384B保持。直达+100µs由基线约2833到稳定filtered约2984–2986，位移约+155 ADC，峰值+166；目标约2977，停后仍超约8–9 ADC。桥forward/reverse=2592/2645 tick，VDD=3211–3222mV，active=0、duty=0。
- **R197近目标脉冲上限80‰**：BIN 19,384B SHA256=`5e766ea3df8e219177dac09871df182618aa85889125710d566e54fde30bba66`；R196写前=`ce4cd90cc2e079904b6dcdd5aa82ad0f46100ed304006316b839b16bc8cf0660`，写后整片=`b9e1ef53dbaa2508fb00fb4bae67e4f7e605defce8302d77b22e08e65fdc8896`，应用匹配、尾384B保持。基线filtered约2986，目标约3131；30秒后filtered=3146–3147，净位移约+161 ADC，停点误差约+15–16 ADC。最大占空180‰；正/反桥2487/2793 tick，VDD=3209–3222mV，active=0、duty=0。
- **轨迹分析及结论**：R196约300ms时反馈已到2965、目标约2977，仍有小正输出；下一100ms采样已到2996才切入−180‰反刹，最终停在约2985。R197近目标正驱动在目标前约10 ADC时停止，但反馈在随后仍从3121到3147，表明惯性继续运动；近目标80‰脉冲/短反向修正未能止住越程。只降低整体占空或近目标脉冲不能解决停车距离估计偏小的问题。下一步应基于实际速度增加诊断专用提前主动反刹门槛/制动控制，再用±212 ADC保护、≤180‰及限时动作验证；先做一轮，停点好转后再复测，不触机械端点。
- **当前板**：R197，整片SHA256=`b9e1ef53dbaa2508fb00fb4bae67e4f7e605defce8302d77b22e08e65fdc8896`，core Running、active=0、duty=0，filtered约3146–3147；R01仍未通过。轨迹和配置摘要见`firmware/evidence/r01_eq100_pair_20261204/r196_r197_brake_probe_20261207.json`。

## 2026-12-08 R227–R228：反向清隙后灵敏度复核

- **R228下载前状态**：拆除USB HUB后DAPLink恢复枚举。R227写前整片备份SHA256=`9d140e00352be539ace25ee0c8792e94c585d9e7f7077a8b9b2573a70575705f`；新鲜静止反馈raw 2439–2442、filtered 2440–2441、VDD 3211–3222mV，core Running、active=0、duty=0。
- **R228构建与镜像核验**：以anchor ADC=2442、pulse=1821µs构建；预载−13µs保持400ms，随后独立−3µs；kick10ms/window250ms、预刹10ADC、220‰峰值、默认反刹时长、±24ADC位置保护及6s超时。为满足Flash/RAM余量关闭该诊断镜像的LCD触摸RX，控制/反馈路径不变。BIN 19,376B SHA256=`3740bf4b6fa88bd7c01b2eb2f77a1d493af9e2b2dd42e7203db97f93a24e10d7`；under-reset下载后整片SHA256=`bd90321896e7bd536a52699f97785492f9e0af762d86e0d9e2ba376f65153fe9`，应用逐字节匹配、尾384B与R227一致、core Running。读回及manifest位于`build/board_readback/20261208_r228_postflash/`和`build/releases/V10.6_R228_CLEARANCE13_MINUS3_RXOFF_20261208/`。
- **R228实测判定**：arm基线2441通过。输入先到1808µs（−13），再到1805µs（独立−3）；reverse桥累计3994 tick、forward制动128 tick，PA1/PA2计数相等、无错配，峰值220‰。预载400ms没有得到明确同向反馈；之后raw有孤立低尖峰2356（相对锚点−85），filtered最低约2430后回到2440–2442，不能认作持续机械位移。锁存filtered displacement +4、raw净位移0，最大滤波偏移11，active=0、duty=0、无位置锁，VDD约3213–3226mV。R228未通过；它说明固定时长−13µs预载不等于已经确认越过死区，且微步分支在无确认位移时以fine_exit=2结束。不能把这轮归类为“死区后−3µs测试成功/失败”，因为死区是否真正清除没有被反馈确认。
- **下一步**：不再重复固定400ms预载。用逐1µs递减阶梯，持续到新鲜滤波反馈连续确认负向运动才结束清隙；以该停点重采稳定锚点，再进行独立−3µs。继续保留±24ADC和限时保护；若清隙阶段最大受限输出仍没有方向一致的滤波变化，则停止调微步参数，转查PWM端实际能量与反馈采样链。R228的动作后只读快照显示raw/filtered约2441、active=0、duty=0、core Running。
- **R229阶梯清隙结果**：构建关闭LCD触摸RX，采用1821→1801µs逐1µs递减、每级100ms、等待3个新鲜滤波样本确认至少1 ADC负向变化后coast；限幅220‰、位置保护±24ADC、6s截止。BIN 18,908B SHA256=`25e5ce7b29b06e246e24d8fe15d025cc32bc4daec13a1641330b958fcce5f9fb`；整片读回SHA256=`53ff3187550203c0ee38717b0862da4a1e1d2d0c499ad9247b7ef481be8e0af0`，应用匹配、尾384B与R228相同。arm基线2441；阶梯走到20µs端点，结果7（未确认运动），reverse桥9725 tick、forward 0、脚位计数无错配，峰值220‰；反馈raw约2441–2443、filtered约2441–2442，最大滤波位移1、raw最大位移5、VDD约3209–3220mV。说明较长同方向PWM计数仍未在220‰下形成确认位移；R01未通过。证据在`build/board_readback/20261208_r229_postflash/`及相应release manifest。
- **R230受限占空递增后清隙结果**：只为明确受限阶梯将max/close-boost从220提高到260‰；新增构建门槛仅允许在显式arm、递减stop-on-motion、1µs步进、总跨度≤20µs、位置保护≤24ADC、绝对锚点有效、6s截止时使用该值。同步更新`tools/build_v10_ubuntu.py`、Makefile及`src/servo_control.c`编译期保护。BIN 18,920B SHA256=`ac63a8693aefa6d174f4039dbca676c95d9fa813720ef32a00d00018542adebf`；整片SHA256=`db8dbd7253ead3a5f0b799f2f52e70dacb3d792911baeadf286dc9a107c9dd7a`，应用匹配、尾384B与R229相同。稳定arm基线2442；阶梯在第6级（pulse1815µs，累计−6µs）触发结果8，3个新鲜滤波样本确认至少−1 ADC，峰值滤波变化−3；随后自动coast。峰值260‰，reverse桥96 tick、forward 0、PA1/PA2计数相等，active=0、duty=0、无位置锁；停稳raw/filter回到约2441，VDD约3209–3228mV。该结果首次标记出反向运动起始阈值约−6µs（在本基线、该限幅下），但只有1ADC最小确认且停后回到基线，不能算独立−3µs灵敏度或稳定位移通过。证据`build/board_readback/20261208_r230_postflash/`、`build/releases/V10.6_R230B_REVERSE_CLEARANCE_D260_20261208/manifest.json`。
- **下一步R231**：沿R230已建立的同向机械预载，在该停点重新确认ADC，再独立施加−3µs微步；使用已成功的10ms kick/250ms窗口、预刹10ADC和不超过220‰峰值，方向确认后读取停稳反馈。该项不再重复扫描死区；若−3µs结果仍回到噪声带，则说明起步阈值的瞬态确认不能代表可保持位移，转查当前闭环的实际输出/反馈关系。全程限位±24ADC，不触端点。
- **R231反向−3µs复测**：R230清隙后停在1815µs方向端，重新锚定filtered约2441ADC/1815µs，独立命令1812µs（−3µs），无预载；微步kick10ms/window250ms、预刹10ADC、默认反刹、最大220‰、±24ADC保护。BIN 19,336B SHA256=`808bdae22e0d4722550187321462344486cc4b264825b42738ce04e4e526b54f`；写后整片SHA256=`2f3e9005454b8d7aa2724bad9bec8fa81df3f7b9d9df74abd597e53d56e722ed`，应用匹配、尾384B保持、core Running。arm基线2441通过；−3µs后反向桥510 tick、正向反刹66 tick，PA1/PA2与PA6/PB0计数相符、无错配，fine_exit=5（到预刹段），最大滤波位移6 ADC、锁存signed位移−6，raw峰值−13，峰值duty220‰。测试后约5.8秒只读raw 2429–2434、filtered 2429–2432，方向为稳定负向变化；VDD约3207–3222mV，active=0、duty=0、无位置锁。判定：在R230同方向清隙后，单独−3µs已得到明确且停后持续的负向反馈变化，**反向3µs灵敏度子项本轮通过**；仍需同条件重复确认。终点未满足0–1 ADC（锁存目标误差约2 ADC，停后滤波位置变化约−9至−12 ADC），因此停点精度不通过，R01整体未通过。证据在`build/board_readback/20261208_r231_postflash/`及`V10.6_R231_CLEARANCE6_DIRECT_MINUS3_20261208/manifest.json`。
- **R232同向复测**：基于R231停后反馈，重新锚定约2432ADC/1807µs，再单独−3µs到1804µs，沿用kick10ms/window250ms、预刹10ADC、默认反刹、最大220‰、±24ADC保护。BIN 19,336B SHA256=`37cb5726cf9edd186c75a0678a9cd3c97d1434fe7771cfb610a887bc06ca5847`；整片SHA256=`539b335e7574e645f40a4cef9118bef59191b799380b8fad058aa59096a72749`，应用匹配、尾384B保持。arm反馈2432通过；反向桥111 tick、正向反刹83 tick，PA1/PA2/PA6/PB0计数无错配，fine_exit=5；最大滤波位移2、锁存signed净位移+1、raw最大5/净+3，VDD3213–3218mV，停后filtered约2431–2432，active=0、duty=0。该轮没有复现R231的稳定负位移，故反向−3µs子项的重复性仍未通过；不能将单次R231当作稳定结论。证据在`build/board_readback/20261208_r232_postflash/`及`V10.6_R232_REPEAT_CLEARANCE6_MINUS3_20261208/manifest.json`。
- **下一步R233**：仅将显式arm的−3µs微步峰值从220提高到260‰，保留10ms kick、250ms窗口、10ADC预刹、同方向基线、±24ADC硬保护与6s截止；该增幅参照R230清隙阶段在260‰下才出现方向一致的3样本响应。若仍无重复位移，暂停调高占空，转查实际电机端能量/机械负载和反馈链路。R01整体未通过。
- **R233实测结果**：因USB Hub已拆，DAPLink恢复。R233以稳定反馈2432ADC/1807µs为锚，单独输入−3µs；kick10ms/window250ms、预刹10ADC、反刹参数不变，峰值260‰、±24ADC保护、6s截止。BIN 19,340B SHA256=`bb3a388524da79df95e799322512ad1cec82a696d55e8654155b84a910d31a3b`；写前R232整片SHA=`539b335e7574e645f40a4cef9118bef59191b799380b8fad058aa59096a72749`，写后整片=`dd33ef12ed8290757e5f9b94b1f62ef3e696093e705c7fa9f67273c25dc05c7d`，应用匹配、尾384B保持、core Running。arm接受；反向/正向桥tick=72/98，PA1/PA2与PA6/PB0无计数错配；最大filtered位移2ADC、signed净位移−1ADC，raw最大偏移5/净0，VDD3192–3222mV，active=0、duty=0、未触发位置锁。`fine_exit=5`且最长有效微步PWM约7ms，动作迅速转入预刹，故增加峰值占空没有改善重复性；R01仍未通过。证据为`build/board_readback/20261208_r233_preflash/`、`build/board_readback/20261208_r233_postflash/`及`V10.6_R233_DIRECT_MINUS3_D260_20261208/manifest.json`。
- **R234验证假设**：R233目标初始误差仅约−4至−5ADC，10ADC预刹窗口覆盖整个目标距离；出现`fine_exit=5`且反馈未动，表明预刹过早是可检验原因。下一轮只把微步预刹lead从10降到2ADC，保留260‰、10ms kick、250ms窗口、−3µs、±24ADC硬限和6秒截止。若反馈开始稳定同向移动，再以该轨迹继续评估停点；若仍无位移或接近±24ADC保护则coast并转查实际电机端PWM/负载，不再增加占空。
- **R234实测结果**：锚点2432ADC/1807µs，直接−3µs；仅将预刹lead由10降至2ADC，其余沿用R233（kick10ms/window250ms、峰值260‰、反刹上限220‰、±24ADC及6s硬限）。BIN 19,340B，SHA256=`c108fbc00310b060aedad53dfc910e740746dbacac475762417655e58a7c45fa`；写前R233整片SHA=`dd33ef12ed8290757e5f9b94b1f62ef3e696093e705c7fa9f67273c25dc05c7d`，写后=`e9ab5c42eeddf96e8a2557f2d201fee501f460a53b73fb43f403f962d768e98e`，应用匹配、尾384B保持、core Running。arm接受（live 2431）；reverse/forward ticks=130/74，无脚位计数错配；fine_exit=5、有效微步PWM最长约5ms；filtered净变化−1ADC、最大相对位移1，raw最大偏移7/净+3；VDD3199–3224mV，无位置锁，active=0、duty=0。降低预刹lead没有改变结论，原假设不成立为主因；R01仍未通过。读回见`build/board_readback/20261208_r234_preflash/`与`20261208_r234_postflash/`。
- **R235下一验证**：R233/R234均出现早期反刹且制动桥tick与反向驱动接近。保持−3µs、260‰峰值、2ADC预刹、kick10ms/window250ms、±24ADC和6秒硬限，只把显式诊断反刹时长钳制为1ms，验证刹车是否把微步刚产生的微小位移抵消。若仍未得到方向一致且停后可辨的滤波位移，不继续调占空/时长，改用1ms轨迹证据定位阶段和实际PA端PWM。
- **R235与R236同条件重复**：R235 BIN 19,288B SHA256及R236 BIN相同，R236写后整片SHA256=`be8d6fd6d6507985c59c9cd2433998335b4fd0b3e10781e1197f785072d2117e`，应用匹配、尾384B保持、core Running。R235锚点2432/1807µs、−3µs、260‰、预刹2ADC、反刹1ms、±24ADC。首次测试reverse/forward ticks=296/72、无脚位错配；raw轨迹2433→2425，滤波到2429，随后停稳滤波2426–2429，方向一致变化约−3至−6ADC，active=0/duty=0；这是单次响应。R236按新停点重锚2428ADC/1804µs后同条件重测，arm反馈2429接受；reverse/forward ticks=114/46，无脚位错配，fine_exit=5、PWM最长5ms，filtered最大偏移1/净0、raw净+1，停稳反馈约2428，故没有复现。两轮均未触位置锁；R01灵敏度重复性仍未通过。R235/R236读回目录分别为`build/board_readback/20261208_r235_postflash/`、`20261208_r236_postflash/`。
- **R237两阶段复核**：上一轮R235/236在直接微步前没有重新用反馈确认清除反向死区，不能当作严格“死区后−3µs”的重复对照。先从当前反馈重新做反向1µs阶梯，最多20µs、260‰、±24ADC保护，需3个新鲜滤波样本确认至少1ADC负向变化才停；若确认，再重锚并构建独立−3µs测试。任何位置保护/超时均自动coast。整体R01仍未通过。

- **R237实测与R238处理**：R237递减阶梯运行到第6级时误触发位置保护：滤波锁存约+29ADC，但raw瞬时曾高出锚点约+122；VDD仍约3.20V，随后coast时反馈回落到基线附近。该次无法证明真实机械位移方向，暴露出PWM期间PA4尖峰被滤波后误触发位置门槛。R238只在显式arm诊断镜像中启用8-count/次的滤波输入跳变限制（产品默认仍按储存参数），并保留1µs×20级、每级100ms、3个新鲜样本确认、260‰峰值、±24ADC及6s截止。R238 BIN 18,824B，SHA256=`39b986bdf7bc4e0df444d1574137608c6c6e73fdb1a227102245a88581280f64`；写后整片SHA256=`3f14ef1141d0a8f1fa1b46189b6906cec31f4618aca2d629d5d645a8eda7ef96`，应用匹配、尾384B保持、core Running。arm前反馈raw2421–2424、filtered2422–2423、VDD3207–3220mV。阶梯在第5级（1804→1799µs）触发结果8，reverse bridge累计2210 tick、forward0，PA1/PA2计数相等；触发时记录filtered相对基线约−3ADC、确认计数3，随后自动coast。峰值raw偏移记录46ADC；高频轨迹中PA4 raw多次到2519–2535，而同时VDD约3209–3218mV，说明仅看VDD平均值不足以排除PWM相关采样干扰。coast约10秒后raw稳定2397–2401、filtered2398–2400（较arm低约21–25ADC），active0/duty0、VDD3211–3222mV。该停后位移可能包含真实机械滑行，也可能叠加PA4瞬态/电位器扰动；R238不能当作−3µs通过，也不能把清隙起点精确定位到第5级。证据：`r238_clearance_watch_20261208.jsonl`、`r238_final_symbols_20261208.jsonl`、`r238_postcoast_20261208.jsonl`、`r238_settled_baseline_20261208.jsonl`及`build/board_readback/20261208_r238_postflash/`。
- **R239下一步**：USB HUB移除后SWD连接恢复，R238读回和监控成功。为避免继续用阶梯检测本身的ADC阈值决定停点，下一轮从当前coast稳定值2398ADC与映射匹配脉宽约1788µs重锚，只执行同方向独立−3µs；占空上限220‰、位置保护收窄至±12ADC、6s截止，保留显式arm和ADC跳变限制。先核实arm基线稳定、桥初始为coast，再启动并记录运动轨迹与停后稳定值。若PWM下raw再次出现大幅跳变，将以实际PA4四次子样本和相邻VDD数据判别，不能把单个filtered确认当成通过。R01整体未通过。

- **R239/R240C结果与方法纠正**：R239第一次arm未传运行时步进，实际留在1804µs，没有形成有效−3µs动作；之后显式传−3µs的轮次触发“反馈趋势反向”保护，不能据此判断编译默认方向。R240C修正直接微步入口：运行时step=0时采用编译配置的signed `SERVO_R01_TEST_STEP_US`；仅在实际H桥输出非零时请求一批PA4四次转换及紧邻VDD样本。R240C BIN 19,588B SHA256=`76fc736db26c06d21a3156a3f89e4ff72737ac9b3c549751cc84512bc917b477`；写后整片20,480B SHA256=`0ab8e65a633a720f6051bffa4f4507e47f16a3c53fbaaa8e5f74604e1bec5d90`，应用逐字节匹配、尾384B与写前一致、core Running。
- R240C arm基线raw 2407–2409、filtered 2409、VDD 3213–3218mV；用编译默认−3µs（未传运行时覆盖）后，命令1804→1801µs，H桥最大duty 220‰，reverse/forward tick=65/277，PA1/PA2与PA6/PB0计数均一致。约430ms后自动coast；`active=0`、`duty=0`、未触位置锁。最大滤波锚点位移−3 ADC、raw峰值偏移5 ADC；输出触发同步四次ADC为2408/2408/2408/2411，配对VDD=3207mV。12.5秒停后raw 2408–2411、filtered 2409–2410、VDD 3207–3220mV。随后在同一安全锚点重复相同编译默认−3µs：起始基线raw/filtered约2409，命令1804→1801µs，max duty220‰，reverse/forward tick=335/341、四脚计数一致；动作后active0/duty0。同步四次ADC样本为2409/2416/2481/2409，配对VDD=3215mV，三点时间跨度约0.3ms；其中2481为孤立尖峰，VDD无同步变化。重复轮滤波锚点最大偏移+6ADC，停后3.5–8秒raw约2404–2407、filtered2404–2405（约−4至−5ADC），与首轮停后近零变化不一致。两次均未触位置锁。结果支持PA4存在非VDD同步解释的瞬态采样/电气扰动，但不能区分ADC采样噪声、PWM耦合或电位器局部瞬态；两轮停点方向/幅度不重复，死区后−3µs仍不通过。R240C重复轮读回到10个1ms轨迹点：前5点duty=220‰、raw依次2407/2408/2412/2490/2445，filtered 2411→2413；随后5点已coast，raw 2586/2498/2410/2442/2441，filtered升至2416，VDD保持3211–3215mV。R240C 4点静态采样VDD 3209–3220mV，四点批次VDD时间戳比首个PA4点早约90µs、PA4批次跨约203µs；动作批次分别约早107/125µs、跨240/296µs。这是按用户要求做的VREFINT估算芯片VDDA/VDD配对监控，不是同一瞬间的高速电源波形。
- **R241B 8点静态对照**：针对4点内偶发两个离群点，诊断构建把每批位置ADC转换数提高到8，去掉两高两低后平均；仅显式arm的R01诊断镜像强制使用编译配置值，普通产品默认仍为4。新增样本4–7及动态地址一致性读取。初次链接RAM超过门槛8B；在direct-micro镜像中移除不用的ramp目标遥测后构建通过，BSS 2948B、data124B。BIN 19,408B SHA256=`9adf61b156909500f75fa887cae65ef9caa0a2d6ffd89b333d0e5a70c60ad676`；2MHz under-reset下载，首个写后SWD读回遇工具C index错误，紧接重试读回通过：全片20,480B SHA256=`5308fceff4938280673a5010b2bb293ee69de52c1495d9d44c5597ddc90d24e0`，应用匹配、尾384B保持、core Running。无自动动作，active0/duty0。
- R241B coast-only冻结12个8点批次（96次PA4转换），全部序列一致，PA4单点范围2309–2513，VDD估值3184–3215mV；VDD采样在首个PA4点前约85–96µs，每个8点批次跨约479–483µs。两高两低截尾平均范围2403–2408.25，中位数2404.5；相比R240C 4点数据的截尾均值范围2403–2429.5，偶发多点尖峰影响明显缩小，但仍有一批残差约+3.75ADC。12批VDD与截尾ADC相关系数约−0.237，样本不足以拟合补偿；若把VDD简单乘入位置读数，会人为引入约22count级修正，故没有启用系数。VDD时序已同步配对，但它只给出约0.5ms批次前的估计，不能排除更快瞬态。当前R01未通过；先基于这组数据评估8点采样的响应时延和多点尖峰抑制，再决定同安全位置的受限动作验证。证据`firmware/evidence/r01_eq100_pair_20261204/r240c_trace_storage_read_20261208.jsonl`、`r240c_static_adc_batches_20261208.jsonl`、`r241b_static8_adc_batches_20261208.jsonl`及`build/board_readback/20261208_r241b_postflash_retry1/`。
- 证据：`firmware/evidence/r01_eq100_pair_20261204/r239_runtime_override_minus3_watch_20261208.jsonl`、`r239_runtime_minus3_final_20261208.jsonl`、`r239_runtime_minus3_postcoast_20261208.jsonl`、`r240c_minus3_paired_watch_20261208.jsonl`、`r240c_final_symbols_20261208.jsonl`、`r240c_postcoast_20261208.jsonl`、`r240c_minus3_repeat_watch_20261208.jsonl`、`r240c_trace_storage_read_20261208.jsonl`、`r240c_static_adc_batches_20261208.jsonl`及`build/board_readback/20261208_r240c_postflash/`。R01整体未通过。


- **R242D clearance阶梯与R01/VDD同步复核（2026-12-08）**：R242D基于R241B的8点PA4诊断；锚定命令1799µs、反馈2405 ADC，沿负向每级1µs，最多−20µs；每级3个新滤波样本确认至少−1 ADC即停止，限幅220‰、±12 ADC保护、6秒截止，显式arm、无上电自动动作。BIN 19,112B SHA256=`565987047ca342452efae698b674a09cdbbba4a76d8924019264e475f3be7f49`；写后全片20,480B SHA256=`130eab5ac76ba3a06e0320fc167ba3eebfd6f25d4be47e2a8739e5f781557d26`，应用匹配、尾384B保持、core Running。一次受限动作从1799降至1793µs（−6µs）后结果码8，3个新滤波样本确认净变化−1 ADC；反向桥113 tick、正向0，最大duty220‰，没有触发位置锁，随后自动coast。raw峰值相对锚点+23，但最终raw回到0差值；这不能算作位移。它只确认本次负向清隙阶梯在−6µs处达到阈值，不等同于独立−3µs灵敏度通过，更不代表R01通过。
- **动作后PA4/VDD配对静态检查**：coast后读取10个冻结一致的8点批次（80次PA4转换）。每批按去掉两高两低后平均，中心值范围2403.75–2406.5 ADC；VDD估值3199–3215mV。每批VDD样本在首个PA4转换前约89µs，8点PA4批次跨度约478–480µs。各批仍出现孤立离群样本（最低2296、最高2502），而截尾均值保持在约3 ADC范围；VDD同步变化未解释这些尖峰，没有依据启用VDD乘法补偿。该通道是VREFINT派生的芯片VDD/VDDA估值，不是高速外部电源波形；因此它能检验慢变化是否同行，不能排除PA4采样期间更快的VDD瞬态。状态记录同时保留VDD值、时间戳、PA4八次原始样本和批次跨度，后续每次R01采集均须一起核对。证据`firmware/evidence/r01_eq100_pair_20261204/r242d_clearance8_watch_20261208.jsonl`、`r242d_clearance8_final_symbols_20261208.jsonl`及`r242d_clearance8_postcoast_20261208.jsonl`；读回见`build/board_readback/20261208_r242d_postflash/`。当前板R242D处于coast，core Running、active=0、duty=0；R01整体未通过。
- **下一步**：从当前稳定约2404 ADC重新只读确认锚点及同步VDD，再以同一负向方向单独测试−3µs（不再把−6µs阶梯当作灵敏度结果）；继续记录八次PA4原始转换、截尾值、VDD估值和两者时间差。之后还需做同一起点的累计100µs与直接100µs等效对照及停点0–1 ADC核验。
- **R242D后续动作前基线复核**：coast状态只读冻结5批PA4/VDD样本，core Running、active=0、duty=0；8点两高两低截尾均值2404.0–2406.5 ADC，VDD 3197–3209mV，VDD采样均早于首个PA4转换约89µs，批次跨度约478–480µs，5/5快照一致。raw单点仍有2297/2446、2353/2454、2476等离群值；截尾反馈稳定在约2405 ADC。由此可继续同方向的受限单独−3µs验证，但不能以raw尖峰当作位移。证据`firmware/evidence/r01_eq100_pair_20261204/r242d_pre_minus3_baseline_20261208.jsonl`。

- **R243D受限单独−3µs测试（2026-12-08）**：针对R242D阶梯只在−6µs确认−1ADC，构建独立direct-micro −3µs镜像；TSSOP20、显式arm、锚点1799µs/2405ADC、±12ADC保护、220‰限幅、8点PA4和每批VDD配对、6秒硬截止。为了满足Flash/RAM余量，关闭触摸RX（LCD发送路径保留）；未改产品默认路径。前一次构建在RX开启时超Flash 272–324B且RAM超64–72B，未下载；关闭RX后Ubuntu构建通过，BIN 19,404B SHA256=`9731eafecc30164546af316d93ae1352268199f5715301efb5dce0f7cec71086`。写前完整镜像为R242D，SHA256=`130eab5ac76ba3a06e0320fc167ba3eebfd6f25d4be47e2a8739e5f781557d26`；under-reset 2MHz下载后完整读回SHA256=`26cf0d872657c79f86ee007e21501b1ee3247c042dfb11b1abba750db69d65c4`，BIN与应用区逐字节匹配，最后384B未变，core Running。arm基线2404ADC与预期2405差1，接受；1799→1796µs后反向请求duty触顶−220‰，软件PA1/PA2计数一致，反向累计1419 tick，正向0。raw短暂2402（约−2），filtered短暂2403后回到2404；停后8批截尾PA4为2403.75–2405.5ADC，没有稳定可确认位移，故单独−3µs本轮失败，R01仍未通过。输出触发的46点轨迹同步记录VDD估值3176–3213mV；同一轨迹raw仅2403–2405、filtered恒2404，VDD波动与位置ADC变化不构成同比漂移证据。coast后8批PA4/VDD样本均一致，截尾均值2403.75–2405.5、VDD3197–3209mV；VDD采样领先PA4约85–96µs、批次跨度约479–481µs。静止raw仍有2309–2476的离群点，截尾值维持稳定。证据`firmware/evidence/r01_eq100_pair_20261204/r243d_prearm_check_20261208.jsonl`、`r243d_direct_minus3_watch_20261208.jsonl`、`r243d_final_symbols_20261208.jsonl`及`r243d_postcoast_20261208.jsonl`；读回见`build/board_readback/20261208_r243d_preflash_retry/`和`20261208_r243d_postflash/`。当前板R243D，core Running、active=0、duty=0。
- **下一步**：测试显示控制器确实发出反向桥驱动，但占空限制220‰下反馈未留下稳定位置变化。下一轮先按用户既定的大行程优先方法，在当前位置和同方向、保持±12ADC/6秒保护的前提下，采用单次小幅较大脉宽变化来确认实际可动的PWM/ADC链路，再逐步缩小幅度；每轮仍同时保存PA4八次样本、截尾反馈和配对VDD。累计100µs与直接100µs等效、停点0–1ADC仍未完成。

- **R243D停机后基线偏移复核与R244A单独−8µs测试（2026-12-08）**：R243D测试后停机样本约2404ADC；稍后静止基线变为2391.75–2393.75ADC。两段VDD范围重叠（R243D停后3197–3209mV；新基线3215–3226mV），且同处约3199mV时反馈分别约2404和2393，不能把约11count偏移归因于VDD；是否为机构缓慢回弹或反馈基线改变仍未确定。连续15批静态样本稳定在2391.75–2393.75ADC，VDD3215–3226mV、active0/duty0；因此R244A按新稳定反馈重新锚定2393ADC，保留脉宽1799µs和±12ADC保护，单独命令−8µs。Ubuntu构建通过，text 19,280B、data124B、BSS2948B；BIN 19,404B SHA256=`bc4cf15b10e705074da12f41665b7789fb7ba79de673807da964a7a3a6ea84c0`。R244A写前全片SHA=`26cf0d872657c79f86ee007e21501b1ee3247c042dfb11b1abba750db69d65c4`；under-reset 2MHz下载后全片SHA=`bcdaae3dca9d188663a71465ddc62d875f6f7a2db5cd9f3d6990c65bff81469e`，应用与BIN匹配、尾384B保持、core Running。基线5批截尾2392.0–2393.0、VDD3220–3226mV。一次arm接受（反馈2392、期望2393、容差3），输入1799→1791µs，控制器多次输出−220‰；反向桥1655tick，PA1/PA2均1655、错配0，正向0。PWM期间46点轨迹PA4 raw2390–2393、filtered恒2392，VDD3215–3232mV；动作后8批截尾2391.5–2393.75、VDD3215–3226mV。没有留下可确认的位置变化，−8µs仍不通过。停后active0/duty0，板未触机械端点。证据`firmware/evidence/r01_eq100_pair_20261204/r243d_resume_baseline_20261208.jsonl`、`r243d_settle_drift_watch_20261208.jsonl`、`r244a_prearm_baseline_20261208.jsonl`、`r244a_direct_minus8_watch_20261208.jsonl`、`r244a_final_symbols_20261208.jsonl`及`r244a_postcoast_20261208.jsonl`；读回见`build/board_readback/20261208_r244a_preflash/`和`20261208_r244a_postflash/`。
- **下一项**：现有证据说明在当前负向位置，−3和−8µs指令均可触发软件反桥输出（220‰限幅），但PA4没有可辨的稳定变化；继续同方向小幅逐增命令到−12µs，仍限±12ADC、220‰和6秒，重点核查8点PA4/VDD配对轨迹。若反馈基线再漂移，先重锚，禁止沿用旧ADC基线。

- **R245A阶梯计时问题与R246B复测（2026-12-08）**：R245A最初设12级×1000ms、预停250ms，但H桥硬coast截止为6秒；状态机在截止后仍能继续推进stage并最终到stage12/result7，因此软件显示“扫完12级”不能证明后半段有实际驱动。R245A在硬截止内只有效覆盖约前5级，不能把它当成−12µs完整运动验证。为避免重复误判，`tools/build_v10_ubuntu.py`和Makefile新增约束：显式stop-on-motion阶梯的预停+全阶梯驻留+终点保持时间必须不超过H桥硬coast截止。R246B改为400ms/级，完整12级总时长5.45秒，限制在6秒内；8点PA4/VDD采样、3ADC×3新鲜样本确认、220‰输出上限、±12ADC位置保护、显式arm保留。R246B BIN 19,112B SHA256=`7d2a4e2296c5f5d8d003adba2da644720e6b5dde710224044654621ed8265b03`；写前整片=`7db391524493c16e1d16f43749bb97e21c1e78fff4ed1287ba07c971164de1d0`，under-reset 2MHz写后整片=`98f91a098ad6f27868fd72744b9a91e5e73d20c1b4e18e52ea7ec1e09f63e6b9`，应用匹配、尾384B未变、core Running。上电稳定VDD从先前3.22V升至3.331–3.336V，PA4截尾反馈约2394.5–2396.75ADC，未呈同比例漂移。arm基线2395ADC接受；−12µs阶梯完整到stage12/result7，未出现3个连续样本的≥3ADC同向变化；H桥反向17424tick，PA1/PA2相等、错配0；raw峰偏6、filtered净−1，active0/duty0。桥输出开始后的配对批次VDD3329mV、PA4八点`2406/2394/2400/2394/2400/2393/2394/2395`，去掉两高两低平均约2395.75ADC；VDD领先首个PA4约106µs，该八点批次跨约594µs。停后8批截尾PA4 2394.5–2396.5，VDD3331–3336mV；每批VDD早约86–96µs、PA4跨478–480µs。R01仍未通过，板当前coast、core Running、active0、duty0。证据`firmware/evidence/r01_eq100_pair_20261204/r245a_clearance_watch_20261208.jsonl`、`r245a_stop_request_20261208.jsonl`、`r245a_stopped_state_20261208.jsonl`、`r246b_prearm_baseline_20261208.jsonl`、`r246b_supply_stability_20261208.jsonl`、`r246b_clearance_watch_20261208.jsonl`、`r246b_final_symbols_20261208.jsonl`及`r246b_postcoast_20261208.jsonl`；读回`build/board_readback/20261208_r245a_postflash/`、`20261208_r246b_preflash/`和`20261208_r246b_postflash/`。
- **下一项**：在R246B的240‰阶梯完整覆盖12µs后仍无≥3ADC变化的基础上，只把受限起步/闭环输出提高到260‰；保持每级400ms、最多12µs、±12ADC、3ADC×3确认、6秒总截止和逐批VDD/PA4配对。若仍无变化，不再继续盲目加占空，转查实际端口波形/机械阻力的区分证据。

- **R247A输出上调复核（2026-12-08）**：在R246B完整−12µs阶梯未达3ADC门槛后，按既有逐步加力方法，仅将close-boost和输出限幅从240提高至260‰；保持每级400ms、范围−12µs、预停250ms、3ADC×3新鲜样本确认、±12ADC和6秒硬coast，实际阶梯5.45秒。BIN 19,124B SHA256=`1e01783fb4b2db65c0b51ad8156faef29f8a905be23aa90d9bc7ea3ee88e2b2f`；写前整片=`98f91a098ad6f27868fd72744b9a91e5e73d20c1b4e18e52ea7ec1e09f63e6b9`，under-reset 2MHz写后整片=`a115aa53c23c34ca17639d6251275462ef22ffc21a5da5a3c94a1a2f44058187`，应用匹配、尾384B保持、core Running。 arm基线截尾2394.0–2394.25ADC、VDD3333–3336mV。完整阶梯到stage12/result7，无≥3ADC×3响应；反向桥16966tick，PA1/PA2均16966，错配0，正向0；raw峰值偏移15ADC但filtered净位移0，不能据raw尖峰认定机械动作。驱动时同步触发的一批PA4/VDD样本为PA4`2394/2394/2394/2394/2393/2395/2393/2400`、VDD3331mV，两高两低截尾均值约2394ADC；VDD在首个PA4前约126µs、批次跨度约740µs。停后8批截尾PA4 2393.75–2395.5、VDD3333–3338mV；每批时间差约86–96µs，批跨约479–480µs。动作后active0/duty0，R01仍未通过。证据`firmware/evidence/r01_eq100_pair_20261204/r247a_prearm_baseline_20261208.jsonl`、`r247a_clearance_watch_20261208.jsonl`、`r247a_final_symbols_20261208.jsonl`和`r247a_postcoast_20261208.jsonl`；读回`build/board_readback/20261208_r247a_preflash/`、`20261208_r247a_postflash/`。
- **下一项**：R247A在260‰、−12µs完整阶梯仍无稳定位移。继续扩大到−20µs，分5µs一级、每级500ms；最大位置偏移24ADC，3ADC×3才提前停，6秒硬截止。仍同步获取PA4/VDD；若停机前反馈出现持续变化则立即coast并记录停点。

- **R248B −20µs阶梯与R249C −100µs大行程复核（2026-12-08）**：R248B将R247A的阶梯扩至−20µs、每1µs 200ms、260‰限幅、±24ADC保护、3ADC×3确认与6秒硬coast；完整运行至stage20/result7，但未确认位移。锚点2394ADC，filtered净变化0、最大filtered偏移1、raw峰偏移10、确认数0；反向输出18,621个PWM导通tick，PA1/PA2 IDR采样均18,621、错配0，正向0。触发时同步PA4八点`2398/2400/2395/2395/2396/2395/2395/2394`，VDD估值3331mV（VDD采样领先PA4约126µs，批跨度约740µs）；动作后截尾PA4约2393.75–2395.25、VDD约3329–3336mV。R248B未通过。

  按用户要求以较大命令行程先找可动区，R249C在显式arm后以1799µs为锚，逐1µs下降至1699µs（总−100µs），每级450ms、限幅220‰、±160ADC保护、3ADC×3稳定反馈才提前停，硬截止6秒；无端点接近。Ubuntu构建BIN 19,136B，SHA256=`31a5933351119b3011d6f53f94e18b27a2269a307f52b8e9fb7abf2e98218dde`。写前R248B整片SHA256=`59d5c8329b3a7cf6d4a6897d17c083a2a051d46a9a8f3676f561068a9f147b65`；under-reset 2MHz写后整片SHA256=`155820b1c77e5b4e4a77fa3e3ea3b523440492567125d9b56a12992f6ed97d36`，应用与BIN匹配、尾384B保持、core Running。完整走完10级/result7后filtered净变化−1ADC、最大filtered偏移2、raw峰偏移7、确认数0；PWM阶段反向导通45,172 tick，PA1/PA2实际GPIO IDR均读高45,172次、错配0，正向0。这证实MCU焊盘逻辑电平与软件反向组合一致；不等同于测量驱动器输出或电机绕组电流。动作触发PA4八点`2394/2394/2441/2392/2393/2400/2396/2394`，配对VDD=3320mV（领先首个PA4约106µs、批跨度约575µs）；2441是孤立尖峰，两高两低截尾均值约2394ADC。停后同步批次截尾反馈2394.0–2395.75ADC、VDD3320–3333mV，尖峰仍被截尾处理，VDD没有与PA4形成同比例变化。结束时core Running、active=0、duty=0。R249C仍未通过R01灵敏度/位移门槛。

  **结论及下一步（按用户更正）**：不再把PA1/PA2或电路输出列为当前阻塞，也不以5V供电为理由降低控制目标；按用户要求推进目标闭环到位，并同步记录VDD/PA4供算法分析。R250C设置300‰后实测峰值仍只有220‰，因此这轮并未真正提高控制器输出；记录见下条。接下来先修复诊断上限被`params->max_duty`覆盖的问题，再用受限目标阶梯看反馈按目标方向移动并稳定到位。

- **R250C闭环目标阶梯测试与限幅覆盖复盘（2026-12-09）**：以1799µs/2395ADC为锚，目标下降20µs，1µs一级、150ms/级、终点保持1200ms，±32ADC位置保护、6秒硬截止；显式arm、PA4/VDD同步采样保留。首版RX开启时RAM超40B且栈余量不足，未下载；关闭触摸RX后Ubuntu构建通过。BIN 18,756B SHA256=`92256ad79ba82c16c3813a6396b1642f903c286b31d214ebc626cff1d93c305f`。写前R249C整片SHA=`155820b1c77e5b4e4a77fa3e3ea3b523440492567125d9b56a12992f6ed97d36`；2MHz under-reset写后整片SHA=`ed681394ecf139b665174327540d7f7631813e8b8975773a96822144ff02bcd9`，应用逐字节匹配BIN、尾384B保持、core Running。arm基线2395ADC；阶梯到stage20/result7，终点1779µs/目标2366ADC，反馈2393–2400ADC、滤波净偏+2ADC、raw峰偏21ADC、确认数0，未到位。配置上限300‰但统计峰值只有220‰，原因是主控制器比例计算仍按运行参数`params->max_duty`限幅；末帧−160‰只是结束状态，不是峰值。动作批PA4=`2394/2395/2395/2394/2400/2394/2395/2396`、VDD3331mV；VDD领先首个PA4约106µs、批跨度约575µs，孤立尖峰截尾后不构成位移。完成后active0、duty0。R250C没有真正达到300‰，不能用来判断该输出下的起步和到位表现。

  已在`src/servo_control.c`修复诊断覆盖：仅显式arm的目标阶梯测试会让比例计算及正反向速度修正采用诊断上限；产品默认仍使用原`max_duty`。构建守卫仅允许≤20µs目标阶梯、≤32ADC位置保护、绝对锚点、终点保持和≤6秒硬截止时将诊断上限提高至350‰。下一轮实测300‰是否生效，再验证反馈方向、到位及停稳误差；继续同时记录PA4八点、VDD和采样时序。

- **R251A诊断上限复查（2026-12-09）**：在主比例控制计算加入诊断上限后，仍用1799→1779µs、300‰设置、±32ADC保护进行同一20µs目标阶梯。写前R250C整片SHA=`ed681394ecf139b665174327540d7f7631813e8b8975773a96822144ff02bcd9`；R251A BIN 18,840B SHA256=`6a77c27bd08b1a3a375b145a95fb7c9dd0599191087cfa47c901145d0c0fb712`；写后整片SHA=`8bc42cc020d2164bff16c18900586021b525be2f474447e811b067b9e3bae920`，应用逐字节匹配、尾384B保持、core Running。arm反馈2397ADC；完整到stage20/result7，终点目标2368、实测反馈2396、滤波净偏−1、最大滤波偏移2ADC、raw峰偏19ADC、确认数0；peak duty仍220‰。反向导通20,499tick，PA1/PA2焊盘计数相同、错配0；该项只作程序内PWM轨迹记录。动作触发PA4=`2399/2396/2392/2396/2395/2397/2399/2400`、VDD3336mV，VDD领先PA4首样约106µs、批跨度约575µs；尖峰截尾后反馈约2397ADC。VDD稳定约3331–3345mV，未呈与PA4成比例漂移。板已coast、active0、duty0。R251A没有真正超过220‰，因此不是300‰下的闭环验收。

  继续追查发现：breakaway细动分支在`Servo_Control_Update1ms()`中又以`params->max_duty`对短脉冲封顶，覆盖前一处诊断上限。已把该显式arm目标阶梯分支中的细动floor、脉冲cap改为受限`control_max_duty`；乘积仍受`SERVO_R01_TEST_MAX_DUTY`及±32ADC/6秒保护约束，未改变生产默认值。此源码改动尚未下载；下一版构建后复核峰值是否达到300‰，并读取位置反馈变化及终点误差。

- **R253A闭环验证（2026-12-09）**：R252A后加入仅显式arm诊断有效的9–48ADC区间力矩覆盖，目标阶梯仍限定20µs、±32ADC、6秒。R253A BIN 18,896B SHA256=`6a5f7a12dd4d4db110f710bd2da8754a95f2f7257ba7efa84b3a802346d2139d`；写前R252A整片=`f662d644b259e725db09bf0d928485f371bf757e55201cbdf12d09ef8743460d`，under-reset 2MHz写后=`989e4dd2d27695309f42eef97aa3e42268b430d7619dc912fc81d11eb4578104`，应用匹配、尾384B保持，core Running。arm基线2397ADC，完整20µs目标阶梯结束于stage20/result5，实测最大duty 300‰；反馈最低约2341ADC，滤波最大相对固定绝对锚点2395为54ADC。保护原因3（滤波位移保护+连续raw保护）触发并执行有界反向制动后coast；锁存时反馈2374/raw2358、目标2398，测试结束新鲜滤波反馈约2353–2355，active0/duty0。该轮证实提高测试输出后电机反馈可产生显著位移，也暴露20µs阶梯加速度下的停点越界；不作为到位/精度通过。动作时PA4诊断样本`2360/2346/2368/2352`，两高两低截尾均值2356ADC、VDD3336mV；VDD估值早于PA4首样约95.5µs，四点采集跨度约479µs。静止/动作状态VDD约3333–3342mV；本轮没有证据要求把该偏移归因于供电。读回证据`build/board_readback/20261209_r253a_postflash/report.json`。
- **方法调整（2026-12-09）**：按用户提出的先用大行程辨识可动/制动区，再逐步缩小辨识灵敏度的办法，不继续在1–20µs窄范围里反复试。已把Ubuntu构建守卫扩展到显式arm、绝对锚点、1–120µs范围、≤212ADC硬位置窗、≤6秒截止的目标阶梯；生产默认输出不变。详细动作见R254C/R255。
- **R254C大行程闭环阶梯（2026-12-09）**：为按大行程先建模，构建守卫和Makefile放宽到显式arm、绝对锚点、≤120µs阶梯、≤212ADC位移窗、≤6秒的受保护测试；仅诊断构建可选至350‰，产品默认不变。Ubuntu构建通过，BIN 18,856B SHA256=`88f68e2c37583e9f8dba6306c41e0a498d08983eede473485f0b0411015bf854`。写前R253A整片SHA=`989e4dd2d27695309f42eef97aa3e42268b430d7619dc912fc81d11eb4578104`；2MHz under-reset下载后整片SHA=`750f22a7c8b256f0499736dfc3a7175a742ade5b7910895e3a90f6c308d1d14a`，20,480B全片读回，应用逐字节匹配BIN、尾384B保持、core Running。绝对基线2351ADC，脉宽1799→1699µs，100级、每级20ms，300‰上限、±212ADC保护、6秒截止；stage100/result6（endpoint reached），无位置锁，active0/duty0。filtered净位移−144ADC、最大filtered位移149、raw最大位移154；终点原始稳定反馈2205ADC，映射目标约2208ADC，误差约3ADC。ServoStatus快照误差字段为−1ADC，但该字段反馈快照与新鲜PA4过滤值相差4ADC，不能据此判定0–1ADC停点通过。实际峰值输出231‰，控制器按大误差比例律调节，没有持续顶在300‰。动作轨迹内VDD为3327–3338mV；coast后PA4=`2205/2205/2206/2208/2203/2206/2205/2205`，两高两低截尾均值2205.5ADC、配对VDD=3329mV；VDD采样领先PA4首样约89.4µs，八点批跨度约478.2µs。大行程一次成功到达终点附近，是R01推进的重要进展，但精停、重复性、回程死区和累计/直达等效仍未验收。证据`firmware/evidence/r01_eq100_pair_20261204/r254c_final_snapshot_20261209.jsonl`及`build/board_readback/20261209_r254c_preflash/`、`20261209_r254c_postflash/`。
- **R255实验设计**：从R254 coast后的稳定反馈约2205ADC，以1699µs为锚，反向增加到1799µs（+100µs），20ms/级、300‰上限、±212ADC绝对位移保护和6秒硬截止；数据见下条R255结果。
- **R255反向+100µs回程（2026-12-09）**：从反馈2204ADC、命令1699µs锚定，+100µs逐1µs、20ms/级，目标1799µs；300‰控制上限、±212ADC绝对位置保护、6秒硬截止。R255 BIN 18,856B SHA256=`c30e7f199c9e880e1e7cc2ec68a2e13fe48960a06aaacdf23b0a4ebe9aed0a02`；写前沿用已验证R254C整片SHA=`750f22a7c8b256f0499736dfc3a7175a742ade5b7910895e3a90f6c308d1d14a`，2MHz under-reset写后读回整片SHA=`48d014954961c17e3e716e7da1e5e4e12c42d9efc16b0597560906e91c21e8b4`，应用匹配、尾384B保持、core Running。stage100到达目标阶梯末端但result7（endpoint miss），无保护触发；filtered净位移+136ADC，raw峰+196ADC，终点目标约2350ADC、停后滤波反馈约2341–2342ADC，残差约+8–9ADC，确认数0，实际输出峰值220‰。因此双向100µs确实均可带动机构，但同样参数下回程末端近目标控制停在约9ADC误差，R01未通过。输出期间同步轨迹VDD范围3320–3345mV；停后PA4八点`2344/2341/2344/2344/2342/2342/2343/2343`，截尾均值约2343.5ADC、VDD3333mV，VDD早于首个PA4样本约87.8µs、采集跨度约478.4µs。轨迹及停后采样见`firmware/evidence/r01_eq100_pair_20261204/r255_return100_watch_20261209.jsonl`与`r255_return100_final_20261209.jsonl`；全片读回见`build/board_readback/20261209_r255_postflash_retry/`。
- **R256下一步**：R255数据将问题收敛到反向回程接近目标时控制器只给出低近目标补偿，留下稳定约9ADC残差；不把它归因于5V供电或硬件。保持同一100µs大行程与绝对位置保护，把显式arm测试近目标boost从默认值提高到160‰，仅用于诊断镜像，观察能否压低残差且不反向过冲；每批仍采8点PA4并同步记录VDD。当前R255已coast、active0/duty0；R01整体未通过。
- **R256近目标boost160‰复核（2026-12-09）**：从R255停点约2341ADC重新锚定+100µs方向阶梯，目标约2486ADC，近目标boost160‰、限幅300‰、±212ADC、6秒。BIN 19,004B SHA256=`0627c2c9a68768d199e7deeaaa948282d7ae680e3b629fedf0c3a52faab1d3a7`；R255写前整片=`48d014954961c17e3e716e7da1e5e4e12c42d9efc16b0597560906e91c21e8b4`，R256写后整片=`c0fc62776f526f74214db25315b02f5b119f2bb37b9944e5e0aa8188e8f3abd0`，应用匹配、尾384B保持、core Running。stage100/result7，未达端点容差；净滤波位移+128ADC、最大filtered位移144、raw最大186，终点状态反馈约2469、目标2486、误差约17ADC，确认0，实际峰值220‰。轨迹VDD3329–3345mV；终点PA4八点`2393/2529/2473/2466/2468/2468/2469/2472`，两高两低截尾约2469ADC，VDD3336mV；VDD领先PA4首样约86.8µs、批跨度约478µs。说明仅把接近终点的boost设160‰仍不足以可靠进入目标容差。
- **R257延长终点保持复核（2026-12-09）**：保持R256参数和近目标boost160‰，终点保持由200ms延至1200ms，检查欠冲是否只是时间不足。BIN 19,008B SHA256=`a96749151435ee6f4366d2aad8580e76ab0a3108fed5c615e00413990d00246c`；R256写前整片=`c0fc62776f526f74214db25315b02f5b119f2bb37b9944e5e0aa8188e8f3abd0`，写后整片=`2ac55e327b006368c08ef421bd714ff2b07ff4ac2991b5fbdf943ea108bec1b2`，应用匹配、尾384B保持、core Running。基线2465、stage100/result7、confirm0；filtered净+123ADC、峰值位移约125ADC、raw峰约131ADC；终点目标2611、filtered约2589，ServoStatus误差24ADC，峰值duty220‰，active0/duty0。额外保持未能拉入容差，排除“只因200ms太短”的解释。运动轨迹VDD3329–3345mV；PA4末批`2586/2589/2588/2589/2696/2596/2590/2589`，去尖峰后约2589ADC，VDD3338mV；VDD领先首个PA4约89µs、批次跨度约478µs。当前停稳约2589ADC，未触及机构端点。证据`r257_plus100_hold1200_watch_20261209.jsonl`、`r257_plus100_hold1200_final_20261209.jsonl`、`build/board_readback/20261209_r257_postflash/`。
- **R258计划及构建门槛更新**：R257已显示接近目标时实际可用的闭环输出不足（近目标状态仍差约24ADC，诊断duty峰值220‰），而芯片VDD轨迹同步记录在3329–3345mV。下一版只提高显式arm诊断近目标boost到260‰，保持100µs、1200ms保持、±212ADC、6秒截止，验证位置误差能否收敛；不改生产默认参数。已相应放宽构建脚本和Makefile的受保护诊断准入条件，限定绝对锚点、≤120µs、≤212ADC、≤6秒和≤350‰总上限。R01仍未通过。
- **R258C大行程近目标260‰（2026-12-09）**：用户重新装好机构后重采样，反馈仍约2589ADC、VDD3331–3336mV，重设锚点2589。R258C保持100µs、20ms/级、1200ms保持、近目标boost260‰、±212ADC和6秒截止。BIN 19,016B SHA256=`632422bdd17dde3122f18b4d6b29a40b57203e4812af01d745e9ffb7daeaed67`；写前R257整片=`2ac55e327b006368c08ef421bd714ff2b07ff4ac2991b5fbdf943ea108bec1b2`，写后整片=`99696a580b6f5726de1e2e59603f4f131f647cd70bc5139cd21ad2720eb45dda`，应用匹配、尾384B保持、core Running。stage100/result7、确认0，净filtered位移约+93ADC，终点误差约52ADC，实际峰值260‰，无位置锁；VDD轨迹3320–3336mV。八点PA4去尖峰后约2689.5ADC、VDD3333mV，首点前约88µs、批次跨度约478µs。只加近目标boost不能解决中等误差区间的驱动力不足。
- **R259 course区间300‰扭矩（2026-12-09）**：只把显式arm、绝对锚定目标阶梯中的大误差/接近段全扭矩覆盖扩大到9–120ADC；产品默认控制不变，限定阶梯≤120µs、位置窗≤212ADC、6秒截止。R259 BIN 19,060B SHA256=`b8f33cdac499faf0409c8fcda53286d44db838ef06d8d4df7dcca45665dd2855`；写前R258C整片=`99696a580b6f5726de1e2e59603f4f131f647cd70bc5139cd21ad2720eb45dda`，写后=`95c2f192647a80be736036a1f6cbea435f5bc1338b0fb14dcd5c62999c076235`，应用匹配、尾384B保持、core Running。基线约2688ADC，100µs上阶梯stage100/result6，3个endpoint样本确认，duty实测达到300‰；净filtered位移+139ADC，filtered峰值偏移151ADC；终点目标约2833ADC，停后PA4八点`2841/2834/2832/2832/2831/2835/2831/2840`，两高两低截尾约2833.25ADC，VDD3331mV，状态快照误差5ADC。同步运动轨迹VDD3320–3336mV；VDD早于PA4首样约88.9µs、批次跨度约478.5µs。raw跟踪有一次约262ADC孤立峰，但滤波峰151ADC、未触发位置保护；后续验收需沿用八点截尾值，不能按单个raw尖峰认定位移。此结果首次证明较大输出/行程能够由闭环送到目标附近，仍非R01整体通过。证据`firmware/evidence/r01_eq100_pair_20261204/r259_course100_torque300_watch_20261209.jsonl`、`r259_course100_torque300_final_20261209.jsonl`及`build/board_readback/20261209_r259_postflash/`。
- **下一步R260**：按大步至小步的方法，把行程缩到50µs；保留300‰ course扭矩、20ms/级、1200ms终点保持、±212ADC窗和6秒截止，记录PA4八点截尾、VDD及时间差。若50µs也能稳定到位，再依次测20/10/3µs与同方向累计/直达等效。
- **R260 50µs缩小阶梯（2026-12-09）**：R259大行程成功后将阶梯降为50µs；其余300‰ course扭矩覆盖、20ms/级、1200ms保持、±212ADC和6秒截止保持。BIN 19,060B SHA256=`ccda2c82cbc7dd625a1801ab3250ed106dc4de1a8e7e674130b17d4241b4416e`；R259写前全片=`95c2f192647a80be736036a1f6cbea435f5bc1338b0fb14dcd5c62999c076235`，R260写后全片=`0fdb7145df05e2222818556f17a51ad5e6859990d849141fcf96e8ed00133bb6`，应用匹配、尾384B保持、core Running。stage50/result7、confirm0；净filtered位移约+40ADC，目标约2904ADC，最后反馈约2868ADC、欠约32ADC；filtered轨迹2833–2936ADC、最大位移约105ADC，实际峰值300‰且未触发位置锁。轨迹显示反馈围绕目标来回摆动（约±30ADC）；全扭矩目标误差覆盖太宽，目标附近每次反转均接近300‰，没有平顺刹停。PA4末批`2869/2867/2873/2872/2867/2867/2865/2868`，去尖峰约2869ADC、VDD3331mV；VDD领先首样约86.7µs、批跨度约478.4µs；运动轨迹VDD3320–3338mV。R260未通过，当前coast反馈约2868ADC。证据`r260_course50_torque300_watch_20261209.jsonl`、`r260_course50_torque300_final_20261209.jsonl`及`build/board_readback/20261209_r260_postflash/`。
- **R261重装后复测（2026-12-09）**：用户拆装后先重读静止反馈，稳定约2866–2868ADC，VDD3329–3336mV；以2867ADC/1774µs重新锚定。R261关闭全误差带300‰覆盖，使用50µs递增阶梯、普通闭环上限300‰、速度提前32ADC触发160‰反刹、±212ADC保护、6秒截止与1200ms终点保持。BIN 19,236B SHA256=`21d304b3ef986b692e373c68bcb3271bc35ba8370431af7b621d26f71f0cef57`；写前R260整片=`0fdb7145df05e2222818556f17a51ad5e6859990d849141fcf96e8ed00133bb6`，R261写后20,480B整片=`7d434d570021d2f369767954aec0d3927f6eccb0177a658fc8d079cb2a165c54`，应用匹配、尾384B保持、core Running。新锚点2866ADC，命令1774→1824µs，目标2867→2939ADC；到stage50/result7（endpoint miss），confirm0，无位置保护触发。filtered净位移+30ADC、停后filtered约2903ADC，离目标约36ADC；峰值偏移36ADC。20ms轨迹显示普通闭环推进约150–220‰，曾有一次−160‰反刹，随后又恢复正向输出；300‰快速推进覆盖未启用（R261的全扭矩覆盖被制动配置关闭），终点保持仍差约36ADC。八点PA4=`2901/2904/2905/2904/2905/2904/2905/2902`，两高两低截尾均值2904ADC；配对VDD3333mV，运动轨迹VDD3320–3336mV。原始PA4首样时间Q4=`1019443631`、第4样时间Q4=`1019451305`，VDD时间Q4=`1019442232`（相对首样早1399 Q4 ticks）。R261说明制动输出路径确实被执行，但普通驱动余量不足；R01未通过。证据`r261_course50_brake32_watch_20261209.jsonl`、`r261_course50_brake32_final_20261209.jsonl`及读回`build/board_readback/20261209_r261_postflash/`。
- **控制逻辑复核与R262候选**：小行程要用足以越过静摩擦的起步扭矩，但不应把高占空保持到整个行程；制动应按实测速度及剩余行程触发。R261代码审查发现累计阶梯每20ms变更目标，主动制动状态会随每次目标变化重置，可能把逐级移动参考误判成多个独立停车点。R262只在误差>60ADC时开放300‰诊断快速推进，接近区退出强推；主动制动仅在阶梯到达最终50µs端点后允许触发，继续采用32ADC速度门槛/160‰制动力，保留±212ADC与6秒硬截止。这样区分“起步脱离静摩擦”与“终点制动”；这轮是受限参数辨识，不代表制动系数已标定。R262候选构建成功，尚未下载/实测。R01整体未通过。
- **R262终点阶段反刹复核（2026-12-09）**：R262将高速诊断推进限制为误差>60ADC，并只在50µs阶梯最终阶段允许32ADC/160‰速度门控反刹；起点锚点2903ADC/1799µs，终点1849µs。BIN 19,280B SHA256=`785c81f8e68f28f805b3ef46f7c991c8a1ef3f9a858e6f99d3041cb7c76825ec`；写前R261整片=`7d434d570021d2f369767954aec0d3927f6eccb0177a658fc8d079cb2a165c54`，R262写后整片=`7bb76122b7d8d4b1e44e361517215b150d065b72d11653d9a6c44d4635ba8005`，应用匹配、尾384B保持、core Running。stage50/result7、confirm0、无位置锁；filtered净位移+53ADC、峰值+57，终点目标约2975ADC、反馈约2957–2958ADC，欠约18ADC。快速300‰推进条件未达到（运动最大跟踪误差约33ADC而阈值为60），实测输出峰值220‰；反向桥仅33个tick，故终点刹车样本不足以判断强度。PA4八点`2959/2870/3048/2956/2957/2960/2962/2958`含两个孤立尖峰，四点截尾均值约2958.7ADC；VDD3336mV，运动轨迹VDD3331–3345mV。R262比R261多移动约24ADC，但仍未到位；结果说明强推门槛设得过高、此次没有测到预期300‰阶段。证据`r262_course50_push300_endpointbrake_watch_20261209.jsonl`、`r262_course50_push300_endpointbrake_final_20261209.jsonl`和读回`build/board_readback/20261209_r262_postflash/`。
- **R263候选与下一动作**：只降低强推启用误差门槛到>20ADC，并限定在阶梯尚未抵达最终50µs目标的爬升阶段；最终目标阶段关闭强推，才允许32ADC速度门控/160‰反刹。这样应能实测到强推而不把300‰持续施加在终点。保持50µs行程、±212ADC、6秒截止、1200ms终点保持，按当前停点重新读取并锚定。R263构建后按under-reset下载并读回；该实验用于区分驱动不足与终点制动，不代表R01通过。
- **R263爬升强推与终点反刹（2026-12-09）**：R262停点2958–2959ADC后以2959ADC/1838µs重锚；终点1888µs，50µs阶梯。BIN 19,280B SHA256=`8f5fabcc59dcee0ed8d034a630281cdf1ac4f250b24362924b385d0c363457b6`；写前R262整片=`7bb76122b7d8d4b1e44e361517215b150d065b72d11653d9a6c44d4635ba8005`，R263写后整片=`f3232dff754dc756c26777e13666751d24ef988e6c9f4efc9052e74b26c8491d`，应用匹配、尾384B保持、core Running。stage50/result7、confirm0，净filtered位移+61ADC，峰值+63，目标约3032ADC；停点filtered约3020ADC、误差约12ADC，±212ADC保护未触发。最大输出达到300‰，桥正向8992tick、反向419tick，PA6/PB0及PA1/PA2各自计数一致、错配0。八点PA4=`3020/3022/3020/3035/3024/3022/3022/3021`，四点截尾均值约3021.83ADC，VDD3336mV。轨迹显示通用预滑行在反馈约3010、目标3032时介入，记录速度约16 Q4（约1ADC/ms），coast后反馈又移动约10ADC到3020，留下约12ADC欠差；它遮挡了终点反刹的独立效果。动作期间VDD轨迹约3324–3336mV，无明显同步压降。R263比R262又多移动约7ADC，接近但仍未达到0–1ADC验收。证据`r263_course50_push300_endbrake_watch_20261209.jsonl`、`r263_course50_push300_endbrake_final_20261209.jsonl`及`build/board_readback/20261209_r263_postflash/`。
- **R264控制权隔离候选**：只在显式arm且启用速度主动反刹的诊断期间，跳过通用预滑行分支，使终点由速度门控反刹控制；产品默认分支不变。保持50µs阶梯、爬升阶段误差>20ADC时300‰短时推进、终点32ADC/160‰反刹、±212ADC、6秒截止。按R263当前停点约3020ADC重读后重锚；验证主动刹车能否消除约12ADC欠差。R264构建后须核验、下载并实测；R01未通过。
- **R264主动刹车独立控制复测（2026-12-09）**：R263停点约3020ADC、目标脉宽1888µs；R264以3020ADC/1880µs锚定并递增50µs至1930µs。显式arm诊断时屏蔽通用coast预测，让速度门控反刹单独控制终点；爬升阶段>20ADC强推最高300‰，终点32ADC速度门槛/160‰反刹，±212ADC保护和6秒硬截止。BIN 19,188B SHA256=`f126842c578bb2af89b4b6396405e1b2423263ed87bbd612b48a746436b15b87`；写前R263整片=`f3232dff754dc756c26777e13666751d24ef988e6c9f4efc9052e74b26c8491d`，R264写后整片=`e83feae5d06c650619014649124eea2681c124a3eaf018340ce9058bcd0952aa`，应用匹配、尾384B保持、core Running。stage50/result6（endpoint reached）、3个稳定样本确认，净filtered位移+71ADC、目标变化约+72ADC，峰值位移76ADC，未触位置保护；正向3844tick、反向221tick，四路相应计数相同、错配0。终点运行状态报告误差约2ADC，但动作后新鲜PA4八点`3087/3088/3092/3085/3068/3085/3087/3087`含单个孤立低点，截尾均值约3086.5ADC；同轮控制状态目标3093、反馈约3091，停后静态反馈稳定约3086–3087ADC，因此真实停稳残差约6–7ADC，尚未达到0–1ADC验收。运动VDD3320–3333mV，末批VDD3336mV；不支持把4–5ADC停后差值归因于VDD波动。关键变化是去掉通用滑行后，终点确认从R263的result7变为result6，整段位移从+61增至+71ADC；但仍需处理制动后的停稳回弹/反馈一致性。证据`r264_course50_nocoast_brake32_watch_20261209.jsonl`、`r264_course50_nocoast_brake32_final_20261209.jsonl`及`build/board_readback/20261209_r264_postflash/`。
- **终点判定修正（2026-12-09）**：复核发现result6使用8ADC容差，且旧代码允许尚未到最终阶梯时累积确认计数，故不能作为0–1ADC验收。`src/app_entry.c`已改为只有到达最终阶梯后才累积终点确认；停机后必须另以新鲜稳定PA4比较目标。重读R264核心Running、active0、duty0、filtered约3086ADC、VDD3333–3336mV，残差仍约7ADC。R265诊断候选Ubuntu构建通过，BIN 19,312B SHA256=`b1d3ac9c6a9bfd42a3730650bbf720750c5c3a525b54e7f70b78e48dbcd48163`，未下载；该修正不解决残差，不改变既有R264板况。
- **R266窄死区实测（2026-12-09）**：发现R264未指定诊断死区，默认至少8ADC，目标附近可停止纠偏。R266指定1ADC死区、220‰近点脉冲、终点保持3000ms，其余50µs阶梯、300‰上限、32ADC/160‰速度反刹、±212ADC/6秒保护不变；起始3086ADC/1926µs。BIN SHA256=`71328c122add7dc48964a536396a17fc571489b1762d7a9d2c4f67c2a8911bce`；写前R264整片=`e83feae5d06c650619014649124eea2681c124a3eaf018340ce9058bcd0952aa`，写后整片=`4a2b4e027495c8acc09c2a03bc6f6e87de4a0a9658ceeb14477bb361afa38f67`，应用匹配、尾384B不变、核心Running。stage50/result6、confirm3（仍为8ADC诊断容差），目标3158ADC，停后新鲜filtered3162–3163ADC、过目标约4–5ADC；PA4八点`3164/3163/3163/3162/3163/3164/3163/3163`，截尾3163，配对VDD3313mV；板内轨迹VDD3315–3333mV。最大输出300‰，正桥6380tick、反桥9113tick，未触位置锁，active0/duty0。缩小死区使停点更接近，但反向纠偏频繁，仍未达到0–1ADC，不能判R01通过。证据`firmware/evidence/r01_eq100_pair_20261204/r266_deadband1_watch_20261209.jsonl`、`r266_deadband1_final_20261209.jsonl`与`build/board_readback/20261209_r266_postflash/`。
- **R266轨迹复核**：约1773ms反馈3158ADC、目标3158，随后输出为零时约2105–3427ms反馈逐渐由3159升至3161；约3756–4092ms观测到反向220‰，反馈仍约3162。不能把最终过冲归因于反向纠偏推过头；现有证据支持到位后缓慢偏移、随后该次反向补偿未拉回。采样间隔约110ms，不能由此推算每个脉冲能量，反馈漂移是机构回弹还是电气变化尚未确定。应记录更密的停稳轨迹和同步VDD，并在同方向清隙后验证有限脉冲及停稳结果；不得凭单次结果认定通用参数。
- **R267反向50µs（2026-12-09）**：基线3163ADC/1979µs，递减至1929µs；1ADC死区、近点上限260‰、终点保持3000ms、32ADC/160‰速度反刹、±212ADC/6秒保护。BIN SHA256=`c69288b0cf4671b0a5c79ca7dd4a7399355fe35e173c02c7644605038701842b`，写前R266整片=`4a2b4e027495c8acc09c2a03bc6f6e87de4a0a9658ceeb14477bb361afa38f67`，写后整片=`2f68ca24563aee8e193ca639df800599f606af35963a2239c987b8da41d1ff29`；应用逐字节一致、尾384B保持、核心Running。stage50/result6/confirm3（8ADC诊断容差），目标3090ADC，动作结束旧控制帧3098ADC；停后新鲜filtered3092–3093ADC，误差约+2–3ADC。PA4八点`3094/3094/3094/3091/3091/3093/3094/3092`，两高两低截尾3093.25ADC，配对VDD3327mV，运动轨迹3320–3336mV。最大duty300‰，正/反桥2657/23970 tick，未触位置锁，active0/duty0。R01整体仍未通过；须重复和小行程验证。证据`firmware/evidence/r01_eq100_pair_20261204/r267_reverse50_watch_20261209.jsonl`、`r267_reverse50_final_20261209.jsonl`，读回`build/board_readback/20261209_r267_postflash/`。
- **R268反向20µs（2026-12-09）**：沿R267同方向、基线3093ADC/1931µs递减至1911µs，1ADC死区、近点260‰、保持3000ms、速度门控反刹160‰，位置窗±80ADC和6秒硬截止。BIN SHA256=`f1807cbaa7dc3482d9088c98e3fdf27b8d2b3c9f2983f9fe007d92fc92d96e1c`；写前整片=`2f68ca24563aee8e193ca639df800599f606af35963a2239c987b8da41d1ff29`，写后整片=`83465f41ca30133c8f999da54b2924d9bbb2a78c2ada49015d00b3b3c3fc07a2`，应用一致、尾384B保持。stage20/result6（8ADC诊断容差），目标3065ADC，停后filtered3058–3059ADC、过冲约6–7ADC；最大filtered位移50ADC、无位置锁，最大duty300‰，正/反桥18538/3412tick，active0/duty0。PA4八点`3058/3059/3058/3064/3075/3057/3057/3064`，两高两低截尾3059.75ADC，VDD3331mV；运动轨迹VDD3320–3331mV。较短行程仍产生较大运动，不能把50µs参数直接用于20µs；R01未通过。证据`firmware/evidence/r01_eq100_pair_20261204/r268_reverse20_watch_20261209.jsonl`、`r268_reverse20_final_20261209.jsonl`及`build/board_readback/20261209_r268_postflash/`。
- **R269诊断候选**：R268在阶梯最终级前已越过最终目标，但R268仅允许最终级触发主动反刹；此外反刹持续时按误差符号换向，目标穿越可能反转制动方向。R269诊断分支允许阶梯过程中按当前目标和速度触发制动、锁存启动时运动方向并在目标更新期间维持正在执行的制动。反向20µs、基线3055ADC、±80ADC/6秒保护、同步PA4/VDD；Ubuntu构建通过，BIN 19,196B SHA256=`e353d30f4330fac9aa85f4fc46e00d8aae5042b67b4b568f40bad071393c4794`，尚未下载与实测。此修改不构成产品整机通过。
- **R269实板结果（2026-12-09）**：under-reset下载后整片SHA256=`f2152de683775179158ca3bc8aa80a4864b7ee180f98e965300d50446912a3e0`，应用逐字节一致、尾384B保持、core Running。反向20µs基线3055ADC、目标3026ADC；stage20/result6（8ADC诊断容差），停后filtered稳定3027ADC，约差1ADC；最大filtered位移35ADC（R268为50），raw峰37、未触位置锁，最大duty300‰，正/反桥3497/5432 tick，active0/duty0。PA4八点`3032/3025/3027/3027/3027/3028/3035/3032`，两高两低截尾3028.5ADC，配对VDD3327mV，运动轨迹VDD3320–3333mV。单次滤波停点满足1ADC但截尾值约差2.5ADC，须多批复测及双向/3µs和累计等效验证，R01整体未通过。证据`firmware/evidence/r01_eq100_pair_20261204/r269_reverse20_watch_20261209.jsonl`、`r269_reverse20_final_20261209.jsonl`及`build/board_readback/20261209_r269_postflash/`。
- **R270反向10µs（2026-12-09）**：R269停后8次读取filtered3026–3027、VDD3320–3333mV。沿同方向以3026ADC/1884µs锚定，递减至1874µs；1ADC死区、260‰近点限幅、32ADC/160‰反刹、±50ADC/6秒保护。BIN SHA256=`89e1ac33e5fec21253992d2fe5b8dde6cd8e397809cc7484ca4a5403114fbf39`，写前整片=`f2152de683775179158ca3bc8aa80a4864b7ee180f98e965300d50446912a3e0`，写后整片=`fd8e27ffe896e4b6da661303974eafdf614859896a8607d93f223d80c4492016`；应用匹配、尾384B不变。stage10/result7、confirm0，目标3012ADC，停后filtered3027ADC，净位移无可确认变化；PA4八点`3032/3026/3032/3025/3025/3026/3027/3026`，两高两低截尾3026.25、VDD3329mV，运动轨迹VDD3320–3340mV。反桥19546 tick、最大260‰，无位置锁，active0/duty0。近点脉冲原始起步值330‰被诊断限幅260‰截断，是需检验的原因之一；不能仅凭此断言机械或供电根因。R01未通过，证据`r270_reverse10_watch_20261209.jsonl`、`r270_reverse10_final_20261209.jsonl`和`build/board_readback/20261209_r270_postflash/`。
- **R271一次性增强起步（2026-12-09）**：发现近点脉冲计时会随目标变化重置，直接提高前5ms上限可能在每个阶梯重复增强。`src/servo_control.c`在显式arm、≤10µs阶梯、绝对锚点、≤50ADC及≤6秒诊断中新增整次动作一次性最长5ms 300‰起步，之后仍限制260‰；产品默认路径不启用。反向10µs、锚点3027ADC/1885µs，BIN SHA256=`e96165cb9cb7afbcbd3f401ea4a0c3a614106cf2212b4942f59c10067136e5fc`，写前整片=`fd8e27ffe896e4b6da661303974eafdf614859896a8607d93f223d80c4492016`，写后=`1ba343d524b66104cff75d4fc5208f593adb2775a8acc5a5f22a766cc78b19d8`；应用匹配、尾384B保持、核心Running。stage10/result3（触发阶梯回退后回到起点附近），位置窗50ADC对应提前回退阈值34ADC，记录触发filtered位移−34、最大位移38ADC；最终filtered3020–3021、active0/duty0，最大duty300‰。PA4八点`3020/3024/3026/3021/3064/3049/3021/3017`，两高两低截尾3023、VDD3327mV，动作轨迹VDD3320–3351mV。增强起步可使机构移动，但本次运动过大、触发回退，未完成10µs目标，R01未通过；不能将该脉冲作为最终参数。证据`r271_reverse10_watch_20261209.jsonl`、`r271_reverse10_final_20261209.jsonl`和`build/board_readback/20261209_r271_postflash/`。
- **R272缩短起步与1ms轨迹（2026-12-09）**：一次性300‰起步从5ms缩至2ms；针对≤10µs、≤50ADC阶梯，在预停结束后以1ms记录46点PA4/滤波/PWM/VDD。基线3021ADC/1881µs，反向至1871µs，±50ADC、6秒限制。BIN SHA256=`09d60194b8b98b5e6223be902bf2fdd0b3559d5d42de7d28f0eeda2a9b16bd46`；写前整片=`1ba343d524b66104cff75d4fc5208f593adb2775a8acc5a5f22a766cc78b19d8`，写后=`0e254e9d2ac89217747604de95f2364ec5ca9a574cd15c52c6d9037bfa35e5f7`，应用匹配、尾384B保持。stage10/result7，目标3006ADC，停后filtered2996ADC、过冲约10ADC，最大filtered位移30ADC，无位置锁，active0/duty0。1ms轨迹中一次−300‰出现后，最初46点反馈仍约3021ADC，但−260‰/−220‰脉冲继续；其后发生位移，不能只依据首个增强脉冲推断总驱动能量。PA4八点`3001/2996/3000/2996/2916/3008/2995/2997`，两高两低截尾2997.25ADC，VDD3318mV；1ms轨迹VDD约3289–3324mV。应限制运动未确认期间的累计驱动并给反馈观察时间；R01仍未通过。证据`r272_reverse10_watch_20261209.jsonl`、`r272_reverse10_final_20261209.jsonl`及`build/board_readback/20261209_r272_postflash/`。
- **R273观察窗口与回退问题（2026-12-09）**：在≤10µs受限诊断中，首次2ms增强后至60ms暂停后续近点推进，保留速度反刹。基线约2995ADC，反向10µs。BIN SHA256=`27038b974837e2689afbcae993f9cfb92c3894b79966acee1c41090c3fb08b04`；写前整片=`0e254e9d2ac89217747604de95f2364ec5ca9a574cd15c52c6d9037bfa35e5f7`，写后=`6e31efaf63bdffec460ce1345c29b162281110f9144026235257aed2cb7ca207`，应用匹配、尾384B保持。stage10/result3，filtered触发−34ADC提前回退，停后filtered约3018ADC、较起点高约23ADC，active0/duty0；PA4八点`3040/3018/3017/3017/3018/3019/3019/3018`，两高两低截尾3018.25、VDD3322mV。观察窗口未解决后续纠偏；保护回退后继续反向运动带来额外位移。`src/app_entry.c`现将终点保持诊断的窗口触发改为result10并立即coast，避免主动返回增加第二次驱动。R274候选构建通过，BIN SHA256=`ca36aafa028859806c5b6cd50dca470e13b4bd8f240acb53d0a34fe3bb2a0dd8`，未下载；当前板R273，R01仍未通过。证据`r273_reverse10_watch_20261209.jsonl`、`r273_reverse10_final_20261209.jsonl`、`build/board_readback/20261209_r273_postflash/`。
- **R274反向10µs（2026-12-09）**：基线3018ADC/1879µs，目标1869µs/3003ADC，其他参数同R273；新增位置窗口触发后直接coast而不主动回退。写前R273整片=`6e31efaf63bdffec460ce1345c29b162281110f9144026235257aed2cb7ca207`，R274写后整片=`bcb3757c24ef7bba60f0a877e7b83148b666393577d6a585878e545fd14ef9cb`，应用匹配、尾384B保持。stage10/result7，最终filtered3018–3019ADC、目标3003ADC，最大filtered偏移31ADC，未触发窗口，故新增result10保护尚未实板验证。轨迹多次在约2990与3019ADC之间往返，正/反桥8105/9481 tick，最终active0/duty0；PA4八点`3021/3024/3017/3018/3021/3020/3019/3017`，两高两低截尾3019.5ADC、VDD3322mV，起步轨迹VDD3315–3327mV。10µs未达标，显示当前近点260‰周期补偿在本位置反复越过目标；继续增加保持时间不能证明收敛。证据`r274_reverse10_watch_20261209.jsonl`、`r274_reverse10_final_20261209.jsonl`及`build/board_readback/20261209_r274_postflash/`。
- **R275短补偿（2026-12-09）**：受限10µs诊断保留2ms首次起步和60ms观察，此后补偿按整次动作时基每30ms最多1个控制周期，避免目标每1µs变化重启脉冲；位置窗±50ADC、6秒截止。基线3019ADC/1880µs，目标1870µs/3005ADC。BIN SHA256=`2872bf076faaf78e637b595125d2f1c8fa1372eccc969c5bcb10bb2dd8bfcf93`，写前R274整片=`bcb3757c24ef7bba60f0a877e7b83148b666393577d6a585878e545fd14ef9cb`，写后=`a4248c0fc932280cbe7f572557fa500c24c8aa19f86def8247c18fc6b415f2e6`，应用匹配、尾384B保持。stage10/result7、confirm0；停后filtered3019ADC、目标误差约14ADC，最大filtered位移1ADC，最大duty300‰，正/反桥87/2433tick，未触窗口，active0/duty0。PA4八点`3018/3033/3057/3019/3019/3020/3019/3017`，两高两低截尾3019.25、VDD3322mV，起步轨迹VDD3302–3322mV。1周期补偿避免R274的大幅摆动，但本次未产生可确认位移，R01未通过；换向死区可能影响单周期脉冲，须按实际输出与反馈核对。证据`r275_reverse10_watch_20261209.jsonl`、`r275_reverse10_final_20261209.jsonl`及`build/board_readback/20261209_r275_postflash/`。
- **R276三周期补偿（2026-12-09）**：换向代码使用默认8ms等待，1周期请求可能在换向等待后消失；为验证，将受限10µs诊断补偿从每30ms一个周期改为最多三个周期，保留换向互锁、±50ADC及6秒保护。基线3019ADC，目标3005ADC。BIN SHA256=`349cf3f2c77c2083c64ba0c97cc67c945129dae8e81196de36485aa9fe3ba02e`；写前整片=`a4248c0fc932280cbe7f572557fa500c24c8aa19f86def8247c18fc6b415f2e6`，写后=`b9e595f5bfd1f063802cf487155c59220c43a5e7c522575a8c24cb63bf891413`，应用匹配、尾384B保持。stage10/result7、confirm0，停后filtered3019ADC、最大filtered位移1ADC，反桥3868 tick，active0/duty0；PA4八点`3020/3020/3019/3020/3019/3019/3019/3017`，两高两低截尾3019.25、配对VDD3304mV、起步轨迹VDD3306–3324mV。反向输出增加但仍无可确认位移，三周期假设未解决，不能认定换向等待为唯一根因。R01未通过；证据`r276_reverse10_watch_20261209.jsonl`、`r276_reverse10_final_20261209.jsonl`及`build/board_readback/20261209_r276_postflash/`。
- **客户微步波形与本板PWM分辨率核对（2026-12-09）**：用户确认两份`sensistyvity`数据为标准样机逐1µs调节后的动作，具体可能累计1、2或3µs才动；不可把每组输出强行对应成恰好3µs。数据支持采用短窄脉冲列及按反馈制动，详细分析见`customer_sensitivity_usbee_analysis_20261209.md`。检查`src/hbridge.c`和`src/board.c`：当前TIM16每20µs中断，两个方向的对应两脚同周期软件PWM；V9.5已验证驱动也采用此组合。仅将频率参数设16kHz时，整数周期62µs按20µs节拍实际循环80µs、约12.5kHz；请求20‰时高电平实际为20µs/80µs=250‰，无法输出样机的1–3µs高电平。PA1和PB0可复用TIM1_CH2N，但PA2、PA6并非同一PWM输出；目前外部脉宽PA3/TIM1_CH1使用1MHz自由计数，改变TIM1周期会影响输入捕获。若一脚硬件PWM、同方向另一脚保持高电平，PWM低电平期间的四路桥状态将不同于当前四脚同时低，必须依据H桥电路和已验证波形核实，不能假定等价。来源：[PY32F002A数据手册](https://download.py32.org/Datasheet%26Reference%20manual/PY32F002A%20datasheet%20Rev0.4.pdf)。当前板重读仍为R276，核心Running、active0/duty0，filtered约3019ADC、MCU VDD3329–3331mV；本次未刷写或运动。下一实现必须同时保留PA3输入测量、两方向映射、换向互锁、硬截止及LCDM；不能把软件PWM的频率设定值当作实际波形。
- **R277导通时间预计算（2026-12-09）**：`src/hbridge.c`将原每20µs ISR执行的占空乘除移到占空/频率更新时预计算，周期、相位、四路组合及硬截止不变。`tools/r01_host_sim/test_hbridge_resolution.c`直接编译实际H桥代码，遍历−1000至+1000占空及100/1000/16000/20000Hz，逐tick与原公式对照，并检查正反双脚、互斥、频率更新与硬截止，全部通过；这仅验证离板逻辑，不证明实体波形。R277 Ubuntu构建BIN 19,412B SHA256=`3abe6f284dad59f910387dce6faa01b85e3840cc85edd1707a7917e80dbda20f`，反汇编TIM16_IRQHandler从R276的378B减至354B且不再调用除法；功能仍为20µs节拍，未实现客户1–3µs脉冲。写前R276整片=`b9e595f5bfd1f063802cf487155c59220c43a5e7c522575a8c24cb63bf891413`，R277写后=`110759c0a6363dd6bd283f1f62d5c30f9e02c75365d711e6bfc09f08ebbd67ef`，应用匹配、尾384B保持。空闲filtered3018–3019、VDD3331–3333mV；以3019ADC为锚点做与R276相同的反向10µs诊断，stage10/result7，目标3004、停后filtered3018–3019、最大filtered偏移1ADC，反桥3489 tick、正桥214 tick，四路对应计数一致、错配0，未触位置锁。末批PA4 `3021/3024/3019/3020/3019/2999/3019/3019`，两高两低截尾3019.25，VDD3331mV，起步轨迹VDD3329–3336mV。当前R277核心Running、active0/duty0；10µs仍无可确认位移，R01未通过。证据`r277_precompute_watch_20261209.jsonl`、`r277_precompute_final_20261209.jsonl`及`build/board_readback/20261209_r277_postflash/`。

- **R278B清隙后灵敏度测试修正（2026-12-09，尚未下载）**：位置指令1–3µs增量不是H桥导通时间。`src/app_entry.c`预载后必须连续3个新鲜滤波样本确认同向≥3ADC位移，才以预载终点ADC为测量基准，输入每20ms增加1µs至累计3µs；未确认或测量方向与预载相反时result11、coast，不记作灵敏度失败。预载仍是受限固定指令/窗口，本次若未清隙成功须另行调整预载，不能假定时间到即消隙。`Makefile`补回builder已有的受限预载260‰配置门槛；首次构建因采样保护配置及Makefile门槛不一致被拒，未写板。`tools/test_r01_preload_gate.py`直接抽取实际命令选择C代码，正反向无位移、重复采样、孤立尖峰、方向错误、1/2/3µs时序检查通过；Ubuntu构建通过，BIN 19644B SHA256=`d9ad8d571410bf6d1dffb07c40d7d5d6b7e73b5d66add35c0ca817c64864169b`。配置锚点3019ADC/1880µs、+10µs预载150ms、后续+1/+2/+3µs，260‰上限、±24ADC窗口、总动作窗550ms，保留8点PA4及配对VDD。下载前R277只读filtered3019、VDD3331mV、active0/core Running。尚无本版实板结果，R01未通过。

- **2026-12-09后续R280–R288记录补齐**：此前本文件停在R278B，未及时记入当日后续构建与板况，现依本地manifest、build log、全片读回和RAM只读快照补记。R281构建BIN 19,708B SHA256=`82c21f105160803463c89cfc2bdb45f33c4157ce605cc64aacb9184b7ce3904c`，50µs阶梯、3µs步、anchor3019/1880µs、8点采样/VDD诊断；R282 BIN 19,120B SHA256=`f2a4fef7a2bb2a4f3b08e61134c310b708ffcd077ecacbc43b1093cf8a5c444e`，20µs扫阶、anchor3041/1880µs、8点采样/VDD；R283/R284为同一BIN 19,124B、SHA256=`3e31475f5072d5a96bff9a31117bad94e4ad21ce62b794144b69d85806d43164`，1µs步/累计3µs、anchor3049/1893µs、±24ADC保护、8点采样/VDD。R280没有manifest，不能据现存产物确认构建完成或实测结论。R285、R285B、R285C、R286、R287因FLASH分别超出392、48、48、392、252B而未生成可下载镜像；这些失败日志此前也未汇总。
- **R288紧凑灵敏度镜像及当前板况（2026-12-09）**：R288为显式arm的递增1µs、累计3µs内部阶梯，锚点3049ADC/1893µs、±24ADC保护、220‰上限、4秒硬截止；为压缩尺寸关闭8点ADC/VDD批次诊断及输出时捕获。BIN 19,992B SHA256=`7348d5f629e6f105d05822c759c21c15e6cda0b1f6dac7db10c4b103ed9021d8`。只读全片备份`build/board_readback/20261209_r288_preflash/before.bin` SHA256=`b78955b464517effd451294adbc62f7a8dc2a591dc0a9b809558036f0e4cb69a`；20,480B读回的前19,992B与R288 BIN逐字节一致，剩余488B SHA256=`3832cbd77b14dad756b4023ff2d1c056c45c5402bb2682353f45de66cb5278a7`。版本字符串仍为通用`P50 V10.6R13LCD`，必须按BIN/整片哈希识别镜像。
- **R288灵敏度结果与限制**：RAM结果为stage3/result7（终点未确认）、confirm=0、filtered相对锚点峰值2ADC、raw峰值8ADC、累计非零duty循环11、峰值duty 220‰；正/反桥计数79/76，对应脚计数一致、错配0。它表明软件诊断请求过短步并执行了受限输出，但没有满足连续同向≥2ADC×3的动作确认。R288未保留同轮8点PA4与VDD批次，故不能据此判定真实机械灵敏度通过或失败，也不能用软件桥计数代替焊盘波形。只读复核10帧、8.7秒：core Running、active=0、arm=2、duty=0；PA4 raw约2348–2352、filtered约2349–2350ADC，MCU VDD估值3320–3329mV。当前稳定位置约2349ADC，与R288编译锚点3049ADC相差约700ADC，且本轮读数不同于早前R288测试保存的3048ADC基线；不得用该镜像重跑。静态快照证据为`firmware/evidence/r01_eq100_pair_20261204/r288_postcoast_readonly_20261209.json`，全片读回见`build/board_readback/20261209_r288_preflash/`。
- **下一步与未通过原因**：R01灵敏度仍未通过；当前首要问题是历史测试锚点3048/3049与现在稳定反馈约2349ADC不一致，并且R288缺少本轮所需的8点PA4/VDD同步证据。先以当前静止PA4/VDD多批次确认基线，并重新生成锚定当前反馈、保留批次捕获的受限镜像；若8点诊断导致FLASH超限，先通过离板代码精简解决，不下载缺少证据的紧凑镜像。确认基线与诊断镜像后，再进行一次显式arm的累计≤3µs单向动作；现阶段不碰机构端点、不重复运行R288。
- **R289构建空间排查（2026-12-09，未下载）**：为当前约2350ADC重锚并保留8点PA4/VDD诊断，`tools/build_v10_ubuntu.py`新增仅允许显式arm、1–3µs单向阶梯、≤24ADC、≤220‰、≤4秒测试使用的post-coast手动ADC快照构建门槛；快照由现有SWD `--adc-snapshot`在动作coast后触发，不自动占用输出期间采样时段。第一次命令因误带`--production-lcdm`与production-loop模式冲突被拒，未构建。R289全诊断构建（8点采样配置）FLASH超224B；改为常规4样本控制采样、同时保留独立8点PA4/VDD诊断和输出触发后超100B；允许coast后手动触发、移除输出触发捕获后仍超72B。上述均未生成BIN、未下载、未触发马达；R288仍是当前板镜像，当前active=0/duty=0。现需仅在受限诊断镜像中关闭冗余1ms RAM微步轨迹，改由arm结果计数和coast后8点快照取证，再复核FLASH/RAM守卫。
- **R289D候选（2026-12-09，构建通过、未下载）**：`src/app_entry.c`新增编译期选项，仅在明确受限配置下省略终点后的冗余RAM轨迹采集；状态机、220‰上限、位置保护与截止时间不变。`Makefile`增加宏与配置约束，`tools/build_v10_ubuntu.py`增加`--r01-disable-micro-trace`及对应准入校验，并允许同类镜像在coast后通过现有SWD请求PA4/VDD快照。Ubuntu构建BIN 20,044B，SHA256=`82a6e80d9d4b842fc8ffcc5ae2225b6ec06650198a66535b7c32bcdd4c422d56`，比保留384B尾区的应用上限20,096B少52B；manifest核对通过。配置锚点2350ADC/1893µs，递增1µs至累计3µs、每级120ms、终点保持100ms、220‰、±24ADC、4秒截止、显式arm；实际`SERVO_ADC_SAMPLE_COUNT=4`，子样本诊断记录的是这4次转换，不是额外8点。当前板仍R288，未写入或触发动作。
- **R289D下载与写后读回（2026-12-09，动作未arm）**：2MHz under-reset写入；全片读回20,480B SHA256=`6a915a4037b71ae46bfc69d192ba9970f7e8b38c01d8018da762233ae21d4073`，前20,044B与R289D BIN逐字节一致，BIN SHA256=`82a6e80d9d4b842fc8ffcc5ae2225b6ec06650198a66535b7c32bcdd4c422d56`。BIN末尾之后436B均与写前R288备份相同，包含保留区最后384B；core Running。板现为R289D，尚未arm，下一步只读确认反馈稳定与8点PA4/VDD批次后再进行单次有界动作。
- **R289D静止基线及arm参数拒绝（2026-12-09）**：SWD只读确认core Running、active=0、arm=0、duty=0；8帧/8.828s的控制反馈约2349–2352ADC，VDD 3322–3327mV，当前锚点2350ADC可通过±2ADC arm门槛。coast诊断快照证据`firmware/evidence/r01_eq100_pair_20261204/r289d_prearm_snapshot_20261209.json`。快照实际配置为`SERVO_ADC_SAMPLE_COUNT=4`，每批只有sample0..3非零，不能称为8点；首批四值2350/2366/2332/2349显示批内跨度34ADC，需保留为采样噪声/时序风险。两次arm前命令均被读取器拒绝、未写arm：一次`--r01-ramp`配step1违反其step±3参数约束；改为step3后，读取器发现该编译期staircase镜像没有运行时step selector。复核源码后确认本候选的1µs×3阶梯固化在编译配置中，最终直接按固化序列arm；本过程暴露通用读取器提示未区分固化staircase与运行时step模式。
- **R289D当前反馈锚定的+3µs阶梯实测（2026-12-09，灵敏度结论无效）**：基线保护实际复核filtered=2350ADC、锚点2350、容差±2；显式arm后由1893µs依次递增到1894/1895/1896µs。约0.64s出现signed duty −220‰请求；短监视期间约0.9s时stage3/result7（终点未确认），随后active=0、arm=2、duty=0并coast。动作后RAM锁存：baseline raw2349、signed净位移+1ADC、filtered净位移0、filtered最大位移2、raw最大位移6、19个非零duty循环、最大绝对duty220‰、fine PWM样本19/最长连续5ms；桥正/反向计数175/77，PA6/PB0及PA1/PA2板内计数一致、pad mismatch=0。动作后四点PA4=`2349/2351/2356/2350`，配对VDD=3327mV；不是八点诊断。证据`firmware/evidence/r01_eq100_pair_20261204/r289d_plus3_watch_20261209.jsonl`、`r289d_post_plus3_20261209.jsonl`。**用户澄清的关键前提：微步灵敏度计数必须从一次明确转动已完成、机械间隙/死区已消除且停稳后的新锚点开始。R289D未先完成这一步，因此result7不能用于判定越过死区后的+1…+3µs灵敏度。**另外，−220‰是固件signed duty，桥on-tick/引脚计数是板内计数；没有示波器确认实际焊盘PWM波形、脉宽/占空及带载幅度是否足够。故本轮只能说明固件路径曾请求输出，不能确认实际电气输出或机构响应，R01灵敏度仍未验收、也不以本轮判为硬件失败。下一轮须先完成有界转动并停稳重锚，同时实测H桥焊盘PWM及带载幅度，再从该锚点做累加微步。当前不得盲目重复R289D或R288动作。
- **R289D当前板况与未解决项（2026-12-09）**：当前板R289D，20,480B读回整片SHA256=`6a915a4037b71ae46bfc69d192ba9970f7e8b38c01d8018da762233ae21d4073`，应用与BIN匹配、尾区保持、core Running；active=0、arm=2、duty=0、静止filtered约2349–2351ADC，VDD约3324mV。下一轮顺序必须是：先完成一次有界、方向已知的转动；待间隙/死区消除且反馈停稳后重新建立灵敏度锚点；用示波器/逻辑分析仪确认H桥焊盘PWM的波形、占空/脉宽和带载幅度；然后才做累计+1/+2/+3µs，并同步记录PWM、raw/filtered ADC与配对VDD。用户需协助提供焊盘波形/机构是否完成转动的实测观察；不触碰端点，不连续驱动，不重复未经核实的灵敏度动作。
- **R290八采样候选构建失败（2026-12-09，未下载）**：为修正R289D只有四个有效PA4子样本的问题，按相同2350ADC/1893µs锚点、+1µs×3阶梯、220‰/±24ADC/4秒限制及paired VDD配置，将`SERVO_ADC_SAMPLE_COUNT`改为8；Ubuntu链接FLASH超出64B，未产生可用BIN、未下载、未触发动作。重试沿用失败输出目录，构建脚本在开始前因目录已存在拒绝运行；未造成板上变化。摘要证据`firmware/evidence/r01_eq100_pair_20261204/r290_adc8_build_20261209.log`。R289D仍是当前板镜像且coast。下一步应在不改变步进、占空、位置限额和截止时间的前提下精简诊断镜像，或先定位32ADC批内尖峰/输出焊盘证据来源；不重复R289D/R288动作。
- **R291 20µs清隙候选拒绝（2026-12-09，未下载）**：为先消除机械间隙而构建的受限清隙阶梯在±32ADC保护窗下可能中途触发，因此放弃该候选，没有写板或动作。BIN 18,916B、SHA256=`9c497cf46b2af35d39f07565b9e97124ec049a5d0ca397234078ae82ff91d9e8`。随后扩大为有界+50µs清隙阶梯，使用独立±128ADC窗和6秒硬截止。
- **R292 有界+50µs清隙实测（2026-12-09）**：从1893µs/约2350ADC起，按1µs/100ms递增，250ms预保持，终点保持500ms，最大请求240‰，绝对位置窗±128ADC、6秒截止；同时记录4点PA4与配对VDD。BIN 18,916B SHA256=`3b5ee5b1ec7f647c4bb7956dcad7cb92ce168b05c8e956c2eef2a9ebd0c09cc`。写前R289D整片SHA256=`6a915a4037b71ae46bfc69d192ba9970f7e8b38c01d8018da762233ae21d4073`；写后整片20,480B SHA256=`02517a03e9e070bc2be06978715fa9938dccad8c5752cc449b2c83994d47d58f`，前18,916B与BIN逐字节匹配，保留区末384B不变，core Running。阶梯在stage39（命令1932µs）触发位置窗并自动coast：锁存filtered位移+115ADC、raw位移+132ADC，瞬时raw峰值+230ADC；最大输出请求240‰，非零请求1984次，正/反桥板内累计8799/589 tick，四路对应引脚计数相符。锁存时反馈帧与事后采样有瞬态差异，不能以孤立raw峰值推断机械行程。驱动后8帧/10.89秒稳定在raw 2405–2407、filtered 2406–2409ADC，相对起点约+56ADC；停后PA4=`2408/2407/2406/2408`，配对VDD=3322mV，驱动期估值3302–3324mV。由实际反馈稳定位移可确认这一轮输出足以带动机构；240‰和桥/引脚tick仍是固件请求及板内计数，没有外部示波器焊盘波形记录。证据`firmware/evidence/r01_eq100_pair_20261204/r292_clearance50_watch_20261209.jsonl`、`r292_postcoast_20261209.jsonl`、`r292_after_clearance_stability_20261209.json`及`build/board_readback/20261209_r292_postflash_verified/`。R292完成了用户要求的先转动和停稳重锚前置条件，但不是灵敏度结果。
- **R293下一轮：清隙后累计+1/+2/+3µs**：以R292停稳位置命令1932µs、filtered约2407ADC为锚，先通过SWD确认新鲜反馈在2407±2ADC内稳定，再显式arm。候选保持单向1µs递增、累计3µs、240‰最大请求、±32ADC位置保护、6秒截止、4点PA4/配对VDD及输出开始时捕获；每一级使用30ms微步窗口并终点coast。R292已证明240‰路径能产生反馈位移，但没有外部示波器波形；报告中继续区分固件duty/板内tick与实际焊盘电压波形。若基线不稳或不在arm窗内，不写arm。该轮完成后需记录各输入脉宽、请求duty、正反桥tick、raw/filtered ADC和VDD，不以软件计数替代实测波形。
- **R293构建与下载暂停记录（2026-12-09）**：首个构建未关闭诊断用不到的TJC RX，链接FLASH超1024B；没有BIN可下载。关闭`--disable-tjc-rx`后R293B构建通过，配置与上项相同，另明确诊断最大duty 240‰、counterdrive 120‰。BIN 20,008B、SHA256=`002e1b9ae98a267076b5118905cdcac44a408f352725ceaa57d5e151bc2fc1c3`，应用区仅余88B，完整manifest在`build/releases/V10.6_R293B_CLEARANCE_MICRO_20261209/manifest.json`；构建产物未刷前写入 release 目录。写前读取整片20,480B SHA256=`02517a03e9e070bc2be06978715fa9938dccad8c5752cc449b2c83994d47d58f`，与R292写后镜像一致。一次用尚未运行的R293 ELF读取R292板上RAM，符号地址不匹配，返回值无效；coast快照请求未获ack，未写arm、未产生运动。发现后立即换回匹配的R292 ELF，只读6帧确认core Running、active=0、arm=2、duty=0，raw 2406–2409、filtered 2406–2407、VDD 3315–3324mV；有效记录`firmware/evidence/r01_eq100_pair_20261204/r292_reanchor_readonly_20261209.jsonl`。启动R293B under-reset下载后长时间无返回，用户下班前要求暂停；中断命令后重新整片只读，SHA256仍为`02517a03e9e070bc2be06978715fa9938dccad8c5752cc449b2c83994d47d58f`、core Running，证明R293B未写入，当前板仍R292、未arm、duty=0。暂停后的状态读回目录`build/board_readback/20261209_r293_paused_flash_status/`；写前备份目录`build/board_readback/20261209_r293_preflash_r292/`。下次继续前先按已验证under-reset流程重新下载R293B并读回校验；之后必须用R293B ELF读取/arm，基线门槛2407±2ADC，不要用R293 ELF读当前R292板。
- **2026-12-10续接检查（无板、未下载）**：核对R293B manifest与BIN一致（20,008B，SHA256=`002e1b9ae98a267076b5118905cdcac44a408f352725ceaa57d5e151bc2fc1c3`，`flashed=false`）。本次`servo_swd_ssh.py check --target py32f002ax5`报告`Expected exactly one DAPLink probe; found 0`，日志`build/board_readback/20261210_165828_897632/ssh.log`；用户随后确认目前没有连接仿真板。未执行Flash写入、未arm、未触发马达。最后一次已确认板况仍为R292（整片SHA256=`02517a03e9e070bc2be06978715fa9938dccad8c5752cc449b2c83994d47d58f`），但不代表当前板况。R293B镜像已存在且哈希与manifest匹配；重新连接仿真板后，先用R293B ELF只读确认2407±2ADC基线，再决定是否arm。
- **本轮离板灵敏度审查**：`src/hbridge.c`仍以TIM16每20µs中断实现软件PWM；当周期请求62µs（16kHz）时，相位实际按20µs递增并在到达/超过62µs时归零，实际周期为80µs（约12.5kHz）。高电平时间小于20µs时，第一次比较前相位已到20µs，因此1–3µs级硬件脉宽无法从此通路输出；R293B的1–3µs是输入命令阶梯，不是H桥脉宽。客户样机捕获到约16kHz、1–3µs高电平，故继续只调目标微步不能证明输出能量已达到该级。
- **离板外设映射核对**：PY32F002A官方数据手册列出PA1、PB0可复用TIM1_CH2N，而本板当前H桥四路为PA1、PA2、PA6、PB0，PA2/PA6没有对应的普通TIM1 PWM输出复用；PA3/TIM1_CH1输入捕获与TIM1其它通道在功能上可并用。参考手册说明TIM1支持PWM和输入捕获。由此可把TIM1_CH2N作为候选窄脉冲输出做离板设计，但它只覆盖现有两路中的一路；在确认驱动器输入真值表、电平有效性和PWM关断时的电流续流路径前，不能把单路硬件PWM当成现有四脚同步drive/coast的等价替代。来源：[PY32F002A数据手册 Rev.0.4，管脚复用表](https://download.py32.org/Datasheet%26Reference%20manual/PY32F002A%20datasheet%20Rev0.4.pdf)、[PY32F002A参考手册，TIM1章节](https://download.py32.org/ReferenceManual/en/PY32F002A%20Reference%20manual%20v1.0_EN.pdf)。下一步应先基于TSSOP20实际接线和桥驱动逻辑核实一种真正可输出窄脉冲且保持PA3输入捕获、两方向映射和换向互锁的实现。本轮仅作源码、外设映射和记录审查，未改固件源码、未构建、未刷写。

- **用户再次明确的R01灵敏度验收定义（2026-12-12；后续讨论以此为准）**：目标是外部控制输入的高电平脉宽每改变1–3µs时，闭环能识别该命令差异并使马达按目标误差转动；同时要求累计改变100µs与一次直接改变100µs最终达到相同角度/位置。必须用真实外部输入脉冲验证，分别记录输入实测脉宽、捕获值、目标映射、反馈raw/filtered、实际机构最终位置，并比较累计与直接两条路径。20µs是H桥软件PWM的输出更新节拍，不是用户要求的输入分辨率或验收尺度，不能据此把任务改成“输出1–3µs H桥脉冲”。内部软件注入阶梯只能隔离控制算法，不能代替外部输入捕获验收。
- **2026-12-12错误方向撤回记录**：本轮曾误把上述输入脉宽灵敏度问题转向H桥输出PWM分辨率，临时尝试TIM1_CH2N高分辨率输出；完整诊断镜像构建因FLASH超出164B失败，未得到可用BIN。该输出PWM代码、Makefile/构建器开关和临时主机测试均已撤回/删除；没有下载、arm或电机动作。构建失败日志保留在`build/releases/V10.6_R294_HIRES_MICRO_PWM_20261212/`供追溯，不应作为候选镜像。
- **后续R01调试顺序**：首先核对PA3/TIM1_CH1外部脉宽捕获的计时分辨率、边沿状态机、丢边/超时和校验；再核对1µs输入变化是否在捕获、滤波/去抖和目标映射中被量化或吞掉；随后检查闭环死区、保持/释放阈值、间隙消除后的累计小步响应；最后按同一起点、相同方向和负载比较累计100µs与直接100µs的最终位置误差。无仿真板期间只做源码/历史数据/离板验证；不把H桥20µs输出节拍当作用户需求，也不据内部注入结果声称外部输入已经通过。
- **输入链路源码核对（2026-12-12）**：实际TSSOP20路径为PA3/TIM1_CH1，TIM1按`SystemCoreClock/1MHz`分频，捕获宽度直接由上升/下降沿CCR差得到，变量以整数µs保存；每个有效控制帧都会立即接受，不做多帧平均。因此源码计时分辨率名义上是1µs，未发现输入侧20µs量化。现有`PWM_Input`主机仿真覆盖1500/1501/1502/1503µs和逐1µs到1600µs，能验证软件捕获状态机/命令读取，但明确不验证真实PA3电气波形或最终角度；R293B使用内部`PWM_Input_SetTestPulse()`，完全绕过真实捕获，不能作为外部输入验收。
- **已定位的灵敏度抑制点（源码默认参数）**：默认映射脉宽500..2500µs至ADC 600..3495，斜率约1.45 ADC/µs；`Servo_Control_MapPulseToAdc()`整数映射使1..3µs约对应1..5 ADC。控制器死区取`max(deadband_count_min, adc_span*deadband_us/us_span)`；默认`deadband_us=2`换算仅约2 ADC，但`deadband_count_min=SERVO_ADC_DEADBAND_COUNT=8`把实际门槛抬到8 ADC，约等于5.5µs输入变化。故在默认参数下，1..3µs输入变化即使被捕获并映射，也可在控制死区内被coast吞掉。`hold_exit_band_count=16`还可能影响稳定保持后的微小目标变化，需结合真实输入和状态轨迹确认具体占比。当前直接代码证据已指出死区下限与1..3µs目标不匹配；不应再把问题归为H桥输出PWM的20µs节拍。
- **当前修正边界与待验证**：未修改生产死区/保持参数，避免在无板状态下把ADC噪声误判为微步并造成持续抖动；未改变H桥输出PWM。后续应先使用真实PA3波形确认每帧捕获的1µs变化，再以小幅参数诊断比较8-count默认死区与灵敏度所需阈值，记录静止噪声、目标ADC变化、signed duty、滤波反馈和稳态角度。修正后同一起点比较累计100µs与直接100µs终点，要求角度误差在约定容差内。当前无仿真板；没有下载、arm或马达动作。
- **离板输入捕获回归（2026-12-13）**：运行`python3 tools/r01_host_sim/run_pwm_capture_tests.py --output /tmp/r01_pwm_input_capture_20261213`，TSSOP20开发默认、SOP8默认及两种覆盖配置各147/147通过。测试包括1500/1501/1502/1503µs、逐1µs变化至1600µs及捕获层100µs累计/直接命令相等。该测试使用模拟TIM寄存器，只证明软件捕获/读取可分辨1µs和命令最终宽度一致；不验证实体PA3波形、舵机角度或累计/直达最终角度等效。
- **用户再次明确的灵敏度起点定义（2026-12-13；作为后续测试准则）**：灵敏度不能从尚未转动的位置开始计数。先选定一个测试方向，沿该方向持续改变输入，直到反馈确认机构开始转动；如果经历换向或机械空隙，这一段属于消隙/起动过程，不纳入灵敏度测量。以已确认转动的位置为候选起点，待机构停稳后记录脉宽和反馈基线；随后施加下一次同方向的小脉宽变化，只有该变化能再次引起同方向转动，才记为该起点下的灵敏度响应。换向、改变方向、重新出现空隙或反馈基线不稳时，必须重新完成同向消隙并建立起点，不能把消隙量算成灵敏度。累计100µs与直接100µs的等效比较也必须从同方向消隙、停稳后的可重复起点开始；两组条件、负载、方向和终点静稳判据保持一致。
- **R01验收按用户指定分两阶段（2026-12-13）**：阶段一只验收灵敏度——同方向消隙至反馈确认开始转动，停稳后重锚，再测同方向下一次1–3µs变化是否再次引起转动；阶段一通过后才进入阶段二，比较同一起点累计100µs与单次100µs的最终角度/位置。阶段二当前未启动。
- **离板源码验收（2026-12-13）**：`python3 tools/verify_r01_source.py --output /tmp/r01_source_acceptance_20261213`通过其源码抽取检查：目标示例1500/1501/1502/1503µs映射2048/2050/2051/2054 ADC；+1µs与+2µs路径在稳定时间门后仍走HOLD分支，+3µs跳过该分支。这个检查证明命令锁存和源码分支，不证明实际电机动作；它进一步支持控制器HOLD/死区会抑制+1/+2µs命令，是阶段一需要优先修正和板测的环节。未改产品门槛，避免无板时引入抖动。阶段二的捕获层命令等价也不能代替角度等效。
- **通用闭环映射验收（2026-12-13）**：将生产`src/servo_control.c`、`src/servo_adaptive.c`与`tools/r01_host_sim/test_generic_mapping.c`编译运行，11/11检查通过。1500µs中心起点的三次1µs累计目标变化为反向−5ADC、正向+4ADC；两方向累计100µs和直接100µs目标ADC完全相等（反向1903、正向2192）。这是绝对目标映射一致性，不是实际角度/机构运动等效。初次`-Werror`编译因R01禁用分支中的三个局部变量未使用而失败；加`-Wno-unused-variable`仅放宽该主机桩构建警告后通过，其余warning仍按error处理；固件源码未修改。
- **用户明确的持续推进要求（2026-12-13）**：R01整体验收通过前，不要因当前无板、阶段受阻或单项结果结束而停下来；持续自主进行源码核对、修正、离板验证、受限构建和记录更新。实板动作仍须遵守已记录的同向消隙、稳定重锚、显式arm及硬保护条件；没有真实外部输入或安全基线时，继续完成可独立推进的代码/构建工作，不把未验证项报告为通过。
- **2026-12-13仿真板重新连接与只读检查**：用户确认仿真板已连接。DAPLink可见；整片读取20,480B、SHA256=`02517a03e9e070bc2be06978715fa9938dccad8c5752cc449b2c83994d47d58f`，与R292一致，PC=`0x080046a9`，版本串`P50 V10.6R13LCD`，核心Running。匹配R292 ELF只读状态显示active=0、duty=0、raw/filtered约2401–2403ADC、VDD3309–3313mV；`input_valid=0`、输入命令1500µs。R292使用内部注入配置，外部PWM捕获符号缺失，因此当前镜像不能验收真实PA3输入脉宽。未arm、未刷写、未触发马达。下一步建立显式arm的外部捕获诊断镜像，保持有限时与绝对位移保护。
