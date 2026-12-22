# Voices

The guests, regulars, VIPs and the owner speak. Each spoken line is one WAV file in `Content/Voices/<Speaker>`, named after the exact words, so there is nothing to import into Unreal.

## Changing or adding a line

1. Change the words in the game's code as usual. Until it is recorded, a new or reworded line is simply silent.
2. Record what is missing and remove what nobody says any more:

       python3 -m venv voices-venv
       voices-venv/bin/pip install kokoro-onnx soundfile scipy
       voices-venv/bin/python Tools/Voices/record.py --model <model folder> --prune

   The model folder holds `kokoro-v1.0.onnx` and `voices-v1.0.bin` from https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0 (about 350 MB; don't commit it).
3. `Tests/LogicChecks/run.sh` fails while any line has no recording, or a recording has no line.

A new kind of line also has to be added to `FVoiceBook::Script()` in `Source/LastStopMotel/VoiceBook.h`. How each person sounds is in `cast.py`.

## Licence

- The voices are made with Kokoro-82M v1.0 (https://huggingface.co/hexgrad/Kokoro-82M), whose weights are under the Apache License 2.0. That allows commercial use. The model is not part of the game; only the recordings are.
- Each character is a blend of Kokoro's stock voices. None imitates a real person, and none should.
- The recordings are AI-generated. Stores can ask about that: Steam's content survey has a section for AI-generated content that players see or hear.
- Kokoro's model card credits two CC BY sources in its training audio: Koniwa "tnc" (CC BY 3.0) and SIWIS (CC BY 4.0).
