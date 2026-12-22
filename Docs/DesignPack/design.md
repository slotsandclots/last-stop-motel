# Last Stop Motel — Gameplay & Systems Design

**Document status:** Initial design specification for the first playable version  
**Related documents:** `blueprint.md`, `implementation_plan.md`  
**Primary rule:** The initial implementation must prove the owner-operator gameplay loop. Later systems are described for direction only and must not be implemented ahead of their milestone.

---

## 1. First playable version at a glance

### Target experience

A short, repeatable business cycle in which the player personally prepares rooms, serves guests, earns money, buys supplies, and improves one part of the motel.

### Prototype content boundary

| Area | Initial scope |
|---|---|
| Property | One compact motel property |
| Rooms | Four guest rooms |
| Other spaces | Reception, supply / utility room, parking / arrival area |
| Guest archetypes | Two or three simple data-driven types |
| Simultaneous guests | A small number; tune to keep the scene readable |
| Tasks | Check-in, room assignment, room cleaning / turnover, restocking, simple inspection / repair |
| Economy | Room income, supply expense, basic daily operating expense, daily summary |
| Progression | At least one purchase that visibly improves a room or the property |
| Employees | Not required for the first end-to-end loop; introduce in a later milestone |
| World | Motel property only; distant town scenery is optional |

This is a prototype boundary, not a promise that every feature is already fully specified. Prefer the simplest implementation that can be playtested.

## 2. Core play session

A typical early-game session should contain the following activities:

1. The player checks the front desk for a booking or a walk-in guest.
2. The player verifies that a room is available and ready.
3. The player assigns the guest to an appropriate room and completes check-in.
4. The guest moves to or is directed toward the assigned room.
5. During the stay, the player can respond to a simple request or issue if one is generated.
6. The guest checks out; the room becomes dirty / needs turnover.
7. The player enters the room, removes rubbish, handles used linens, cleans required areas, and replenishes supplies.
8. The room returns to ready status and can be sold again.
9. The player reviews money and purchases a visible improvement or necessary supplies.
10. The day closes and a summary reports what happened.

The loop should not require every possible activity in every session. The player should have short gaps to make decisions or explore the property.

## 3. First-person controls and interaction

### Movement

- Standard first-person walking and looking.
- Running may be included if it does not compromise movement feel or animation scope.
- Interaction prompts should be visible when the player is looking at a usable object within range.
- Use a configurable interaction key; do not hard-code control assumptions throughout gameplay code.

### Interaction model

Use a consistent interaction pattern:

1. Detect the object under the player's aim using a camera-origin line trace or equivalent.
2. Check distance and whether the object is currently usable.
3. Show a concise prompt describing the available action.
4. On interaction, invoke the object's specific action.
5. Give immediate visual, audio, and/or UI feedback.

Keep the first interaction system small. Do not build a generalized interaction framework for hypothetical future games.

### Physicality

The player should feel present in the property. Use visible world objects and world-space feedback for important tasks. Not every item needs full physics simulation. A hybrid approach is acceptable:

- important objects can be picked up, moved, or placed where it adds real value;
- repetitive consumables can be represented by a compact action and inventory count;
- room cleanliness can be represented through a small set of physical interaction points, visual states, or both.

Do not simulate every towel, soap bar, or rubbish particle as a fully physical object unless a playtest proves that is enjoyable and worth the cost.

## 4. Guest and booking lifecycle

### Guest arrival sources

For the first version, bookings may be pre-generated or offered by a simple booking interface. Walk-ins may arrive through a defined arrival point. Do not build a complex online reservation marketplace.

### Check-in flow

1. Guest arrives at reception.
2. Player interacts with the reception system / guest.
3. The game displays the guest's booking or basic requirements.
4. Player selects an eligible ready room.
5. Player confirms the room rate and check-in.
6. The room changes to occupied and the guest proceeds to it or exits the reception flow.

Prevent assignment of rooms that are dirty, under maintenance, already occupied, or otherwise unavailable.

### Check-out flow

1. Guest reaches the end of their stay or checks out through a simple interaction.
2. Payment is recorded according to the booking / stay rules.
3. Guest satisfaction is calculated from the small set of active factors.
4. A review, reputation adjustment, or feedback message may be generated.
5. The room changes to a dirty / needs-turnover state.

### Guest archetypes

Archetypes should be data-driven and configurable. Each archetype may define:

- display name;
- likely stay length;
- preferred price band;
- importance weights for cleanliness, room quality, quiet, and basic service;
- optional request / complaint chances.

Do not implement advanced personality simulation in the first version. Guest behavior should be understandable and predictable enough for the player to learn.

### Guest movement

Simple navigation between arrival point, reception, assigned room, and exit is sufficient. Use a NavMeshBoundsVolume with a simple AIController / AI Move To flow if guest navigation is needed. Keep routes limited to arrival point, reception, assigned room, and exit. Do not build sophisticated crowd simulation, complex schedules, Behavior Trees, StateTree logic, or collision-heavy social behavior for the prototype.

If navigation proves unreliable, use a clear fallback rather than blocking the business loop.

## 5. Room state and turnover

Rooms are the central operational units of the business. Every room must have one authoritative state at a time.

Suggested initial states:

- **Vacant / Ready:** clean, supplied, functional, and available to sell.
- **Reserved:** assigned to an upcoming booking and not available to another guest.
- **Occupied:** currently assigned to a guest.
- **Needs Cleaning:** guest has departed; the room cannot be sold until turnover is complete.
- **Needs Maintenance:** a required item is broken or the room needs a repair before sale.
- **Out of Order:** unavailable until a blocking issue is resolved.

Implementation may combine or rename states if a simpler state model is more robust, but avoid multiple contradictory boolean flags that allow impossible combinations.

### Cleaning tasks

A room turnover should be a short set of readable tasks, for example:

- collect rubbish;
- remove used linens / prepare the bed;
- clean bathroom surfaces;
- replenish essentials;
- inspect the room and mark it ready.

The design should support different room conditions without requiring every room to have every task every time. A guest who leaves a room in good condition may require less work; a careless guest may require more.

### Cleaning quality

For the first version, calculate a simple cleanliness / readiness value from completed tasks. Provide clear feedback about what remains. Avoid hidden quality calculations that the player cannot understand.

### Anti-tedium rule

Room turnover must be concise. The goal is not to reproduce every minute of real housekeeping. Each interaction should feel responsive and contribute to visible progress. Repetition should be reduced through upgrades, better tools, and eventually staff.

## 6. Room quality, pricing, and guest satisfaction

Use a small number of factors at first:

- cleanliness / readiness;
- maintenance condition;
- furnishing / comfort tier;
- price relative to room quality;
- availability of promised essentials.

Guest satisfaction should produce understandable feedback. If a guest is unhappy, the game should communicate the main reason rather than only changing an invisible score.

Room pricing should be simple. A room has a base or chosen rate. Guest willingness to pay can be influenced by archetype and quality. Advanced dynamic pricing and market competition are deferred.

## 7. Inventory and supplies

### Initial consumables

Keep the first inventory small. Candidate items:

- toilet paper;
- soap / toiletries;
- towels or clean linens;
- cleaning supplies.

The exact item list should be chosen to support the room-turnover loop, not to maximize item count.

### Inventory rules

- Restocking a room consumes the relevant item counts.
- Cleaning tasks may consume a small amount of cleaning supplies.
- The supply room shows available quantities.
- The player receives a clear warning when an item is low or unavailable.
- If a required item is unavailable, explain the consequence and provide a purchase / restock path.

### Purchasing

For the first playable version, purchasing can use a simple supplier interface at the office or supply area. A delivery truck, driving to a supermarket, supplier negotiation, and a fully simulated shopping trip are later options, not requirements.

Purchases must deduct money and update inventory immediately or at a clearly communicated delivery time. Keep the first version deterministic and easy to test.

## 8. Finance and daily accounting

### Money events

Track money through explicit transactions rather than scattered changes to a cash variable.

Initial transaction categories:

- room payment income;
- supply purchase expense;
- basic operating expense;
- room / property upgrade expense.

Employee wages are added when employees are implemented.

### Daily summary

At the end of a business day, present:

- opening cash;
- room revenue;
- other income, if present;
- supply costs;
- operating costs;
- upgrade / repair costs;
- net daily result;
- closing cash;
- occupancy or rooms sold;
- guest feedback / reputation change, if implemented.

The summary should answer: **Did the motel make money today, why, and what can I do about it?**

### Economy guardrails

- Do not add loans, credit ratings, complex taxation, insurance, or a stock market to the first playable version.
- Do not create costs that the player cannot understand or influence.
- Do not allow a bookkeeping bug to soft-lock the player without a clear recovery path.
- Starting cash, room rates, costs, and booking frequency are tuning data, not hard-coded design truths.

## 9. Reputation and demand

For the first version, reputation can be a simple value or tier influenced by guest feedback. It may affect the number or quality of booking opportunities.

Keep the causal chain clear:

- clean, functional rooms and fair prices tend to produce better feedback;
- poor room readiness, unresolved maintenance, or misleading prices tend to produce worse feedback;
- reputation can influence future demand.

Do not implement a complex regional demand model until the core loop is stable.

### Morning road report (built)

The first of the "simple event modifiers" from `blueprint.md` section 7. Each morning the lobby radio gives a short, comic piece of local news. From day 4 it can add or remove one walk-in, send one kind of guest (those who want quiet, or easygoing road trippers) to the front of the line, and move every guest's budget by $5. The effects stay small and the desk states them in plain words, so the business stays readable. The report depends only on the day number, so it adds nothing to the save. Rules: `Source/LastStopMotel/RoadReport.h`; player-facing description: the README's "Morning road report" section.

## 10. Upgrades and property customization

### First upgrade

The initial prototype must contain at least one affordable, visible improvement. A good candidate is a better mattress / bed package or a room renovation item that improves comfort and guest satisfaction.

### Upgrade categories for later development

- room furniture and appliances;
- room surfaces, lighting, and decor;
- bathroom fixtures;
- signage and exterior appearance;
- parking and landscaping;
- shared amenities;
- room additions / property expansion.

An upgrade may affect one or more of:

- guest comfort / perceived quality;
- maintenance frequency;
- cleaning effort;
- supply consumption;
- operating cost;
- property appearance.

Avoid upgrades that only increase a number without a visible or understandable consequence.

## 11. Employees — later system design

Employees are intentionally not required for the first end-to-end prototype. When introduced, start with one employee role: **housekeeper**.

### Basic employee model

An employee should have:

- role;
- wage per shift or day;
- availability / shift;
- task capability;
- current task / idle state;
- basic efficiency or work speed, if needed.

### Task delegation

The game can maintain a small queue of available jobs. A housekeeper takes an eligible room-turnover job when available. The player may still clean the room manually or override / reprioritize tasks.

### Employee design constraints

- Start with one role and one or two simple tasks.
- Avoid full employee life simulation, complex pathfinding behaviors, social networks, skill trees, and intricate schedules initially.
- Wages must be visible before hiring.
- Hiring should improve capacity or reduce workload enough to justify its cost.
- An employee should not silently fail; communicate if a task cannot be completed because supplies are missing or the room is inaccessible.

Future roles follow the staff ladder in `blueprint.md` section 9: front desk clerk, handyman, stock runner, night auditor and manager, plus rare staff quirks.

## 12. UI and information hierarchy

The player should be able to understand the business without constantly opening menus.

### In-world information

- Interaction prompts near usable objects.
- Room status indicators where practical.
- Reception interface for bookings and check-in.
- Supply counts in the supply area.
- Visible cash / simple status display, if it does not clutter the view.

### Management interfaces

- Bookings / arrivals.
- Room status overview.
- Inventory / supplier purchase.
- Daily finances.
- Upgrade purchase information.

### UX rules

- Show the next actionable step where possible.
- Explain why a room is unavailable.
- Show the cost before a purchase or hire action.
- Confirm meaningful transactions.
- Avoid excessive popups and tutorial walls.
- Use consistent labels for room states and task names.

## 13. Audio and feedback direction

The first playable version can use placeholder audio, but important actions should provide clear feedback:

- interaction success;
- cleaning / task completion;
- check-in and checkout;
- payment received;
- low inventory warning;
- purchase confirmation;
- guest satisfaction or complaint.

**(built)** First version, tuning and recipes in `Source/LastStopMotel/SoundBook.h`, player guide in the main `README.md` under Sound. All seven above have a sound, along with the desk bell, phone, doors, footsteps, deliveries, repairs, VIPs, critics, motel levels and the five-star ending, over a quiet highway, breeze, crickets and lobby radio. Decided as a first answer: every sound is generated by the game in C++, so there are no files to license or import; everything tuned is in one key, so overlapping sounds agree; repeats are spaced out, vary in pitch and get softer in a run; low stock warns at the last one with no box coming; the volume (off, low, medium, high) is kept apart from the motel's save.

Visual feedback is equally important: dirty-to-clean changes, room readiness, repaired equipment, upgraded furniture, and transaction summaries should be visible.

## 14. Save and persistence

Persistence is not required to validate the earliest interaction prototype. Before the first longer playtest, add a simple local save for essential state:

- cash;
- day number / current day state;
- room state and upgrades;
- inventory;
- bookings / active guests as appropriate;
- reputation, if implemented.

Use a versioned save format or a clear migration strategy from the beginning of persistence work. Do not save raw Unreal Actor or Object references as persistent identity. Save stable IDs and the minimal logical state needed, then resolve placed actors when the level loads.

## 15. Unreal Engine technical design guidance

This is guidance for a small, maintainable Unreal project, not a mandate to build a large framework. Preserve the project's existing conventions where they are already sensible.

### Default implementation approach

- **Blueprint-first:** Build the initial prototype primarily with Blueprints so gameplay can be iterated quickly. If the existing project is already C++-based, preserve its structure and use C++ / Blueprint together consistently.
- Do not introduce substantial new C++ architecture just to implement basic interactions or management logic. Recommend C++ only when there is a clear benefit for reuse, performance, complexity, or an engine integration requirement; explain the reason before making a major architectural change.
- Use Unreal's Enhanced Input system if it is already configured or can be adopted without disrupting the project. Preserve existing input mappings when possible.
- Use focused Actor Blueprints and Actor Components for reusable behavior. Avoid putting every system into one enormous Level Blueprint or one all-purpose manager Blueprint.
- Use Blueprint Interfaces for shared interactions where different actor types need to respond to the same player action.
- Use Primary Data Assets or Data Tables for mostly static definitions such as item definitions, guest archetypes, room upgrade definitions, and prices. Keep mutable runtime state separate from these definitions.
- Use UMG widgets for prompts, management panels, booking / checkout interfaces, and daily summaries. Keep physical first-person tasks in the 3D world wherever that improves the experience.
- Keep one authoritative source for cash and one transaction path for income / expenses. A small motel-state manager Actor or similarly simple project-consistent owner is sufficient initially; do not create a subsystem framework unless the project genuinely needs it.
- Use an explicit room state model and validate state transitions before allowing bookings or check-in.
- For basic guest movement, prefer NavMesh navigation with a simple AIController / AI Move To flow. Add more advanced AI only when the simple route has been playtested and found insufficient.
- Use Unreal's SaveGame system for local persistence when the save milestone is reached. Persist stable IDs and logical state rather than raw references to transient Actor instances.
- Prefer event-driven updates over broad per-frame Tick logic. Use Tick only where continuous behavior is genuinely needed, and avoid adding Tick to every interactable or management object.

### Suggested naming and organization

Follow existing project conventions first. If the project has no established convention, use readable Unreal-style names, for example:

- `BP_` for Blueprint Actors / Characters;
- `BPC_` for reusable Actor Components;
- `BPI_` for Blueprint Interfaces;
- `WBP_` for UMG Widgets;
- `DA_` for Data Assets;
- `DT_` for Data Tables;
- `SG_` for SaveGame classes.

Keep assets grouped by purpose, for example `Content/Maps`, `Content/Blueprints/Player`, `Content/Blueprints/Interactables`, `Content/Blueprints/Motel`, `Content/UI`, `Content/Data`, and `Content/Props`. Do not reorganize an existing project merely to match this example.

### First-person interaction pattern

For the initial interaction system, use a camera-origin line trace on a dedicated or deliberately selected trace channel. The trace should identify an interactable actor, check range and availability, and display a short UMG prompt. A Blueprint Interface such as `BPI_Interactable` can expose the prompt text and interaction event. The player should invoke the interaction only when the target is valid. Keep interaction distance, trace frequency, and prompt behavior consistent across doors, desks, shelves, room objects, and upgrade points.

### Avoid

- One enormous Level Blueprint or Player Character Event Graph containing all game systems.
- Premature Gameplay Ability System, Mass Entity / Mass AI, StateTree, complex Behavior Trees, or ECS-style architecture for this small single-player prototype.
- Large third-party frameworks for basic interactions, inventory, or management features.
- Multiple overlapping systems that represent the same cash, inventory, booking, or room state.
- Changing the Unreal Engine version, renderer, project type, or enabled plugins without explicit approval.
- Adding paid assets, marketplace plugins, or large asset packs without approval.
- Building speculative systems for features outside the active milestone.

## 16. First playable acceptance criteria

The first complete loop is ready for a focused playtest when all of the following are true:

- Player can move through the motel in first person without control or camera defects.
- Player can interact consistently with reception, rooms, supplies, and at least one upgrade object / interface.
- A booking or walk-in guest can be processed.
- A clean, available room can be assigned to that guest.
- An unavailable room cannot be assigned.
- Guest checkout produces a payment transaction.
- The room becomes unavailable until required turnover tasks are complete.
- The player can clean and restock the room through concise interactions.
- A completed room becomes ready for another guest.
- Supply purchases deduct the correct money and add the correct inventory.
- The daily summary reconciles with the transaction log.
- The player can buy at least one visible upgrade.
- The game can be played through multiple business days in Play In Editor (PIE) without a blocker or soft lock.

A feature is not complete merely because its code exists. It must work in the relevant Unreal map and be testable in PIE.
