import json
# UE coords (cm). Room 101 = index 0 (no Y offset). Desk shift D=-100. Boxes: centre + full size.
def box(c,s): return {"center":c,"size":s}
slots = {
 # ---------------- Room 101 ----------------
 "Room_Bed_Frame": dict(pivot=[368,317,22], tag="Bed0", parts=[box([368,317,22],[228,178,40]), box([368,317,55],[225,180,31])],
   note="Bed base and mattress. Head end faces +X (back wall). Mattress top at Z 70.5; clean covers rest on it."),
 "Room_Bed_Headboard": dict(pivot=[493,317,75], tag=None, parts=[box([493,317,75],[10,208,148])], note="Flat to back wall (X 498). Quilted or panelled headboard."),
 "Room_Bed_CleanCovers": dict(pivot=[367,317,72], tag="Bed0", moves=True, parts=[box([348,317,72],[195,187,13]), box([348,317,61],[195,187,18]), box([303,317,73],[50,189,17]), box([447,273,82],[52,82,22]), box([447,361,82],[52,82,22])],
   note="Made bed: bedspread, folded-back sheet band, throw across foot, 2 pillows at +X end. Whole group is pulled down/up by the bed chore, so it must be one mesh with pivot at the group origin."),
 "Room_Bed_Laundry": dict(pivot=[349,317,74], tag="Bed0", moves=True, parts=[box([380,317,74],[205,160,35])],
   note="Crumpled used sheets heaped on the mattress, shown when the room is dirty. Loose fit."),
 "Room_Nightstand": dict(pivot=[457,173,36], tag="Lamp0", parts=[box([457,173,36],[69,79,69]), box([457,173,73],[77,85,6])], note="Two drawers facing -X (into room). Top surface at Z 76."),
 "Room_Lamp_Base": dict(pivot=[457,173,79], tag="Lamp0", parts=[box([457,173,79],[30,30,6]), box([457,173,103],[7,7,46])], note="Ceramic or brass lamp body sitting at Z 76."),
 "Room_Lamp_Shade": dict(pivot=[457,173,131], tag="Lamp0", parts=[box([457,173,131],[42,42,34])], note="Drum shade, separate mesh so its material can glow when the lamp is on (material param Glow 0..1)."),
 "Room_TV": dict(pivot=[24,320,152], tag=None, parts=[box([24,320,152],[10,152,90])], note="Wall-mounted flat TV on the front wall, screen faces +X."),
 "Room_WallPrint": dict(pivot=[491,317,209], tag=None, parts=[box([491,317,209],[7,136,87])], note="Framed desert print above the headboard, faces -X. Unique texture."),
 "Room_Clipboard": dict(pivot=[19,215,144], tag="Inspect0", parts=[box([19,215,144],[9,48,68])], note="Hangs on front wall by the door, faces +X. Board colour shows status (material param StatusTint)."),
 "Room_TrashBin": dict(pivot=[148,412,27], tag="Trash0", parts=[box([148,412,27],[48,48,51]), box([148,412,53],[51,51,6])], note="Round plastic bin with rim at Z 56."),
 "Room_TrashLiner": dict(pivot=[148,412,0], tag="Trash0", moves=True, parts=[box([148,412,36],[41,41,46]), box([148,412,62],[44,44,14])], note="Full bin liner with crumpled paper on top; lifted out in the chore."),
 "Room_SodaCan": dict(pivot=[198,345,11], tag="Trash0", moves=True, parts=[box([198,345,11],[30,17,17])], note="Crushed soda can lying on its side along X. Oversized for readability (keep the fit box)."),
 "Room_TakeoutCarton": dict(pivot=[97,345,9], tag="Trash0", moves=True, parts=[box([97,345,10],[31,25,14])], note="Takeout box on the floor."),
 "Room_Vanity": dict(pivot=[464,68,45], tag="Sink0", parts=[box([464,68,45],[59,116,88]), box([461,68,91],[68,122,8]), box([492,68,161],[6,121,132]), box([485,68,220],[8,94,6])],
   note="Cabinet with 2 doors facing -X, counter, inset basin, faucet, framed mirror, light bar. HARD RULES: counter top surface at Z 95.0; mirror glass face is the plane X 486.0 facing -X, glass area Y 14..122, Z 109.5..218.5. Grime decals sit on those surfaces."),
 "Room_Vanity_Mirror": dict(pivot=[488,68,164], tag="Sink0", parts=[box([488,68,164],[4,108,109])], note="Mirror glass only, separate mesh for the mirror material."),
 "Room_TowelShelf": dict(pivot=[340,11,136], tag="Towels0", parts=[box([340,11,136],[132,9,111]), box([340,28,88],[139,45,6]), box([340,28,147],[139,45,6]), box([340,28,191],[139,45,6])],
   note="Wall shelf on the side wall (Y 6.5), shelves stick out toward +Y. Shelf tops at Z 91, 150, 194 must stay."),
 "Room_TowelStack": dict(pivot=[310,28,112], tag="Towels0", moves=True, parts=[box([310,28,112],[57,39,41])], note="Three folded towels stacked (white, teal, white). Moved to the tray in the chore."),
 "Room_SoapPair": dict(pivot=[372,28,112], tag="Towels0", moves=True, parts=[box([372,28,112],[38,18,40])], note="Two pump soap bottles at local X -11 and +11 (teal and gold)."),
 "Room_Tray": dict(pivot=[340,81,53], tag=None, moves=True, parts=[box([340,81,56],[146,53,11])], note="Housekeeping tray shown in the close-up."),
 "Room_Cloth": dict(pivot=[0,0,0], tag=None, moves=True, parts=[box([-1,1,0],[3,24,21])], note="Folded microfibre cloth held in the wipe chore. Local X is the surface normal."),
 # ---------------- Front desk (lobby) ----------------
 "Lobby_Desk_Counter": dict(pivot=[240,-317,50], tag="Desk", parts=[box([240,-317,50],[77,316,100]), box([240,-317,103],[93,332,9]), box([194,-317,63],[5,148,45])],
   note="Retro wood-panel counter. Guest side faces -X and carries a FRONT DESK plaque; owner side +X. Top surface at Z 107.5 (props sit on it)."),
 "Lobby_Desk_Computer": dict(pivot=[231,-237,139], tag="Computer", parts=[box([231,-237,139],[10,77,49]), box([235,-237,112],[17,18,10]), box([237,-237,104],[26,30,3])],
   note="Period monitor on a stand; screen faces +X (staff side). Keep a flat screen surface 70 x 42 at X 236.5 for the live website."),
 "Lobby_Desk_Keyboard": dict(pivot=[263,-237,108.5], tag="Computer", parts=[box([263,-237,108.5],[17,46,2])], note="Keyboard on the counter."),
 "Lobby_Desk_Mouse": dict(pivot=[264,-201,109], tag="Computer", parts=[box([264,-201,109],[10,6,3.5]), box([264,-201,108],[18,22,0.6])], note="Mouse and pad."),
 "Lobby_Desk_Register": dict(pivot=[216,-330,109], tag="Desk", parts=[box([216,-330,109],[32,56,3])], note="Open guest register / ledger with ruled lines."),
 "Lobby_Desk_Key": dict(pivot=[215,-324,112], tag="Desk", moves=True, parts=[box([215,-328,112],[15,21,3])], note="Room key on a diamond fob stamped 101. Hidden when taken."),
 "Lobby_Desk_Bell": dict(pivot=[212,-410,110], tag="Desk", parts=[box([212,-410,114],[19,19,12])], note="Brass service bell, hero prop, slightly oversized."),
 "Lobby_Stool": dict(pivot=[450,-210,32], tag=None, parts=[box([450,-210,36],[44,44,72])], note="Staff bar stool, red vinyl seat."),
}
json.dump({"units":"cm, Unreal world space; Room 101 shown (other rooms add 460 cm in Y per index)",
  "axes":"Unreal: +X into the building (front wall X 0, back wall X ~500), +Z up. Blender: X=UE X, Y=-UE Y, Z=Z, metres.",
  "slots":slots}, open("/home/claude/art/phase0/spec/fit_boxes.json","w"), indent=1)
print(len(slots))
