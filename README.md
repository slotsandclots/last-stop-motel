# Last Stop Motel | Reception and housekeeping

Double-click **Play Demo.cmd** in this folder. The game opens in a window using Unreal Engine 5.9.0 installed on this PC. Give it a moment to start.

Walk with **W A S D** and look with the **mouse**. Aim the dot at an object and press **E** to work up close. Hold the **left mouse button** and drag to do the work. **Right-click** or press **E** to step back. **Esc** pauses or resumes. To quit the game, press **Esc** and then **Q**.

## The opening

A new motel starts with a cinematic of about 48 seconds: your pickup pulls in at sunrise, you look over the wreck you bought, and a time-lapse fixes it up into the motel you start with. Press **E** or click to skip it. To see it again, press **Esc** and then **O**. It doesn't play when you carry on from a save.

It is made in code, with no video or sound files, so it always shows the motel as the game draws it. `OpeningPlan.h` holds the timing: shots, camera moves, captions and the order things get fixed. `Opening.cpp` builds the pickup, the new owner and the run-down pieces, and takes them away at the end. `OpeningSound.h` makes the sound, which follows the **M** volume setting.

## Your first shift

1. Go into the reception lobby and press **E** on the guest or the counter. You can also walk around either end of the counter and serve guests from behind it. You'll get the master key. Click Room 103, the first ready room, and confirm its $75 rate. The guest walks to the room. Room 104 already has a guest.
2. At the supply shelf on the lobby's left wall, click **Fill bag**, then right-click to step back. Open Room 101 or 102. The yellow switches beside the doors work from both sides.
3. Work in any order. Skip anything already marked done. An orange ring marks where to start a drag and a green ring shows the destination.
   - **Bed** — pull the used covers down. Release, then pull the fresh sheet up.
   - **Bin by the TV** — click each item to toss it or drag it onto the bin. Click the bin or pull up to lift out the liner.
   - **Vanity** — hold the left button and move the cloth across each dirty spot on the mirror and counter. A stationary cloth has no effect.
   - **Towels and soap** — move each item from the tray to the corresponding spot on the wall shelf.
4. Face the exit from inside the room and use the clipboard next to the door. The room becomes ready only after it passes inspection.
5. Return to the desk to sell ready rooms. Each guest says what they hope to pay and some want quiet. Rooms 103 and 104 are farther from the office. You set each room's rate (see Room rates and reviews).
6. Choose **Next morning** and confirm when you're ready. Each stay lasts one night. Ending the night costs $20 for power and water. The desk then shows the day's summary: opening cash, room payments, supplies ordered, running costs, the day's profit or loss, closing cash and the bills you are about to collect. Guests pay at checkout, so a night's rooms show up in the next day's summary. Click **Start day** and collect each bill at reception. After a guest walks away, press **E** again for the next guest. Room payments go into your cash, shown at the top of the screen. You start with $150.
7. A checkout leaves a room dirty. Some travelers leave less mess. Follow the room checklist, inspect, then offer that room to another guest. Cleaning progress and stock carry over between days, and the game saves every night (see Saving).

## Room rates and reviews

Each room starts at its usual rate: $65, $70, $75 and $80 for Rooms 101 to 104. At the desk, click **-** or **+** beside a room's price to change it by $5, up to $120 a night ($10 more for a refurbished room, and $30 to $60 more for a themed suite). The lowest rate is $55, or $70 while a housekeeper is on the books: enough for one room to pay a night's power, the wages and its own supplies, so a motel selling one cheap room a night never runs out of money to restock. Every guest will take a room at its lowest rate. A guest already in the room keeps the rate they agreed to; the new rate is for the next guest.

The guest at the counter shows what they hope to pay. When you click a room, the line under the room list tells you how it will go:

- **At or under their budget:** a happy guest.
- **Over their budget:** they take the room but lose a star for every $10 (or part of it) over, and the desk says how many.
- **More than $20 over:** they won't take it at that rate. Match them, lower the rate or pick another room.
- **A quiet guest in Room 101 or 102:** one star off for noise, unless the room is refurbished.
- **A guest call nobody answered:** one star off (see Guest calls).
- **A room whose theme the guest loves:** a tip, and one star for noise or an unanswered call is forgiven (see Room themes and Themed suites).

Guests pay and leave their stars at checkout. The notice says why any stars were lost, for example *Wanted a quiet room, $15 over budget* or *Never got a wake-up call*, and **Tab** shows the last review.

The **motel rating** is the average of the last 8 reviews (a new motel counts as 4.0 until it has 8). An undercover critic's review counts as two of the eight (see Undercover critics). It shows at the top of the desk screen and in the day summary, and it decides two things:

- **How many guests walk in each day:** 4 from 3.8 stars, 3 from 3.0, 2 from 2.2, otherwise 1 (up to 6 once the wing is open: see The closed wing). The morning road report can add or take away one (see Morning road report). Once today's guests are in, the desk says *No more guests today* and you can close the night.
- **What they'll pay:** each tenth of a star above 4.0 adds $1 to every guest's budget, and each tenth below takes $1 off. A 5.0 motel's guests pay $10 more.

**Match** saves you setting a rate for every guest. Click a room, and if its rate isn't already the best for the guest at the counter, a second button appears beside **Check in**, for example **Match $75**. One press checks them in at the highest $5 step they'll pay without losing you a star for the price, for this stay only. The room's own rate stays where you set it. It earns exactly what the most careful owner would with **-** and **+**, and it keeps to Dot's book and Marge Pettibone's prize money. If even the lowest rate is over their budget, the button says **Lowest** and offers that.

So a higher price earns more tonight but can cost stars, guests and budgets tomorrow. Rates, today's guest count and every review are kept in your save.

## Morning road report

Every morning the lobby radio has a road report, and from day 4 on it can change the day. It is the last box on the day's summary, under **Start day**: the headline, then what it means for you, in gold when it changes the day. On those days, while a guest is waiting for a room, the desk shows the report's name beside the guest count and its effect on the line below. The effect goes by your rating, so it can change once the morning's reviews are in.

A report can do up to three things:

- **One guest more or fewer.** A detour or a long weekend brings one more walk-in than your rating would, unless every room you have is already spoken for. Cows on the highway cost you one, though the guests who get past pay $5 more. You never get more guests than you have rooms, and never fewer than one.
- **Change who comes first.** Some news sends guests who want quiet to the front of the line (the Stapler Expo, a rare bird sighting). Other news sends easygoing guests first (a long weekend, a rubber duck spill). Quiet guests hope to pay more and leave less mess. Easygoing guests pay less, leave a full clean and buy ice if you have the machine. The news never sends more quiet guests than you have quiet rooms: two for Rooms 103 and 104, one more for each of Rooms 101 and 102 you refurbish, and two more for Rooms 105 and 106 once the wing is open. The rest of that day's guests are easygoing, so a quiet-guest day costs no stars as long as the quiet guests get the quiet rooms.
- **Move budgets by $5.** Expense accounts at the Stapler Expo add $5 to what every guest hopes to pay. A jump in gas prices takes up to $5 off, but never takes a budget below the lowest rate of your cheapest room, so that room never costs a star because of the news. The guest's card always shows the budget for today.

There are ten stories. The first three mornings are always ordinary. From day 4, every ten days each story runs once, in a different order each time, and the same story never runs two mornings in a row. Three of the ten change nothing, and only one costs a guest. The report goes by the day number, so loading a save gives the same news.

## Motel levels

Every star in every review also counts toward the motel's **level**. Unlike the rating, the count never goes down: a bad week slows the climb but can't undo it. Money can't buy a level; only reviews can, and a five-star stay counts five times as much as a one-star stay.

| Level | Review stars needed | Who starts stopping by |
|---|---|---|
| 1. Roadside stop | 0 | The first six travelers |
| 2. Worth the detour | 60 | Birdwatchers: Opal Finch hopes to pay about $90 and calls for a wake-up call. The parking lot can be repaved (see Fixing up the place) and the closed wing can open (see The closed wing). The breakfast counter is for sale (see Breakfast) |
| 3. Local favorite | 200 | Touring musicians: Gus Novak hopes to pay about $95, leaves a full mess and calls for towels. A neon sign and the World's Largest Donut can go up (see Fixing up the place). The cowboy suite is for sale (see Themed suites) |
| 4. Talk of the highway | 450 | Antique pickers: Lena Marsh hopes to pay about $105 and spends up to $5 an item at the drinks machine. The haunted and UFO suites are for sale (see Themed suites) |

Each new guest joins the others in turn at the desk and hopes to pay more than the first six, so you can raise a room's rate for them without losing stars. None of them asks for a quiet room. With four happy guests a day, level 2 comes in about four days, level 3 in about twelve and level 4 in about twenty-five. A notice tells you when the motel reaches a level, and **Tab** shows the level and how many stars the next one needs, under the room list. The level comes from your saved reviews, so it is kept in your save.

## Five stars

The motel's long-term goal is to become famous, and that is the game's ending. It happens the first time both of these are true once the morning's last bill is in:

- **The rating is 5.0:** every one of the last 8 reviews gave five stars.
- **The motel is built up:** all eight things on the **road to five stars** are done.

| On the road | What it takes |
|---|---|
| **Level 4** | Talk of the highway, 450 review stars |
| **The closed wing** | Rooms 105 and 106 are open |
| **The giant donut** | it is bought and standing |
| **Themed suites** | two of the three, whichever you like |
| **Signed VIP photos** | five of the seven |
| **Weekend events** | three that went fine or better, of any kind |
| **Gold star rooms** | all six (see Gold star rooms) |
| **The swimming pool** | all four stages finished (see Swimming pool) |

Do them in any order. Once one is done it stays done, and nothing you choose can rule one out: a VIP who left unhappy comes back, and an event that went badly is followed by another offer. A bad review in the last 8 only delays the ending. Keep going and it drops out of the count. The last thing on the list can also finish the climb the moment you buy it, if the rating is 5.0 just then.

**Tab** shows the **road to five stars** under the day's panel at the top right: how many of the eight are done, how many of the last 8 reviews gave five stars and what is costing the most of them (rates over budget, quiet guests by the office, unanswered calls, special wishes missed, or things a critic found broken or empty). Below that is the list itself, each line with a tick or the one thing it needs next. The list makes way while you stand in a room that needs cleaning. A notice says when a line gets its tick.

A motel that was already famous in an older save stays famous, with or without a pool. A save from before this list counts every weekend event you have already held as one that went well.

On the day, fireworks and confetti go up over the sign and the lot, the bulbs on the sign chase, and a **FIVE STARS** banner goes up on top of the roadside sign, with five gold stars over the lobby door. A card tells the story of your run: the day, guests and five-star reviews, money taken and spent, purchases, gold star rooms, level, how the regulars feel, and things found, with a row of ticks for the road. If you are in the middle of a chore or at the desk, the card waits until you step back. If you save and quit before closing it, it comes back when you load. Press **E** to close it; the fireworks go on for another 30 seconds, so step outside.

Then keep running the motel for as long as you like. The banner and the stars stay up, even if the rating drops. It happens once per save, and the day is kept in your save.

## The closed wing

Past the drinks corner, at the far end of the building, stand Rooms **105** and **106** with boards across their doors and windows. They are the motel's first big purchase.

- **What it needs:** motel level 2 and a rating of 4.0 stars or better. Money alone can't open it. The card on each boarded door says so, and aiming at a door names the one thing still missing: the level, the rating or the cash. The notice for a new level also tells you what it lets you buy.
- **What it costs:** $1,200, once. Like other purchases it leaves tonight's power, water and wages in the till. If no guest is staying it also leaves $48, a case of each product, so you can always clean a room and sell it.
- **How to buy it:** press **E** on either boarded door. The first press names the price; press **E** again within 8 seconds to pay. A quick double tap doesn't pay. Once you have earned the wing and can afford it, the objective line mentions it whenever the day's work is done.
- **What you get:** the boards come down and both rooms join the desk, the room list and the housekeeper's rounds. They have stood empty for years, so each needs a full clean and an inspection before its first guest. They are at the quiet end, and their usual rates are $85 and $90.
- **More guests:** with the wing open, a motel rated 3.8 or better gets one more walk-in a day, and 4.4 or better gets two more, so a well-run motel can fill all six rooms.

The wing's rooms can't be refurbished yet, and the Rooms page says so once the wing is open. They can take a room theme: the Themes page offers all six rooms then. The open wing, its guests and its rates are kept in your save.

Everything else at the motel treats Rooms 105 and 106 like the first four once they are open: the housekeeper cleans them, the clerk sells them and collects their bills, regulars can stay in them (only 104 is Dale's room, and Vern has two more rooms to investigate), the road report counts them as quiet rooms, and their taps can start to drip.

## Fixing up the place

Three sandwich boards stand out on the property, each where a building work will happen. Like the wing, each work needs a motel level and a rating as well as the money, and is bought once.

| Work | Where its board stands | Needs | Price | What it does |
|---|---|---|---|---|
| Repaved parking lot | By the wheel stops in front of Room 102 | Level 2 and 3.5 stars | $250 | Fresh asphalt and bright stall lines cover the cracks and oil. Guests arrive in a better mood: each hopes to pay $5 more. Raise your room rates at the desk to collect it |
| Neon sign | Under the LAST STOP MOTEL sign by the drive | Level 3, 4.3 stars and the drinks machine | $350 | Pink neon round the sign, seen from the highway. Each night, drivers pull in for cold cans from the drinks machine and drive on |
| World's Largest Donut | In front of the lobby windows, between the roadside sign and Room 101 | Level 3 and 4.0 stars | $2,400 | A four-metre pink donut with sprinkles stands on the lobby roof. It fills a room on slow days, and day-trippers buy souvenirs every day |

Aim at a board to see the one thing still missing (the level, the rating, the drinks machine or the cash), and press **E** to buy: the first press names the price, and a second within 8 seconds pays. A quick double tap doesn't pay. Like the wing, a work leaves tonight's power, water and wages in the till, and $48 more if no guest is staying. Once it is paid for, the board goes and the work shows. The notice for a new level tells you when a work can be bought.

**The lot** changes what guests hope to pay, which the desk shows for the guest at the counter. It earns nothing until you ask for it: a room priced as before sells as before. A guest already checked in keeps the rate they agreed to.

**The neon sign** brings night drivers, not guests: nobody new comes to the desk. How many stop depends on your rating: 2 below 3.8 stars, 3 from 3.8, 4 from 4.4 and 5 from 4.8. Each wants 2 cans and pays up to $3 a can, so above $3 they all drive on. They buy after your guests, from what is left, and what they can't get counts as sales lost to an empty machine. Up to ten more cans a night means the machine needs a case most days. The Machines page counts the drivers in what a price would sell, and says the next morning how many cans they bought. On a night the roadside sign is flickering or the drinks machine is out of order (see the section on things that break), no drivers stop until it is mended.

**The World's Largest Donut** is the motel's biggest building work, and you can see it from the road. Once you have earned it and can afford it, the objective line mentions it whenever the day's work is done, unless the closed wing is still waiting for you to buy it: then the wing is mentioned first. It does two things:

- **One more guest a day**, on top of what your rating, the road report and a flickering sign leave, but never more guests than you have rooms. A motel that would have filled every room anyway gets nobody extra, so the donut earns its keep on slow days: when cows are on the highway, when the roadside sign is dead or when your rating has slipped. On a morning it brings someone, the day summary says so beside the guest count.
- **Souvenirs.** Day-trippers pull over for a photo whether you have a room or not, and each buys one souvenir for $5: 4 of them below 3.8 stars, 6 from 3.8, 8 from 4.4 and 10 from 4.8. That is $20 to $50 a day with nothing to restock. The money goes in the till when you close the night, before the bills are paid, and the day summary shows it as **Donut souvenirs**. A dead roadside sign doesn't put them off: nobody misses a donut that size.

If your rating drops after you buy it, the donut stays up.

All three works are kept in your save.

## Inventory

Press **Tab** while walking to see supply counts, the chores left in each room, guests, bills and your most recent checkout rating. The bag holds two of each product, or four once you buy the cleaning cart. One unit is used only when its job is finished. Taking out the trash costs nothing. You can leave a job and come back without losing completed steps.

The **to-do line** at the top right says what to do next. Once the day's work is done, staff or no staff, it says **Advance to morning** and the big thing you're saving for, with how much more it takes. That is the breakfast counter, the closed wing, the building works, a themed suite, a gold star room or the pool's next stage: one you have earned and can pay for, or else the cheapest you have earned. Before you have earned any, it is a machine for the drinks corner, and then the level and rating the first big one needs. Once everything is bought, it names what the road to five stars still asks for. When something else needs you that evening, such as a VIP who wants cans, it says that instead.

In a quiet moment while your staff have everything in hand, it says who is busy with what, and then the next person to hire, or a big thing you can already pay for. With everyone hired it is the same goal as at the day's end. A long line takes two rows.

The lines at the **bottom left** say what is going on: the desk, deliveries, each of your staff and any box you're carrying, one slim line each. A line turns gold, with a bar beside it, when it needs you.

**Fill bag** takes only what you need from shelves, then cartons. Click a product to pack one unit or click a bag row to put one back. Click a carton to unpack as much as fits. You can also drag between cartons, shelves and your bag. Each shelf holds four units.

## Ordering supplies

Supplies cost money. Walk behind the front desk and press **E** on the computer to open the Roadside Supply Co. website. Use **+** and **-** to fill your cart: sheets are $20, cleaner $12 and towels + soap $16, each a case of four. Then click **Place order**. You pay right away. While a guest is staying, the store keeps $20 back for the night's power and water, plus the housekeeper's wage once you hire one, and the top of the page shows how much you can spend. About a minute later the boxes arrive outside the lobby, to the left of the entrance, and a notice tells you so. Press **E** on a box to pick it up, carry it to the supply shelf and press **E** again to slot it in as that product's carton. A carton must be empty before a new box can go in. **Right-click** puts a box down anywhere outside the guest rooms. You can have up to four boxes of each product waiting or on the way at once.

## Upgrades

The computer's website has a **Tools** tab. Click it to see three things you can buy once with the money you earn. Each one works as soon as you pay and is kept in your save.

- **Microfiber cloth ($40)** wipes a wider path, so a vanity is clean in about half the strokes. In the close-up you'll see a larger blue cloth and a wider ring around the pointer.
- **Cleaning cart ($120)** parks beside the supply shelf. Your bag then holds four of each product instead of two, enough for four rooms. **Fill bag** packs up to four.
- **Express shipping ($60)** brings supply boxes to the lobby entrance in about 20 seconds instead of a minute.

Click **Buy** next to an upgrade. Upgrades keep the night's $20 for power and water in the till, and any wages. While nobody is staying they also keep **$48**, enough for a case of each supply, so you can always clean a room and sell it. The top of the page shows what that leaves you to spend, and a line below says so when the $48 is being kept. Check a guest in and it is yours again. The same goes for everything else you buy except the supplies themselves: refurbishing, themes, machines, cans, repair parts and the big projects. The button turns to **Owned** and you can't be charged twice. The **Supplies** tab takes you back to ordering. Upgrade purchases show as their own line, **Tools and upgrades**, in the day's summary at the desk.

## Lost and found

Guests sometimes leave something behind. When a guest checks out, there's about a 2 in 5 chance that one item is hidden in their room: **under the pillow**, **in the waste bin** or **behind the TV**. You turn it up by changing the bed, clearing the bin, or at the final inspection by the door. The housekeeper turns things up the same way. A card at the top of the screen shows what you found and how rare it is. The last guest in Room 101 left something under the pillow, so your first bed change shows you how it works.

There are 12 things to find in four kinds, from common (a coffee can of loose change, a paperback) to uncommon (a brass harmonica, a wind-up tin rocket), rare (an engraved pocket watch, an unreleased demo tape) and one of a kind.

Everything you find goes into the **lost and found case** in the lobby, against the wall to the right of the entrance as you walk in. Press **E** on it to open it.

- **In the box:** for three nights, the guest may call back for it. When they do, you send it back, they tip you and their stay gets one more star. A notice tells you who called when you step away from the desk.
- **Unclaimed:** after three nights nobody has called, so it's yours. Click **Display** to put it in the case, or **Sell** for the price shown.
- **Display case:** the case has one spot for each of the 12 things, so the board on the right shows which ones you still haven't found. Items on display also show on the case's shelves in the lobby. **Sell** under a spot sells that item and leaves a gap. If you already have one on display, a second one can only be sold.

Tips and sales go into your cash. The day summary shows them as **Lost and found** on its last line, and they're counted in the day's profit. Finds are kept in your save.

## Sound

The motel has sound. On the pause screen (**Esc**), press **M** to step it through off, low, medium and high. It starts at medium. The game remembers your choice, and saving, loading or starting over doesn't change it. If the PC has no speakers or headphones, the game plays as usual without sound.

What to listen for:

- **The desk bell** rings when someone new is at the counter. A VIP gets a short horn call instead.
- **The phone** rings at the front desk when a guest calls from their room. You can hear it from the far rooms.
- **The till** rings when a bill is paid. Then a guest who left five stars goes out on three rising notes, and one who left three stars or fewer on a low droop. An undercover critic has a tune of their own.
- **Cleaning** answers your hands: the cloth, the sheets, the litter, the towels. Two notes mean a chore is done, and three mean a room passed inspection, whether you or the housekeeper did it. A new lamp bulb clicks on first.
- **On the desk computer**, two quick rising notes mean you paid or hired, and two falling ones mean no: not enough cash, already owned or a limit reached.
- **Two low, level notes** after a chore mean you're down to the last one of something in the whole motel, counting your bag, the shelf and the carton, with no box on the way. The housekeeper running out sounds the same.
- **A springy clatter** goes with the notice about something that broke overnight. Each go with the toolbox is a tap, and three rising notes mean it is mended.
- **News** has a soft chime. A new motel level gets a longer run of notes, and the five-star ending has a fanfare and fireworks.

Footsteps, doors and boxes make their own sounds, and the staff and guests can be heard walking when they are close. Behind it all are the highway, a breeze and a couple of crickets, all quieter indoors, and an old radio in the lobby.

**Guests talk.** Open the desk and whoever is at the counter says what their card shows, once. Regulars and VIPs have a last word as they leave. The owner speaks twice in the opening. Voices follow the same volume setting, and only one person speaks at a time. Buck the Jackalope never says a thing.

Everything except the voices is made by the game itself while it runs. The voices are recordings in Content/Voices, made with a free AI voice model; Tools/Voices/README.md says how, and covers the licence.

## Debug menu

Press **F8** while playing to open the debug menu, and **F8** or **Esc** to close it. It changes the game's numbers while the game runs, and every change works at once.

- Move the pointer with the mouse and click **-** or **+**, or hold them to go faster. The arrow keys do the same. **Tab** turns the page, the wheel scrolls, and **Backspace** puts the picked number back to usual.
- You can still walk with **W A S D**. Hold the **right mouse button** to look around, so you can watch the light change as you set it.
- A changed number turns green and gets a **reset** button. The line at the bottom says its usual value and how far it goes.

The pages are **Money** (every price, the night's costs and tips), **Guests** (how many come, what they pay, the review stars for each level, VIPs and critics), **Ending** (what the five-star ending asks for), **Events**, **Staff** (wages, speeds and the clerk's naps), **Repairs**, **Feel** (walking, reach, mouse, field of view, waiting times), **Look** (sun, sky, haze, lights and glow) and **Sound** (the loudness of each sound, which plays as you change it).

**Shortcuts** saves waiting: add cash, skip to the next morning, ready every room, fill the shelves, deliver now, add reviews, bring a VIP, offer an event, break or mend things, own everything, see the ending or the opening, and run the game faster.

- Changed numbers are kept in `Saved/DebugTuning.txt`, apart from the motel's save, so they are still there next time. **Put every number back to usual** on the Shortcuts page undoes them all. Deleting the file does the same.
- The first shortcut that changes the motel keeps a copy of it first. **Go back to before I used shortcuts**, pressed twice, brings that copy back and saves it, so anything played since then is lost.
- If you make the ending easier, it starts with the next bill or big purchase.
- Moving the review stars for a level never takes away anything the motel already owns.
- To make a number you like permanent, send the file along, or change the number where it is defined in the code.

## Saving

The motel saves itself every time you close a night at the desk. When you start the game again it carries on from that save, and a notice says which day it is.

On the pause screen (**Esc**):
- **S** saves right now.
- **L**, pressed twice, goes back to the last save. Anything you did since then is lost.
- **N**, pressed twice, deletes the save and starts a new motel from day 01.
- **M** changes the sound volume (see Sound). It is kept apart from the motel's save.
- **O** plays the opening again, then hands the motel back as it was.

A save keeps the day, cash and every ledger entry, the guests and their rooms, each room's remaining chores, any lamp with a blown bulb, your bag, the shelf and cartons, boxes waiting or on the way, your upgrades, the closed wing and building works once bought, the day the motel became famous, which rooms have a gold star, how many weekend events went well, how far the swimming pool has got, what floats in it and who swam, each room's theme or suite and whether its centrepiece is playing up, which VIPs have stayed and their signed photos, a weekend event on offer or booked and what is set up for it, the breakfast counter with its sign, the patterns you have seen and who has had breakfast this morning, the housekeeper, the clerk, the handyman, the stock runner with their order switch and the night auditor, the night log with every entry and the switch that keeps a room for 3 AM, anything the handyman has "improved", and the ice and drinks machines with their stock and price. Anything in motion starts fresh: guests are already in their rooms, the housekeeper and the runner start from the lobby and the handyman from the drinks corner, and a chore or a breakfast you were halfway through has to be done again. A box you or the runner were carrying goes back where it was picked up. After **L** you stand at the lobby entrance.

The demo uses simple guest models and fixed walking routes. Guests appear at the counter for arrival and checkout. There is no overnight simulation inside the rooms.

## Guest calls

Some guests call the desk once, a little while after they reach their room. A notice tells you who called and the objective line points the way.

- **Extra towels:** take a towel set in your bag to the guest's door and press **E** on it.
- **A wake-up call:** open the reception desk and click the guest's room in the list.

Your first guest may ask for towels before you've packed your bag. That's fine: the call waits until the night ends, so you can fill your bag at the shelf first. A towel set handed over is one fewer for cleaning, so pack an extra one if you can.

An answered call adds an $8 tip to the guest's bill next morning. A call still unanswered when you end the night costs a star at checkout. Guests who haven't called by the end of the night won't call. The DESK line, the reception list and the **Tab** room list all show who is waiting.

## Regulars

Three guests keep coming back. They turn up one at a time: Dale on day 6, Vern on day 8 and Dot on day 10. A regular takes the place of the day's first walk-in, and a notice that morning says who is in the lot and what they want. The guest card at the desk says **REGULAR**, which visit this is and how they feel about the place. Each one has a single wish. Click any room without a guest in it, clean or not, and the line under the room list tells you how it sits with that wish before you check them in.

- **Dale Pruitt, long-haul trucker,** always wants **Room 104**, where he can see his truck from the bed.
- **Vern Whitlow** is sure the motel is haunted. He wants **a room he hasn't investigated yet**, and once he has started, his morning notice lists the rooms still to do. Once he has been through every open room (four, or six with the wing) he gives his verdict and starts again. Rooms 105 and 106 are new ground for Vern, and they are not Dale's room.
- **Dot Kowalski, retired bookkeeper,** writes what she pays in her little book and expects to pay **no more than last time**. A room at the lowest rate the desk allows is always fine by her, and the desk says so.

Regulars remember how you treated them:

- **Wish granted and five stars:** they grow fonder, up to three steps. Each step adds $3 to what they hope to pay.
- **Wish missed:** one star off, and the review says why, for example *Wanted Room 104*. They become one step less fond (down to two steps below neutral, $3 less each) and bring it up next time. Nothing else changes how fond they are.
- **How often:** a regular checks in again 6 days after their last check-in, 5 days once they are two steps fond, and 8 days while they are sore. With all three, a regular is at the desk on roughly half the days.
- A wish can always be granted: clean the room they want, or take the rate down. If you have a housekeeper, the room a regular needs is the next one they start. A regular never stops coming, however the last visit went.

Each regular says something at the counter in the morning and something more on the way out, and their jokes move on from visit to visit. The parting line shows as a notice once you step back from the desk. Grant Dale's or Dot's wish three times, or let Vern finish every room, and the joke pays off. What each regular remembers is kept in your save. A save from before regulars carries on normally. If it is already past day 10, the three arrive on three mornings in a row.

## VIP guests

Once the motel has made a name for itself, strange and notable people start to turn up. They don't come for luxury. They come because the place is charming and odd, or because nobody would look for them here. Each one has a single odd request and leaves a big tip if you see to it.

| VIP | Who they are | What they want | Tip |
| --- | --- | --- | --- |
| Rusty Dial | regional radio DJ | a wake-up call | $25 |
| Marge Pettibone | county fair pie champion | a room at $70 or less | $30 |
| Buck the Jackalope | minor league mascot, in costume | extra towels | $25 |
| The Gravel Saints | one-hit wonders on a comeback tour | 6 or more in a working drinks machine when the night ends | $60 |
| Pip Larkin | travel vlogger | a room with any theme or suite | $45 |
| Ghost O'Clock | ghost-hunting TV crew | a quiet room: 103 and up, or any refurbished room | $50 |
| Lorenzo Dashwell | film star, definitely called Norman | the farthest room: 104, or 106 once the wing is open | $80 |

- **When they come:** the first three (locally famous) need 3.0 stars and motel level 2. The next three (quirky famous) need 4.0 stars and level 3. Lorenzo needs 4.7 stars and level 4. Nobody famous comes before day 7. After that there's a VIP every 3 to 5 days, as long as someone who hasn't stayed lately is ready to come.
- **Whose place they take:** a VIP takes the place of one ordinary walk-in. A regular still goes first, and the VIP is next. On a day too slow to leave an ordinary walk-in as well, no VIP comes.
- **What they want:** a notice in the morning says who is in the lot. At the desk their card says **VIP**, and the line under the room list gives the wish and the tip. Click a room to see whether it suits them. Rusty and Buck ask at the counter, so you can book the call or hand over the towels as soon as they're in.
- **Wish granted:** the tip is added to their bill, and they have something to say on the way out. They won't be back for about 40 days.
- **Wish missed:** one star off and no big tip, and the review says why. They give the place another chance after about 12 days.
- **It can always be done:** a VIP only comes when the motel can grant the wish that day. Pip waits until a room has a theme, and the Gravel Saints until you have a working drinks machine. A room at the lowest rate the desk allows is always fine by Marge.
- **With staff:** your clerk only gives a VIP a room that suits them, and otherwise leaves them for you. Your housekeeper gets a suitable room ready next, after a regular's. Towels and the drinks machine are still up to you.

A VIP nobody checks in waits in the lot, day after day, until you check them in, or drives on if the motel can't suit them that day. Your save remembers who has stayed and who is waiting.

## Guest hall of fame

The wall beside the lost and found case has seven frames, one for each VIP. A VIP who checks out with their wish granted leaves a **signed photo** in theirs, the first time only. Until then the frame is an empty outline.

- Press **E** on the wall to see the list: who signed, on which day and what they wrote. An empty frame tells you the star rating and motel level its guest is waiting for, but not who it is.
- Guests love the wall. Each photo adds $1 to what every guest hopes to pay, so a full wall is worth $7 a guest. Raise your room rates to collect it.

Photos are kept in your save, and nothing takes one down. If a VIP left happy before the motel had this wall, their photo is already up.

## Weekend events

Once the motel has a name, people ask to hold things in its parking lot. The teal **EVENTS** board stands outside the lobby, between the roadside sign and the lobby windows. Until organisers have heard of you, aim at it to see what is missing: **level 3**, a **4.0 rating**, and **two staff on the books or the closed wing open**. Nobody asks before day 10.

About every two weeks an organiser leaves an offer on the board, **three days ahead**. A notice says so in the morning. Aim at the board for their note, the price, the checklist and what a great day pays, then press **E** on **YES** or **NO THANKS**, and once more to confirm. Saying no is free. An offer stays up for two days. The money up front is only taken from cash you can spend, never from what is kept back for the night.

| Event | Up front | Pays: shambles / fine / great | What it wants |
| --- | --- | --- | --- |
| A wedding (Hattie Blum) | $90 | $70 / $220 / $240 and $60 in tips | Every room clean, no guest call left ringing, nothing broken, 2 sheets and 2 towel sets in the lobby, the flower arch, chairs and cake table set up |
| Tri-County Bigfoot Convention (Wendell Crisp) | $50 | $20 / $110 / $130 and $15 in tips | 2 clean rooms, 12 cans in a working drinks machine, 4 cleaner, the photo cut-out, evidence table and blurry photo set up |
| Chrome and Pie Car Show (Loretta Spokes) | $80 | $25 / $140 / $160, and visitors | 3 clean rooms, nothing broken, 3 cleaner, the winners' steps, rope line and pie stand set up |

- **Getting ready:** the checklist is on **Tab**, and the objective line says what is next when the rooms and desk are done. A clean room counts whether or not a guest is in it. Supplies count on the shelf or in their cartons, and aren't used up. A dripping tap in a guest's room doesn't count against you.
- **Setting up:** once you say yes, three crates wait out in the lot. Press **E** at each one, on any day up to the event.
- **With staff:** your housekeeper, clerk, handyman and stock runner help by doing their own jobs. The crates are yours.
- **On the day:** the lot is dressed with bunting and a banner, and a wedding tent, two small tents and three cardboard Bigfoots, or four polished cars. Your usual guests, regulars and VIPs still come. It is all gone the next morning.
- **How it went:** the event is judged when you close that night, by what is done at that moment. Everything done is **A great day**, one thing missing is **It went fine**, and more is **A bit of a shambles**. Each crate you leave shut counts as one thing missing, so opening one of the three isn't enough. The convention doesn't mind one missing thing, as long as it isn't a crate. If nothing at all is set up in the lot, it is a shambles however tidy the rest is. The day summary shows the result, what was paid and what someone said about it.
- **After a great day** every guest hopes to pay **$5 more** for three days. **Tab** shows it, with the last day it counts.
- **A shambles** pays back less than the money up front, so saying yes and doing nothing for it always loses you a little, between $6 and $31. It gets a funny review, never costs stars, and they will ask again.

**The convention** needs a drinks machine. It buys up to 12 cans at your price, if that is $3 or less, but only the ones tonight's guests and the neon sign's drivers don't want. A full machine and no neon sign usually means all 12. With the sign up it is more like 5 to 11 with four rooms full, and 1 to 7 with six. The next day a heap of cans is left at each thing you set up, three at most. Clear each with **E** for a **$5** deposit. They are gone the day after. **The car show** needs the repaved parking lot. Its visitors pay $4 each to look: 12 of them below 3.8 stars, 16 from 3.8, 20 from 4.4 and 24 from 4.8, or half as many at a shambles.

Your save remembers an offer, a booking and what is set up, so loading brings the same event. No organiser asks while the scripted playtest runs.

## Swimming pool

The empty end of the lot, past the event ground, is for the biggest thing a motel can save for. The teal board there says **COMING SOON, MAYBE** from the first day. Press **E** at it, and once more to pay. The pool is bought in four stages, and each takes a morning or two to finish.

| Stage | Price | Needs | Ready in | What changes |
| --- | --- | --- | --- | --- |
| A hole | $1,500 | level 3, 4.0 stars | 1 morning | An orange fence and a small digger, then a boarded pit with a ladder, a puddle and a sign that calls it a very good hole |
| Tiles and water | $2,800 | level 4, 4.2 stars | 2 mornings | A cement mixer and tiles, then a raised deck and blue water. The pool opens |
| Loungers and lights | $3,800 | level 4, 4.3 stars | 1 morning | Four loungers, two umbrellas and a string of lights. One lounger already has a towel on it |
| The slide | $5,400 | level 4, 4.4 stars | 2 mornings | A pink slide with a duck on top that was not in the plans |

All four come to $13,500. Like every big purchase, a stage leaves the night's bills in the till, and $48 for supplies while nobody is staying. The builders stay inside their fence, so nothing else on the lot waits for them, and a stage you have paid for is never taken away.

- **Who swims:** with water in it, the first guest you check in each day goes for a swim. Each later stage makes room for one more, and a hot day, about two in five, for two more. The check-in notice says who, and they stand in the water until you end the night.
- **What it does:** a guest who swam says something nice in the review, and gives back one star lost to noise from the office or a call nobody answered. A rate over their budget still counts, and so does a VIP's request. The pool never pays anything.
- **Leaves:** four nights after the water was last clear, leaves blow in. Net them from the deck, one press of **E** at each of six clumps. The first time, and every third time after that, one of them is something else.
- **If you leave them,** the water goes green after two more nights and the pool closes. Nobody swims until you skim it. That never costs a star or a tick on the road to five stars.
- **A handyman** with nothing to mend skims it overnight, just before it would have closed.
- **Falling in** gets you wet. You are put straight back on the deck.

Boxes can't be put down on the pool's ground once work has started. Any already there are moved beside the board.

## When money is tight

While no guest is staying, supply orders may use all your cash, including the money kept back for power, water and wages, so an empty motel can always buy a case of each product, clean a room and sell it. Nothing else you buy may touch the last $48 of that (see Upgrades).

If you still end up with no guest, no room ready and too little for what the easiest room needs, Roadside Supply sends a case of each missing product, on the house. A save that was already stuck gets the same help when you load it. Anyone who can still pay for the cases gets nothing.

If the till is short when you end the night, it pays what it holds and the rest comes out of the first bill you collect next morning. The day summary says when that happens. Cash never goes below zero.

## Refurbishing rooms

The computer's **Rooms** tab refurbishes one of Rooms 101 to 104 for $90, once. It gets blackout curtains, an upholstered headboard with reading lights, a plant in the back corner and a brass DELUXE plaque by the door. Its nightly rate goes up by $10 on top of the rate you set at the desk, from the next check-in, and quiet guests no longer mind Rooms 101 and 102 being next to the office. It leaves the same money in the till as other upgrades do. A higher rate can go past a guest's budget, which the desk warns about when you pick the room.

## Gold star rooms

From motel level 4, **Gold stars >** on the computer's **Rooms** tab opens a page where you finish a room for good. A room gets one small luxury, from proper bathrobes to a mattress called Harold, and a gold star on the wall beside its door.

- **The price** is **$2,400** for the first room and **$700** more for each one after it: $3,100, $3,800, $4,500, $5,200 and $5,900. All six come to $24,900. Any room can be next.
- **Before you can buy it,** Rooms 101 to 104 must be refurbished, Rooms 105 and 106 need the wing open, and the room can't have a guest in it. Click twice to pay. The night's power, water and wages stay in the till, and $48 for supplies while nobody is staying.
- **What it does:** a guest in a gold star room gives back the star for a call nobody answered. A VIP's request still counts, and so does a rate over the guest's budget. It doesn't change the room's rate.

The star stays for good, whatever theme or suite the room wears later. All six are needed for the five-star ending.

## Room themes

The computer's **Themes** tab sells four decor kits. Click a room along the top of the page, then **Decorate** beside a theme. The room gets new art over the bed, decorations on the wall beside it, a rug inside the door, a few props and a small plaque by the door outside.

- **Flamingo Paradise ($90)**: road trippers and birdwatchers love it.
- **Gone Fishin' ($90)**: field engineers and sales reps love it.
- **Grandma's Parlor ($70)**: weekend travelers and antique pickers love it.
- **Atomic Age ($120)**: photographers and touring accordionists love it.

A guest who stays in a room whose theme they love adds a tip to their bill: $5 for Flamingo and Fishin', $6 for the Parlor and $10 for Atomic. They also forgive one star they would have taken off for office noise or, if there was no noise, for a call nobody answered. A star lost to a rate over their budget is never forgiven. A ready room's row at the desk shows its theme and whether it is quiet or hears the office, and when you click a room for a guest who loves it, the line under the room list says so. The Collect button and the morning's bills include the tip, and the checkout notice says when a theme earned one or won a star back, for example *Fishing fan: +$5, star back*.

A room wears one theme at a time. Buying another replaces it at the full price, and you can't redecorate a room while a guest is staying in it. Themes work in refurbished rooms too. Like other upgrades, they keep the night's power, water and wages in the till, and $48 for supplies while nobody is staying. They show under **Upgrades and rooms** in the day's summary and are kept in your save.

## Themed suites

The three big makeovers, sold on the computer's **Themes** tab behind the **Themed suites >** button. They are savings goals: with a full motel, each costs days of takings.

| Suite | Price | Needs | Every guest pays up to | Fans tip | Who loves it |
|---|---|---|---|---|---|
| Cowboy | $1800 | level 3 and 4.3 stars | $30 more | $15 | June, Ria, Lena, Dale and Marge Pettibone |
| Haunted | $3200 | level 4 and 4.4 stars | $40 more | $20 | Maya, Sam, Gus, Vern and the Ghost O'Clock crew |
| UFO | $4800 | level 4 and 4.7 stars | $60 more | $25 | Ben, Cal, Opal, Rusty Dial and Pip Larkin |

Pick a room along the top, then click **Build**. The first click says what it costs and what goes with it, and a second one pays. If you can't have one yet, the row says the one thing that is missing. A suite leaves tonight's power, water and wages in the till, and a case of each supply too if nobody is staying.

- **What it replaces:** the room's kit, for good and with no refund. A refurbished room keeps its curtains, its quiet and its $10, and Rooms 101 to 104 can still be refurbished later. A kit can't go over a suite.
- **Changing your mind:** there is one of each suite and no refund, but a suite can move to another empty room for $150. The room it leaves is plain again.
- **Which rooms:** any room without a guest, Rooms 105 and 106 included once the wing is open. Two suites can't share a room.
- **The rate:** every guest hopes to pay more for that room, whether they love it or not, so its rate goes up by the same amount when the suite is built and its top rate rises too: $150, $160 or $180 instead of $120. The lowest rate doesn't change, so a suite can always be sold, and Dot's book and Marge's prize money can still be met there. With a suite selected, the guest's card shows what they would pay for it.
- **Fans:** guests who love a suite tip and forgive a star the way a kit's fans do. A VIP's missed wish is still a missed wish.

Each suite has a centrepiece on the luggage rack, and **once in every five stays it plays up**: Sheriff Prickles loses his hat, Gerald the bedsheet turns to face the wall, or the model saucer takes off. A notice says which room. Go in once the guest has left and press **E** on it. Until you do, the room sells as usual, but its fans keep their tip and forgive nothing. The housekeeper won't touch it.

From the lot, a suite has its name along the canopy, a landmark on the roof and a plaque by the door.

## Hiring a housekeeper

After you've turned over at least one room yourself, open the desk computer and click the **Staff** tab. **Hire** puts a housekeeper on staff for $35 a night. You pay when you end each night, and the summary shows it under *Staff wages*. Until then, today's wage stays in the till like the power and water money, so upgrades, rooms and staff can't use it. Only supply orders in an empty motel may, as described above.

The housekeeper waits in the lobby in a teal tunic and gold cap. When a room is dirty they walk over, do each chore in about 10 seconds, inspect the room and mark it ready. The **STAFF** line at the bottom left says what they're doing. They use stock from the supply shelf and its carton, never your bag. If a product runs out they do every chore that doesn't need it, move to another room if they can, and otherwise stop and the objective line tells you what to shelve or order. They won't walk into the room you're standing in and never finish the chore in your hands, so you can still clean by hand. A blown lamp bulb is left to you. The day summary shows how many rooms they made ready.

**Let go** on the same page stops the wage from the next night on. A day that has started is still paid that night, and hiring again the same day costs nothing more.

## Hiring a front desk clerk

Once a housekeeper is on staff, the **Staff** tab offers the next hire: a **front desk clerk** for $45 a night. Today's wage is kept in the till like the housekeeper's, and is paid when you end the night.

The clerk stands behind the counter in a burgundy vest and takes over the desk's routine whenever you are away from the desk, so you can leave the lobby:

- **Bills:** each morning, once you have clicked **Start day** on the summary and stepped away (right mouse), they check out every guest and collect the bills, one at a time.
- **Check-ins:** they give each walk-in a room at what that guest hopes to pay, like the desk's **Match** button, and up to $5 more (see Great with guests). The rates you set are for your own check-ins, and the clerk leaves them alone. They never sell a room that would cost a star for its price or for office noise.
- **The right room:** a guest gets the room whose theme or suite they love, if it is ready. Otherwise guests who don't mind the office get Room 101 or 102, which keeps the quiet end free, and they never get the last quiet room just for its theme.
- **Regulars:** the clerk only gives a regular what they wish for. Dale waits for Room 104, Vern for a room he hasn't investigated, and Dot pays no more than the rate in her book. You can still check a regular into any room yourself.
- **Wake-up calls:** they book them a few seconds after the phone rings. Any call still waiting when you end the night is booked too, so a wake-up call never costs a star while a clerk is on staff.

Each job takes them about six seconds. Towel runs and ending the night stay with you. The **CLERK** line at the bottom left says what they're doing, and a notice tells you about each bill, check-in and call. You can use the desk at any time, and the clerk stands by while you do. They never sell the room you're standing in, Rooms 105 and 106 included. If a guest arrives at a room while you're still inside, press **E** on the door to let yourself out.

When a guest is waiting and the clerk has no room for them, the CLERK line says why:

- **Waiting for a room:** nothing is ready yet. Clean a room and the clerk carries on.
- **Needs a quiet room** (gold): only rooms beside the office are ready and this guest wants quiet. Get Room 103 or 104 ready, or check them in yourself.
- **Needs you at the desk** (gold): even the lowest rate is more than the guest will pay without minding, which only happens when a poor rating has cut what guests will pay. Check them in yourself and accept the lost star.

The clerk has one quirk:

- **Great with guests:** anyone they check in doesn't mind paying up to $5 more than they hoped, so the clerk asks for it, with no star lost. The notice says *charmed* when that happens.
- **Naps on slow days:** one day in every six (never their first two), after 20 quiet seconds, they nod off at the desk, once. A ringing phone, a bill or a waiting guest wakes them within 12 seconds, and pressing **E** on the desk wakes them at once (press again to open the desk).

If the till can't cover the clerk's whole wage when you end the night, they take what's there and go home, and the summary says so. What they were left short is back pay: it never comes out of the till by itself, but it is due, with that day's wage, before they'll come back. The same goes for a clerk you let go on a day the till then can't pay for. The housekeeper's wage is different: it can wait for the morning's first bill, as before. With both on staff the lowest room rate is still $70.

**Let go** stops the wage from the next night on. A day that has started is still paid that night, and hiring again the same day costs nothing more. The day summary's *Staff wages* line shows how many rooms the housekeeper made ready and how many guests the clerk checked in or out.

## Hiring a handyman

Once a clerk is on staff, the **Staff** tab offers the third hire: a **handyman** for $30 a night. Today's wage is kept in the till like the others, and is paid when you end the night.

The handyman waits in the drinks corner in an orange shirt, blue dungarees and a red cap. When something breaks (see the next section) they walk to it and mend it with the same three steps you would use, about 8 seconds each:

- **What they mend:** the roadside sign first, then the drinks machine, the ice machine and the dripping taps. Blown lamp bulbs stay your job. The one other thing they do is skim a neglected pool (see Swimming pool).
- **Parts:** they buy them from the till at the usual price, $10 for a tap, $15 for the sign and $20 for a machine. They only use cash you could spend yourself, so the night's power, water and wages stay put, and so does the $48 for supplies while nobody is staying. Parts show under **Upgrades and rooms** in the day summary.
- **Working together:** you can still mend anything yourself, or finish a repair they started. The parts are only ever paid for once.

The **HANDYMAN** line at the bottom left says what they're doing, and a notice tells you about each repair. While a handyman is on staff the objective line no longer sends you to broken things. When nothing broken can be mended yet, the HANDYMAN line says why:

- **Needs $10 to mend...** (gold): the till can't spare the parts. They start as soon as it can.
- **Guest staying:** the tap is in an occupied room, and waits until the guest checks out.
- **Scrub the vanity:** the vanity under the tap is still dirty. Once you or the housekeeper scrub it, they carry on.
- **Waiting for you to leave Room 101:** they don't walk into the room you're standing in.

The handyman has one quirk: they fix anything, but about one repair in four comes back **"improved"**. The notice says what it is now with, for example *Now with a rubber duck*, and the extra stays where you can see it. It costs nothing, changes nothing and gets in nobody's way. It is never their first repair, and each thing is improved only once.

If the till can't cover the handyman's whole wage when you end the night, they take what's there and go home, and what they were left short is back pay, just as with the clerk. The two are owed separately. The lowest room rate stays $70.

**Let go** works as it does for the others: a day that has started is still paid that night, and hiring again the same day costs nothing more. Anything they improved stays improved. On a day they mended something, the day summary's wages line counts it, for example *1 mended*.

## Hiring a stock runner

Once a handyman is on staff, the **Staff** tab offers a **stock runner** for $30 a night. Click **Stock runner >** at the top of the page to open their sheet. Today's wage is kept in the till like the others', and is paid when you end the night.

The runner waits by the lobby door in a bright yellow vest and a sweatband, and looks after the stock:

- **Boxes:** they pick up each delivered box, jog it to the supply shelf and slot it in as that product's carton. The product with the least on the shelf comes first. A carton still has to be empty before a new box goes in, so they move what's left in it up to the shelf first. If that doesn't fit, the box waits where it is.
- **The shelf:** when a product is down to two on the shelf, they top it up from its carton.
- **The drinks machine:** they carry a case to the machine and load it once all 12 fit.
- **Automatic orders:** when a product is down to 4 units, counting the shelf, the carton and every box waiting or on the way, they phone in one case at the store's usual price. When 12 or fewer cans are left in your drinks machine they order a case of those, but only if you'd still have $48 to spend, enough for a case of each supply. A notice tells you what was ordered and what it cost.

**Switch off** on the same sheet stops the automatic orders. The runner still carries whatever you order yourself. The sheet shows the rule and the counts it goes by.

Automatic orders only use what the store says you can spend. They never touch the money kept for the night's power, water and wages, even in an empty motel where your own supply orders may. They also keep to four boxes of each product, counting the cases in your cart, and wait while you're at the computer or haven't started the day yet.

The runner walks round a guest at the front desk, by the wall, and so does the housekeeper.

The runner never takes a box you're carrying, never uses your bag and stays away from the shelf while you're using it. The **RUNNER** line at the bottom left says what they're doing, or why something isn't getting done:

- **Sheets low / $20, and $8 to spend** (gold): not enough cash for the case.
- **Sheets low / Orders switched off** (gold): order it yourself or switch the orders back on.
- **Sheets low / Your cart is full** (gold): your own cart already holds as many cases as the store allows. Place the order or take some out.
- **Sheets box waits / Shelf is full** and **Cans wait / 18 still in the machine:** there's no room for the box yet.
- **Cans low / Keeping $48 for supplies:** cans wait until there is more to spend.

The runner has one quirk:

- **Jogs everywhere:** they move faster than anyone else at the motel, even with a box.
- **Victory laps:** one day in every six (never their first two), the first box they shelve calls for a lap round the roadside sign with both arms in the air. It takes about ten seconds, their hands are always empty, and it waits for another box if any supply has run out.

If the till can't cover the runner's whole wage when you end the night, they take what's there and go home, like the clerk, and the summary says so. The clerk and the handyman are paid first. What the runner was left short is back pay on a tab of their own: it is due, with that day's wage, before they'll come back. With the whole crew on staff the lowest room rate is still $70, so one cheap room a night always keeps the motel running, though not the whole crew.

**Let go** stops the wage from the next night on. A day that has started is still paid that night, and hiring again the same day costs nothing more. A box they were carrying goes back where they picked it up, and the same happens if you load a save made while they had one. The day summary's *Wages* line shows how many boxes they put away.

## The night auditor and the 3 AM guests

From night 4, somebody odd turns up at 3 AM one night in every three. If a clean room is standing empty when you close, they may take it. They pay **$40**, are gone by morning and leave the room to clean, usually just the bed and towels. The day summary has a line about it, and the money is in the **Room payments** row.

- **On your own** you sleep through most of them. You hear the bell about one time in four and let them in yourself in your slippers. The rest drive on, and the summary says what you missed.
- **With a night auditor** nobody is slept through. Once a stock runner is on staff, the **Staff** tab offers an auditor for **$25** a night: click **Stock runner >**, then **Night auditor >**. You never see them, only a lit lamp, a mug and a jacket on the stool behind the desk. If the till can't pay them, they go home.
- **Quirk:** the auditor has a feeling the morning before somebody comes, and tells you to keep a clean room free. The downside is that about one guest in five gets the room for half price, for a good story.

A 3 AM guest never costs you a star, and never takes a room that someone staying has, or that a regular or VIP due that morning has wished for. Nobody comes the night before a weekend event. They drive on if you don't have the supplies to redo the room afterwards. The auditor costs more than the late guests bring in: about half the wage comes back. What you are buying is the log.

**The night log** is a navy book on your side of the front desk, there from the first odd guest you know of. Press **E** to read it. It has twelve pages, one for each visitor, with the night they first stayed and what the desk made of them. A blank page has a hint. Four can come any night. The others want something first: a working ice machine, the neon sign, the giant donut, one of the three themed suites clean and empty, a 4.7 rating or a weekend event. Visitors you haven't met are more likely to come. Filling the log puts a gold thermos on the front desk.

On a night with a feeling, a clerk won't give a walk-in the last clean room while someone else is already staying. If one of your suites hasn't had its visitor yet, the clerk sells the other rooms first and keeps that one. That can mean one evening guest fewer, so **Switch off** on the auditor's sheet stops it, and you can still sell that room yourself. It stops by itself once the log is full.

Closing the same night again after loading brings the same visitor at the same bill. Nobody comes at 3 AM while the scripted playtest runs.

## When things break

From day 3 on, something around the motel gives out every three or four nights. A notice tells you what in the morning, and the objective line points you to it once you can reach it and afford the parts. At most two things are broken at once, and nothing breaks two nights running.

- **A dripping tap** in one of the rooms: a puddle spreads in front of the vanity, and each night it drips adds $5 to the power and water on the day summary. It only ever comes out of spare cash, never out of the money kept back for the night's power, water and wages.
- **The ice machine** or **the drinks machine** (once you own them): the OUT OF ORDER card goes back up and it sells nothing overnight. The drinks machine keeps its stock.
- **The roadside sign:** the big MOTEL letters flicker, and one walk-in fewer finds the motel each day. A motel already down to two walk-ins or fewer loses none.

To mend something, walk up to it and press **E** three times: at the room's vanity, at the machine, or at the grey service box on the sign's post. The first press buys the parts ($10 for a tap, $15 for the sign, $20 for a machine), keeping the same money in the till as any other purchase. The third press mends it. Parts show under **Upgrades and rooms** in the day summary.

A tap in a room with a guest in it waits until they check out, and a tap over a dirty vanity is mended after the vanity is scrubbed, so cleaning never waits on a repair. Nothing that breaks stops you from selling rooms, so a repair can always wait until you have the cash. A handyman does all of this for you (see the section above). What is broken, and how far each repair has got, is kept in your save.

## Blown lamp bulbs

Some guests stay up late, and now and then one of them leaves with the bedside lamp's bulb blown. Sam works past midnight, Gus plays the accordion, Vern leaves the light on for the ghosts and the Ghost O'Clock crew films all night. It starts on day 3 at the earliest and happens about once a week. A notice at checkout says whose fault it was and which room.

The lamp stays dark, with a scorched shade, until you fit a new bulb. Step into the room once the guest has gone, press **E** on the lamp and drag the spare bulb from the nightstand up into the shade. The lamp comes on when it's in.

- **It costs $4**, shown under **Upgrades and rooms** in the day summary. It only ever comes out of cash you can spare. If the till has less than $4 to spare it takes what there is, and if there's nothing to spare the bulb is free.
- **It never holds a room up.** You can clean, inspect and sell a room with its lamp dark, before or after fitting the bulb. Ordinary guests don't take off a star for it.
- **It's your job.** The housekeeper and the handyman leave bulbs to you. The room's checklist and the **Tab** room list show which lamp needs one, and the to-do line mentions it once the rooms are clean and nothing that costs you money is waiting.
- **A critic notices.** If the lamp in an undercover critic's room had already been dark since the day before, it counts as something left broken (see the next section). A weekend event's *nothing broken* doesn't count lamps.

At most two lamps are dark at once, and a few days always pass between one blown bulb and the next. Dark lamps are kept in your save. No guest blows a bulb while the scripted playtest runs, until its last steps stage one.

## Undercover critics

Once the motel is doing well, a critic from the Roadside Gazette checks in now and then without saying so. It takes all three of day 10, motel level 2 and a rating of 4.2 stars or better, and then one comes about every 7 to 10 days. The critic is one of the day's ordinary walk-ins, with the same budget and wishes as always. Nobody is replaced, regulars are never critics, and no notice tells you. The clerk can't tell either.

There is one small clue. From level 2 the guest card says what each walk-in is carrying. Half a sandwich or a kite in pieces means nothing. Something for measuring or taking notes, such as a very small notebook or one white glove, means a critic.

A critic judges what any guest would: a rate over their budget, office noise if they asked for quiet, and a call nobody answered. They also mark down what you left undone that day:

- **Something left broken:** one star, however many things are broken. The sign and any machine you own count if they are still broken when you end the night. A dripping tap counts only in the critic's own room, and only if it was already dripping when you closed the night before. The same goes for a dark lamp in their room.
- **An empty drinks machine:** one star if it has nothing in it when you end the night. A motel without one loses nothing.

They never mark down what you couldn't help: a repair or a case of cans the till couldn't pay for, something that broke after you closed, or a rate over their budget that is already the lowest the motel can charge.

The critic gives themselves away at checkout, and a notice says who it was. The review counts as **two of the last 8** in your motel rating, so a one-star visit takes a 5.0 motel down to 4.0 and a three-star visit takes it to 4.5. That is the worst a critic can do, and 8 more reviews clear it like any other. Toward the motel's level it counts once.

When you close that day, the critic's column lies beside the day's summary, with a headline, a verdict and everything they marked down. If they found nothing at all to mark down, it is a **glowing column**: every guest hopes to pay **$10 more** for three days, starting that morning. Raise your rates to collect it, and bring them back down afterwards. **Tab** shows the last critic's visit and how long a glowing column still counts.

A motel below 4.2 stars gets no critics, so one bad column never leads straight to another. Who the critic is and what they have noted so far are kept in your save, so loading brings the same visitor. No critic comes while the scripted playtest runs.

## Ice and drinks machines

The drinks corner past Room 104 has an ice machine and a red drinks machine, both marked **OUT OF ORDER** until you buy them. Open the desk computer and click the **Machines** tab.

- **Ice machine ($40)** makes its own ice, so there is nothing to restock. Road trippers with coolers each buy a $2 bag overnight.
- **Drinks + snacks machine ($100)** holds 24 cans and snacks. Once you own it, its button becomes **Order a case**: 12 items for $12, so each one costs you $1. The case arrives at the lobby door like a supply box. Carry it past Room 104 and press **E** on the drinks machine to load it. A full case goes in only when all 12 fit. You can have two cases waiting or on the way.
- **Vending price** sets what guests pay for each item, from $1 to $5 (it starts at $2). Each guest has a most they will pay and buys nothing above it. The page says how many items the guests in now would buy at the price you set.

Guests use the machines while you sleep, room by room, when you confirm the next morning. The takings go into the till before the night's power and water are paid, and the day summary shows them as **Ice and vending**, with how many items and bags of ice were sold. The Machines page also says which guest found the price too high, or how many sales were lost because the machine ran out. Press **E** on a machine to see its stock and last night's sales.

## Breakfast

From **level 2** a long crate under the lobby's front window is for sale: the **breakfast counter**, $400, waffle iron included. Aim at it and press **E** twice.

On a morning with guests to check out, press **E** at the counter before you collect their bills. Everything is done with the left mouse button and takes about 15 seconds:

1. Drag the **jug** over to the iron. The lid shuts and the waffle starts to cook.
2. While it cooks, sweep the **coffee pot** over the three mugs and drag two pieces of **fruit** from the crate to the bowl.
3. Drag the iron's handle up to **lift the lid**. The waffle holds together after 4 seconds, turns golden after 8 (a bell rings) and burns after 14. The bar above the hint shows where it has got to.

- **Ingredients** cost $2 for each guest still to check out, taken when breakfast goes out. That never touches tonight's power and wages or the $48 kept for supplies. If the till is that low, collect a bill first: finished food waits for you. There is nothing to stock.
- Every guest who had breakfast **tips**: $6 for a golden waffle, $5 for a pale or burnt one. They also give back **one star** lost to office noise or a call nobody answered, though a VIP's call stays theirs to forgive. The checkout notice and the review say what they thought of it.
- **Skipping it costs nothing.** Guests check out, pay and rate exactly as they would without a counter.
- The iron presses one of **eight patterns** into the waffle. You don't get to choose, and it shows all eight before one comes round again.
- You can step away with the right mouse button and come back. The iron doesn't wait for you.
- A **clerk** holds the first bill for 20 seconds each morning so you can get to the counter, and stops for as long as you are making breakfast.

After **five breakfasts** you can hang a **Help Yourself** sign: $90, on the card at the right-hand end of the counter. On mornings you don't make breakfast, each guest then makes a plain waffle on the way out and tips $3, and you pay the usual $2 for the batter. No star comes back for those, so your own is still worth making.

Breakfast's cost shares the **Supplies ordered** row of the day summary, and the tips are part of **Room payments**.

## Project notes

The starting folder was empty. The supplied ZIP contained five planning documents. This project uses the installed Unreal Engine 5.9.0 build 61469031. No third-party assets are required.

- Open LastStopMotel.uproject to edit the OpeningShift level. BP_RoadsideMotel holds the building settings. BP_Caretaker exposes reach, mouse sensitivity and the use key. BP_OpeningShift selects the player class.
- C++ builds the placeholder scenery and handles movement, interaction, prompts and the shift. The scene uses Unreal shapes and materials. Enhanced Input handles the controls.
- Build Demo.cmd rebuilds the editor target. The player launcher uses the local engine in game mode. This folder is a development project for this PC.
- Running `"Play Demo.cmd" -check` starts a scripted local playtest, records the result in Saved/Playtest.log and takes screenshots under Saved. The check moves between test positions and also sends simulated input. A person still needs to judge how walking and aiming feel.
- GitHub runs the logic checks in Tests/LogicChecks on every pull request (workflow `.github/workflows/logic-checks.yml`). They compile the engine-free headers (money, rooms, guests, supplies, upgrades, motel levels, the wing, building works, undercover critics) against stand-in engine types and play 40 simulated days. Unreal isn't involved, so they don't replace `"Play Demo.cmd" -check`. Any header in Source/LastStopMotel that includes only CoreMinimal.h and other such headers must compile there too.
- Screen layouts that have to fit (the day summary, the status lines, the to-do line) and the desk computer's colours are in Source/LastStopMotel/HudLayout.h. The staff's way round a guest at the desk is in LobbyWay.h, the five-star banner's place among the other signs in RoadSigns.h, and what the ending asks for in RoadToFive.h. The cloud checks add all of them up. The playtest ends with staged pictures of a full staff, the fullest day summary, the runner passing a guest and the signs from across the lot (Staging.cpp), then a blown lamp bulb being fitted (Bulbs.cpp), a guest checked in with the Match button, the road to five stars, the opening cinematic, the debug menu and a breakfast made by hand (Breakfast.cpp).
- Sounds are arithmetic in Source/LastStopMotel/SoundBook.h: one table with each sound's loudness, pitch wander, shortest gap and reach, and one recipe for each. MotelSound.cpp plays them. The cloud checks build every sound and test its length, height, start and end. The scripted playtest is silent and keeps its own volume setting.
- The debug menu's numbers are the ones marked `static inline` instead of `static constexpr`. Source/LastStopMotel/Tuning.h lists them, one line each, and says how to add another. DebugMenu.h is its layout and DebugMenu.cpp draws it and runs the shortcuts. The scripted playtest opens the menu but never reads or writes the file.
- Tools/CreateMotel.py was used to create the initial map and Blueprints in the editor. It is unnecessary for playing.
- The lived-in props (room dressing, lobby details, the parked station wagon, the ice and drinks corner, stains and cracks) come from Tools/Art/motel_dressing.py. Run `python Tools/Art/motel_dressing.py` after changing a prop: it rewrites Source/LastStopMotel/DressingData.h, which Dressing.cpp places in the level. Add `--preview SomeFolder` to also render preview pictures (needs numpy and Pillow). The previews use simplified lighting and a rough copy of the building, so they only show layout and colour.
- Room theme decor comes from Tools/Art/room_themes.py in the same way: run `python Tools/Art/room_themes.py` after changing a kit and it rewrites Source/LastStopMotel/ThemeData.h, which Themes.cpp builds, hidden, in every room. `--preview SomeFolder` renders three pictures of each theme. The rules (prices, who loves what, tips) are in Source/LastStopMotel/Themes.h, and the cloud checks make sure no decor piece reaches into the bed, doorway, cleaning spots or anything a refurbished room adds.
- The three themed suites come from the same script, which also writes Source/LastStopMotel/SuiteData.h; `--suite-previews SomeFolder` renders them, playing up included. Suites.cpp builds each one once, hidden, and moves it to the room that has it. Prices, gates and lines are in Source/LastStopMotel/Suites.h, and buying, fans and centrepieces in Themes.h.
