"""Records every spoken line that has no recording yet into Content/Voices, with Qwen3-TTS.

The list of lines comes from the game itself (VoiceBook.h, through the logic checks), so there is no script to keep in
step. See README.md for setting up. Usage, from anywhere:

    python Tools/Voices/record.py [--prune] [--lines lines.txt] [--takes 1 --out <folder>] [Speaker or Speaker/file ...]

--lines reads a list saved from "Tests/LogicChecks/run.sh --voice-lines", for a PC without a C++ compiler for it.
With --out, several takes of each line go there as <Speaker>/<name>_<take>.wav to choose from, and the game is left alone.
Name speakers (Dot) or single lines (Dot/32725332) to record only those.
"""
import argparse
import re
import subprocess
from pathlib import Path

import numpy as np
import soundfile

from cast import CAST, READ_AS

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
VOICES = ROOT / "Content" / "Voices"
RATE = 24000
BATCH = 12


def script(saved=None):
    if saved:
        out = Path(saved).read_text(encoding="utf-8")
    else:
        out = subprocess.run(["bash", str(ROOT / "Tests/LogicChecks/run.sh"), "--voice-lines"], check=True, capture_output=True, text=True).stdout
    return [tuple(row.split("\t")[1:]) for row in out.splitlines() if row.startswith("VOICE\t")]


def number(value):
    ones = "zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen".split()
    tens = "x x twenty thirty forty fifty sixty seventy eighty ninety".split()
    if value >= 100:
        return ones[value // 100] + " hundred" + (" and " + number(value % 100) if value % 100 else "")
    if value < 20:
        return ones[value]
    return tens[value // 10] + ("-" + ones[value % 10] if value % 10 else "")


def reading(text):
    """The words to say: prices and room numbers as people say them."""
    text = READ_AS.get(text, text)
    text = re.sub(r"\$(\d+)", lambda m: number(int(m[1])) + " dollars", text)
    return re.sub(r"\b10([1-6])\b", lambda m: "one-oh-" + number(int(m[1])), text)


def finish(wave):
    """Trim the silence, bring everyone to the same loudness, round off the peaks and soften the ends."""
    wave = np.asarray(wave, dtype=np.float64)
    heard = np.where(np.abs(wave) > .012)[0]
    if not len(heard):
        raise ValueError("a take came out silent; record it again")
    wave = wave[max(0, heard[0] - 480):heard[-1] + 2400]
    wave = wave * (.12 / np.sqrt(np.mean(wave[np.abs(wave) > .02] ** 2)))
    peak = np.abs(wave).max()
    if peak > .8:
        wave = np.tanh(wave * 1.1) * (.8 / np.tanh(peak * 1.1))
    wave[:240] *= np.linspace(0, 1, 240)
    wave[-1200:] *= np.linspace(1, 0, 1200)
    return wave


def main():
    ask = argparse.ArgumentParser()
    ask.add_argument("--model", default="Qwen/Qwen3-TTS-12Hz-1.7B-Base")
    ask.add_argument("--lines")
    ask.add_argument("--takes", type=int, default=1)
    ask.add_argument("--out", type=Path)
    ask.add_argument("--references", type=Path, default=HERE / "References")
    ask.add_argument("--prune", action="store_true", help="also delete recordings of lines nobody says any more")
    ask.add_argument("speakers", nargs="*")
    want = ask.parse_args()
    if want.takes > 1 and not want.out:
        ask.error("--takes needs --out")
    if want.prune and want.out:
        ask.error("--prune changes the game's recordings, so it can't go with --out")
    lines = script(want.lines)
    if not lines:
        ask.error("the list of lines is empty")
    names = {name for file, _ in lines for name in (file.split("/")[0], file[:-4])}
    for name in want.speakers:
        if name not in names:
            ask.error(f"nobody is called {name}")
    if want.prune:
        known = {file for file, _ in lines}
        for path in VOICES.rglob("*.wav"):
            if path.relative_to(VOICES).as_posix() not in known:
                path.unlink()
                print("removed", path.relative_to(VOICES))
    todo = [line for line in lines if not want.speakers or {line[0].split("/")[0], line[0][:-4]} & set(want.speakers)]
    if not want.out:
        todo = [line for line in todo if not (VOICES / line[0]).exists()]

    import torch
    from qwen_tts import Qwen3TTSModel
    model = Qwen3TTSModel.from_pretrained(want.model, device_map="cuda:0" if torch.cuda.is_available() else "cpu", dtype=torch.bfloat16)
    voice = {who: model.create_voice_clone_prompt(ref_audio=str(want.references / f"{who}.wav"), ref_text=CAST[who][1])[0]
             for who in {file.split("/")[0] for file, _ in todo}}
    # Lines of about the same length go together, because a batch takes as long as its longest line.
    todo.sort(key=lambda line: len(reading(line[1])))
    for take in range(1, want.takes + 1):
        for start in range(0, len(todo), BATCH):
            part = todo[start:start + BATCH]
            says = [reading(text) for _, text in part]
            torch.manual_seed(take * 1000 + start)
            # The model makes 12.5 steps a second. The limit is about twice what a slow speaker needs, in case a take never ends.
            waves, rate = model.generate_voice_clone(text=says, language=["English"] * len(part), max_new_tokens=60 + 2 * len(says[-1]),
                                                     voice_clone_prompt=[voice[file.split("/")[0]] for file, _ in part])
            assert rate == RATE, rate
            for (file, _), wave in zip(part, waves):
                path = want.out / f"{file[:-4]}_{take}.wav" if want.out else VOICES / file
                path.parent.mkdir(parents=True, exist_ok=True)
                soundfile.write(path, finish(wave), RATE, subtype="PCM_16")
            print(f"take {take}: {start + len(part)} of {len(todo)} lines", flush=True)


if __name__ == "__main__":
    main()
