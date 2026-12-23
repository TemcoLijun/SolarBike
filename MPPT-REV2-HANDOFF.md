# SolarBike MPPT 快速交接 · 2026-12-23

**当前 [V69 DC](firmware/mppt_rev2/build/mppt_rev2_v69_dc.hex)，[重构说明](firmware/mppt_rev2/V69.md)，[主入口](firmware/mppt_rev2/v69/main.c)，12Fh 首字节 45h。仅完成离线验证，未上板。** 继承 V68 的控制和保护策略，持续掉压仍待排查。仅隔离 24V、限流 0.4A、490Ω 电阻台架，无电池。V68 基线在本地提交 c77151c。

**上一版 [V68 DC](firmware/mppt_rev2/build/mppt_rev2_v68_dc.hex)，[说明](firmware/mppt_rev2/V68.md)，12Fh 首字节 44h，已实测，第 246 秒持续掉压，第 342 秒 04 锁停。** 仅隔离 24V、0.4A 限流、490Ω 电阻、无电池。V67 新一轮[完整记录](captures/V67_20261223_114812/frames.csv)和[趋势图](captures/V67_20261223_114812/run.svg)覆盖之前缺失的拐点。197s 53.636V，198s 52.759V、38.8°C、30036 脉冲/半秒，314s 142h=04 15 86 5B C9 74 23 00。掉压期间面板 CV 24V 0.36A，未精确同步。初始损耗原因待查。

**上一版 [V67 DC](firmware/mppt_rev2/build/mppt_rev2_v67_dc.hex)，[说明](firmware/mppt_rev2/V67.md)，已上板，实测约 53.88V、间歇发波。旧版 [V66 DC](firmware/mppt_rev2/build/mppt_rev2_v66_dc.hex)，[说明](firmware/mppt_rev2/V66.md)，实测输出跌落锁存。旧版 [V65 DC](firmware/mppt_rev2/build/mppt_rev2_v65_dc.hex)，[说明](firmware/mppt_rev2/V65.md)，上电短暂输出后停止，未读到停机原因。旧版 [V64 DC](firmware/mppt_rev2/build/mppt_rev2_v64_dc.hex) 实测反复接管，见 [V64](firmware/mppt_rev2/V64.md)。旧版 [V62 DC](firmware/mppt_rev2/build/mppt_rev2_v62_dc.hex) 未实测，见 [V62](firmware/mppt_rev2/V62.md)。[V61 DC](firmware/mppt_rev2/build/mppt_rev2_v61_dc.hex)，[说明](firmware/mppt_rev2/V61.md)，已实测。上一版 [V60 DC](firmware/mppt_rev2/build/mppt_rev2_v60_dc.hex)，[说明](firmware/mppt_rev2/V60.md)，未实测。上一版 [V59 DC](firmware/mppt_rev2/build/mppt_rev2_v59_dc.hex)，[版本说明](firmware/mppt_rev2/V59.md)，已实测，恢复后能重新升压，热机持续失压。V58 已实测，冷启动曾过 50V，持续掉压且热恢复后反复接管。详见 [V58 说明](firmware/mppt_rev2/V58.md)。V57 DC 首次实测输出约 13V，V56 没有实测记录。启动卡在 25～27V 和热机掉到约 43V 是两个独立问题，均未确认解决。** 新对话先读本页，按需查 [V57 说明](firmware/mppt_rev2/V57.md) 和 [完整历史](MPPT-REV2-HISTORY-through-V57.md)。

## 下一步

1. 有新数据先看 12Fh 首字节是否为 45h（V68 为 44h）（V67 为 43h）（V66 为 42h）（V65 为 41h）（V64 为 40h）（V61 为 3Dh）（V60 为 3Ch），再用 146h 运行秒数排除重启。优先用已有 PCAN 截图或 Trace、万用表和电源读数。用户偏好中文、简洁、少反复测量。修改固件时列出文件、HEX 路径和验证边界，保留旧版。
2. 卡在 25～27V 时看 143h 负载识别、141h 首字节是否连续驱动、14Ah 进入和退出次数的变化、14Bh 的预充进度。区分从未接管和反复退出。不要只改门槛。V56 起要求连续三轮各返回至少 4 个启动脉冲且时序余量足够，失败后等待至少 100ms。
3. 能升压但随后掉压时，对照 14Ch 温控状态、147h 第五字节和 14Dh 最后两字节。若 147h 为 06 且命令等于非零上限，控制已到时序上限。结合 141h、142h 和电源 CV/CC 判断。避免把冷启动波形与热机连续 PWM 比较。不要把仿真当实测。
4. 重点记录同一次运行的启动、稳定、掉压或热暂停、恢复。按 V57 实测节拍更新 tests/cold57.inc，模型 V57 停在 13.35V，V58 模型能进入连续运行，但未复现热恢复失败。禁止用旧结果宣称已能接电池。

## 当前固件与目标

- [台架 DC](firmware/mppt_rev2/build/mppt_rev2_v67_dc.hex) 用于隔离直流电源。[V57 Solar](firmware/mppt_rev2/build/mppt_rev2_v57_solar.hex) 在此基础上启用光伏寻优，无固定 0.4A 软件输入上限。四路输入电流仍未校准，历史 CAN 604mA 对电源 350mA，效率仅供参考。147h 第六字节 00/01 区分两版。
- V66 无 PI 恒压功能，按保护上限裁剪固定请求。旧版恒压目标 54.6V，平均输出上限 2A。输入窗口 10～30V，CAN 125 kbit/s，通信中断不作为停机条件。四屏依次显示输入电压、电流、输出电压、电流。V64 预充 TIM3，连续 TIM1 约 60kHz，重叠最多 65 拍，受实时余量和电流增量模型约束。保留故障保护。
- V61 取三路最高温，达到 75°C 停驱，降至 60°C 及以下且恢复条件连续满足 5 秒后重新验载。14Ch 状态 04 过温、05 恢复确认。
- V60 取最高温，超过 50°C 当次采样停驱，普通暂停恢复确认 500ms，75°C 暂停仍确认 5 秒，均要求降至 45°C 及以下且满足验载前置条件。14Ch 的 03 改为普通热停。无 V59 的降一拍试验。
- 旧版 V57～59 取三路最高温，超过 50°C 逐步降低电流上限。驱动阶段高温且校准输出低于 53.6V 持续 2 秒暂停，达到 75°C 采样即暂停。降至 45°C 及以下持续 5 秒、输入有效、输出残压低于 4V 且无故障后重新验载和软启动。冷却不清除严重故障。490Ω 在 54.6V 需约 111mA、6.08W，电流不足时无法同时恒压。
- 14Ch 首字节 00 常温、01 降额、02 高温失压计时、03 高温失压暂停、04 超温暂停、05 等待恢复、06 常温失压、07 故障。14Dh 前两组小端 16 位数为热暂停和解除次数。详细字段见 V57 说明及 [V52 基础帧表](firmware/mppt_rev2/V52.md)。

## 已有证据

### V67 首测
[CAN](captures/V67_logic/can.txt) 运行 21～131 秒内分段 204 组，146h 校准输出均值 53.881V，范围 53.516～54.394V。最高温度 34.7°C，14Ah 1/0，142h、14Dh 暂停计数和 14Fh 未见故障或退出。未测长期热平衡。[单周期](captures/V67_logic/screen.png) 原版 CH1/4 约 14.8/9.7µs，自制 CH3/2 约 14.7/8.2µs，重叠约 6.5µs。[长时基](captures/V67_envelope/screen.png) 原版连续，自制有约 0.8～1.1ms 空档，与上限停驱回差相符。CAN 快照命令为零不代表永久停机。示波器恢复 CH3 触发、5µs/div。


### V59 DC 首测
[CAN 分段记录](captures/V59_run1/can.txt) 在 V58 扩展列后增加 14Eh、12Fh。40/39/40 拍为 51.409/50.821/51.137V，降低一拍无改善。24s 输出 48.294V，71s 44.766V，87s 44.487V。带载电源面板 CV 24V 0.35A，板端 CAN 约 22.7V。490Ω 输出约 4W，源端约 8.4W，未同步校准，不可直接归因某器件。连续驱动 40 拍，进入退出 2/1。155s 热暂停锁存 43.565V，50.2°C。204s 解锁，205s 曾 26.111V 后回升 48.872V，进入退出 5/3，232s 45.006V 计数未再增。恢复成功一次，仍有短暂重试，持续掉压未解决。波形 V59_run1/2/3、V59_recovered；CH3 回落存在周期间差异，不能代替栅极或电感电流实测。


### V58 DC 首测
PCAN 截图 34s 校准 51.264V、输入 22.645V、29.2°C。直接接收 CAN 306s 43.491V、22.866V、49.8°C。两者 147h 原因 06、14Dh 28/28、进入/退出 3/2。319s 热暂停记录 43.362V、50.2°C。用户 CV 24V 0.025A 回报在暂停附近，不能代表负载下状态。362s 进入冷却等待，367s 解除。恢复后 373s 7/6，459s 54/53，约 25～27V。14Bh 失败加值 4、峰值余量 13，刚够重试。核对 handoff43 的 7 拍初值、爬升与实际带载能力。热机连续阶段已封顶，需同步核实带载电源和能量损耗。禁止把保护暂停视为稳压成功。

[掉压波形](captures/V58_sag1/screen.png) / [恢复波形](captures/V58_restart/screen.png) / [分段 CAN](captures/V58_sag1/can.txt)。各列为运行秒、校准输出 mV、输入 mV、指令、141/147/14C/14D/14A/126，后段追加 14B/13C/144/142/13D。按 14D 到达时取各 ID 最近值，可能差一帧。PCANBasic USB1 125k 可与 PCAN-View 同时接收。


V57 DC 首测（PCAN 单帧截图，隔离 24V、490Ω）：12Fh=39h 开头，146h 运行 73 秒，输入 23.551V，校准输出 13.275V。143h 验载通过进入 DRIVE38，13Bh 请求/完成均 2536，13Ch 为 20 20 01 01，14Bh 宽度步数 150、分组数 0，14Ah 进入/退出均 0，14Ch=06。124h 输出原始 13.418V，低于 drivers/startup_pwm.inc 分组条件 GROUP_MIN38 原始 14V。此次卡在单脉冲阶段，原因待查。

|版本|结论|
|---|---|
|V50～51|热机约 43V，PWM 曾达到 40 计数。V51 临时取消渐进降额后仍掉压，J5 36.2°C 时已约 46.94V。吹风及换原版 L2 均未解决。硬件损耗来源未确认。|
|V52～54|V52 约 27V，截图显示尚未连续驱动。V53 调门槛，V54 改动态切换，用户报告仍约 25V。|
|V55|14Ah 进入和退出计数均为 28588，存在频繁切换。|
|V56～57|V56 分离预充和连续控制状态。V57 加温控、暂停及恢复。已编译并通过主机回归、HEX/BIN 和向量检查。V57 DC 首测启动受阻，热稳定、恢复及光伏效率未验证。|

## 硬件与现场

- 设计基准为 Z:\Designs\SolarBike\MPPT\MPPT-REV3 的 MPPT-REV3.DSN 和 MPPT-REV3-1.xlsx。固件和实测板仍沿用 REV2，不能直接套用新版引脚。STM32F103RCT6，U8/U9 为 EG3112。U4 为 CJAC80SN10，第一块板曾 D-S 短路，已更换，根因不明。
- L2 自绕 25 圈约 47µH，原版约 48µH。3.8A 是配置假设，未经饱和实测。PA2 测滤波后平均回流电流，无法代替逐周期硬件保护。NTC B 值 3435K，J5 在 L2 背面。
- 仅无电池电阻台架。此前隔离 24V、外部限流 0.4A、490Ω 至少 10W。热暂停可能自动恢复，保持有人看护。电池相关代码仅离线测试。
- 最近示波器 CH2 接 L2 靠 U8 端，CH3 靠 U9 端，地夹同接可接地板地。V57 已核对实物与菜单均为 10×，之前削顶数据作废。先排除测量异常再通电。采集用 scopebench-mcp，按当前接线确认。旧波形在 captures/。

## 工程入口

工作目录 firmware/mppt_rev2。运行 ./build.ps1 -Bench67 或 ./build.ps1 -Solar57，再运行 python tests/control_test.py。输出在 build/。当前项目根目录未检测到 Git 仓库。

- control/main.c 调度，controller.c 电压电流闭环，supervisor57.h 温控，mppt.c 寻优，config.h 参数。
- control/startup.inc、transition56.h、drivers/startup_pwm.inc 管预充交接，drive42.h 管连续 PWM，check46.h 管负载识别，drivers/telemetry.inc 管 CAN。
- tests/control_test.c、tests/policy57.inc 为主机测试。旧版按日期或版本在历史文件中检索，后续只将当前结论写入本页。

### V57 首测示波器
[captures/V57_13V_pair](captures/V57_13V_pair/screen.png) 同次触发，两路菜单 10×。CH2 20V/div 偏置 -30V，触发后 0.25～3.70µs 连续 70 个屏幕点顶格约 116V，不能作为真实峰值。CH3 约 4µs 升至 14～15V，约 10µs 开始振荡。已确认 CH2 实物误在 1×，改回 10× 后[单脉冲](captures/V57_corrected10x/screen.png)平台约 24V、4µs，[间隔](captures/V57_10x_spacing/screen.png)约 180～215µs。146h 以 main.c 的 snap50 为准，第七字节为指令，末字节为复位标志。

### 原版 L2 对照
[同次触发](captures/OEM_L2_14/screen.png) / [按输入侧上升沿对齐](captures/OEM_L2_14/compare.svg)。原版实体电池、源设定 24V CC 0.4A，用户确认 CH1/4 实物 10×，菜单由 1× 修正为 10×。按平台推断 CH4 输入侧约 23.2V，CH1 输出侧约 49.8V（用户确认电池 49.18V）。CH4 周期 16.6～16.7µs，高约 14.8µs，CH4>12V 且 CH1<10V 约 8µs。CH1>35V 约 6.9～7.0µs。V59_run1 电阻负载，CH2 高约 15µs，对应窗口 6.1～6.2µs 和 4.3～4.5µs。节点电压窗口不等于驱动命令。两板工况不同，不据此放宽 40 拍上限。原版截图右侧自动测量为 CH2，不能代替 CH4 周期。

### V61 实测
3Dh，73s 输出 44.328V，120s 43.770V，149s 43.471V、52.3°C。40/40 拍，进入退出 2/1，未热停。[CAN](captures/V61_OEM_pair/can.txt) 列同 V59 去掉 14Eh。独立供电，原版 CH4/1 带电池、自制 CH2/3 带 490Ω，四路同事件 [5µs/div](captures/V61_OEM_pair/screen.png)、[20µs/div](captures/V61_OEM_long/screen.png)、[10µs/div](captures/V61_OEM_check/screen.png)。CH3 高于 35V 的窗口跨周期交替，10µs/div 复测 4.1、4.8、4.1、4.9、4.2µs。CH2 高电平 15.0～15.1µs。原版 CH1 高平台约 7µs。L2 两端不能确定 U9 LIN 指令时长或峰值电流。下一步同采两板 U9 LIN 与输出侧节点，先查单双周期差异来源，勿直接套用节点窗口为重叠指令。

### V61 与原版 U9 LIN 已同采
[四路细节](captures/V61_LIN_final/screen.png) / [长窗口](captures/V61_LIN_long/screen.png)。接线已变更，CH1 原版输出侧 L2，CH4 原版 LIN，CH2 自制 LIN，CH3 自制输出侧 L2。5µs/div、50ns/点，LIN 1.6V 门限。原版高约 9.8µs，节点 >35V 约 6.7～6.8µs。自制 LIN 约 6.5µs，符合 (40+12)/8，CH3 >35V 约 4.2 与 4.8µs 交替；跌破 10V 有时早于 LIN 上升约 0.2µs，有时晚约 0.3µs。不能归为 LIN 指令交替，未测电感电流、栅源电压或两输入实际重叠。CH2 负尖峰需排除探测伪影。不要用 LIN 总宽直接作重叠。示波器已恢复 RUN。

### 四路逻辑信号已采集
[同次触发](captures/V61_four_logic/screen.png) / [比较](captures/V61_four_logic/compare62.svg)。当前 CH1/4 原版 HIN/LIN，CH3/2 自制 HIN/LIN，均 10×。原版约 14.8/9.8µs，交叠约 8.2µs，跨周期空隙约 0.1～0.2µs。V61 约 15.0/6.5µs，交叠约 5µs。V62 仅逼近 HIN，保留重叠上限。未实测电流和功率管栅极，不把 V44 故障前时序直接下发。

[V63](firmware/mppt_rev2/V63.md) 为独立逻辑复现，非充电固件，未上板。V64 已恢复闭环台架功能。V44 故障与时序无已证实的因果关系。

### V64 复现接管失败
V64 第 149 秒 274/274 次，第 237 秒 348/348 次，约 27V、33.9°C，14Bh 峰值 13 拍。CH3 为自制 HIN，CH2 自制 LIN，原版 CH1 HIN、CH4 LIN。[CH2 触发预充](captures/V64_own/screen.png)，[CH3 宽度触发](captures/V64_longH/screen.png)。已恢复 CH3 上升沿 1.6V、5µs/div。两块板时钟独立。V65 关注 14Fh 退出锁存、14Ah 是否停止增长及 141h 是否持续 01。

### V65 停驱
[示波器截图](captures/V65_stop/screen.png) CH2/3 低，原版正常；PCANBasic 0x1400，无 CAN 证据，不推断为热停。V66 仅限隔离无电池电阻台架。连续模式 control/direct66.c 取代 controller.c 和 mppt.c。

### V66 现场锁存
[恢复 PCAN 后的记录](captures/V66_recheck/can.txt) / [原版已恢复，自制板停驱](captures/V66_recheck/screen.png)。14Fh 8B 55 AD D9 35 00 38 01，连续 53ms 后原始输出 55725mV 退出；142h 04 00 3C 5C DE 74 21 00，原始输出 29918mV 锁存。14Ch 07，14Dh 热停 0。V67 修复高压停脉冲误回预充，未验证实际峰值或重启。重点核对 14Ah、14Fh、142h。

### V67 同次运行后续，已失压锁存
[CAN](captures/V67_sag/can.txt) 131～264s 缺记录。264s 输出 45.544V、输入 22.866V、44°C、47 拍；312s 34.502V、32 拍；318s 32.648V、28 拍；326s 142h=04 15 80 5A 1A 75 22 00，原始输出 29978mV、输入 23168mV、重叠 21 拍，触发输出崩溃锁存。14Ah 1/0，14Fh 全零，未退出预充交接、无热暂停。和 V66 的高压退回预充不同。[四路](captures/V67_sag/screen.png) 自制 HIN 约14.7µs，LIN 约7.5µs；[长时基](captures/V67_sag_long/screen.png) 之前毫秒级空档已消失。direct66.c 的退磁余量随输出下降而缩窄，可能进一步加重失压。初始下跌原因未确定，不能依靠删除 04 解决。不要用前 131 秒数据宣称持续稳压。

### V67 锁存复核（保护未改）
[复核 CAN](captures/V67_sag/recheck.txt) 运行 913～915s，142h=04 15 6C 5A 1A 75 23 00，127h 故障 08，14Ch=07，热停 0 次。与首轮 142h 的输入、PA2 和 14Ah 首次接管电压不同，不能拼为同一次运行。两份锁存原始输出均 29.978V、上一条重叠命令均 21 拍。watch45 首次低于 30V 即临时停驱，连续第三次锁存。旧记录 264s 后锁存前 111 条非零命令均原因 06；用 146h 同行电压反算，退磁上限与命令 104 条相同，7 条差 1 拍，电流增量预算至少高 10 拍。说明限幅跟随掉压，不能确定初始扰动。尚缺约 131～264s 首次持续下降段的密集数据。

### V68 DC 2026-12-23 实测
[趋势](captures/V67_20261223_123654/run.svg) [原始 CAN](captures/V67_20261223_123654/frames.csv)。目录沿用记录器旧前缀，12Fh=44h。首次连接失败，重连从第 69s 开始。245s 53.816V、平均命令 54.64 拍、28781 脉冲、58 次启动。246s 52.759V、54.08 拍、30060 脉冲、0 次启动。246s 到锁停前 193 组均为 06，30060～30091 脉冲/半秒，启动数均为 0。342s 47.5°C 热停 0，142h=04 16 5E 5B DE 74 22 00。故障窗口有 1 次启动。示波器见 captures/V68_base、V68_bursts、V68_sag、V68_train、V68_edge。稳压期 CH2/3 停驱约 1ms，掉压后 1ms 窗未见整周期漏发。CH2 低电平约 380ns 后有约 20ns 越过 1.6V，未确认来源。下一步同步看自制板 L2 两端与控制输入，优先电感电流。更换接线前重新确认。V68 未解决，不能按延迟时间推断改善。
