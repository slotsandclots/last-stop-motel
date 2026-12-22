"""Who sounds like what. Each voice is a blend of Kokoro's stock voices, then a pace and a pitch (1 is unchanged).

Rules: free voices only, and never an imitation of a real person. Change a line here, delete that speaker's folder in
Content/Voices and run record.py to hear them again.
"""

CAST = {
    "Owner": ({"am_puck": .6, "am_liam": .4}, .95, 1.0),
    "June": ({"af_heart": .6, "af_bella": .4}, 1.0, 1.0),
    "Ben": ({"am_michael": .55, "am_liam": .45}, 1.0, 1.0),
    "Maya": ({"af_nova": .5, "af_kore": .5}, 1.05, .98),
    "Cal": ({"am_eric": .5, "bm_lewis": .5}, .95, 1.02),
    "Ria": ({"bf_emma": .55, "af_aoede": .45}, 1.0, 1.03),
    "Sam": ({"am_echo": .6, "am_adam": .4}, 1.05, 1.0),
    "Opal": ({"bf_alice": .6, "bf_isabella": .4}, .90, .95),
    "Gus": ({"am_fenrir": .6, "im_nicola": .4}, .95, .95),
    "Lena": ({"af_sarah": .5, "af_river": .5}, .98, .96),
    "Dale": ({"am_onyx": .6, "am_adam": .4}, .86, .90),
    "Vern": ({"am_puck": .45, "bm_fable": .55}, 1.0, 1.05),
    "Dot": ({"bf_emma": .4, "af_alloy": .6}, .85, .92),
    "Rusty": ({"am_liam": .5, "am_puck": .5}, 1.15, .97),
    "Marge": ({"af_sarah": .35, "af_kore": .3, "bf_isabella": .35}, .95, .90),
    "Saint": ({"am_santa": .45, "am_onyx": .55}, .88, .94),
    "Pip": ({"af_jessica": .6, "af_aoede": .4}, 1.15, 1.05),
    "Ghost": ({"am_echo": .4, "bm_george": .6}, .90, .93),
    "Lorenzo": ({"bm_george": .4, "im_nicola": .3, "bm_daniel": .3}, .92, .98),
}

# How a line is read when the spelling on screen would be read wrongly.
READ_AS = {
    "On air at five. I've slept through it twice.": "On air, at five. I've slept through it twice.",
}
