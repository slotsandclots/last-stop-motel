"""Who sounds like what, in words. Qwen3-TTS designs a voice from each description (design.py), and one approved clip per
person in References/ then keeps them the same in every line (record.py).

Rules: free voices only, and never describe or imitate a real person. To recast someone, change their description, run
design.py for them, pick a take, then delete their folder in Content/Voices and run record.py.
"""

ACTING = " Natural and conversational, like a line in a dry small-town comedy. Not an announcer, not a cartoon."

# Speaker: (description, what they say in their reference clip). The clip is only for casting and never plays in the game.
CAST = {
    "Owner": ("Rugged American man in his forties. Very deep, low bass voice with a little gravel, dry and warm, understated humor. Easy, natural pace.",
              "Well, it's not much to look at. But the roof's still on, mostly, and I've got a toolbox. I've started with less."),
    "June": ("American woman around thirty, warm, friendly and relaxed, medium pitch, a little road-weary.",
             "I've been driving since breakfast, and I think my car is as tired as I am. This looks fine to me."),
    "Ben": ("American man in his mid thirties, polite and practical, medium-low pitch, slightly tired, speaks clearly.",
            "I'm on a job site by six tomorrow, so I'll be gone before the coffee is. I won't be any trouble."),
    "Maya": ("American woman in her late twenties, bright and direct, medium pitch, good-humored about being broke.",
             "I'm on a budget, and the budget is not doing well. But I tip in compliments, and they're good ones."),
    "Cal": ("American man around thirty, soft-spoken and thoughtful, light medium pitch, unhurried and a little shy.",
            "The light out here is really something. I shot four rolls today, and I'd like to sleep before I ruin them."),
    "Ria": ("Woman in her late twenties with a light British Indian accent, calm, crisp and courteous, medium pitch.",
            "We've done nine hundred miles and seen eleven giant statues. I would very much like to lie down now."),
    "Sam": ("American man around forty, a smooth but weary travelling salesman, medium pitch, confident and brisk.",
            "I've been on the phone since Tuesday. If anyone asks, I'm in a meeting, and the meeting is a nap."),
    "Opal": ("Elderly American woman in her late seventies. Aged, slightly crackly voice, low to medium pitch, gentle and spry, quietly delighted by small things.",
             "I saw a cactus wren this morning, and it saw me too. We had what I would call an understanding."),
    "Gus": ("Very deep, low bass voice of a big man in his late fifties with a light Eastern European accent. Rumbling chest voice, a little gravel, hearty, warm and sincere.",
            "Forty years I play the accordion. Forty years, people ask me to stop. And still, here I am."),
    "Lena": ("American woman in her mid forties, low smooth voice, shrewd and amused, always sizing things up.",
             "That's a lovely old clock. It doesn't work, does it? They're worth more when they don't work."),
    "Dale": ("American man in his late fifties, very deep gravelly voice, slow Midwestern delivery, completely deadpan and gentle.",
             "She's got a million miles on her. Never complains. I talk to her some. She's a good listener, for a truck."),
    "Vern": ("American man in his forties, medium-low male voice, slightly nasal, earnest and intense, leaning in as if sharing a secret.",
             "I've been doing this for nineteen years, and I've almost seen something twice. Tonight could be the night."),
    "Dot": ("American woman in her late seventies, small sweet elderly voice, precise and slow, kindly but not to be crossed.",
            "I kept the books for forty-one years, dear, and they balanced every single night. I sleep very well."),
    "Rusty": ("American man in his forties, energetic small-town radio host, husky mid-range voice, fast and cheerful, badly short of sleep.",
              "Good morning, good morning! It's eighty degrees, the coffee's cold, and I've lost the traffic report again."),
    "Marge": ("American woman in her sixties, sturdy warm Southern voice, proud, plain-spoken and funny.",
              "The secret is cold butter, honey. The other secret is not telling anybody about the first secret."),
    "Saint": ("American man in his fifties, worn-out rock singer, low raspy voice, slow, dry and mellow.",
              "We had one hit, man. One. It was about a gravel road. People still come up and tell us about their driveways."),
    "Pip": ("American woman in her early twenties, bubbly and quick, higher bright voice, always half talking to a camera.",
            "Okay, so I just got here, and I'm obsessed with this ice machine. I'm going to need everyone to stay calm."),
    "Ghost": ("Man in his forties with a low, hushed, serious British voice, dramatic pauses, treats everything as evidence.",
              "It's two in the morning. We've heard one creak, and one possible sigh. The sigh may have been the cameraman."),
    "Lorenzo": ("Italian man around fifty with a light Italian accent. Deep, low-pitched, velvety male baritone. Slow, smooth and charming, a film star trying hard and failing to sound ordinary.",
                "I enjoy ordinary things, like sandwiches and parking. Please, do not look at me. You may look a little."),
}

# How a line is read when the spelling on screen would be read wrongly.
READ_AS = {}
