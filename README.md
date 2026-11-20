# EightBitMetaSound 插件说明

以 UE 5.8 MetaSound 为底座的 8-bit 复古程序化音效合成器插件，配套宿主测试工程 `EightBitSoundLab`。

- 工程：`X:\MyUnreal\EightBitSoundLab`
- 插件：`X:\MyUnreal\EightBitSoundLab\Plugins\EightBitMetaSound`
- 引擎：`X:\UnrealEngine`（UE 5.8.4 源码版，GUID `{FA338EB0-4AC5-2BCB-69F0-A58BC6562C6D}`）

---

## 1. 它能做什么

| 能力 | 入口 |
|---|---|
| 逐样本精确的 8-bit 合成（8x 超采样 + 整数周期量化 + 32 样本 S&H 噪声） | 自定义 MetaSound 节点 `EightBitMetaSound.Voice` |
| 11 种游戏音效预设 + Random + Mutate | `UEightBitPresetLibrary` |
| 22 个参数滑块 + 波形/采样率/位深 | 工作台窗口 |
| 实时试听（走 MetaSound Source 资源） | 工作台 Play / `UEightBitSoundSubsystem::PlayParams` |
| 导出 8-bit / 16-bit RIFF WAV（44k/22k/11k/8k） | 工作台 Download .wav / `ExportWav` |
| 预设 JSON 存取、Base58 分享码 | 工作台 Save .json / Open Save / Share Code |
| 物理单位读数（Hz / sec / 8va / % / dB / msec / OFF） | `FormatParameterValue` |

## 2. 打开工作台

在编辑器控制台执行：

```text
EightBitMetaSound.Workbench
```

或菜单 **Window → 8-Bit Synthesizer**。三栏布局：

- **Generator**：Random、10 个分类预设、Mutate、Play
- **Manual Settings**：Square / Sawtooth / Sine / Noise + Envelope / Frequency / Vibrato / Arpeggiation / Duty / Retrigger / Flanger / Low-Pass / High-Pass / Output 共 23 个滑块，右侧实时显示物理单位
- **Sound**：Play、波形包络预览、File size / Samples / Clipped / Duration / Rate、Sample Rate、Sample size、Download .wav、Save .json、Open Save、Stop、Base58 分享码

## 3. 代码结构

```text
Plugins/EightBitMetaSound/
├── EightBitMetaSound.uplugin
└── Source/
    ├── EightBitMetaSound/                 # Runtime 模块
    │   ├── Public/
    │   │   ├── EightBitSynthTypes.h        # 枚举 + FEightBitSynthParams / FEightBitRenderResult
    │   │   ├── EightBitSynthDSP.h          # 纯 C++ 8x 超采样合成核心
    │   │   ├── EightBitPresetLibrary.h     # 预设 / Mutate / JSON / Base58 / 单位格式化
    │   │   ├── EightBitWaveExporter.h      # 8/16-bit RIFF WAV + float32 原始导出
    │   │   └── EightBitSoundSubsystem.h    # 蓝图/Python 门面
    │   └── Private/
    │       ├── EightBitMetaSoundModule.cpp # MetaSound 节点注册
    │       ├── EightBitVoiceNode.cpp       # 自定义节点 EightBitMetaSound.Voice
    │       ├── EightBitSynthDSP.cpp
    │       ├── EightBitPresetLibrary.cpp
    │       ├── EightBitWaveExporter.cpp
    │       └── EightBitSoundSubsystem.cpp  # 含 MS_EightBitSynth 资源程序化构建
    └── EightBitMetaSoundEditor/            # Editor 模块
        ├── Public/SEightBitSynthWorkbench.h
        ├── Public/SEightBitWaveform.h
        └── Private/…                       # 工作台与波形控件、模块入口
```

## 4. 自定义 MetaSound 节点

`EightBitMetaSound.Voice`（分类 `8-Bit Synthesizer`）：

- 输入：`Play`(Trigger)、`Wave Shape`(int)、22 个 float 参数、`Volume`、`Seed`、`Sample Rate Mode`、`Bit Depth`、`Format Crush`
- 输出：`Out Audio`(Audio)、`On Finished`(Trigger，样本级精确)

宿主工程里由 `UEightBitSoundSubsystem::EnsureSynthSourceAsset()` 程序化构建
`/EightBitMetaSound/MetaSounds/MS_EightBitSynth`（One-Shot Source，全部参数暴露为 Graph Input）。

## 5. 数值一致性

`Tools/Verify/` 提供与上游 jsfxr 实现逐样本比对的完整工具链：

```powershell
C:\Python312\python.exe X:\MyUnreal\EightBitSoundLab\Tools\Verify\run_all.py
```

- `reference_sfxr.js` / `riffwave.js`：上游参考实现（oracle）
- `ref_render.js`：用 Node 渲染参考 float32 序列（参数按 float32 取整，与 MetaSound float 引脚一致）
- `compare.py`：逐样本 diff
- `capture_window.ps1`：编辑器窗口截图辅助

## 6. 已知限制

- 参数以 float32 存储（MetaSound 引脚类型），与 JS 双精度输入相比在极端滑音下可能有 1 个样本的 LSB 级差异；参考 oracle 已按 float32 对齐，因此比对结果为 0 误差。
- 噪声波形使用确定性 `FRandomStream` 种子，因此同一 Seed 可复现；上游原始实现用不可复现的 `Math.random()`。
- Base58 分享码为本插件自有格式（不是上游 permalink 格式）。
