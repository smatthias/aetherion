# Batch 28 integration candidate

Free-world viewer: G selects/picks the nearest visible object in a forward cone or drops a carried object; H toggles the nearby reference room door. Objects are authoritative translation-only sphere bodies rendered as proxy boxes. Static collision, fixed-tick gravity, carry and checkpoint continuation use the existing movable-world implementation. Blocked carry releases the object. Player horizontal movement checks unheld object proxy bounds. Object/vehicle/NPC mutual impulses and a third-person player rig are not included.

NPC visit activity drives a fixed-tick crossfade into a reference gesture clip. Carry arm pose is available as a blend input to the rigid character rig; no player avatar or NPC object task is wired. No production skinning/IK, animation retargeting or LOD.

The scenario-owned reference room is separate from editable solid buildings: walls, door and furniture share AABBs for rendering and static collision. It is axis-aligned, roofless and uses the terrain as floor. The door cannot close onto an actor, vehicle or object. Arbitrary building interiors, floor flattening, NPC indoor navigation and authored door assets remain future work.

AECWv010 persists objects, the door and NPC blend weights; v008/v009 decoding remains supported. The new tests cover selection/occlusion/checkpoint round-trip, clip blending and door/furniture occupancy. Native interactive input and cross-platform behavior require CI/manual verification.
