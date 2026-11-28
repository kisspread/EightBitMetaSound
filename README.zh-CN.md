# EightBitMetaSound

**Unreal Engine 5.8 的复古游戏音效生成器。**

打开 **8-Bit Synthesizer** 工作台，点 **Pickup/coin** 或 **Jump**，再按 **Play** 听一下。每点一次生成按钮，都会得到一个新声音。听到喜欢的，可以点 **Mutate** 找一个变体，或者自己拉滑块调音高和衰减，最后导出 WAV。工作台和 MetaSound 节点用的是同一套合成器。

[English](README.md) · [快速上手](#快速上手) · [蓝图与 MetaSound](#蓝图与-metasound)

## 听听同一枚金币的两种声音

[初始金币音 · WAV](Docs/Audio/pickup.wav) · [一次微调后的金币音 · WAV](Docs/Audio/pickup-variation.wav)

工作台刚打开时直接按 **Play**，听到的就是第一条，它由 **Pickup/coin** 用种子 `1337` 生成。第二条沿用这组参数，用种子 `42` 做了一次 **Mutate**。可以留意尾音，原声长 0.178 秒，变体长 0.244 秒。两条都是 44.1 kHz、8-bit 单声道 WAV。

## 快速上手

1. 在自己的 UE 5.8 工程根目录克隆插件，再编译工程的 Editor 目标。

   ```sh
   git clone https://github.com/kisspread/EightBitMetaSound.git Plugins/EightBitMetaSound
   ```

2. 打开工程，在 **Edit → Plugins** 确认已启用 **EightBitMetaSound**。从 **Window → 8-Bit Synthesizer** 打开工作台，按 **Play** 听初始音色。
3. 想换一个金币音，再点一次 **Pickup/coin**。想从头找灵感，点 **Random**。想保留当前声音的特点，点 **Mutate**，它会微调一部分滑块。波形随之更新，按 **Play** 即可对比。
4. 选好采样率和位深，点 **Download .wav**。文件写到工程的 `Saved/` 下，状态栏会给出完整路径。**Save .json** 可以保存这组参数，**Open Save** 会读回最近一次保存的设置。

## 按听感调参数

| 想改什么 | 试试这些控件 |
| --- | --- |
| 起音与尾音 | 调低 **Attack**，起音会更干脆。缩短 **Decay**，金币音会更快收住。 |
| 跳跃音的音高 | **Start Frequency** 决定起始音高，把 **Slide** 调成正值可以让声音往上滑。 |
| 音色 | 在 **Square**、**Sawtooth**、**Sine** 和 **Noise** 之间切换。选方波时，**Duty Cycle** 可以改变脉冲宽度。 |
| 导出的颗粒感 | 对比 44,100 Hz 和 11,025 Hz，或切换 8-bit 与 16-bit PCM。调输出增益时，可以看波形旁的 **Clipped** 削波计数。 |

工作台还有 Powerup、Hit/hurt、Click、Blip/select、Laser/shoot、Explosion、Synth 和 Tone 等生成按钮。当前声音的时长、样本数和文件大小会随参数更新。

要分享音色，可以复制 **Share Code (Base58)**，其中包含波形和 22 个合成滑块的值。要把噪声种子、增益、采样率和位深也一起交给别人，就保存 JSON。

## 蓝图与 MetaSound

在蓝图里，**Generate Preset** 接受声音类型和种子，返回一组参数。把它交给 **Eight Bit Sound Subsystem** 的 **Play Params** 就能播放。要导出刚才那一版，把同一组参数和绝对文件路径传给 **Export Wav**。JSON 可以保留完整配方，包括种子和输出格式。[参数生成接口](Source/EightBitMetaSound/Public/EightBitPresetLibrary.h) · [播放与导出接口](Source/EightBitMetaSound/Public/EightBitSoundSubsystem.h)

自己搭 MetaSound 时，搜索 **8-Bit Voice**（`EightBitMetaSound.Voice`）节点。触发器连 **Play**，单声道 **Out Audio** 接到输出，用 **On Finished** 接下一声。打开 **Format Crush** 就能在播放时听到所选采样率和位深的效果。打包游戏里如果要用 **Play Params**，先在编辑器生成共用的 `MS_EightBitSynth` Source，并将它纳入 Cook。

## 重现开头的试听

启用 UE 自带的 **Python Editor Script Plugin**，在编辑器的 Python 环境运行下面几行。工程的 `Saved/` 下会生成开头的两份 WAV。

```python
from pathlib import Path
import unreal

synth = unreal.get_engine_subsystem(unreal.EightBitSoundSubsystem)
recipe = unreal.EightBitPresetLibrary.generate_preset(unreal.EightBitPresetType.PICKUP_COIN, 1337)
variation = unreal.EightBitPresetLibrary.mutate(recipe, 42)
saved = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()))
synth.export_wav(recipe, str(saved / "pickup.wav"))
synth.export_wav(variation, str(saved / "pickup-variation.wav"))
```

## 插件结构

| 模块 | 职责 |
| --- | --- |
| [EightBitMetaSound](Source/EightBitMetaSound/) | 运行 8 倍过采样合成器，注册 MetaSound 声部，生成与微调参数，导出 PCM WAV。 |
| [EightBitMetaSoundEditor](Source/EightBitMetaSoundEditor/) | 提供随机生成按钮、手动调参、波形、试听和导出工作台。 |

插件版本 **0.1.0**，已在 **Win64 / UE 5.8** 编译和运行验证。合成算法参考了 sfxr/jsfxr。[第三方说明](ThirdPartyNotices.md)
