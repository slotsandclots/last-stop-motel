"""Records every spoken line that has no recording yet into Content/Voices.

The list of lines comes from the game itself (VoiceBook.h, through the logic checks), so there is no script to keep in
step. See README.md for setting up. Usage, from anywhere:

    python Tools/Voices/record.py --model <folder with kokoro-v1.0.onnx and voices-v1.0.bin> [--prune] [Speaker ...]
"""
import argparse
import os
import re
import subprocess
from concurrent.futures import ProcessPoolExecutor
from fractions import Fraction
from pathlib import Path

import numpy as np
import onnxruntime
import soundfile
from kokoro_onnx import Kokoro
from scipy.signal import resample_poly

from cast import CAST, READ_AS

ROOT = Path(__file__).resolve().parents[2]
VOICES = ROOT / "Content" / "Voices"
RATE = 24000
engine = None


def script():
    out = subprocess.run(["bash", str(ROOT / "Tests/LogicChecks/run.sh"), "--voice-lines"], check=True, capture_output=True, text=True).stdout
    return [tuple(row.split("\t")[1:]) for row in out.splitlines() if row.startswith("VOICE\t")]


def reading(text):
    """The words to say: room numbers as people say them, and a dollar sign after its number."""
    text = READ_AS.get(text, text)
    text = re.sub(r"(?<!\$)\b10([1-6])\b", lambda m: "one-oh-" + ["one", "two", "three", "four", "five", "six"][int(m[1]) - 1], text)
    return re.sub(r"\$(\d+)", r"\1 dollars", text)


def start(model):
    global engine
    options = onnxruntime.SessionOptions()
    options.intra_op_num_threads = 1
    session = onnxruntime.InferenceSession(str(Path(model) / "kokoro-v1.0.onnx"), options, providers=["CPUExecutionProvider"])
    engine = Kokoro.from_session(session, str(Path(model) / "voices-v1.0.bin"))


def record(line):
    file, text = line
    blend, pace, pitch = CAST[file.split("/")[0]]
    style = sum(engine.get_voice_style(name) * part for name, part in blend.items())
    british = sum(part for name, part in blend.items() if name[0] == "b") > .5
    # Playing it slower lowers the voice, so it is spoken that much faster first.
    wave, _ = engine.create(reading(text), voice=style, speed=pace / pitch, lang="en-gb" if british else "en-us")
    shift = Fraction(1 / pitch).limit_denominator(100)
    wave = resample_poly(wave, shift.numerator, shift.denominator)
    # Trim the silence, bring everyone to the same loudness, round off the peaks and soften the ends.
    heard = np.where(np.abs(wave) > .012)[0]
    wave = wave[max(0, heard[0] - 480):heard[-1] + 2400]
    wave = wave * (.12 / np.sqrt(np.mean(wave[np.abs(wave) > .02] ** 2)))
    peak = np.abs(wave).max()
    if peak > .8:
        wave = np.tanh(wave * 1.1) * (.8 / np.tanh(peak * 1.1))
    wave[:240] *= np.linspace(0, 1, 240)
    wave[-1200:] *= np.linspace(1, 0, 1200)
    path = VOICES / file
    path.parent.mkdir(parents=True, exist_ok=True)
    soundfile.write(path, wave, RATE, subtype="PCM_16")
    return file


def main():
    ask = argparse.ArgumentParser()
    ask.add_argument("--model", required=True)
    ask.add_argument("--prune", action="store_true", help="also delete recordings of lines nobody says any more")
    ask.add_argument("speakers", nargs="*")
    want = ask.parse_args()
    lines = script()
    if want.prune:
        known = {file for file, _ in lines}
        for path in VOICES.rglob("*.wav"):
            if path.relative_to(VOICES).as_posix() not in known:
                path.unlink()
                print("removed", path.relative_to(VOICES))
    todo = [line for line in lines if not (VOICES / line[0]).exists() and (not want.speakers or line[0].split("/")[0] in want.speakers)]
    with ProcessPoolExecutor(os.cpu_count(), initializer=start, initargs=(want.model,)) as pool:
        for count, _ in enumerate(pool.map(record, todo), 1):
            if count % 50 == 0:
                print(count, "of", len(todo))
    print(f"{len(todo)} recorded, {len(lines)} lines in all")


if __name__ == "__main__":
    main()
