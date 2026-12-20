# Last Stop Motel | Reception and housekeeping

Double-click **Play Demo.cmd** in this folder. The game opens in a window using Unreal Engine 5.9.0 installed on this PC. Give it a moment to start.

Walk with **W A S D** and look with the **mouse**. Aim the dot at an object and press **E** to work up close. Hold the **left mouse button** and drag to do the work. **Right-click** or press **E** to step back. **Esc** pauses or resumes. To quit the game, press **Esc** and then **Q**.

## Your first shift

1. Go into the reception lobby and press **E** on the guest or the counter. You can also walk around either end of the counter and serve guests from behind it. You'll get the master key. Your first guest, Ben, wants a quiet room. Click Room 103, the ready room at the quiet end, and confirm the $75 rate. The desk stays open while Ben walks to the room, and the next guest steps up when Ben arrives. Right-click to leave the desk. Room 104 already has a guest.
2. At the supply shelf on the lobby's left wall, click **Fill bag**, then right-click to step back. Open Room 101 or 102. The yellow switches beside the doors work from both sides.
3. Work in any order. The room checklist marks chores the last guest didn't create as **Not needed**: Room 102's guest was tidy and left no trash. An orange ring marks where to start a drag and a green ring shows the destination.
   - **Bed** — pull the used covers down. Release, then pull the fresh sheet up.
   - **Bin by the TV** — click each item to toss it or drag it onto the bin. Click the bin or pull up to lift out the liner.
   - **Vanity** — hold the left button and move the cloth across each dirty spot on the mirror and counter. A stationary cloth has no effect.
   - **Towels and soap** — move each item from the tray to the corresponding spot on the wall shelf.
4. Face the exit from inside the room and use the clipboard next to the door. The room becomes ready only after it passes inspection.
5. Return to the desk to sell ready rooms. The guest card shows each guest's budget and whether they want quiet. Each ready room shows how that guest would rate it before you choose. Rooms 103 and 104 are farther from the office and count as quiet. A guest who gets a quiet room (if they asked) within budget gives 5 stars and a $10 tip. Each missed preference costs a star and the tip. A guest at the counter will wait while you clean a better room.
6. Choose **Next morning** and confirm when you're ready. Each stay lasts one night. Every night costs $10 to keep the lights on, plus $5 for each room with a guest. The desk then shows a **day summary**: what you opened and closed with, room payments, tips, supplies, upgrades and running costs, plus a tip on how to earn more. Click **Start day** to carry on. Collect each bill at reception. The guest's review appears on the desk screen. The next guest steps up without you closing the desk. You can pick a room for the next guest while the last one is still walking. Room payments and tips go into your cash, shown at the top of the screen. You start with $150. Guests pay when they leave, so cash dips on the first night and recovers at the first checkouts.
7. A checkout leaves a room dirty. Some travelers leave less mess. Sam, a sales rep who works late, also blows the bedside lamp bulb: the lamp goes dark and the room checklist adds **Replace bulb**. Press **E** on the lamp and drag the spare bulb from the nightstand up into the lamp ($4, shown in the day summary under supplies and repairs). Follow the room checklist, inspect, then offer that room to another guest. Cleaning progress and stock carry over between days during this play session.

## Inventory

Press **Tab** while walking to see supply counts, the chores left in each room, guests, bills and your most recent checkout rating. The bag holds two of each product (four once you own the housekeeping cart). One unit is used only when its job is finished. Taking out the trash costs nothing. You can leave a job and come back without losing completed steps.

**Fill bag** takes only what you need from shelves, then cartons. Click a product to pack one unit or click a bag row to put one back. Click a carton to unpack as much as fits. You can also drag between cartons, shelves and your bag. Each shelf holds four units.

## Ordering supplies

Supplies cost money. Walk behind the front desk and press **E** on the computer to open the Roadside Supply Co. website. Use **+** and **-** to fill your cart: sheets are $20, cleaner $12 and towels + soap $16, each a case of four. Then click **Place order**. You pay right away. If you are short of cash and completely out of a product, one case of it goes on account so you are never stuck; your cash can dip below zero until the next checkout. About a minute later the boxes arrive outside the lobby, to the left of the entrance, and a notice tells you so. Press **E** on a box to pick it up, carry it to the supply shelf and press **E** again to slot it in as that product's carton. A carton must be empty before a new box can go in. **Right-click** puts a box down anywhere outside the guest rooms. You can have up to four boxes of each product waiting or on the way at once.

## Your first upgrade

The **Next goal** panel under the room list shows what to save for and how close you are. The first goal is **Soundproofing** ($220) for Room 101 or 102, the rooms next to the office. Buy it on the desk computer, below the supplies. Heavy drapes, door seals and a QUIET ROOM plate appear in that room right away. The desk lists it as soundproofed, quiet guests rate it 5 stars, and it sells for $10 more a night (the same as the quiet end). A room with a guest staying can only be soundproofed after checkout. Until you can afford it, the panel shows how much is still due from guests checking out. Once both rooms are done, the next goal is the **Housekeeping cart** ($180, also on the computer). It parks beside the supply shelf and carries four of each product instead of two, so one trip to the shelf covers two rooms. You can buy it earlier if you prefer. After that, the goal is to **hire a housekeeper**, then to earn 10 five-star stays.

The tall sign by the road shows **VACANCY** or **NO VACANCY** and the motel's average review, which updates after every checkout.

**Your first employee.** The help-wanted board above the lobby sofa hires **Dot**, a housekeeper, for **$35 a night**. Nothing is charged when you hire her. Her wage is paid at each night's close and shows as its own line in the day summary, with how many rooms she readied that day. Between jobs she waits by the end of the front desk. When a room needs cleaning she walks over, props its door open and turns it over: trash, bed, vanity and towels, about 4 seconds plus 3 per chore. Then she marks the room ready. She takes products from the lobby shelf and its cartons, never from your cart. If the shelf is out of something a room needs, she waits and says so: unpack the box, wait for the delivery, or order more. She leaves lamp bulbs to you and stays out of any room you are standing or working in. You can still clean any room yourself. The **DOT** panel at the lower left always shows what she is doing. To let her go, press **E** on the board twice. That day's wage is still owed, and no more after that.

The demo uses simple guest models and fixed walking routes. Guests appear at the counter for arrival and checkout. There is no overnight simulation inside the rooms or saving between play sessions.

## Project notes

The starting folder was empty. The supplied ZIP contained five planning documents. This project uses the installed Unreal Engine 5.9.0 build 61469031. No third-party assets are required.

- Open LastStopMotel.uproject to edit the OpeningShift level. BP_RoadsideMotel holds the building settings. BP_Caretaker exposes reach, mouse sensitivity and the use key. BP_OpeningShift selects the player class.
- C++ builds the placeholder scenery and handles movement, interaction, prompts and the shift. The scene uses Unreal shapes and materials. Enhanced Input handles the controls.
- Build Demo.cmd rebuilds the editor target. The player launcher uses the local engine in game mode. This folder is a development project for this PC.
- Running `"Play Demo.cmd" -check` starts a scripted local playtest, records the result in Saved/Playtest.log and takes screenshots under Saved. The check moves between test positions and also sends simulated input. A person still needs to judge how walking and aiming feel.
- Tools/CreateMotel.py was used to create the initial map and Blueprints in the editor. It is unnecessary for playing.

