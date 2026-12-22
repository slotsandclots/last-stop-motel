# Voices

The guests, regulars, VIPs and the owner speak. Each spoken line is one WAV file in `Content/Voices/<Speaker>`, named after the exact words, so there is nothing to import into Unreal.

## Changing or adding a line

1. Change the words in the game's code as usual. Until it is recorded, a new or reworded line is simply silent.
2. Record what is missing and remove what nobody says any more:

       python3.12 -m venv ../voices-venv
       ../voices-venv/bin/pip install qwen-tts
       ../voices-venv/bin/python Tools/Voices/record.py --prune

   The first run downloads the voice model (Qwen3-TTS-12Hz-1.7B-Base, about 4.3 GB) into the Hugging Face cache in your home folder; delete it from there afterwards if you need the space. It runs without a graphics card, in about 7 GB of memory and a few seconds a line.
   On Windows the programs are in `voices-venv\Scripts` instead of `voices-venv/bin`. Without a C++ compiler there, save the output of `Tests/LogicChecks/run.sh --voice-lines` somewhere that has one and pass it with `--lines`.
3. `Tests/LogicChecks/run.sh` fails while any line has no recording, or a recording has no line.

The model reads a line a little differently each time. To choose between readings, record a few beside the game with `record.py --takes 3 --out <folder> Dot/32725332` (a person, or one file), listen, and copy the best over the file of the same name without its `_1`, `_2` or `_3`.

A new kind of line also has to be added to `FVoiceBook::Script()` in `Source/LastStopMotel/VoiceBook.h`.

If a word is read wrongly, give the line another spelling in `READ_AS` in `cast.py`; the words on screen stay as they are.

## Changing how someone sounds

Everyone's voice is one short clip in `References`, and every line they say is recorded in the voice of that clip.

1. Change their description in `cast.py`.
2. `../voices-venv/bin/python Tools/Voices/design.py --out <folder> Gus` makes three new clips of Gus from it, with a second model of the same size. The same description always gives the same three, so add `--takes 6` for more.
3. Copy the best one to `References/Gus.wav`, delete `Content/Voices/Gus`, and record again as above.

## Licence

- The voices are made with Qwen3-TTS (https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-Base and https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign). Its code and weights are under the Apache License 2.0, which allows commercial use. The model is not part of the game; only the recordings are.
- Each voice was designed from a written description. None imitates a real person, and none should.
- The recordings are AI-generated. Stores can ask about that: Steam's content survey has a section for AI-generated content that players see or hear.
