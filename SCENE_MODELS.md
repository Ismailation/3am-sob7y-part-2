# Scene Models — Part 1

Theme: **House**

Two different rooms, both built from external, textured Poly Haven models.
Every model below is used **exactly once**. There are no repeated models
inside a room and no model is shared between the two rooms.

- Total imported scene models: **20 unique**
- Models per room: **10**
- Player asset: `assets/models/player/character-a.obj` (defined in
  `src/Scene.h` as `PLAYER_MODEL_FILE`)

Coordinates are metres in the room's local space. Rotation is a yaw in
degrees; scale is uniform `(1, 1, 1)` unless stated otherwise.

---

## Room 1 — Living Room

| Property | Value |
| --- | --- |
| Size (X × Z) | 12 m × 9 m |
| Wall height | 3.0 m |
| Floor texture | `wood_floor_diff_1k.jpg` |
| Wall / ceiling texture | `white_plaster_rough_01_diff_1k.jpg` |
| Camera start | `(0.00, 1.65, 3.20)`, yaw `-90°`, pitch `-4°` |
| Movement bounds | min `(-5.55, 0.35, -4.00)`, max `(5.55, 2.70, 3.90)` |

| # | Object | Asset (`assets/models/living_room/`) | Position (x, y, z) | Yaw |
| --- | --- | --- | --- | --- |
| 1 | Sofa | `sofa_03/sofa_03_1k.gltf` | `-2.10, 0.00, -3.60` | 0° |
| 2 | Coffee Table | `CoffeeTable_01/CoffeeTable_01_1k.gltf` | `-1.10, 0.00, -1.55` | 0° |
| 3 | Armchair | `ArmChair_01/ArmChair_01_1k.gltf` | `3.25, 0.00, -1.15` | -25° |
| 4 | TV Console | `ClassicConsole_01/ClassicConsole_01_1k.gltf` | `2.50, 0.00, 4.12` | 180° |
| 5 | Television | `Television_01/Television_01_1k.gltf` | `2.50, 0.95, 4.12` | 180° |
| 6 | Bookshelf | `wooden_bookshelf_worn/wooden_bookshelf_worn_1k.gltf` | `-4.55, 0.00, -4.10` | 0° |
| 7 | Potted Plant | `potted_plant_01/potted_plant_01_1k.gltf` | `-5.15, 0.00, 3.35` | 20° |
| 8 | Wall Clock | `wall_clock/wall_clock_1k.gltf` | `0.00, 2.25, -4.46` | 0° |
| 9 | Side Table | `side_table_01/side_table_01_1k.gltf` | `-4.15, 0.00, -2.50` | 0° |
| 10 | Oil Lamp | `vintage_oil_lamp/vintage_oil_lamp_1k.gltf` | `-4.15, 0.55, -2.50` | 0° |

Layout notes:

- The sofa sits against the back wall and faces the TV wall across the room.
- The coffee table is centred in front of the sofa.
- The armchair is angled towards the seating area.
- The TV console and TV are against the front wall, facing the sofa.
- The bookshelf and wall clock are on the back wall.
- The side table and oil lamp sit together beside the sofa.
- The plant fills the front-left corner.

---

## Room 2 — Bedroom / Study

| Property | Value |
| --- | --- |
| Size (X × Z) | 11 m × 8 m |
| Wall height | 2.9 m |
| Floor texture | `old_wooden_floor_02_diff_1k.jpg` |
| Wall / ceiling texture | `blue_plaster_wall_diff_1k.jpg` |
| Camera start | `(0.00, 1.65, 3.00)`, yaw `-90°`, pitch `-3°` |
| Movement bounds | min `(-5.15, 0.35, -3.65)`, max `(5.15, 2.60, 3.65)` |

| # | Object | Asset (`assets/models/bedroom/`) | Position (x, y, z) | Yaw |
| --- | --- | --- | --- | --- |
| 1 | Gothic Bed | `GothicBed_01/GothicBed_01_1k.gltf` | `-2.10, 0.00, -2.65` | 0° |
| 2 | Bedside Table | `side_table_tall_01/side_table_tall_01_1k.gltf` | `-3.45, 0.00, -3.25` | 0° |
| 3 | Dresser | `drawer_cabinet/drawer_cabinet_1k.gltf` | `5.16, 0.00, -2.70` | -90° |
| 4 | Ceramic Vase | `ceramic_vase_01/ceramic_vase_01_1k.gltf` | `5.16, 1.88, -2.70` | 0° |
| 5 | Desk | `metal_office_desk/metal_office_desk_1k.gltf` | `4.85, 0.00, 1.35` | -90° |
| 6 | Desk Chair | `dining_chair_02/dining_chair_02_1k.gltf` | `3.75, 0.00, 1.35` | 90° |
| 7 | Desk Lamp | `desk_lamp_arm_01/desk_lamp_arm_01_1k.gltf` | `4.90, 0.88, 0.85` | 0° |
| 8 | Wall Mirror | `ornate_mirror_01/ornate_mirror_01_1k.gltf` | `1.30, 1.80, -3.96` | 0° |
| 9 | Potted Plant | `potted_plant_02/potted_plant_02_1k.gltf` | `-4.75, 0.097, 3.00` | 0° |
| 10 | Grandfather Clock | `vintage_grandfather_clock_01/vintage_grandfather_clock_01_1k.gltf` | `-5.15, 0.116, -1.60` | 90° |

Layout notes:

- The bed's headboard is against the back wall; the bedside table is beside it.
- The dresser stands on the right wall with the ceramic vase on top.
- The desk is on the right wall; the chair faces the desk; the lamp sits on it.
- The mirror is mounted on the back wall.
- The plant fills the front-left corner.
- The grandfather clock stands against the left wall.

---

## Uniqueness check

Living Room assets: `sofa_03`, `CoffeeTable_01`, `ArmChair_01`,
`ClassicConsole_01`, `Television_01`, `wooden_bookshelf_worn`,
`potted_plant_01`, `wall_clock`, `side_table_01`, `vintage_oil_lamp`.

Bedroom assets: `GothicBed_01`, `side_table_tall_01`, `drawer_cabinet`,
`ceramic_vase_01`, `metal_office_desk`, `dining_chair_02`,
`desk_lamp_arm_01`, `ornate_mirror_01`, `potted_plant_02`,
`vintage_grandfather_clock_01`.

The two sets are disjoint and each set contains 10 distinct assets.

---

## Player asset (for Part 2)

```cpp
// src/Scene.h
inline constexpr const char* PLAYER_MODEL_FILE = "models/player/character-a.obj";
```

Files:

- `assets/models/player/character-a.obj`
- `assets/models/player/character-a.mtl`
- `assets/models/player/Textures/texture-a.png`

Part 1 loads the player once at start-up to validate the OBJ + MTL + PNG
pipeline. It is not drawn yet.

---

## Acceptance checklist (Part 1)

| Requirement | Status |
| --- | --- |
| OpenGL 3.3+ Core Profile | Yes |
| Window, input handling, delta-time loop | Yes |
| Shader loader | Yes |
| Texture loader | Yes |
| External model loading (OBJ / FBX / glTF via Assimp) | Yes |
| Per-model translation / rotation / scale | Yes |
| Textures on every model | Yes (PBR base-colour + opacity) |
| One theme, two different rooms | House — Living Room + Bedroom/Study |
| At least 8 imported models per room | 10 per room |
| No repeated models inside or between rooms | 20 unique models |
| Realistic placement | Furniture against walls / around the seating area |
| Ground and boundaries | Floor + 4 walls + ceiling, camera clamped to bounds |
| Player model asset defined | `PLAYER_MODEL_FILE` |
| Part 1 only | Parts 2–4 intentionally not implemented |
