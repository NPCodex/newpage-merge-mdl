# 五编译器功能整合清单 / Five-compiler integration checklist

目标：以 PulseModel 为源码基础，将 CE、NekoMDL、StudioMDL 2013、StudioMDL++
可用的模型编译功能整合到 NewPageMergeMDL。当前源码为 v1.3.5。[发布状态](https://github.com/NPCodex/newpage-merge-mdl/releases)及范围以对应发布说明为准。

v1.3.5 修正 `$collisionmodel` 道具碰撞网格的首帧定位，并让 `$collisionjoints` 跳过退化的薄片刚体。四件道具的运行时对照见 [GMod 验证](VALIDATION.md#v135-prop-collision)。

v1.3.4 移植 PulseModel v1.19.1-r1 的数值 Flex 左右映射、单侧 VTA Flex、多网格表情反编译和动画去重修复。[兼容说明](COMPATIBILITY.md#pulsemodel-flex-and-animation)

v1.3.3 移植 PulseModel v1.17.5-r1 的首顶点切线、DMX hitbox 集合合并、`frames` 语法和 AG2 微小位移修正。GMod 原版 Faceposer 可驱动 96 个表情控制器，MDL 可包含更多控制器。[兼容说明](COMPATIBILITY.md#gmod-flex-controllers)

**每次生产编译都必须将 `-game` 指向目标游戏/模组中包含正确 `gameinfo.txt` 的目录。** `-OutDir` 只设置输出，不替代目标识别或资源挂载；请保留原始输入，并隔离输出进行验证。详细条件见 [编译前必读](README.md#编译前必读)。

发布采用每个平台一个完整 ZIP，安装及更新均完整解压到新目录，见 [INSTALL.md](INSTALL.md)。Windows 包含 C4D 桥接程序；Windows/Linux 均包含主程序、反编译器、辅助工具、独立 VRML 转换器及其对应源码、准备脚本与 GMod Lua 模块，以及文档、许可、`upstream-manifest.json`、`SHA256SUMS.txt` 和 `tests/reports/`。自动合并与手动维护包均内嵌精确源码 `sources/NewPageMergeMDL-source.zip`，由包内 manifest 的 `controller_sha` 及来源散列标识；替换附件时保留的发布标签可能仍指向旧源码。Linux 的 C4D 输入仍须先在 Windows 转为 GLB；Python 脚本仍需自行安装 Python 3。单包化与体积优化均不扩展下表的游戏运行时认证范围。

v1.2.26 历史发布构建及 `x64-compact` 预设采用 `MinSizeRel` 与 IPO/LTO，保留全部导入器和工具。安装包运行目录中的 tinyusdz 仅保留 `LICENSE`、`LICENSE-APACHE-2.0`、`SOURCE.md` 和 `THIRD_PARTY_NOTICES.md`，省去运行无需的源码与开发图片；完整项目源码的获取规则不变，GPL VRML 转换器对应源码继续随包附带。当时 Windows C4D 使用原先已验证的 helper。Plum 与 viewarms 的本地模型输出逐文件一致，最终体积与验证范围见 [验证记录](VALIDATION.md)。

v1.2.25 修复真实手臂 QC：VRD 短名父骨在折叠时同步解析并重算姿态；共用皮肤表的未使用基材质列警告后跳过，保留实际使用的替换与全部行。CE 会保留未使用的皮肤材质登记，本工具继续裁剪；详见 [验证记录](VALIDATION.md)。

v1.2.24 仅精简 Release 链接产物，保留五编译器固定功能范围及全部导入器；不改变下表中的功能状态和已知兼容边界。

v1.2.28 合并 PulseModel `52cf296..578e86e` 的 18 个提交：默认按骨骼顶点盒计算序列包围盒，提供 `-legacysequencebounds` 回退；接入 DMX 物理图元、内联 `$physicsshape primitive`、DMX attachment 继承及共享 DMX/KV3/zstd 库。新增的 `ag2proportions` 是实验性 CS2 AnimGraph2 辅助工具，不属于普通 Source1 MDL 编译或 GMod/CSGO 手臂修复。新版本的验证证据以 [VALIDATION.md](VALIDATION.md) 为准，下方历史检查结果不自动适用于本次合并。

v1.2.29 修复程序骨物理：具有碰撞几何的 jiggle 骨可保留独立刚体；显式物理依赖参与骨骼保留，物理骨及父链补齐引擎计算标志。原始 Plum `playermodel_f_compile2_hair.qc` 无须编辑即恢复 21 个刚体与 3 个独立头发刚体。显式 joint merge/skip 和强制折叠仍有效；父体显式约束不被子体回退覆盖。CE 0.2 原 QC 为 18 个刚体，保留头发骨的对照副本为 21 个；本工具主动保留显式物理引用，不宣称默认输出完全一致。394 项本地兼容回归及 GMod prop/NPC ragdoll 各 20 秒观察通过，范围见 [VALIDATION.md](VALIDATION.md)。

这份表按需求来源追踪功能，不以测试数量或基础设施数量代表整合完成度。
v1.2.30 同步上游图标资源支持，使用项目所有者提供的 NewPage 标志制作自有编译器/反编译器图标；修正版本元数据，不新增模型处理功能。当前发行验证范围见 [VALIDATION.md](VALIDATION.md)。

v1.2.31 合并 PulseModel `174f8c0` 的弃用代码清理：删除从未构建或发行的 `importqc` 源码与注释状态的构建入口，清理过时注释。上游删除的 `meshtool` 作为 NewPage 维护扩展保留源码、构建和发行，不减少现有工具；本轮没有模型编译算法变化，NewPage 图标继续保留。

v1.2.32 修复 `flexfile` / `eyelid` 省略扩展名的源文件查找：先保留 `$fakevta` 完整名称匹配，其余无扩展名引用默认补 `.vta`，不误选同名网格。原始 Luluka QC 无须修改即可生成 123 骨、63,426 顶点、19 个物理体，59 份原始输入哈希不变；五份产物与 v1.2.31 编译显式 `.vta` 的隔离副本逐字节一致。本轮未据此扩大 CE 字节等价或游戏运行认证范围。

v1.2.33 合并 PulseModel `0396e3d`：单帧主序列的 autolayer 周期换算避免除零，不再写入 NaN/Inf；多帧周期及姿态参数单位保留。回归直接检查输出字段，没有新增游戏运行认证。

v1.2.33 Windows 完整包沿用本机 MinSizeRel + ThinLTO 构建流程，已完成的检查见 [VALIDATION.md](VALIDATION.md)。最近的 GitHub Actions 任务因账户计费限制未启动，本版 Linux 包尚未构建或验证；历史平台结果不能代替本版验证。
“已实现”指存在实际编译路径；“有差异”表示实现策略或默认值不同；
“待确认”表示资料不足或参考程序未复现。未列出的历史缺陷不能自动算作已修复。
兼容性测试通过也不等于所有格式、模型、游戏均通过。

本轮五编译器 R/E/V/S/O 固定总账及 H 边界见 [FIVE_COMPILER_COMPLETION.md](FIVE_COMPILER_COMPLETION.md)。所有已知类别均在该表结账；未公开参考信息保留未知，不伪装兼容。

本轮 CSGO 固定范围 A1–A7/B1–B4 共 11 包已全部完成；原可选扩展 B 区已获授权并交付。完整范围与排除项见 [CSGO_PORTING_SCOPE.md](CSGO_PORTING_SCOPE.md)，新增布料语法见 [CSGO_CLOTH_AUTHORING.md](CSGO_CLOTH_AUTHORING.md)。

## 当前辅助工具与反编译契约

当前六项改进及验收状态见 [v1.3.0 台账](tests/reports/v1.3.0-work.md)；[33 项台账](tests/reports/v1.2.38-improvements.md)保留 v1.2.38 历史范围。[游戏/平台矩阵](GAME_PLATFORM_MATRIX.md) 按编译、加载、材质、flex、LOD、IK/程序骨、物理与动画分别记录实测，不以编译成功推导游戏成功。源码版本不代表已经发布。

VMD 按每帧左右腿 IK 开关选择 IK/FK，关闭时保留 Thigh/Calf/Foot 的 FK；PMX、绑定姿态、比例与最终姿态拒绝非有限数值。正交相机尚无支持的输出表示，会在写入前明确失败，非法 perspective 标记也拒绝。AG2 校验完整资源及 preload CRC32。反编译保留各 LOD 独立权重并检查伴随文件 checksum、结构和解码范围；存在但损坏的 PHY 失败，缺 PHY 时明确警告无法证明碰撞完整性。

Python 准备脚本统一暂存模型及运行时 JSON，具有同目标锁和持久 journal，下次运行可恢复进程中断；外部修改冲突保留现场，不能保证任意断电安全。VRM 外置本地 buffer/image 在暂存前内嵌。Lua VRM/vertexanim 校验元数据及时间；弹簧骨使用固定 60 Hz 模拟步长，[本轮实机回调](tests/reports/v1.2.38-gmod-runtime.md)与四档帧率的独立数值测试分开记录。

AG2 独立第一人称模式与自定义 helper 骨保留已有[资源验证](tests/reports/ag2-firstperson-v1238.md)及[本轮实机验证](tests/reports/ag2-gameplay-v1238.md)：1.1 倍 SAS 在生成图下观察 AWP/M4A4/Desert Eagle 持握、射击、重载、M4A4 inspect、完整人物蹲伏，以及补齐测试模型物理关节后的死亡布娃娃。历史[原版第一人称图对照](tests/reports/ag2-gameplay-20261020.md)保留原范围；不扩为任意骨架、所有附件或图节点调试认证，工具保持实验性。详见[用法](subtools/ag2proportions/README.md)。

| 当前扩展 | 已实现范围与边界 |
| --- | --- |
| 场景输入与缓存 | 同源骨/动画名消歧、DMX 蒙皮数组校验、完整 VPK CRC；预算化 LRU 和生命周期释放，不是进程 RSS 硬上限。见 [SCENE_IMPORT](SCENE_IMPORT.md)。 |
| 采样与 USD | 可选位置/法线容限减少顶点帧，未知/STEP 插值保留密集帧；USD 有界静态单引用/选定变体/实例，新增文件型嵌套 subLayers、强度覆盖及相对引用。复杂层栈明确失败，不是完整 OpenUSD。见[分层验证](tests/reports/v1.3.0-usd-layers.md)。 |
| 动画工具 | VMD 尾轨时长、独立相机/表情、自定义人形映射与可选减帧；[真实 Blender 八骨下肢](tests/reports/v1.2.38-blender-vmd.md)核对非对称比例、绑定、脚固定与数值蒙皮。L4D 支持混合格点/pose 层及遮罩；[官方 Zoey→Rochelle](tests/reports/v1.2.38-l4d-production.md) 17序列离线往返及本轮四个固定位置人物的移动/瞄准混合通过，另有[v1.3.0 玩家动作/重载](tests/reports/v1.3.0-gameplay.md)有界实测；不扩为所有活动或游戏 pose-envelope 认证。 |
| C4D 缓存与骨骼动画 | 保留静态缓存，新增有界单网格线性蒙皮及关节线性 TRS 动画；材质/UV 拆分保留权重，不支持的复杂 rig 明确失败。真实保存场景与独立应用求值样本对照通过，未进行新的 C4D 实机运行。见[验证报告](tests/reports/v1.3.0-c4d.md)。 |
| 反编译 | VVD 内容校验、每模型质量 JSON、选择性资产导出及保留目录、可选 DMX 减帧；选择性资产集不保证可独立回编。见 [导出说明](DECOMPILER_EXPORTS.md)。 |
| 作者脚本 | OBJ/GLB 网格包装、本地 VMT/VTF 依赖收集、完整搜索根声明下的增量编译；独立批次支持并发数与估算内存预算，失败保留各自旧输出。[Medusa 六模型](tests/reports/v1.2.38-medusa-materials.md)保留原材质证据，不等于游戏着色认证。见 [工作流](AUTHORING_WORKFLOWS.md)。 |
| 碰撞正确性与性能 | 修复位置/法线容差链导致几何丢失，保留首匹配规则；空间候选、并查集和 ragdoll 源复用，密集候选仍可能平方复杂度。见[回归与测量](tests/reports/v1.3.0-collision.md)。 |
| 维护与验收 | 安全 perf/dependency 报告、结构化诊断、平台基线、符号/变异/可重复构建的实际完成状态逐项列于台账；[候选包验收](tests/reports/v1.2.38-candidate.md)核对双平台完整包、精确源码及符号。内存与复现检查保留各自源码身份。 |

## v1.2.36 替换构建

本轮处理 VMD/L4D 持久事务、后置骨骼父级、无需 realign 时的变换、meshtool 协议边界及 Linux 发布验证。具体实现和本轮实际测试见 [验证报告](tests/reports/v1.2.36-replacement-validation.md)。历史报告保留原版本、日期和散列，不以旧构建通过代替当前包验证。C4D 仍只随 Windows 包提供；Linux 用户需先在 Windows 转换 C4D 为 GLB。

## v1.2.34 替换版：完整性修复与补充验证

反编译器保留 UTF-8 骨名与唯一替代名，预检全批次输出冲突，缺 VVD/VTX/ANI 或写出失败不再报告成功，并暂存每个模型的结果。VMD 转换统一检查人物/相机/表情/QC/音频输出；l4d_animswap 验证实际所需引用链，存在但序列表/标签损坏的 Light 模型也必须失败。两者现在暂存整批结果并在普通失败时整体回滚，包括相机、音频、retarget 动画和 Light QCI；L4D retarget 文件名同时包含 rig 与 target，防止 `-all` 同名动作互相覆盖。VMD `-compile` 直接调用随包 `NewPageMergeMDL`，保留真实 `-game` 并暂存编译产物。meshtool simplify 拒绝坏索引、非三角形数据与非法数值。主编译器严格读取 SMD 三角形并报告文件/行号；恢复 `.vertexanim.json`，事务清理与旧 MDL checksum 相符的同名废弃伴随文件。未知归属及自定义共享文件保留，checksum 仅用于模型关联。

AG2 预检工具链，暂存源、compiled 与可选 VMDL/首次备份。AG2 与反编译器均增加持久日志、同目标进程锁和内容指纹检查，支持强杀后重跑恢复，检测外部修改冲突并保留备份；16 项专项验证涵盖中断恢复、恢复时再次强杀及 Windows 大小写/Unicode 别名。持久化不等于任意硬件断电下的绝对保证；此处 VMD/L4D 普通失败回滚为 v1.2.34 历史范围，v1.2.36 已补齐整批持久恢复和并发保护。八个新版 AG2 真实 CS2 资源案例覆盖实际编译、失败及后续文件锁回滚；资源级结果与最终模型/游戏验证分开记录。

补齐组合 flex 自动法线的纯法线 corrective：CE profile 使用等面加权和已观测阈值，native 保留面积加权；六项定向回归覆盖组合子集顺序、接缝和开关。命令行完整数值/缺值校验与 DMX 小数帧率往返有六项专项测试。Windows C4D helper 增加按多边形选择集和纹理标签顺序分配材质，拆分时保留 UV、作者法线及平滑法线；十项真实 C4D 夹具回归通过，不扩展到蒙皮、动画、生成器或完整着色网络。替换构建、最终安装包与发布状态以 [替换版报告](tests/reports/v1.2.34-replacement-validation.md) 为准；原 v1.2.34 发布包验证保留为历史证据。本版 Linux 尚未验证。

## 需求来源 / Requirement sources

| 来源 | 核对依据 |
| --- | --- |
| PulseModel | 固定基线 `0396e3d2263945896de7d3d4f457e5f47dfe0378` 的源码及 UPSTREAM_README.md；持续通过维护补丁合并更新，`meshtool` 作为本项目扩展保留。 |
| StudioMDL-CE | 主分支命令指南、changelog 和 banner 为 `0.3.0 (Preview)` 的参考程序；该标识不是正式发布标签。v1.2.29 另以官方 `0.2` 标签（作者标注 unstable）进行物理对照；见 COMPATIBILITY.md 与 VALIDATION.md。 |
| NekoMDL | 用户提供的中文版 ChangeLog.txt v2.3.0、NewCommands.qci 和参考程序。历史版本条目按当前行为复核，不能假定旧实现仍有效。 |
| StudioMDL 2013 | [Cra0 原始页面](https://cra0.net/blog/posts/archived/2014/studiomdl-2013/)。2012 libs / 2013 两包的 EXE SHA256 相同，作为同一来源；不同依赖配置单独记录。 |
| StudioMDL++ | [Tools 页面中 StudioMDL++ 的专属 Changelog](https://ficool2.github.io/HammerPlusPlus-Website/tools.html)，以及用户提供的 Oct 26 2026 / Oct 3 2026 参考程序。其他工具的条目不能算作 StudioMDL++ 需求。 |
| CSGO Source1 补充移植 | 参考树 `f82112a2388b841d72cb62ca48ab1846dfcc11c8` 的活跃编译与 FE 构造路径；v1.2.22 的 11 个固定功能包见 [完成清单](CSGO_PORTING_SCOPE.md)。其底层能力扩展不计作第六个“五编译器”需求来源。 |

## PulseModel：保留基础功能 / Preserved foundation

| 功能组 | 整合状态与入口 |
| --- | --- |
| QC、SMD、DMX、FBX，骨骼与动画编译 | 已保留；qcloader、smdloader、dmxloader、fbxloader、compile。 |
| flex、眼球/眼睑、procedural、IK、LOD、碰撞 | 已保留并扩展；对应 compile/write 路径及兼容回归。v1.2.32 补齐 `flexfile` / `eyelid` 的默认 `.vta` 扩展名，保留显式后缀与 `$fakevta` 完整名称匹配。 |
| meshoptimizer、自动网格分割、动态输出缓冲 | 已保留；CE/Neko 选项复用同一编译管线，不调用外部参考编译器。 |
| 反编译器和附属工具 | 随项目保留；上游已删除的 `meshtool` 继续由本项目构建、维护和打包。从未发行的 `importqc` 已清理。不能用附属工具数量代替主编译器功能整合。 |
| 序列包围盒优化 | 默认逐帧变换骨骼顶点盒，可能比逐顶点蒙皮更宽；`-legacysequencebounds` 保留旧算法。本项目的顶点动画、范围诊断和 QC 策略保留。 |
| DMX 物理图元与 attachment 继承 | `$datamodelphysics` 读取物理图元并按骨骼 merge 分组生成凸包；`$physicsmodel` 内的 `$physicsshape primitive box\|sphere\|capsule` 支持骨空间尺寸、缩放及 ragdoll origin；`$attachment inherit` 支持已加载的 DMX attachment。 |
| 共享 DMX/KV3/zstd 库 | 已接入编译器、反编译器及需要它们的辅助工具；保留 SubD DMX 往返扩展和已有输入校验。共享库不代表新增任意 DMX 算子兼容。 |
| 实验性 CS2 AnimGraph2 比例工具 | Windows/Linux 包提供 `subtools/ag2proportions`，使用当前项目版本号；用法、CS2/Workshop Tools 条件和原位修改注意事项见 [INSTALL.md](INSTALL.md)。许可在 `subtools/licenses/zstd.txt` 与 `subtools/licenses/ValveResourceFormat.txt`。不扩大五编译器 Source1 固定清单，不宣称 CS2 实机已认证。 |

### 2026-10-18：AG2 资源级验证（v1.2.33，仍为实验性）

安装版 Windows 工具使用 CS2 build `25966348` 的四份官方骨架/动画图资源及 Workshop Tools，通过官方比例与 `leg_upper_L` 局部 X +3 两组隔离控制样本。最小 VPK 中四份资源的 CRC 与字节内容已核对；两组均生成并实际编译比例 clip、第三人称图和 UI 图，clip 均有 75 条静态轨道且增量旋转为单位四元数。详见 [验证报告](tests/reports/ag2-cs2-20261018.json)。

缺工具链负例退出 1，但测试 VMDL 与已有生成源文件已提前改写，这是 v1.2.33 的失败回滚缺陷证据；v1.2.34 替换版已补齐预检、暂存及持久恢复。该历史资源实验未验证最终带网格 ModelDoc 模型、游戏运行或完整递归依赖；不扩大五编译器固定范围，也不宣称 CS2 全面兼容。新的验证另见替换版报告，历史构建/帮助检查仅代表当时范围。

## StudioMDL++：按公开模型编译日志核对

Oct 26 2026 更新的逐项状态和有界对照见 [v1.3.1 升级记录](tests/reports/v1.3.1-studiomdlpp.md)。此轮没有扩展游戏运行认证范围。

2026-10-30 按用户新增截图复核全部20项，v1.3.1 的三处诊断缺口见[历史截图核对](tests/reports/2026-10-30-studiomdlpp-screenshot-audit.md)。v1.3.2 已补齐 Windows 松散文件大小写警告、零长度/近零长度 IK 链警告，以及延迟解析 weightlist 错误的源码/宏/include 上下文；范围和本地验证见[修补记录](tests/reports/v1.3.2-studiomdlpp.md)。两项引擎专属扩展仍未实现。

| 功能组 | 状态 / 当前路径 |
| --- | --- |
| 文件名大小写、退化IK、延迟weightlist诊断 | v1.3.2 新增 Windows 已成功打开的松散路径大小写警告和零长度/近零长度 IK 链警告；未知 QC weightlist 保留行列、源码插入符及宏/include 来源。详见修补记录，未扩展为全部语义错误诊断或任意 IK 求解检查。 |
| 语法位置、include/宏上下文 | 原始文件、行与插入符保留，include EOF 宏错误仍有完整来源链；词法错误同样显示原始行。 |
| 输出目录 | `-OutDirModels` 对应新版 ++ 的直接模型根目录，相对进程工作目录；现有 `-OutDir` / `$OutDir` 继续 CE 的 QC 相对根目录及 `models/` 子目录规则。 |
| VRD baseang / scale / 目录 | 新增 `<baseang>` 外层四元数旋转、aim basepos 按导入时 `$scale` 缩放；trigger 缩放已支持。`$PUSHDProcedural 1` 显式启用 `$pushd`/`$cd`，默认继续 CE 查找规则。触发器保持32个上限，修复超过上限重复旋转最后条目。 |
| 动画块与一维混合 | 未知 `blockname` 警告并保留有效选择/默认动画；未知动画选项仍拒绝。单 blend 参数自动生成 N×1 行，显式 blendwidth 优先。 |
| 确定性、EOF宏、weightlist容量 | 原有支持已用新旧参考重新核对；重复产物哈希稳定、无结尾换行的宏及257个weightlist通过有界检查。 |
| 原生动画缩放与 `$retarget` | 未移植扩展输出格式。新版缩放使用额外动画字段/flags，官方要求引擎支持；`$retarget` 仅MVZ，和离线L4D辅助工具不同。现有Source目标不写这些扩展；DMX非单位骨骼缩放显式拒绝，避免静默丢失。 |
| SMD 读取与编译性能 | 已有快速按行加载及专项优化；修复规则网格顶点在 MSVC 哈希桶的严重碰撞，保持首次出现的顶点顺序。相对 ++ 的整体提速幅度未确认。 |
| 顶点/材质/网格/动画容量与输出缓冲 | 动态容器与分割已实现，具体格式字段有边界；不是固定 32 MB 分配。 |
| AppID 资源挂载 | 已实现 resources.cpp：Steam 安装路径、gameinfo 搜索顺序及 VPK。 |
| `-nodx80`、取消 SW VTX、未使用材质清理 | 已实现。 |
| `reverse`、`match pos/rot`、`copy`、动画条件 | 已实现；原七个姿态/FPS 对照通过。2026-10-18 新增 33 种命令组合、58 次数值对照通过，REA 确认按输入顺序处理；不代表任意命令全面一致。无显式 weightlist 的 copy 仍为原生扩展。 |
| 宏默认值、`$endmacro`、全局变量回退 | 已实现；v1.2.13 恢复传统单/双反斜杠续行宏。重复宏报错、重复变量警告与 `$setvariable` 已实现。 |
| 数字 contents、可选 activity weight/attachment offset | 已实现 QC 解析。 |
| `-noremap`、`-cullanims`/`nocull`、`gmtime` | 已实现；UTC 播放需模组支持。 |
| 选择网格计算 bbox、大位移边界框 | 已实现；v1.2.23 增加首个越界骨/零基帧/位置和有适用条件的 skipboneinbbox 提示，触发当前世界坐标范围裁剪。 |
| cmdlist 容量检查、缺失 weightlist 骨骼警告 | 动态命令列表及语法校验已实现；不复刻参考固定数组上限。 |
| 源骨骼、扩展名省略、权重阈值 | 源容量保护、碰撞/LOD 扩展名解析已实现；新增显式 $boneweightpolicy native|neko|ce，见固定总账 S1。 |
| 强制折叠和各类依赖骨骼保留 | v1.2.27 默认保留有权重的骨骼及父骨链，修复外部驱动手臂的前臂/手指误删；显式折叠模式和 `$CEBoneRules` 的优先级语义保留。证据范围见 VALIDATION.md。 |
| 骨骼重命名/碰撞、空身体组、超量网格等修复 | v1.2.23 按固定 V5 六类输入验收；不以有限用例宣称任意历史崩溃均等价。 |

## StudioMDL-CE：命令与算法

| 功能组 | 状态 / 当前路径 |
| --- | --- |
| body/bodygroup 面部块、多 studio、控制器覆盖/重复 | 已实现；显式 CE 面部策略与组合 rig 对照已加入。 |
| 逆向 flex、自动控制器、默认 flex、衰减和缩放 | 已实现 AddInvStudioFlexes/InvertControllers、addcontrollerbyflex、IgnoreDefaultFlexKey、ZeroFlexDecay、DefaqScale/IgnoreDMXDefaq/fscale。 |
| 法线、皱纹和绑定空间重映射 | 选项与 RemapFlexToGlobal 已实现；v1.2.34 替换版修复自动法线重算遗漏组合纯法线 corrective，按依赖顺序扣除基础/低阶贡献。CE 使用等面加权与观测阈值，native 保留面积加权；作者法线直接导入继续支持。六项回归及边界见 [替换版验证](tests/reports/v1.2.34-replacement-validation.md)，[REA 分析](tests/reports/2026-10-18-rea-second-pass.md) 是替换前证据。 |
| 眼球缩放、瞳孔缩放、眼睑关闭 | 已实现 EyeballScale 及 Ignore 系列；GMod 有限定样例。 |
| `NoAutoDMXRules` 与 Legacy | 两种行为均有实现；native 按源禁用，Legacy 清除先前自动规则/控制器，有意保留差异。 |
| 单骨绑定、碰撞单骨绑定 | 已实现，实验性；不把参考自身的实验功能写成全面认证。 |
| 私有材质重命名/前缀、include 前缀 | 已实现，包含多对一材质合并和 flex/LOD 重映射。 |
| 骨骼前缀折叠、保留策略、hitbox 子骨排除 | 已实现。 |
| 输出路径/缓冲上限、pushd include/procedural | 已实现；采用动态缓冲而非固定预分配。 |
| NvTriStrip 与全局分割 | 已实现；全局分割作用于统一 LOD 字典，非参考源文件预拆分逐字复现。 |
| `$lod replacemodel ... reverse` | **v1.2.12 补齐**：静态控制流及三组 CE 输出确认，反转替换 LOD 绕序、保留法线、隔离共享源。 |
| `$lod replacemesh` | **待确认**：日志列为修复，但提供的 `0.3.0 (Preview)` 二进制未识别本轮候选用法，x86/x64 均未找到命令字符串，x64 LOD 分支已反汇编核对；后续仍未发现公开语法、源码实现、Issue 示例或发布资产。不能猜成 replacemodel 别名。现有 replacemodel/replacematerial 不受影响。 |
| `$DontDestroy` / `-DontDestroy` | 默认不清理输出策略；编译/预检失败保留既有输出。主编译器从 v1.2.23 起使用持久日志和输出锁，进程终止后下次编译先恢复；v1.2.34 补齐 sidecar 与删除恢复。外部修改或坏日志保留并报错，不承诺任意硬件断电无损。 |
| 历史 VTA/DMX、分割、LOD、缩放缺陷修复 | 多 VTA、默认姿态、flex 重映射等有对应实现/回归；其余历史修复仍按具体输入核对，不仅检查开关存在。 |

## NekoMDL：按中文日志核对

下表原有实现以 2.3.0 中文日志为基准。2026-10-24 用户提供的程序运行标识为
2.4.0，但 Windows 属性仍为 2.3.0；[新版核对报告](tests/reports/2026-10-24-nekomdl-2.4-reference.md)
记录了实测差异；v1.2.39 的移植范围如下，实机消费能力另行标注。

| 功能组 | 状态 / 当前路径 |
| --- | --- |
| glTF/GLB/VRM、FBX 与 Assimp 场景格式 | 已实现导入，含无 UV/形态键法线；尚未逐格式验证所有 Assimp 格式。FBX 使用 ufbx；v1.2.11 保留 Assimp glTF 几何导入并用原始采样器修复 STEP/CUBICSPLINE，glTF/GLB/VRM 双后端数值检查通过。2026-10-18 静态 glTF 双路径对照确认当前逆转置法线与镜像绕序补偿正确，保留与 Neko 参考侧缺陷的差异；未扩张任意蒙皮/动画保证。 |
| 场景节点、蒙皮、形态键、动画、LOD | 已实现；InNode、Pick、SampleRate、FPS、按后端 UpAxis 与缓存已接入。 |
| `$NekoModel`、named flex/flexpair、眼球/眼睑 | 已实现；多 studio 面部作用域与显式 Neko 面部策略已测试。 |
| `$NekoDriverBone`、jiggle 轴向、NoBoneRealign/AppendScale | 已实现；v1.2.10 修复动画父级及不同姿态层级，6 组参考数值对照和 12 组命令顺序回归通过；任意 rig 全面一致不作保证。 |
| `$RenameMorph`、`$PreRenameMaterial`、舍弃形态键法线 | 已实现；RenameMorph 早于本轮已在基线源码中存在，旧表漏记。v1.2.9 在显式 neko 模式补齐导入原名映射、缺失忽略、大小写敏感、不连续映射及命名 flex 筛选；native 行为保留，目标重名明确拒绝。 |
| 顶点/flex/材质/skin 容量、MaxVerts/MaxBones/FileBufferSize | 已实现动态容器与预算；部分默认值/裁剪阶段不同，见 COMPATIBILITY.md。 |
| 行条件、变量、可选 include、assert、消息 | 已实现 `$if/$ifdef/$elif/$eldef/$else/$endif`、UndefineVariable、`-D`、iffileexists 等。 |
| 便携输出、modelname/outdir、序列顺序、HLMV/beep | 已实现；默认序列顺序保留策略与 Neko 不同，`-noremap` 可选择 QC 顺序。 |
| OBJ 材质名、科学计数、大小写扩展名、中文路径 | 已有导入/数值/路径实现；各平台和格式的完整组合覆盖仍需扩充。 |
| `$prefer_fbx`、`$forcecapsules`、旧 strip 参数 | **v1.2.8 补齐**：前两者按当前参考接受并警告，不改变导入/生成胶囊；`-usenvtristrip` 映射既有 NvTriStrip。 |
| 历史 Blender/FBX SDK 切换与 DLL 配置 | 属于历史实现路线，不作为要求恢复的外部依赖；当前导入器直接编译源模型。 |
| 2.4.0 `$DisableCache` | **v1.2.39 接入**：无参数、忽略大小写，绕过后续源缓存查找和写入；保留先前源及独立的 DMX/场景解析缓存。`$SceneCacheMiB 0` 不等价。 |
| 2.4.0 多材质组元数据 | **v1.2.39 接入、运行端待验证**：最终 `$qccompatibility neko` 为多组生成 `neko_material_group` 组名、起始行和数量，并追加默认行；原生模式/单组保留原行为。不是完整组合换肤表。 |
| 2.4.0 BodyGroup 状态上限 | **v1.2.39 显式兼容**：最终 `$qccompatibility neko` 拒绝乘积达到 2³¹；原生模式继续验证实际存储的 base 和 preset，保留有合法 base 的末组。 |
| 2.4.0 L4N 重载通知 | `-reloadpid PID` 指定进程，多个候选拒绝猜测，发送限时一秒后继续通知 HLMV。14项[隔离协议测试](tests/reports/v1.3.0-reload.md)通过；[L4N 实际游戏](tests/reports/v1.3.0-gameplay.md)用挂点新增/恢复读回验证缓存刷新，不推广到普通 L4D2 或任意插件组合。 |

## 运行时后续核验 / Runtime follow-up verification

| 目标 / 项目 | 结果与边界 |
| --- | --- |
| L4D2 2.2.4.3 build 10097 网格状态 | 标准 `prop_dynamic` 可创建 `states/avatar/basic` 并消费 `mesh_state` bodygroup（初始 `1`，`SetBodygroup(0, 2)` 可切换到 `2`）。三个实体均无 `m_flexWeight`，因此不能宣称标准实体消费顶点表情；需要 `CBaseFlex`、引擎扩展或游戏专用接口。 |
| CE `replacemesh` | 后续仍无公开语法、源码、Issue 示例或发布资产；继续证据不足，不能作为 `replacemodel` 别名。 |
| Neko 固定二进制格式 | 提取的 64 个扩展名均已覆盖现有登记集合，未发现新的格式入口。 |
| Insurgency 游戏内模型加载 | 仍无可靠读回证据，未认证；历史 QC 编译/结构检查不等于运行时兼容。 |

详细记录见 [v1.2.23 后续运行时报告](tests/reports/v1.2.23-followup-runtime.json)。

## StudioMDL 2013：同一程序、不同依赖配置

| 页面公开能力 | 状态 |
| --- | --- |
| 材质容量提升 | 当前 130 材质输出专项通过；页面未给出具体新上限，不能据此宣称完全相同。 |
| 大 VTA | 172.88 MiB、240 万条真实顶点记录已编译并检查输出。 |
| 页面第三项容量声明与运行依赖 | 既有调查结论保留在 RESEARCH.md，不重复开启已讨论的格式限制课题。v1.2.23 已用2012包隔离bin依赖恢复同EXE；130材质拒绝、255骨通过/256以上拒绝、大VTA9000移动顶点通过/30000移动拒绝。CSGO DLL配置另记访问违例。 |

## 固定清单结账 / Fixed integration ledger

R/E/V/S/O 已统一纳入 [完成总账](FIVE_COMPILER_COMPLETION.md)，不再保留旧的“后续顺序”。
`$qccompatibility`、`$fbxcompatibility`、`$boneweightpolicy` 是显式策略；材质/面部/分割/LOD组合、九类骨规则、2013依赖恢复及有限性能对照已有固定证据。
独立扩展现有有限拓扑播放器、VRM客户端、蒙皮实例、恢复journal与额外格式路径；运行适配不是未经修改引擎的原生能力。
CE replacemesh及闭源未公开精确格式集合继续标为证据不足，需要新资料才改变结论。CSGO固定11包保持关闭。

English: the tables track advertised compiler capabilities separately from project
extensions. Existing implementations, intentional differences and unresolved
reference evidence are not interchangeable. The first v1.2.8 integration batch
restores legacy Neko script acceptance, its old strip switch and CE DontDestroy acceptance; it does not claim
complete five-compiler parity. The two 2012/2013 archives count as one compiler.

The v1.2.9 batch adds explicit Neko morph mapping and checked output staging/rollback. Power loss and forced termination recovery are not guaranteed.

The v1.2.10 batch resolves sampled Neko driver/helper world poses against model bind parents and isolates pose-only skeleton ownership. Six reference cases pass; this is bounded rig evidence, not universal parity.

The v1.2.11 batch retains Assimp geometry while sampling original glTF animations; STEP and CUBICSPLINE loss is fixed. Other-format interpolation and complex hierarchy coverage remain open.

The v1.2.12 batch recovers and implements CE replacemodel reverse from binary control flow and actual reference outputs; the separately advertised replacemesh entry remains unresolved.

## v1.2.13：实际游戏 QC 兼容修复

叛乱 2 / 军事冲突：越南的原始 QC 编译及输出结构检查通过：传统续行宏、改名后附件/命中盒/hitgroup 引用、仅大小写骨骼改名已修复。游戏内渲染/物理仍未在这两款游戏验证；不是新增的五编译器行为全覆盖声明。

## v1.2.14：CSGO QC 指令补齐

`$preservetriangleorder` 已接入统一 VTX 输出：跳过缓存/过度绘制/NvTriStrip 排序，保留参考边遍历顺序。32 面自制 CE 顺序对照、两种 VTX 格式及 LOD/legacy 组合通过；Yvette 用户 QC 与 Plum 编译及结构检查通过。不宣称全局源面顺序或所有模型与 CSGO 游戏内行为一致。

## v1.2.15：此前 33 个 CSGO 缺失入口的逐项处理

v1.2.15 当时补上 31 个入口，剩余 `$cloth` / `$clothplanecollision` 两个入口当时未实现；v1.2.19 新增下文列出的限定 FE 路径。支持入口中包含 reference warning-only 的 `$externaltextures`、无纹理处理用途的 `$gamma`，以及既有 native LOD 蒙皮行为的 `$skinnedLODs`；不能据此称为 31 个新算法。`$insertbone` 只执行参考中启用的 reparent 行为，v1.2.15 的 `$subd` 当时仅提供全局 header flag，完整 quad/SubD 导入当时尚未实现；v1.2.20 的新路径见下文。详细语法/行为差异见 COMPATIBILITY.md，全部 33 个名字与状态记录于 tests/reports/v1.2.15-validation.json。

新增 controller、runtime bone flags、prefix/substr alias、reparent/realign/center、bbox/UV/tangent、collision grid、source append、attachment/bodygroup、CONTENT、naming、no-sequence、strict remap 和 in-memory OBJ VTA/VCA 输出回归。181 项完整兼容、20 项自动化测试及 Plum/Yvette 编译结构检查通过；未取得 CSGO cloth 或游戏内行为验证，不宣称全面 CSGO 移植。

Historical v1.2.15 next step was real FE cloth and plane data. v1.2.19 added that core; v1.2.20 extends its settings and adds native quad/SubD geometry. Remaining limits are listed in the latest section below.

## v1.2.16：目标游戏 VTX 布局 / Target-game VTX layout

CSGO legacy / MCV 的 `gameinfo.txt` SteamAppId 自动选择扩展布局，CLI / QC 显式选择保留。旧布局造成的指定模型加载崩溃已修复；不要混装 MDL 和旧 VTX。七份模型经对应 HLMV 监测，实际角色与引用动画经观察，并记录游戏内限定场景；详见 tests/reports/v1.2.16-validation.json。布料、完整 SubD 和其他既有未完成项不因本轮加载修复而标为完成。

## v1.2.18：CONTENT 与 CSGO LOD 权重

CONTENT 通配符、VPK 和分卷查找已补齐，并保留按需启用和查找优先级。CSGO AppID 730 默认按根模型最近顶点传递低 LOD 权重，`$skinnedLODs` 保留作者权重；其他目标保持原行为。187 项兼容回归、6 项专项及 Plum/Yvette 编译结构验证通过。v1.2.18 当时尚未完成复杂组合下的容差匹配与骨骼折叠全面对照、FE 布料及原生 quad/SubD 输出，不以这两个子功能替代全部移植。

CSGO / MCV 目标还修正为 256 字节扩展头，保留 FE 指针槽（v1.2.18 当时为零），身体组预设写入正确偏移；其他目标保留原布局。两款游戏的预设样例分别通过 15 秒 HLMV 调试器监测，无访问异常，临时游戏文件已清理。这是布料序列化前置修正，不代表 FE 布料功能完成。

## v1.2.19：真实质量、附加碰撞源与限定 FE 布料

本节保留 v1.2.19 当时的实现与验证；当前扩展和限制见下文 v1.2.22 及固定范围清单。

| 功能 | v1.2.19 当时状态与剩余范围 |
| --- | --- |
| `$automass` / `$calculatemass` | 已实现按挂载的 density/thickness 计算总质量；manifest、VPK/分卷、base 继承、重复定义覆盖、骨骼 surfaceprop 与 MDL/PHY 总质量一致。保留参考的 volume×massbias 分配及每刚体 1 kg 下限。 |
| `$addconvexsrc` | 已实现 quoted offset 的位置/角度/缩放、活动源缩放补偿、独立源副本和 concave 标记；全局 `$concave` 下合并标记源后跨文件焊接，未启用时合为单凸体；`$collisionjoints` 忽略附加源。offset 依据历史源码，安装的原版会警告并忽略 offset，未声称原版二进制/VPhysics hull/drag 等同。 |
| `$cloth` | 已实现 CSGO AppID 730 骨骼目标的显式 cloth_enable 三角形/四边形 DMX 代理、固定点、FE 元素及加权控制骨回算和扩展头序列化。上限 4096 代理点；按 `$cloth` 指令当时的 scale 导入；锚定连通分量、单骨固定点、分离固定/动态控制骨及非共线拟合要求明确检查。 |
| `$clothplanecollision` | 已实现骨骼绑定的无限单面碰撞平面；每面要求共面且同骨绑定，同一 DMX 的多个网格分别选择各模拟点前方最远的有效平面。不是有限三角形碰撞网格。 |
| 布料剩余项 | v1.2.19 当时拒绝 settings 块、未知 maps 和其他游戏目标；没有动态游戏内布料运动认证，也没有完整 CSGO 布料行为/逐字节等同声明。 |
| 原生 Quad/SubD | v1.2.19 当时未实现完整导入与 patch topology；FE 四边形代理不等于渲染网格的 SubD 输出。 |

209 项兼容回归、20 项自动化回归通过，包括 6 项质量、6 项附加碰撞源和 10 项 FE 专项，另有 6 项 CONTENT 挂载回归通过。quad/tri 含 plane 样例各经 CSGO HLMV 15 秒检查，无访问异常；6 个临时游戏文件全部清理。Plum 原 QC 哈希不变，隔离编译/结构检查通过，MDL/PHY 总质量均为 30 kg。HLMV 加载、输出结构及旧版本游戏记录不替代本版动态布料游戏验证。

原版 CSGO 默认材质四面体边长 10/20 的总质量为 5.462355/43.698837 kg，与当前工具相同到打印 6 位小数。同几何布料对照确认固定节点、逆质量、2 个固定偏移和 4 个平面约束一致（法线仅有浮点误差）；stock NodeBase/ReverseOffset 与当前加权 FitMatrix 回算不同，变形等价仍未验证。

## v1.2.20：FE 扩展、Quad/SubD 烘焙、DMX rig 与动画求值

本节记录 v1.2.20 的历史范围；表中的拒绝项只描述该版本，后续扩展见下文 v1.2.21/v1.2.22。`flex_borders`、`prerotate`、混合骨拟合及固定点多权重现已由 v1.2.22 完成。

| 功能 | v1.2.20 当时实现 | v1.2.20 当时边界 |
| --- | --- | --- |
| FE 设置与弯曲 | `$cloth { ... }` 写出局部响应、拉伸、重力、风力、阻力及速度平滑参数；共享边产生 scalar/SIMD 杆，支持曲率范围和刚性轴向铰链。新增动画位置/力吸引及目标偏移。 | 当时要求 4096 代理点内、锚定连通分量、单骨固定点、分离固定/动态骨及非共线拟合。`flex_borders`、`prerotate`、`cloth_use_rods`、`cloth_anchor_free_rotate` 在 v1.2.20 尚未支持，已由 v1.2.21/v1.2.22 接入。非零速度平滑率启用一次迭代，与参考 QC 默认零迭代有意不同。 |
| FE 碰撞与零重力 | 新增 ground 参数分组、节点半径、碰撞树掩码；`world_collision` 启用世界 sphere/capsule flags。`gravity_scale 0` 编码为节点 gravity=0、descriptor scale=1，避开引擎旧默认值回退。 | 世界球体/胶囊需要运行时提供碰撞体，不等于编译器已生成这些形状；plane 仍为无限单面平面。仅 CSGO AppID 730 骨骼模型/扩展 VTX。 |
| Quad/SubD | `$subd`、`$model ... subd` 或 DMX `subdivisionSurface=true` 默认两轮 Catmull-Clark 烘焙普通三角形；`$subd levels 1..3` 调轮数，传播蒙皮/位置 morph、保留 UV 接缝并重算法线。`$subd native` 显式输出原生 patch。 | 烘焙要求 authored quad，每源最多 262144 refined quads；拒绝非流形、冲突焊接权重/morph、normal-only morph及融合部件身份。原生模式仅供可用的SubD renderer：已测CSGO legacy/HLMV会崩溃并有编译警告；要求扩展VTX、每mesh/LOD≤8192 patches、valence≤16、每patch≤52环引用，不接受levels。 |
| CSGO 多目标 rig | `$datamodeljoints rig.dmx proceduralbones` 或全 rig 导入 Point/Orient/Aim/Parent，按多个目标、权重、偏移、base pose、Aim up 和骨骼依赖逐帧烘焙普通骨骼动画；支持保骨、改名和 realign。 | 限 CSGO 骨骼目标。引擎忽略 8/9/10/12，记录仅作元数据，slave 不设 ALWAYS_PROCEDURAL。烘焙在 QC 动画操作之前，不会随运行时 IK/混合或后续 QC 修改重算。Twist、reverse、raw delta、运行时程序骨依赖、centerbonesonverts组合、缺骨、非法权重、依赖环及冲突报错。 |
| DMX 动画求值 | 当前 DmeChannelsClip 的多跳 Connection、Expression、Vector/Quaternion Pack/Unpack、Transform 算子逐帧求值；处理分层 log、线性/slerp/阶梯采样及 clip 时间变换，烘焙普通骨骼帧，适用于所有目标。 | 不支持的连接算子、curve-type 插值、压缩 log、无效键/类型、环和冲突 writer 报错；不是完整 SFM 求值器。 |

功能回归核对实际序列化数据、SubD 反编译再编译和动画数值。20 点 FE 对照中，stock 与本工具均走 16 权重 FitMatrix，初始化点/逆质量/中心偏移一致，20 条杆仅有浮点误差；单 quad 与 grid 的 SubD 邻域字段亦经归一化对照。此类结构证据与游戏内动态证据分开记录，最终测试与运行场景见 [VALIDATION.md](VALIDATION.md)。

本版最终 Windows 验证：248 项兼容、20 项自动化、6 项挂载测试通过，Plum 原始资产不变。游戏内布料、默认 SubD 烘焙及四类约束烘焙的实际覆盖和限制见 [VALIDATION.md](VALIDATION.md)。


## v1.2.21：绑定碰撞体、布料绑定与动画扩展

本节保留 v1.2.21 的历史实现和验证；本轮完成状态见下一节。

| 功能 | 本版实现 | 明确边界 |
| --- | --- | --- |
| 绑定球体/胶囊 | `$cloth` 块中的 `sphere` / `capsule`；骨局部中心、半径、指令时缩放、保骨/改名/轴重映射；真实 FE rigid collider 数据。 | CSGO 骨骼模型；≤1024 个；禁止绑定动态布料骨和运行时程序骨；近包含胶囊由引擎近似为大球；不保证每帧所有渲染点零穿透。 |
| 稀疏布料与 maps | 单点/双点/共线控制点使用邻接 NodeBase+ReverseOffset；自由旋转固定代理点；指定面改为完整距离杆图并去重。 | 要求非退化邻接；不改变现有有效 FitMatrix；杆面规则补全参考空分支，不宣称完全等同参考 builder。 |
| AxisInterp | legacy `$proceduralbones` 六轴姿态读入和原生程序骨写出，支持保骨/改名、缩放、可表达的轴重映射。 | 依赖排序、父骨匹配和cardinal轴限制；不可表达的变换明确报错。 |
| Twist | DMX parent/child + 多slave、inverse、bind/up参数，按参考求解后烘焙普通动画。 | 不依赖游戏默认关闭的Twist开关；运行时IK/混合和后续QC不重算；reverse rig、原始delta及程序骨依赖拒绝。 |
| DMX曲线/压缩 | Float 0–15曲线，Vector3/Quaternion 0–13/hold；三通道RLE日志输入解码；异常流保留旧输出。 | mode14仅Float；压缩限Vector3/Quaternion；不是任意SFM求值器或新MDL输出压缩。 |

最终测试、原版数值对照、Plum 和游戏验证见 [VALIDATION.md](VALIDATION.md)。

本版最终 285 项兼容、20 项自动化、6 项挂载回归通过；AxisInterp 默认QC/PulseQC/datamodeljoints反编译回环及stock重编译通过。CSGO 1.38.8.1 / 8802 离线 `de_dust2` 已观察 7 个 cloth21 样例加载、多骨变形及移动；零重力、相同可见壳的 4 个 sphere/capsule `contact_on/off` 样例呈现不同碰撞响应。原生 AxisInterp NP/stock 在同步 0.5/1 秒名义相位视觉一致，正向/inverse Twist 的正负方向播放正常，仍为普通烘焙动画。地图重载后，7 个布料、4 个接触对照及 4 个程序骨样例均重新载入。尚未证明逐帧接触、全点无穿透、精确游戏骨角或 stock 全量等价。

## v1.2.22：CSGO 固定 11 包全部完成

| 包 | 已完成能力 | 验证入口与保留边界 |
| --- | --- | --- |
| A1：完成 | 布料/平面代理按自身 Y/Z-up 转换；`prerotate pitch yaw roll` 旋转最终 FE 初始姿态。 | [cloth_scope_cases.py](tests/cloth_scope_cases.py)：主模型/代理混合轴与非零旋转。prerotate 不重建此前生成的局部约束。 |
| A2：完成 | `flex_borders`、固定/动态混合 Fit、固定点多权重、拟合阈值及可调小点云门限。 | 同一 scope 模块检查静态/动态权重分区、运行时中心与稀疏回解；实机观察混合边界变形。默认 flex_borders=false、影响阈值 .05、门限 3，设 8 可采用参考小点云分界。 |
| A3：完成 | quad 顺序/交叉修正、弯曲容差及全动态弯曲面沿短对角线拆分。 | 同一 scope 模块检查 topology/rest shape；退化、非流形和代理锚定要求保留。 |
| A4：完成 | Rotation、两段骨 IK 与 Point/Orient/Aim/Parent/Twist 动画图依赖求值。 | [procedural_scope_cases.py](tests/procedural_scope_cases.py) 及 CSGO Rotation/IK 姿态变化；输出普通烘焙动画，后续 QC、运行时 IK/混合不重新求解。 |
| A5：完成 | QAngle/VMatrix 日志值与 Pack/Unpack 算子。 | [dmx_scope_cases.py](tests/dmx_scope_cases.py)；VMatrix 使用正确的 4×4 输入/输出索引语义，修正参考实现问题。 |
| A6：完成 | DMX flex expression `$变量$` 在 QC 上下文展开。 | [csgo_closure_cases.py](tests/csgo_closure_cases.py)；保留有效规则，无法解析明确报错，替代旧版整条丢弃行为。 |
| A7：完成 | MouthShader texture flags/used 与 VTX `MESH_IS_TEETH`。 | 同一 closure 模块覆盖 skin family、材质重命名及输出标记；既有 `$mouth` 保留。 |
| B1：完成 | 高级双节点 stretch capsule、逐节点 in/out sphere/plane、mask、rigid/stretch capsule stickiness。 | [cloth_advanced_cases.py](tests/cloth_advanced_cases.py)；真实 FE 记录、骨改名/重新对齐及运行样例。逐节点 sphere/plane 不开放运行时不消费的粘附参数。 |
| B2：完成 | 显式 rod/spring、无面 rope 朝向、follow/FTL、质量/倍率、局部响应、体积反馈、平滑迭代、世界半径及 legacy stretch/质量 damping/uninertial/OS offset。 | 同一 advanced 模块及独立多骨绳链实跑；体积反馈需 FitMatrix，世界碰撞需游戏供给碰撞体。局部平移数组保留精确作者值，并处理运行时非均匀响应的入口条件。 |
| B3：完成 | 代理最近表面/双侧体积投射、envelope、连通岛、无蒙皮代理与自动根骨。 | [cloth_projection_cases.py](tests/cloth_projection_cases.py) 检查最终 VVD 权重、两侧比例、错过保留蒙皮及折叠后骨数限制；实机多骨变形。最多三个最终权重，双侧绑定保留每侧贡献。 |
| B4：完成 | Color/String/Time 日志、Color Pack/Unpack、倒放、嵌套 clip 时间映射及 FilmClip/track/shot 输入。 | [dmx_scope_cases.py](tests/dmx_scope_cases.py) 的连接和时间采样数值验证；扩展输入不等于完整 SFM 会话求值器。 |

本版最终 325 项 compatibility、20 项 automation、6 项 mount 验证通过。原始 Plum 隔离编译与结构检查通过：126 骨、572277 顶点、18 个物理刚体、质量 30 kg、65 材质，原始资产保持不变。

10 个布料和 2 个 rig 样例已在 CSGO 离线实跑，观察代理/投射多骨变形、混合边界变形、高级碰撞可见壳与绳链，以及 Rotation/IK 姿态变化。本轮执行 `changelevel de_dust2` 后，10 个布料（READY10）与 2 个 rig（READY2）重新创建并经截图确认；6 项设置恢复并读回核对，正常 `quit` 后进程退出码为 0，62 个登记临时文件经哈希核对后删除。高级碰撞证据仍限于加载/运行与输出结构，未作定量接触效果或零穿透认证。详细记录见 [VALIDATION.md](VALIDATION.md)。

固定排除项为 Source2、引擎运行时 solver、SFM 编辑器、已知崩溃的原生 SubD renderer、参考中未接通或空 TODO 路径、无活跃求解分支的 reverse rig，以及无范围上限的逐帧/逐字节对齐。默认离线 SubD 烘焙和已实现的 inverse Twist 不属于这些排除项。上述边界不再拆成新的待移植批次。

English: v1.2.22 completes all eleven authorized CSGO scope packages, including the four originally optional extensions. The final 325 compatibility, 20 automation and 6 mount checks pass. Ten cloth and two rig fixtures ran in offline CSGO and were recreated and visually confirmed after map reload. Advanced collision evidence remains structural and observational, without quantitative contact guarantees. See the fixed scope and cloth authoring guide for supported inputs and exclusions.
