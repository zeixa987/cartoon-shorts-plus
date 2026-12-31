# Credits

**Cartoon Shorts Plus** is upgraded and maintained by the YouTube channel **AKAL BIMA**. It is built on the original skill `cartoon-shorts` by donneyx708 (MIT licence, below).

Added in this version: the house rules and the full checklist from 34 Shorts and 6 long videos, automatic checks before a film is rendered and handed over, sound mixing, the cover picture maker, long landscape videos, new models and effects.

# Where the parts come from

- **Engine, templates, cookbook, most of the guide:** the skill `cartoon-shorts`, published at https://github.com/donneyx708/cartoon-shorts under the MIT licence, below (84 of the 87 files this version started from are identical there, compared on 30 December 2026). Changed and extended here. Its fonts have their own licences: `engine/assets/fonts/LICENSES.txt`.
- **Method, style numbers, gate, one sheet, notes list, the idea of the motion and camera checks:** adapted from https://github.com/WinkLore/ricksclips-style-shorts, MIT, below. No code, picture or character of it is included; the measuring in `scripts/short.py` was written anew.
- **Idea of a camera spline through timed stops, a camera brief per word and a check for single jumping pictures:** https://github.com/nocodehack/animation-engine by NoCodeHack (Apache 2.0). Written anew for this engine, none of its code is included.
- **Colour and roughness of many materials in `kit/stuff.cpp`:** Physically Based by Anton Palmqvist, https://physicallybased.info, CC0 1.0.
- **Recorded sounds in `engine/assets/sounds`:** cut, slowed down and layered with made sounds. All sources are public domain or CC0 on Wikimedia Commons (`https://commons.wikimedia.org/wiki/File:<name>`): Explosion-LS100155.ogg, Explosions-LS100150.ogg, -LS100152.ogg, -LS100155.ogg (Fg2); Explosion 10.ogg (tcpp); Thunderstorm after hot summer day 17 minutes 01 of 04.ogg, Assorted gravel rock and stones.ogg, Bones breaking wood fire ice crackling.ogg (stephan, PDSounds); Dry grass burning in open fireplace.ogg (ezwa, PDSounds); 439280 schots angry-tiger.wav (schots, CC0); Alligatorbellow1.ogg (US Fish and Wildlife Service).
- **New here:** `kit/story.h`, sound mixing and built-in sounds, `measure`, `learn`, `compare`, `words`, the warship.
- Not affiliated with Ricks Clips. Nothing of theirs is included.

## MIT License (cartoon-shorts)

Copyright (c) 2026 donneyx708

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## MIT License (WinkLore)

Copyright (c) 2026 WinkLore

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

`scripts/Montserrat-Black.ttf`: Montserrat by Julieta Ulanovsky and others, SIL Open Font License 1.1 (text in `engine/assets/fonts/LICENSES.txt`).
