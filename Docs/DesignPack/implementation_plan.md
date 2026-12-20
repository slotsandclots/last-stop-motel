# Last Stop Motel — Implementation Plan

**Purpose:** Keep development incremental and protect the project from scope creep.  
**Rule:** Work on one milestone at a time. Do not start later systems because they sound exciting; first satisfy the current milestone's acceptance criteria.

---

## Development philosophy

The project has previously risked spending too much effort on design without reaching a playable build. This plan deliberately prioritizes a crude but functional game loop over broad design completeness.

- Build in Unreal Engine using the existing project and exact installed engine version. Use Blueprint-first unless the existing project is already structured around C++.
- Use placeholder art and simple geometry first.
- Keep every milestone playable in the Unreal Editor through Play In Editor (PIE).
- Prefer one end-to-end feature over several disconnected systems.
- Do not add content or systems simply because they appear in the long-term vision.
- Play the build after each meaningful milestone.

### Unreal implementation defaults

- Preserve the exact Unreal version and existing project type discovered during the audit.
- Prefer Blueprint-first implementation for the prototype. If the project is already C++-based, retain the existing conventions rather than converting it.
- Use focused Actor Blueprints / Actor Components, Blueprint Interfaces, Data Assets or Data Tables, UMG, Enhanced Input, NavMesh, and SaveGame only when the current milestone needs them.
- Avoid giant Event Graphs, giant Level Blueprints, unnecessary Tick logic, premature advanced AI frameworks, and large third-party dependencies.
- Use greybox geometry and placeholder materials until the gameplay loop is validated.

## Milestone 0 — Repository and project audit

**Goal:** Understand what already exists before modifying anything.

Agent tasks:

1. Read `README.md`, `blueprint.md`, `design.md`, and this plan.
2. Inspect the `.uproject`, exact Unreal Engine version, project type (Blueprint or C++), Content / Source structure, maps, plugins, input setup, rendering settings, and build configuration.
3. Identify existing maps, Blueprints, C++ classes (if any), Enhanced Input mappings, plugins, rendering settings, collision channels, player setup, UI widgets, and test / build setup.
4. Identify existing Actors, Actor Components, Blueprint Interfaces, Data Assets / Data Tables, widgets, and other work that can be reused safely.
5. Report risks, missing setup, and a minimal Phase 1 asset / map plan.

**Do not:** implement the whole game, replace the project, upgrade Unreal Engine, import large asset packs, or reorganize unrelated files.

**Exit criteria:** A concise repository audit and a proposed Phase 1 implementation checklist are delivered. No unnecessary project changes are made.

## Milestone 1 — First-person movement and interaction

**Goal:** Make it pleasant and reliable to walk around a tiny greyboxed motel and interact with objects.

Build:

- A simple test map or motel greybox level.
- First-person movement and camera look.
- A consistent camera line-trace interaction system.
- Clear interaction prompts using a small UMG widget.
- A few test interactables: reception desk, room door, supply shelf, and a simple object / switch.

**Acceptance criteria:**

- Player can move and look without camera jitter or obvious clipping.
- Interaction works consistently at the intended range.
- Prompts appear and disappear correctly.
- The same interaction pattern works across several object types.
- Blueprints compile without new errors and the test map can be played in PIE. If the project uses C++, the relevant target builds successfully.

**Out of scope:** guest AI, economy, cleaning, employees, detailed art, large property.

## Milestone 2 — Room states and satisfying room turnover

**Goal:** Prove that preparing a room is enjoyable and that room readiness has operational meaning.

Build:

- Four simple guest rooms or a smaller temporary test set if necessary.
- An explicit room state model.
- A simple room inspection / status display.
- Compact cleaning tasks: rubbish, bed / linen, bathroom, supplies, final inspection.
- Clear progress and completion feedback.
- Supply counts for the items required by room preparation.

**Acceptance criteria:**

- A room can be marked occupied / dirty / ready through valid transitions.
- The player cannot sell a room that is not ready.
- Room tasks are understandable without external explanation.
- Completing tasks visibly changes the room or its status.
- Turnover feels concise and responsive; it does not require dozens of trivial interactions.
- Missing supplies are communicated clearly.

**Out of scope:** complex guests, bookings, staff, town simulation, deep inventory catalog.

## Milestone 3 — Guest arrival, check-in, stay, and checkout

**Goal:** Connect room readiness to actual customers and revenue.

Build:

- A basic booking or walk-in arrival source.
- A simple guest presentation / interaction at reception.
- Room assignment rules.
- A basic guest movement flow using NavMesh and AI Move To, or a clearly staged arrival flow if navigation is not yet reliable.
- Check-in and checkout.
- Payment calculation and guest departure.
- Room transition to needs-cleaning after checkout.

**Acceptance criteria:**

- Player can process a guest from arrival through checkout.
- Only eligible rooms can be assigned.
- The guest receives the room assigned to them.
- Checkout creates exactly one payment transaction.
- The room becomes unavailable until turnover is complete.
- A second guest can use the room after it is prepared again.

**Out of scope:** complex pathfinding, guest life simulation, persistent named regulars, advanced complaint systems.

## Milestone 4 — Money, supplies, and the daily business loop

**Goal:** Make the motel function as a simple business with understandable income and costs.

Build:

- One authoritative cash balance.
- Transaction records for income and expenses.
- Basic room rates and guest payments.
- Supply purchasing and consumption.
- Basic operating expense.
- A day-end summary.
- A simple way to begin the next business day.

**Acceptance criteria:**

- All transactions update cash exactly once.
- Supply purchases deduct the correct amount and add stock.
- Room turnover consumes the intended supplies.
- The daily summary reconciles against the transaction records.
- The player can complete multiple days without an economy soft lock.
- The player can understand why the day made or lost money.

**Out of scope:** loans, taxation, detailed utility simulation, dynamic market pricing, staff wages (until staff milestone).

## Milestone 5 — First upgrade and progression proof

**Goal:** Prove that working and earning money leads to a visible, satisfying improvement.

Build:

- One purchaseable room or property upgrade.
- A visible before / after state in the world.
- A clear purchase cost and resulting benefit.
- A simple explanation of how the upgrade affects guest experience or operations.

**Acceptance criteria:**

- Player earns money through the core loop.
- Player can afford or work toward the upgrade.
- Purchase deducts money exactly once.
- The motel visibly changes.
- The change has an understandable gameplay effect.
- The player can continue operating after the purchase.

At the end of this milestone, conduct a focused playtest. Do not add employees until the manual owner-operator loop is enjoyable.

## Milestone 6 — First employee: housekeeper

**Gate:** Only begin after Milestones 1–5 are stable and the manual loop has been playtested.

**Goal:** Make hiring feel like a meaningful step forward by delegating a task the player previously performed.

Build:

- A simple employee hire / wage decision.
- One housekeeper role.
- A small list of eligible room-turnover jobs.
- Basic worker behavior to select and complete an assigned cleaning job.
- Clear status when the employee is busy, idle, or blocked by missing supplies.
- Player ability to continue doing the same work manually.

**Acceptance criteria:**

- Hiring deducts or commits the expected cost and wages are visible.
- Housekeeper can complete at least the basic room-turnover task.
- Employee does not claim completion when a required supply is missing.
- Player can still clean rooms personally.
- Delegation creates a meaningful time / capacity benefit.
- Employee behavior is reliable enough to understand and trust.

**Out of scope:** employee needs, relationships, complex schedules, skill trees, multiple roles, elaborate staff AI.

## Milestone 7 — Broader motel operations

**Gate:** Only begin after the first employee and core loop are stable.

Potential systems, prioritized by playtest value:

1. Additional guest archetypes and simple guest requests.
2. More room upgrades and furnishing choices.
3. The next hire on the staff ladder (front desk clerk or handyman; see `blueprint.md` section 9).
4. Additional motel amenities such as vending or laundry.
5. Better booking / demand variety.
6. Local events that temporarily affect demand.
7. Basic reputation progression.

Do not attempt all of these at once. Select one feature, define its player-facing purpose, implement it, and playtest it.

## Milestone 8 — Save / load and content expansion

Add a stable local save system before substantially expanding the amount of persistent content or asking for longer play sessions.

Use Unreal SaveGame for authoritative logical state, not raw transient Actor references. Store stable IDs for placed motel objects and resolve them after loading. Include a save version and handle missing or outdated fields safely.

After save / load is stable, expand rooms, items, upgrades, guests, and the property in response to playtest results.

## Definition of done for a milestone

A milestone is complete only when:

- Its acceptance criteria are met in the running Unreal project / PIE session.
- Blueprints compile without new errors; if C++ is present, the relevant target builds without new errors.
- The relevant map can be played in PIE.
- Existing completed milestones still work.
- Any manual setup steps are documented.
- Known limitations are listed honestly.

Code existing in the repository is not sufficient evidence that a feature works.

## Playtest questions

After Milestones 2–5, evaluate:

- Is moving around and interacting with the motel pleasant?
- Does room preparation feel satisfying, or like repetitive busywork?
- Is it immediately clear what needs to be done next?
- Do guests create a fun operational rhythm?
- Does the player understand how money is earned and spent?
- Is the first upgrade something the player genuinely wants?
- Does a new business day create anticipation rather than obligation?

If the answers are weak, improve the existing loop before expanding scope.
