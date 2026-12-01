# Reply to M5Stack — PocketChat 2.5.0 on a classic Cardputer

Posted as a comment on the 2.5.0 submission. English first, 中文 below (same
content, not a shortened version).

---

## English

Thank you for testing 2.5.0 on a classic Cardputer and for saying plainly that it
does not work there. You were right: the image was built and checked against a
Cardputer-Adv, and the report is about the ordinary model. I am not going to argue
with it — I have changed the code instead.

**What was wrong, as far as the code shows.** `M5Cardputer` 1.1.1 does not have
one keyboard path. It chooses at runtime from `M5.getBoard()`: a 7×8 GPIO matrix
on the classic Cardputer, a TCA8418 over I²C on the Adv. The board is identified
by probing pins inside `M5.begin()`. If that probe concludes "Adv" on a classic
unit, the library attaches the TCA8418 driver to a chip that is not on that board,
and the result is precisely the symptom you describe: **the interface draws, no
key ever registers.** A build is never validated by the compiler for this — it
compiles identically for both boards and only fails on one of them.

**What changed in 2.6.0-beta.4.** PocketChat no longer trusts that choice:

- it starts the keyboard itself, after `M5Cardputer.begin(cfg, false)`;
- if the board table says Adv but no TCA8418 answers at `0x34` on the internal I²C
  bus, it installs the GPIO matrix reader instead of a driver for absent hardware;
- the boot log states which driver is running, so this is observable from a serial
  console rather than inferred:

```
[PocketChat] board=1 adv=0
[PocketChat] keyboard=io-matrix
```

`tca8418`, `io-matrix`, or `io-matrix (forced)` when the board table and the probe
disagreed. The decision rule is pinned by `tools/test_keyboard_choice.cpp`, which
runs in CI: classic → IO matrix; Adv without a TCA8418 → IO matrix; Adv with one →
TCA8418.

**A correction to my earlier explanation.** When the rejection came back I first
blamed packaging and presented the merged image as the fix. That was a guess
written as a fact, and I have withdrawn it from the release notes. The merged
image is still published, because M5Burner does write a single file at `0x0` and
an app-only image cannot boot from there — but that is a separate, older defect,
and it is not the explanation for your report.

**One thing I should flag.** `2.6.0-beta.3` was published with these notes while
its images had been built before this code existed — the `keyboard=` line is not
in the beta.3 binary. If beta.3 was part of what you looked at, please ignore it;
beta.4 is the same release with the fix actually inside the image. I verified the
string in the published binary this time, and the release workflow now refuses to
publish an image that does not contain the version it claims.

**What I do not claim.** I do not have a classic Cardputer, so this release has not
been run on one, and I am not going to tell you it is fixed when I cannot show it.
Three explanations fit what you saw, and only the device separates them:

| Cause | What you would see | Settled by |
| --- | --- | --- |
| Wrong keyboard driver from a mis-detected board | interface drawn, keys dead | the `keyboard=` boot line; this release addresses it |
| Boot failure before the UI | black screen or a reset loop | the serial log |
| Image written at the wrong offset | black screen | how it was flashed |

If you have a minute with that unit, the serial log at 115200 baud decides it
between them. Two lines are enough:

```
[PocketChat] board=… adv=0
[PocketChat] keyboard=…
```

If nothing is printed at all, the firmware never reached `setup()`, so it is not the
keyboard, and I would want to look at the boot and partition images instead.

**Files.** The app-only image is at `0x10000` (M5Launcher, `esptool`); the merged
image is at `0x0` (M5Burner, catalogue). Both are in the
[`v2.6.0-beta.4`](https://github.com/Jacobikson/PocketChat/releases/tag/v2.6.0-beta.4)
release with SHA-256 sums. If it is still wrong on a classic unit, the serial
output above is what I need, and I will fix what it points at.

---

## 中文

感谢你们在**经典版 Cardputer** 上测试 2.5.0，并直接指出它在普通机型上无法使用。
你们是对的：那个镜像是在 Cardputer-Adv 上构建和检查的，而反馈说的是普通版本。
我不辩解，直接改代码。

**从代码看问题出在哪里。** `M5Cardputer` 1.1.1 并不使用单一的键盘通路，而是在运行时
根据 `M5.getBoard()` 选择：经典版使用 7×8 的 GPIO 矩阵键盘，Adv 使用 I²C 上的
TCA8418。板型是在 `M5.begin()` 内部通过探测引脚判定的。如果这个探测在经典版机器上
得出「Adv」的结论，库就会为一块并不存在的芯片装载 TCA8418 驱动，结果正是你们描述的
现象：**界面能正常绘制，但任何按键都不会被识别。** 编译器不会发现这个问题——两种板型
编译结果相同，只在其中一种上失效。

**2.6.0-beta.4 改了什么。** PocketChat 不再直接接受这个选择：

- 在 `M5Cardputer.begin(cfg, false)` 之后自行初始化键盘；
- 如果板型表判定为 Adv，但内部 I²C 总线上 `0x34` 地址的 TCA8418 没有应答，则改为
  安装 GPIO 矩阵键盘驱动，而不是为不存在的硬件装载驱动；
- 启动日志会打印实际使用的驱动，可通过串口观察，而不是靠推测：

```
[PocketChat] board=1 adv=0
[PocketChat] keyboard=io-matrix
```

取值可能是 `tca8418`、`io-matrix`，或者当板型表与探测结果不一致时的
`io-matrix (forced)`。判定规则由 `tools/test_keyboard_choice.cpp` 固化并在 CI 中运行：
经典版 → IO 矩阵；Adv 但无 TCA8418 → IO 矩阵；Adv 且有 TCA8418 → TCA8418。

**对之前解释的更正。** 收到驳回时，我首先归因于打包问题，并把合并镜像当作修复方案。
那只是把猜测写成了结论，我已从发布说明中撤回。合并镜像仍然保留发布，因为 M5Burner
确实是在 `0x0` 写入单个文件，仅应用镜像从该地址无法启动——但那是另一个更早就存在的
缺陷，并不是你们这次反馈的原因。

**另外需要指出一点。** `2.6.0-beta.3` 发布时，说明里写了上述修复，但它的镜像是在这部分
代码存在之前构建的——beta.3 的二进制中并没有 `keyboard=` 这一行。如果你们检查的是
beta.3，请忽略它；beta.4 才是把修复真正打进镜像的同一版本。这次我已在发布后的二进制中
核对了该字符串，发布流程现在也会拒绝发布不包含其声称版本号的镜像。

**我不做的声明。** 我手上没有经典版 Cardputer，因此这个版本**没有**在经典版上实际运行过，
在无法证明的情况下我不会说它已修好。能解释你们所见的共有三种情况，只有设备本身能区分：

| 原因 | 现象 | 如何确认 |
| --- | --- | --- |
| 板型误判导致键盘驱动错误 | 界面绘制正常，按键无反应 | `keyboard=` 启动日志；本版本针对此项 |
| 在进入界面之前启动失败 | 黑屏或反复重启 | 串口日志 |
| 镜像写入偏移错误 | 黑屏 | 烧录方式 |

如果方便用那台机器复测，115200 波特率的串口日志足以区分它们，两行即可：

```
[PocketChat] board=… adv=0
[PocketChat] keyboard=…
```

如果完全没有输出，说明固件根本没有进入 `setup()`，那就不是键盘问题，我需要查看启动
镜像和分区表。

**文件。** 仅应用镜像写入 `0x10000`（M5Launcher、`esptool`）；合并镜像写入 `0x0`
（M5Burner、应用目录）。两者都附有 SHA-256 校验值，位于
[`v2.6.0-beta.4`](https://github.com/Jacobikson/PocketChat/releases/tag/v2.6.0-beta.4)。
如果经典版上仍然不可用，我需要的就是上面的串口输出，我会按它指向的位置继续修。
