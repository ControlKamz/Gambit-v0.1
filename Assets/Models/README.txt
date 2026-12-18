# GAMBIT Starter World + NPC 3D Pack

Contents
- gambit_starter_world_map.glb: one low-poly starter valley map with keep/castle, village,
  market, roads, river, bridge, trees, rocks, lamps and well.
- NPCs/: 16 separate GLB character prototypes, including the player placeholder.
- manifest.json: asset names, roles and integration notes.

Scale and orientation
- Y is up. Ground is approximately Y=0.
- Map footprint is approximately 120 x 120 world units.
- Character height is approximately 2.5 units before role-specific scaling.
- Models use simple low-poly geometry and flat/PBR base colors.

Important prototype limitations
- These are static mesh prototypes, not production-ready animated characters.
- No skeletons, skin weights, facial rigs, animation clips, UV texture maps,
  collision meshes, LODs, navmesh, or gameplay scripting are included.
- The map is a single GLB scene. For a large open world, split it into streamed
  chunks and add collision/navigation data.
- NPCs need rigs/animations and gameplay AI before they can walk, talk, fight,
  trade, or react in-game.
- The map layout is a first playable-zone blockout, not a final detailed world.
