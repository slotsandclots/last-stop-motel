# Last Stop Motel — Project Pack

A working design and implementation brief for a first-person motel management simulator.

## Start here

Give the agent these files together and ask it to read them before changing the project:

1. `blueprint.md` — the game's vision, pillars, progression, boundaries, and intended player experience.
2. `design.md` — the playable loop and the rules for the first version of each system.
3. `implementation_plan.md` — the staged development plan and acceptance criteria.
4. `AGENT_PROMPT.md` — operating instructions for Claude Code, Codex, or another coding agent.

## Project snapshot

- **Working title:** Last Stop Motel
- **Genre:** First-person business / management / economic simulation
- **Engine:** Unreal Engine (preserve the exact installed version; discover and record it during the initial audit)
- **Implementation approach:** Blueprint-first for the initial prototype; preserve an existing C++ project structure and introduce C++ only when there is a clear technical reason
- **Setting:** A modern-day fictional American highway town
- **Tone:** Cozy and comedic, with absurd touches sprinkled in
- **Core fantasy:** Start as an owner-operator doing every job personally; earn money, improve the motel, hire staff, and turn this one motel into a famous one.
- **Long-term goal:** One famous motel, measured mainly by its star rating. Reaching 5 stars is the ending for now. The game stays with a single property; there is no second motel and no chain.
- **Primary design priority:** Make the hands-on gameplay loop enjoyable before expanding simulation depth or world size.

## Source-of-truth rules

- The **blueprint** defines what the game is trying to be.
- The **design document** defines how the first playable version should work.
- The **implementation plan** defines what should be built now and what must wait.
- If an implementation idea conflicts with these documents, do not silently expand or reinterpret the design. Explain the conflict and recommend the smallest in-scope solution.

## Current development target

The Unreal project should use a small, maintainable Blueprint-first structure unless the existing project already establishes another convention. Prefer Unreal-native systems such as Enhanced Input, Actor Components, Blueprint Interfaces, Data Assets / Data Tables, UMG, NavMesh navigation, and SaveGame where appropriate. Do not introduce all of them at once; use only what the active milestone needs.

The first target is a **small, complete playable motel loop**, not a full commercial release and not a large town simulation. The initial playable property should be small enough to greybox and test quickly: a reception area, a supply area, a parking / arrival area, and four guest rooms.

The first build should let a player:

1. Walk around the motel in first person.
2. Interact with the reception desk and motel systems.
3. accept a guest booking or walk-in;
4. assign the guest to a clean, available room;
5. prepare and clean rooms using concise physical interactions;
6. check guests out and receive payment;
7. buy or consume basic supplies;
8. see whether the day's operation made or lost money; and
9. reinvest in at least one visible motel improvement.

Employees, a large town, driving, advanced guest personalities, and deep economic simulation are later expansions. They are not prerequisites for proving the core game. Multiple properties or a motel chain are not planned at any stage.

## How to use this pack

For the first agent handoff, use `AGENT_PROMPT.md` in **audit-first mode**. Have the agent inspect the repository and report the current state, relevant project settings, existing systems, and a recommended Phase 1 task list. Do not ask it to build the entire game in one run.
