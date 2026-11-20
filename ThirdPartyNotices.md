# Third-party notices

## sfxr / jsfxr reference and derived Retro algorithms

DreamSFX's Retro/Noise note adapters reuse the project's EightBitMetaSound C++ DSP. That DSP was implemented with reference to sfxr/jsfxr behavior (including oscillator, oversampling, envelope/filter/flanger and quantization conventions). The development oracle is `Tools/Verify/reference_sfxr.js`; its canonical UTF-8/LF bytes exactly match the pinned upstream `sfxr.js` (including upstream ESM compatibility). The separate RIFFWAVE stub is local. It is not a DreamSFX product name or an endorsement by the upstream authors.

Upstream project: https://github.com/chr15m/jsfxr/
Application: https://sfxr.me/
Upstream README credits sfxr to Dr. Petter, the HTML5 port to Eric Fredricksen, and maintenance to Chris McCormick.

The upstream repository's UNLICENSE was retrieved on 2026-11-16 from:
https://raw.githubusercontent.com/chr15m/jsfxr/master/UNLICENSE

Its text is reproduced below. On 2026-11-17 the local oracle was matched exactly to upstream commit `8080b1aa56f1dbb4cecbad9b163f3ef62c530ef8`, file `sfxr.js`, Git blob `9641b790c2195b1da8fd61834d05034206f73a5c`, SHA256 `6095a6358e654bc3ffd55d9ccecf694f187953d78b1391ee2823a6fcb92551c5`. This pins reproducible source content; the original download event was not recorded. Source and license hashes are in `Tools/Verify/reference_sfxr.provenance.json`. Pinned source: https://github.com/chr15m/jsfxr/blob/8080b1aa56f1dbb4cecbad9b163f3ef62c530ef8/sfxr.js ; pinned license: https://github.com/chr15m/jsfxr/blob/8080b1aa56f1dbb4cecbad9b163f3ef62c530ef8/UNLICENSE . No commercial Pro application source, account service or paid assets were imported.

### Unlicense text

This is free and unencumbered software released into the public
domain.

Anyone is free to copy, modify, publish, use, compile, sell, or
distribute this software, either in source code form or as a compiled
binary, for any purpose, commercial or non-commercial, and by any
means.

In jurisdictions that recognize copyright laws, the author or authors
of this software dedicate any and all copyright interest in the
software to the public domain. We make this dedication for the benefit
of the public at large and to the detriment of our heirs and
successors. We intend this dedication to be an overt act of
relinquishment in perpetuity of all present and future rights to this
software under copyright law.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.

For more information, please refer to <http://unlicense.org/>

## Development-only helper

`Tools/Verify/riffwave.js` is a minimal local stub for headless tests, not the upstream browser WAV encoder. Browser UI libraries and web assets are not runtime dependencies.

## Unreal Engine

Unreal Engine, MetaSound and bundled engine dependencies remain governed by Epic's applicable Unreal Engine license and their respective notices. Nothing here relicenses Unreal Engine source or grants distribution rights to engine components. The engine checkout is not included in this repository.

## Samples and musical examples

Piano/MusicBox are procedural synthesis prototypes, not sampled instruments. Checked-in DreamSFX example phrases were authored for this project; no external audio sample pack or protected-game melody is included. This statement is not a subjective timbre or music-rights guarantee.

## Project license

No new general license for the project's original code is granted by this notice. The project owner must choose any public release license separately.
