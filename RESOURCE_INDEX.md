# Resource index: Last Stop Motel

A one-page cheat sheet. Check it before building anything new, and read only the one to three entries that fit the task.

This is a baseline, not a cage. If an entry is outdated or weak, or you know a better approach or open-source tool, do not force the local file. Pitch the upgrade to the user in plain English first, then write code.

The external links come from a public list of free game-dev resources (offsyntax on X, 19 Dec 2026). The licence notes are that list's claims and have not been checked here. Confirm the licence on the site itself before anything is added to the game, and record where each added asset came from.

## Inside this project

| Task | Read this |
| --- | --- |
| How the game plays today, controls, prices | `README.md` |
| Start or build the demo | `Play Demo.cmd`, `Build Demo.cmd` |
| Game design and rules | `Docs/DesignPack/design.md` |
| Structure of the game's systems | `Docs/DesignPack/blueprint.md` |
| Order of work and milestones | `Docs/DesignPack/implementation_plan.md` |
| Standing instructions for coding agents | `Docs/DesignPack/AGENT_PROMPT.md` |
| Build or rebuild the motel level by script | `Tools/CreateMotel.py` |
| Bring art into the Unreal project | `Tools/ImportArt.py`, source files in `ArtSource/` |
| Game code | `Source/` |
| Art, blueprints and maps inside Unreal | `Content/Art`, `Content/Blueprints`, `Content/Maps` |

## Outside references

### Surfaces, props and lighting

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| Carpet, wallpaper, wood, tile, asphalt, concrete | ambientCG: https://ambientcg.com/ | CC0 |
| Scanned props, high-quality textures, sky lighting | Poly Haven: https://polyhaven.com/ | CC0 |
| Furniture and room props for quick stand-ins | Kenney: https://kenney.nl/assets | CC0 |
| Ready 3D models with a machine-readable catalogue | Open Source 3D Assets: https://github.com/ToxSam/open-source-3D-assets | CC0 registry, check per pack |
| Make a custom surface material | Material Maker: https://www.materialmaker.org/ | MIT |
| Simple low-poly props | Blockbench: https://blockbench.net/ | GPL |
| Shrink or tidy a model before import | glTF-Transform: https://gltf-transform.dev/ | MIT |

### Guests and animation

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| Walking, idle and gesture animations for guests | Mixamo: https://www.mixamo.com/ | Free account, closed source |
| Hand poses for holding keys, bags, cloths | Handcraft: https://kevintngo.github.io/handcraft/ | MIT |

### Sound

| Task | Resource | Licence (as claimed) |
| --- | --- | --- |
| Doors, footsteps, cloth, room tone, traffic | Sonniss GDC Bundle: https://sonniss.com/gameaudiogdc/ | Royalty-free, no credit, no AI training |
| Any specific sound effect | Freesound: https://freesound.org/ | Filter by CC0 |
| Background music and loops | OpenGameArt: https://opengameart.org/ | Filter by CC0 |
| Quick menu clicks and notification sounds | ChipTone: https://sfbgames.itch.io/chiptone | Free tool, CC0 output |

### Menus and screens

| Task | Resource |
| --- | --- |
| How other games lay out desks, shops, inventories, summaries | Game UI Database: https://www.gameuidatabase.com/ , Interface In Game: https://interfaceingame.com/ |
| Icons (credit required, CC BY 3.0) | Game-icons.net: https://game-icons.net/ |
| Colour palettes | Lospec: https://lospec.com/ |
| Accessibility checklist | Game Accessibility Guidelines: https://gameaccessibilityguidelines.com/ |

### Layout, code and troubleshooting

| Task | Resource |
| --- | --- |
| Laying out rooms, sightlines and walking routes | The Level Design Book: https://book.leveldesignbook.com/ |
| How to organise game code | Game Programming Patterns: https://gameprogrammingpatterns.com/ |
| Guest movement and pathfinding ideas | Red Blob Games: https://www.redblobgames.com/ |
| Find out why a frame draws slowly or wrongly | RenderDoc: https://renderdoc.org/ |
| Smoke, steam or dust effects | EmberGen free VDBs (CC0, search "JangaFX free VDB"), Effekseer: https://effekseer.github.io/en/ |
| Directory of 3D helper skills and connectors for AI agents | Awesome 3D Skills: https://github.com/zhuyansen/awesome-3d-skills (review before installing anything) |
