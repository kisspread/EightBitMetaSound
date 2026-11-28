# EightBitMetaSound

**A retro sound-effect generator for Unreal Engine 5.8.**

Open the **8-Bit Synthesizer**, click **Pickup/coin** or **Jump**, then press **Play**. Each click on a generator gives you a new sound. When you find one you like, use **Mutate** to explore variations, shape the pitch or decay by ear, and export a WAV. The workbench and the MetaSound voice use the same synth.

[简体中文](README.zh-CN.md) · [Quick start](#quick-start) · [Blueprint and MetaSound](#blueprint-and-metasound)

## Hear a coin and its variation

[Original coin · WAV](Docs/Audio/pickup.wav) · [After one mutation · WAV](Docs/Audio/pickup-variation.wav)

Press **Play** as soon as the workbench opens to hear the first clip. It starts with the **Pickup/coin** generator at seed `1337`. The second clip uses those same settings with one mutation at seed `42`. Listen to the tail: the first sound lasts 0.178 seconds, the variation 0.244. Both are 44.1 kHz, 8-bit mono exports.

## Quick start

1. From your UE 5.8 project root, clone the plugin and build the project's Editor target.

   ```sh
   git clone https://github.com/kisspread/EightBitMetaSound.git Plugins/EightBitMetaSound
   ```

2. Open the project, check **Edit → Plugins → EightBitMetaSound**, then open **Window → 8-Bit Synthesizer**. Press **Play** to hear the starting sound.
3. Click **Pickup/coin** for another coin or **Random** for a fresh starting point. **Mutate** nudges a selection of the current sliders. Each operation updates the waveform. Press **Play** to hear the new settings.
4. Choose a sample rate and bit depth, then click **Download .wav**. The status line shows the file path under the project's `Saved/` directory. **Save .json** keeps the settings for another session. **Open Save** loads the most recent saved settings.

## Shape the sound

| What you want to change | Controls to try |
| --- | --- |
| The attack and tail | Lower **Attack** for a sharper onset. Shorten **Decay** to make a pickup end sooner. |
| The pitch of a jump | **Start Frequency** sets the initial pitch. A positive **Slide** bends it upward. |
| The character of a note | Try **Square**, **Sawtooth**, **Sine** or **Noise**. On a square wave, **Duty Cycle** changes the pulse width. |
| The texture of the export | Compare 44,100 and 11,025 Hz, or switch between 8- and 16-bit PCM. Use the **Clipped** count beside the waveform to check the output gain. |

The generator buttons also cover Powerup, Hit/hurt, Click, Blip/select, Laser/shoot, Explosion, Synth and Tone. The workbench displays duration, sample count and file size for the current settings.

To share a timbre, copy **Share Code (Base58)**. It carries the waveform and 22 synth sliders. Save JSON when the recipient also needs the same noise seed, gain, sample rate and bit depth.

## Blueprint and MetaSound

In Blueprint, **Generate Preset** takes a generator type and seed and returns the synth parameters. Pass them to **Play Params** on the **Eight Bit Sound Subsystem**. To save that same take, pass the parameters and an absolute file path to **Export Wav**. JSON keeps the full recipe, including the seed and output format. [Preset functions](Source/EightBitMetaSound/Public/EightBitPresetLibrary.h) · [Playback and export API](Source/EightBitMetaSound/Public/EightBitSoundSubsystem.h)

For a custom MetaSound, search for **8-Bit Voice** (`EightBitMetaSound.Voice`). Connect a trigger to **Play**, route the mono **Out Audio** to your graph, and use **On Finished** to start the next sound. **Format Crush** applies the selected sample rate and bit depth during playback. If a packaged game uses **Play Params**, generate the shared `MS_EightBitSynth` Source in the editor and include it in the cook.

## Reproduce the audio examples

With Unreal's **Python Editor Script Plugin** enabled, run this in the editor's Python environment. It writes the two WAVs linked above into the project's `Saved/` directory.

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

## Inside the plugin

| Module | Role |
| --- | --- |
| [EightBitMetaSound](Source/EightBitMetaSound/) | Runs the 8× oversampled synth, registers the MetaSound voice, generates and mutates parameters, and writes PCM WAV files. |
| [EightBitMetaSoundEditor](Source/EightBitMetaSoundEditor/) | Provides the generator buttons, manual controls, waveform, playback and export window. |

Plugin **0.1.0** has been built and tested on **Win64 with UE 5.8**. The synthesis algorithms follow sfxr/jsfxr. [Third-party notices](ThirdPartyNotices.md)
