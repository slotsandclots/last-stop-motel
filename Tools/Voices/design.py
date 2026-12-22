"""Casts voices: several takes of each person's reference clip, designed by Qwen3-TTS from the words in cast.py.

    python Tools/Voices/design.py --out <folder> [--takes 3] [Speaker ...]

The same description gives the same takes again, so ask for more takes or change the words to hear something new.

Listen, then copy the chosen take to Tools/Voices/References/<Speaker>.wav.
"""
import argparse
from pathlib import Path

import soundfile
import torch
from qwen_tts import Qwen3TTSModel

from cast import ACTING, CAST

BATCH = 9

ask = argparse.ArgumentParser()
ask.add_argument("--out", type=Path, required=True)
ask.add_argument("--takes", type=int, default=3)
ask.add_argument("--model", default="Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign")
ask.add_argument("speakers", nargs="*", choices=[*CAST, []], metavar="Speaker")
want = ask.parse_args()

want.out.mkdir(parents=True, exist_ok=True)
model = Qwen3TTSModel.from_pretrained(want.model, device_map="cuda:0" if torch.cuda.is_available() else "cpu", dtype=torch.bfloat16)
speakers = want.speakers or list(CAST)
for take in range(1, want.takes + 1):
    for start in range(0, len(speakers), BATCH):
        part = speakers[start:start + BATCH]
        torch.manual_seed(take * 1000 + start)
        waves, rate = model.generate_voice_design(text=[CAST[who][1] for who in part], language=["English"] * len(part),
                                                  instruct=[CAST[who][0] + ACTING for who in part])
        for who, wave in zip(part, waves):
            soundfile.write(want.out / f"{who}_{take}.wav", wave, rate, subtype="PCM_16")
            print(who, take, f"{len(wave) / rate:.1f} s", flush=True)
