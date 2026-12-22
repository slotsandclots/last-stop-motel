# Last Stop Motel — Game Blueprint

**Document status:** Initial project blueprint  
**Working title:** Last Stop Motel  
**Engine:** Unreal Engine (exact installed version to be recorded during the initial project audit)
**Implementation approach:** Blueprint-first for the prototype; use the project’s existing C++ conventions if it is already a C++ project  
**Perspective:** First-person, single-player  
**Genre:** Business, management, and economic simulation

---

## 1. High concept

Last Stop Motel is a cozy, comedic first-person motel management simulator set in a modern-day fictional American highway town. The player takes over a small, struggling roadside motel and turns it into one famous motel.

The player begins as an **owner-operator**. There is little money and no meaningful staff, so the player personally handles reception, room preparation, cleaning, restocking, basic maintenance, guest service, and business decisions. As the motel earns money, the player reinvests in better rooms, more capacity, new amenities, equipment, and employees. Staff gradually take over routine work, allowing the player to supervise a larger operation and pursue further growth.

The central progression fantasy is simple and visible:

> **Work → Earn money → Improve the motel → Hire staff → Grow the motel's fame → Repeat.**

The game should be approachable and immediately understandable, while offering enough interconnected systems to make business decisions matter.

## 2. Player fantasy

The player is not a distant hotel tycoon managing spreadsheets. They own a physical place and initially keep it running with their own hands.

The player should feel the difference between:

- a tired owner cleaning the last room before a guest arrives;
- an owner who can finally afford a housekeeper;
- a growing operator juggling more rooms, bookings, maintenance, and employees; and
- an established motel manager who has built a reliable business and can focus on improvements and on making the motel famous.

The early game is chore-heavy and hands-on. As customers grow and the motel is built up, play shifts toward running the business: hiring and directing employees, choosing upgrades and setting priorities. Touchstones for this shape are TCG Card Shop Simulator and waterpark management sims.

The motel should feel like a place the player knows, owns, improves, and takes pride in.

## 3. Design pillars

### Pillar A — Hands-on first-person work

The player physically moves through the property and performs understandable tasks: checking guests in, preparing rooms, collecting rubbish, changing linens, restocking supplies, inspecting damage, using equipment, and making improvements.

Interactions should be tactile, readable, and satisfying. Routine work must be concise. The game should not confuse realism with making every chore slow or repetitive.

### Pillar B — Clear, rewarding business progression

Money has an understandable purpose. Revenue enables purchases; purchases improve the property or operations; upgrades create new opportunities and/or costs; staff reduce routine workload while adding wages and management decisions.

The player should regularly understand what they are working toward and why an investment matters.

### Pillar C — A motel that responds to its operation

Guests react to price, cleanliness, room condition, available amenities, and service. Rooms move through clear operational states. Supplies are consumed. Equipment can need maintenance. Poor operations can reduce reviews and future demand; good operations can improve reputation and bookings.

These systems should be interconnected but initially simple. The game does not need a fully simulated economy to make consequences visible.

### Pillar D — Growth through delegation, not player removal

Hiring employees is a milestone. Staff should take over repeatable jobs, freeing the player to focus on guests, improvements, purchasing, and expansion.

Automation should reduce busywork, not remove the player's ability to interact with the motel. The player may still perform any job personally.

### Pillar E — A property worth caring about

Renovations should be visible in the world. Better furniture, lighting, fixtures, landscaping, signage, and facilities should make the motel look and feel more successful. Customization should have both aesthetic and practical value where appropriate.

## 4. Target experience

- **Camera:** First-person.
- **Mode:** Single-player, offline-first.
- **Session structure:** Business days with a clear daily summary and the ability to advance to the next day. The run builds toward one ending: the motel reaching a 5-star rating.
- **Setting:** Modern-day, fictional American highway town. The initial playable area is the motel property, with a small amount of nearby context visible beyond it.
- **Tone:** Cozy and comedic, with absurd touches sprinkled in. The motel is a warm, low-stress place to work, and the humor comes from guests, their odd requests and the strange things that happen around an everyday roadside motel. The absurd moments are seasoning on top of an understandable business game: the systems stay readable, and the game is not a horror game.
- **Art direction:** Readable, appealing, moderately stylized realism is acceptable. Prioritize a coherent, achievable visual style over expensive photorealism.
- **Primary audience promise:** Enjoyable, cozy first-person business operation with satisfying upgrades and a clear path from a struggling owner-operated motel to one famous, fully staffed motel.

## 5. Core progression loop

### Moment-to-moment loop

1. Notice a task or guest need.
2. Move to the relevant location or object.
3. Perform a short physical interaction.
4. Receive immediate feedback: task completion, room status, guest reaction, inventory change, or payment.
5. Choose the next useful task.

### Daily business loop

1. Review bookings, room statuses, supplies, and the current cash position.
2. Prepare rooms and facilities for arrivals.
3. Welcome guests, assign rooms, and provide service.
4. Handle check-outs, room turnover, complaints, and maintenance.
5. Purchase supplies or make an investment when affordable.
6. Close the day and review revenue, costs, reputation, and upcoming bookings.

### Long-term progression loop

1. Improve the motel's condition and service quality.
2. Increase guest satisfaction and/or available capacity.
3. Earn more reliable revenue.
4. Hire staff to cover repeatable operational work.
5. Add rooms, amenities, and more complex services.
6. Manage a larger operation and choose the next investment.

The loop should be understandable without a lengthy tutorial. The first few tasks should teach it naturally.

## 6. Progression structure

These are broad experience stages, not a mandatory linear campaign. Exact room counts, prices, costs, unlock requirements, and pacing must be tuned through playtesting.

### Stage 1 — The struggling owner

- Small, run-down roadside motel.
- A limited number of guest rooms.
- Minimal starting cash and basic supplies.
- No regular employees.
- Player performs reception, cleaning, restocking, simple maintenance, and management.
- Primary goals: keep rooms available, satisfy guests, avoid running out of essentials, and reach a positive cash flow.

### Stage 2 — Establishing the business

- Renovate rooms and replace poor-quality equipment.
- Improve cleanliness, comfort, and appearance.
- Build a better reputation and attract more bookings.
- Hire the first employee, likely a housekeeper.
- Begin delegating routine room turnover while retaining the option to help.

### Stage 3 — Growing the property

- Add room capacity or improve existing rooms.
- Introduce selected amenities such as vending, ice, laundry, coffee, or breakfast service.
  - **(built)** The breakfast counter, rules in `Source/LastStopMotel/Breakfast.h`, player guide in the main `README.md` under Breakfast. $400 at level 2. The owner makes one breakfast a morning by hand, at $2 a guest: a $5 or $6 tip each and one star back for noise or a missed call. Skipping it costs nothing. After five, a $90 Help Yourself sign takes over a plain version for a $3 tip. All numbers are placeholder tuning.
- Hire additional staff as the workload justifies them.
- Balance greater revenue potential against utilities, supplies, repairs, and wages.

### Stage 4 — Established motel business

- Manage a larger property and more guest activity.
- Handle more varied bookings and operational demands.
- Maintain standards across multiple rooms and service areas.
- Make meaningful choices about premium rooms, amenities, staffing, and property improvements.

### Stage 5 — A famous motel

- The motel reaches 5 stars and has become famous: a destination in its own right that travelers seek out.
- Reaching 5 stars is the game's ending for now (see the long-term goal below).
- Growth happens within this one motel (new rooms, wings and amenities). There is no second property and no chain; managing several motels was ruled out as too much scope.

### Long-term goal: one famous motel

The player's long-term goal is to make this one motel famous.

**How fame is measured (decided):** fame comes primarily from the motel's star rating climbing. Guest reviews add up to the motel's star rating, and a rising rating is the main sign that the motel is becoming famous.

**The ending (decided for now):** reaching a 5-star rating is the end of the game. It is a big moment with a celebration that marks the achievement.

**The five-star ending (built as a first answer, not yet decided):** the motel is famous the first time its rating is 5.0 (all of the last 8 reviews at five stars) with everything on the road to five stars done (see below), once the morning's last bill is in or on buying the last thing. The celebration is fireworks and confetti over the sign and lot, a FIVE STARS banner on top of the roadside sign, gold stars over the lobby door, and a full-screen card with the story of the run from the save. The player can keep playing afterwards and the banner stays as a trophy, even if the rating falls. It happens once per save. Tab shows the road to five stars: the list, five-star reviews in the last 8 and what is holding the rating back.

**The road to five stars (built as a first answer, not yet decided):** a 5.0 rating at level 4 alone let an owner who bought nothing finish on day 24. The ending now also asks for the closed wing, the giant donut, two of the three themed suites, five of the seven signed VIP photos, three weekend events that went fine or better, and a gold star on all six rooms. Nothing on the list can be lost again or ruled out by an earlier choice. No level gate moved. Gold stars are the new money goal for level 4: $2,400 for the first room and $700 more for each after it, $24,900 in all, for one small luxury and a star by the door. They add nothing to the rate, and guests there forgive a call nobody answered. A motel that is already famous stays famous. The rules are in `Source/LastStopMotel/RoadToFive.h` and `GoldStars.h`, and every number is placeholder tuning.

Simulated owners, 16 runs of 150 days for each type:

| Owner | Ending day, before | Ending day, now | Days in the first 60 with nothing to save for, before and now | Cash on day 60, before and now |
|---|---|---|---|---|
| Careful | 20 | 56 to 60 | 38, now 8 | $27,950, now $1,900 |
| Average | 23 to 82, middle 41 | 65 to 82, middle 74 | 34, now 4 | $22,700, now $2,100 |
| Sloppy | never | never, unless they stop overcharging | 46, now 12 | $18,700, now $3,200 |
| Perfect service, buys nothing | 24 | never, until they invest | not measured | $19,500 both |

At a guessed 5 to 8 minutes a day, that is about 5 to 8 hours for a careful owner and 6 to 10 for an average one, so it is still only a third to a half of the 20 hours decided below. Closing the rest needs more things to chase, not dearer ones. Simulated owners are not real players, and a person still has to time real days. An average owner can also finish the list and then wait up to about two weeks for eight clean reviews in a row.

**Playtest polish (built as a first answer, not yet decided):** when the staff cover everything, the to-do line names who is busy and one goal: the next hire, else the cheapest thing the motel has earned, else the first it could earn. Staff lines at the bottom left are one slim row each and turn gold only when the owner is needed. FIVE STARS stands on the roadside sign, above where the handyman's weathervane goes, so it never crosses the donut's billing.

**The climb (decided):** getting to 5 stars should be a real climb and a worthwhile achievement, not something that happens on its own. The last stars should take sustained good work and investment. The full climb from a new game to 5 stars should take about 20 hours of play, in line with TCG Card Shop Simulator and waterpark management sims.

Pacing note: as currently built, every upgrade in the game (tools, cart, express shipping and deluxe refurbishment of all four rooms, about $580 in total, plus $140 for the two machines) can be bought within the first few days. The climb to 5 stars needs pacing so there is always something worth saving for. Exact prices, unlock ratings and how fast the rating rises are tuning work.

**What a gameplay review changed (built as a first answer, not yet decided):**

- **No dead ends.** Every purchase except supplies now leaves $48 for a case of each supply while nobody is staying; before, only the big ones did. In a check of 4,000 made-up owners who press things at random for 20 days, 191 got stuck under the old rule and none do now. If an owner still runs dry by ordering the wrong supplies, or loads a save that is already stuck, the store sends the missing cases for free, and only then.
- **A Match button at the desk.** Setting a rate for each guest was the best way to play and a chore. One press now does the same sum for one stay. A made-up careful owner takes $862 a day late in the game by hand or with the button, and $699 if they never touch the rates.
- **The clerk matches too.** They used to sell at the owner's board rates, so hiring one quietly cost a careful owner about $165 a day late in the game ($623 a day against $787 at the desk with the same staff). They now ask what each guest hopes to pay plus their $5 charm, for $813 a day. The best owner's climb moves by a day at most, but an owner who never set rates and hires a clerk earns about $190 a day more than before. They also know which kit or suite a guest loves.
- **Events have to be worked for.** Each crate left shut counts as one thing missing, and the convention only leaves cans to clear at what was set up, so an ignored event always loses money.
- **The day ends with a goal.** The to-do line names the big thing to save for every evening, whoever is on staff.

**Pacing pass (built as a first answer, not yet decided):** three simulated owners (careful, average and sloppy) play the game's own rules for 110 days in `Tests/LogicChecks/PacingChecks.inl`. They showed a dead week before level 3, up to nine days of idle cash before level 4, and three big purchases landing on one day. So the wing is now the big goal of level 2 ($1,200), the donut moved from level 4 to level 3 ($2,400), and the suites cost $1,800, $3,200 and $4,800. A careful or average owner now buys something at least every eight days or so until about day 30, one big thing at a time, and then saves for gold stars until the ending. A sloppy owner still has quiet spells while the rating is too low for the next thing. After everything is bought, gold stars included, money still piles up (some $700 to $900 a day at six full rooms). An idea for that, not built: a repeatable **pie social** for a few hundred dollars that gives every guest something to smile about for one night, with the town turning up and no profit in it. Simulated owners are not real players, so a person still has to say how the days feel.

Open questions, not yet decided:

- Whether anything besides the star rating adds to fame, and how much. (A first answer is built: see the road to five stars above.)
- Whether the player can keep playing after the 5-star ending, and what the celebration moment looks like (a first answer to both is built: see above).
- What milestones mark the path from struggling motel to 5 stars, and what each one unlocks.

**Motel levels (built as a first answer, not yet decided):** the game now has motel levels as milestones. Every star in every review counts toward the level and the count never drops. Each level brings a new kind of guest, and later levels are meant to open the bigger purchases (new rooms and facilities). Levels do not replace the star rating: fame is still the rating, and the ending is the rating plus the road to five stars. The level thresholds (60, 200 and 450 stars) are placeholder tuning and come far too fast for a 20-hour climb.

**The closed wing (built as the first big purchase):** Rooms 105 and 106 stand boarded up past the drinks corner from the first day. They open for $1,200 once the motel is level 2 with a 4.0 rating, which takes the motel from four rooms to six and brings up to two more walk-ins a day. The price and both requirements are placeholder tuning.

**Fixing up (built as a first answer, not yet decided):** two one-time building works bought at boards out on the property, each needing a level and a rating as well as cash. A repaved parking lot ($250, level 2, 3.5 stars): guests hope to pay $5 more, which the owner collects by raising room rates. A neon sign ($350, level 3, 4.3 stars, needs the drinks machine): each night 2 to 5 drivers, more at a higher rating, pull in and buy up to two cans each at $3 or less, so the machine needs filling more often. That extra restocking is the sign's responsibility; the lot has none yet. The sign brings passing trade, not guests, so it leaves room for the roadside attraction (feature 3) to be what draws people to stay. In a forty-day check with six rooms the two together earn back their $600 about three times, so they are cheap for what they do. All numbers are placeholder tuning.

### Content for the climb to 5 stars

The climb needs more to buy, chase and protect at the higher ratings. These six features unlock along the way as the rating rises, and they help the player earn the last stars. Features 1 to 3 are the suggested core, because each brings in money, gives the player something to buy and makes the motel funnier. Which rating unlocks each one, prices and balance are tuning work for later.

1. **Strange VIP guests.** Notable guests who only arrive once the star rating is high enough. They have odd requests and tip big. They must make sense for a roadside motel: they come because the place is charming and odd, or because nobody would look for them there, never for luxury. Their fame grows with the motel's reputation:
   - **3 stars, locally famous:** a regional radio DJ, the county fair pie champion, a minor league mascot (in costume).
   - **4 stars, quirky famous:** a one-hit-wonder band on a comeback tour, a travel vlogger, a ghost-hunting TV crew.
   - **Near 5 stars, actually famous:** a real celebrity hiding from photographers, who picked the motel because it is the last place anyone would look.
   - **(built)** First version, rules in `Source/LastStopMotel/Vip.h`, player guide in the main `README.md` under VIP guests. Seven VIPs, one wish each, all using things the motel already does. Because a new motel counts as 4.0 stars, each tier also needs a motel level: 3.0 stars and level 2, 4.0 and level 3, 4.7 and level 4, never before day 7. One comes every 3 to 5 days in place of an ordinary walk-in, after any regular, and only when the wish can be granted that day. Tips are $25 to $80; a missed wish costs one star. The same VIP returns after 40 days, or 12 if the wish was missed. All of these are tuning data.
2. **Themed suites.** Expensive room makeovers such as a UFO suite, a "haunted" room or a cowboy room. They soak up money, earn higher rates and give the motel its look. A first, cheaper step is already in the game: four room themes (decor kits of $70 to $120 on the desk computer's Themes page) that earn tips from the guests who love them, who also forgive a star for noise or a missed call. Themed suites should build on those: bigger, dearer makeovers that unlock at a higher rating.
   - **(built)** First version, rules in `Source/LastStopMotel/Suites.h` and `Themes.h`, player guide in the main `README.md` under Themed suites. Cowboy ($1800, level 3, 4.3 stars), haunted ($3200, level 4, 4.4 stars) and UFO ($4800, level 4, 4.7 stars). Decided as a first answer: one of each; a suite takes the place of a room's kit for good but keeps its refurbishment; no refund, but it moves to another empty room for $150; the wing's rooms count. Every guest will pay $30, $40 or $60 more for the room and the top rate rises to match, while the lowest rate stays put, so no suite can become unsellable. Fans tip $15 to $25 and forgive a star like a kit's. The responsibility is comic: once in five stays the centrepiece plays up, and its fans hold back their tip until the owner presses E on it. In simulated runs a well-run motel builds all three between about day 11 and day 32, and later with a full crew. Not built: a housekeeper who dreads the haunted room, and quests or guests that only come for a suite.
3. **A roadside attraction.** A big, visible build such as the world's largest donut on the roof, mini golf or a pool slide. It draws in passing road traffic and shows from the road that the motel is on its way to fame.

   **(built as a first answer, not yet decided)** The World's Largest Donut stands on the lobby roof, bought at a sign board like the other building works: $2,400, level 3 and 4.0 stars. It brings one more walk-in a day, never more guests than rooms, so in practice it fills a room on slow days (a motel at 4.5 stars already fills up on ordinary ones). Because of that it also has a steady income: 4 to 10 day-trippers a day, more at a higher rating, each buy a $5 souvenir. It has no upkeep or responsibility yet. In a sixty-day check it brings in about $3,500, about one and a half times its price. A well-run motel saves for it for about four days. Mini golf is not built; the pool slide is part of the swimming pool below. All numbers are placeholder tuning.
4. **Big weekend events.** The motel hosts a wedding, a Bigfoot convention or a car show, and the player's staff run it alongside the player.
   - **(built as a first answer, not yet decided)** From day 10, level 3 and 4.0 stars, with two staff or the wing, an organiser leaves an offer on a board by the lobby about every two weeks, three days ahead. Saying no is free; saying yes costs $50 to $90 up front. The checklist is made of things the motel already does (clean rooms, nothing broken, supplies in, cans in the machine) plus three crates to set up in the lot, so staff help by doing their own jobs. It is judged as the night closes: a great day pays best and lets every guest hope to pay $5 more for three days, a poor one pays back less than it cost and gets a comic review, and nothing costs stars. A lot left empty is always a poor day, so an event accepted and ignored loses up to about $30. Events add to the day's guests and replace nobody. In a 140-day check 11 events done well add about $2,400 to $2,700, some 5 to 7% of what the motel earns. Staff have no event jobs of their own yet, and one event is one day long. Rules are in `Source/LastStopMotel/Events.h`; all numbers are placeholder tuning.
5. **Surprise undercover critics.** A critic can check in unannounced and cost the motel a star, so the rating stays at risk on the way up and the top stars are worth protecting.
   - **(built as a first answer, not yet decided)** From day 10, level 2 and 4.2 stars, one ordinary walk-in every 7 to 10 days is secretly a critic. The only tell is what they carry, on the guest card. They judge price, noise and unanswered calls like anyone, plus one star for things left broken and one for an empty drinks machine, and never anything the owner couldn't have known about or paid for. Their review fills two of the eight places in the rating, so the worst visit costs exactly one star at 5.0. A stay with nothing marked down adds $10 to every budget for three days. A motel under 4.2 is left alone, so there is no spiral. The reveal is at checkout and the column comes with that day's summary. Rules are in `Source/LastStopMotel/Critics.h`; all numbers are placeholder tuning.
6. **A guest hall of fame.** Signed photos of famous guests hung beside the lost and found case, a collection for the player to fill in.
   - **(built)** First version, rules in `Source/LastStopMotel/HallOfFame.h`, player guide in the main `README.md` under Guest hall of fame. Seven frames, one for each VIP, filled the first time that VIP leaves with their wish granted. Each photo adds $1 to what every guest hopes to pay. The bonus is tuning data.

These are direction for the later game, not part of the first playable version; build them only after the core loop, staff and star rating work.

## 7. The motel and surrounding world

### Initial property

The first playable property should be compact and legible:

- Reception / front office.
- Four guest rooms.
- Supply / utility room.
- Parking and guest arrival area.
- Basic outdoor circulation.

A small exterior area is useful for atmosphere and guest arrivals, but the prototype should not require a fully explorable town.

### Future property additions

Potential expansions include additional room wings, a laundry room, vending area, ice machine, breakfast area, swimming pool, landscaped courtyard, improved parking, and upgraded signage.

**(swimming pool built)** Rules in `Source/LastStopMotel/Pool.h`, player guide in the main `README.md` under Swimming pool. Bought in four stages for $13,500 in all, from level 3 to level 4, on the empty end of the lot past the event ground. Guests who swim forgive a noisy night or a missed call; it pays nothing. It needs skimming every few days or it closes, and it is the eighth thing on the road to five stars.

Each new facility should create a clear player-facing benefit and a corresponding operational responsibility. Do not add amenities merely as decorative checkboxes.

### Surrounding town

The motel exists in a larger fictional highway town. Nearby businesses, attractions, construction projects, seasonal events, road conditions, and local demand can later influence guest volume and guest types.

For the first playable version, the town may be represented by contextual scenery, simple event modifiers, or abstract demand sources. A drivable, fully simulated town is explicitly out of scope for the first prototype.

## 8. Guests

Guests are customers first, but should be presented as people rather than anonymous counters.

### Initial guest model

Start with a small set of guest archetypes, such as:

- **Road tripper:** short stay; values convenience and a fair price.
- **Business traveler:** values a clean, quiet, reliable room.
- **Budget traveler:** particularly price-sensitive; accepts basic facilities if the price is right.

These are gameplay profiles, not rigid stereotypes. They should be data-driven so additional types can be added without rewriting the guest system.

### Guest expectations

For the initial game, guest satisfaction can be based on a few legible factors:

- Is the assigned room clean and ready?
- Is the room in working order?
- Is the price reasonable for the room quality?
- Are advertised essentials available?
- Was the check-in / service interaction completed properly?

### Regulars with running jokes (decided)

The motel has recurring regular guests who come back again and again, each with a running joke. Examples: a trucker who always wants Room 104, or a man convinced the motel is haunted. Regulars give the motel its comedy and make guests feel like people rather than counters. Which regulars there are, how often they return and how their jokes pay off are open for design and tuning.

First version, built (rules in `Source/LastStopMotel/Regulars.h`, player guide in the main `README.md` under Regulars): three regulars, each with one wish that is the joke. Dale the trucker wants Room 104, Vern the ghost enthusiast wants a room he hasn't investigated, and Dot expects to pay no more than the price in her little book. A regular replaces the day's first walk-in, from day 6. A missed wish costs one star and the review says why. A five-star stay with the wish granted makes the regular fonder, so they hope to pay a little more, and a regular who is fond enough returns a day sooner. Each returns about every six days, so one is at the desk on roughly half the days. A wish can always be granted and a regular never stops coming, so the downside stays small, in line with the rule for staff quirks. Visit gaps, dollar amounts, the lines and the payoffs are tuning data. More regulars are still future work.

Deep guest simulation (full life schedules, relationships between guests, long personal storylines) is still a later possibility and must not delay the core business loop.

## 9. Employees and delegation

Employees are a major progression reward and an economic commitment.

### The staff ladder (decided)

Each hire takes one chore off the player's hands, in roughly the order those chores start to pile up:

1. **Housekeeper:** cleans and restocks guest rooms. This is the first hire.
2. **Front desk clerk:** checks guests in and out and answers guest calls, so the player can leave the lobby.
3. **Handyman:** handles repairs and inspections, such as a broken ice machine, a leaky tap or the sign's flickering letters.
4. **Stock runner:** keeps the supply shelf and the drinks machine full.
5. **Night auditor:** covers late check-ins and the odd guests who turn up at 3 AM.
6. **Manager:** runs the day for the player once there is a full crew. This is the point where the game becomes mainly about running the business.

**Stock runner (built as a first answer, not yet decided):** rules in `Source/LastStopMotel/StockRunner.h`, player guide in the main `README.md`. $30 a night, offered once the handyman is on staff (`FStockRunner::After`). The runner carries deliveries in, tops up the shelf, loads the drinks machine and orders one case when a supply is down to 4 units, by a rule the player can read and switch off. Automatic orders never use money kept for the night. The lowest room rate still counts only the housekeeper's wage: the runner is paid from the till at night or goes home. Quirk: jogs everywhere, with a harmless ten-second victory lap one day in six. The wage and every number are placeholder tuning.

**Night auditor (built as a first answer, not yet decided):** rules in `Source/LastStopMotel/NightDesk.h`, player guide in the main `README.md`. $25 a night, offered once the stock runner is on staff (`FNightDesk::After`). One night in three somebody odd turns up at 3 AM and takes a clean spare room for $40. Without an auditor the owner sleeps through three in four. The reward is the night log, twelve visitors to collect, and a gold thermos on the desk, not income: late guests pay back about half the wage. Quirk: a feeling about the coming night, against half price now and then for a good story. The auditor has no figure, only a lamp, a mug and a jacket. Every number is placeholder tuning.

### Staff quirks (decided)

Each staff member can have one quirk with an upside and a downside, for comedy. For example, a clerk who is great with guests but naps on slow days, or a handyman who fixes anything but always leaves something "improved."

Rule: quirks must be rare. They add comedy without getting in the way of the business gameplay, so a quirk's downside should never block the player or cost much. Exact frequencies are tuning work.

Wages, unlock points and hiring costs for each role are tuning work.

Handyman, first version (built; rules in `Source/LastStopMotel/Handyman.h`, player guide in the main `README.md` under Hiring a handyman): opens once a clerk is on staff and costs $30 a night. They walk to whatever breaks and mend it with the owner's own three steps and parts prices, using only cash the owner could spend. A tap waits for an occupied room or a dirty vanity, as it does for the owner. They do repairs only; inspections are still future work. The quirk's first answer is that about one repair in four, never the first, leaves a small prop on the thing they mended (a rubber duck, a tiny top hat), once per thing. It is only ever something to look at. A handyman the till can't pay in full goes home and is owed back pay, like the clerk, and the lowest room rate stays $70 with all three on staff. The wage, pace and odds are tuning data.

Blown lamp bulbs, first version (built; rules in `Source/LastStopMotel/Bulbs.h`, player guide in the main `README.md` under Blown lamp bulbs): a chore from an early branch, brought back to fit the game as it is now. Four guests who stay up late (Sam, Gus, Vern and the Ghost O'Clock crew) blow the bedside bulb about once a week between them. Decided as a first answer: it is neither a breakdown nor a room chore, so it never blocks cleaning, an inspection or a sale, doesn't use up one of the two breakdowns and doesn't spoil a weekend event. It stays the owner's own small job however many staff there are: drag the spare bulb up into the lamp, $4, or less when the till is short. Only an undercover critic minds a dark lamp, sharing the one star for things left broken, and only when it was dark the day before.

Employee systems should begin simply. A worker has a role, wage, shift or availability, and a set of tasks they can perform. The player assigns or enables duties; the game chooses eligible tasks from a small, understandable queue.

Employees should not be a requirement for the prototype's first complete loop. The first employee should be introduced only after the manual loop is enjoyable.

## 10. Economic model

The economy should be simple enough to understand and deep enough to create decisions.

### Core revenue

- Room-night payments.
- Later: optional amenities and additional services.

### Core costs

- Supplies and consumables.
- Repairs and replacement equipment.
- Utilities / property operating costs.
- Employee wages, once staff exist.
- Future: loans, taxes, insurance, and other detailed costs if they create meaningful choices.

### Core feedback

At a minimum, the player needs to understand:

- Current cash.
- Income earned.
- Expenses paid.
- Net result for the day.
- Upcoming bookings and near-term obligations.

Do not build a complex accounting simulator. Every cost and revenue source shown to the player should have a clear gameplay purpose.

## 11. Customization and upgrades

The motel should be physically customizable over time. Prioritize upgrades that visibly change the property and/or affect guest experience.

Examples:

- Beds, mattresses, linens, and pillows.
- Televisions and appliances.
- Bathroom fixtures and room supplies.
- Paint, flooring, lighting, curtains, and decor.
- Exterior paint, signs, landscaping, and parking.
- Shared amenities and new room capacity.

Upgrades can influence comfort, perceived quality, maintenance reliability, or operating cost. Avoid creating dozens of hidden stats before the player has a reason to care about them.

## 12. Scope boundaries

### Must prove early

- First-person movement and interaction feel good.
- Room preparation and turnover are satisfying rather than tedious.
- Guest arrival, assignment, stay, and checkout are understandable.
- Money is earned and spent in a legible way.
- A visible upgrade creates a sense of progress.
- The player has meaningful work to do without unnecessary friction.

### Later, after the core loop works

- Employee AI and task assignment.
- More room types and a larger motel property.
- More guest archetypes and more regulars with running jokes.
- Additional amenities and services.
- Nearby businesses and local events affecting demand.
- More nuanced pricing, reputation, and market conditions.
- Property expansion within the one motel (new rooms, wings and amenities).

### Explicit non-goals for the first playable version

- A fully explorable open-world town.
- Driving simulation or a vehicle ownership system.
- Multiple motel properties (ruled out for the whole game, not only the first version).
- Deep life simulation for every guest.
- Complex social relationships or narrative campaigns.
- Realistic hotel-industry accounting.
- Multiplayer or online services.
- Procedural generation of the motel or town.
- Advanced construction tools or unlimited freeform building.
- Large-scale staff simulation or dozens of job roles.

## 13. Success criteria

The concept is succeeding when:

1. The player understands the immediate task and why it matters.
2. Physical tasks are enjoyable enough to repeat, with useful variation and feedback.
3. A clean, ready room has clear value because it can be sold to a guest.
4. Guests create operational demand rather than behaving like passive timers.
5. Earnings lead to decisions the player cares about.
6. The first upgrade is visible and satisfying.
7. Hiring staff feels like meaningful progress rather than a menu unlock.
8. The player still has interesting choices after routine work is delegated.

## 14. Design risks and mitigations

| Risk | Mitigation |
|---|---|
| Cleaning becomes repetitive busywork | Keep room turnover compact; use a few satisfying interactions; vary room conditions and supply needs. |
| Management becomes spreadsheet-heavy | Present only actionable information; keep key numbers visible and explain changes. |
| Automation removes the fun | Preserve hands-on options and introduce higher-level responsibilities as routine work is delegated. |
| Simulation scope expands too early | Use the milestone plan; defer town simulation and complex guests; keep the game to one motel. |
| Economy becomes arbitrary | Tie each income or expense to a visible action, service, or operating responsibility. |
| First-person interaction feels clumsy | Prototype movement, targeting, prompts, and interaction feedback before building large content sets. |

## 15. Guiding rule

**Build the smallest version that feels like owning and operating a motel. Then expand the simulation around the parts that are already fun.**
