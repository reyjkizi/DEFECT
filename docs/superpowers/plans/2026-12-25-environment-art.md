# Industrial Environment Art Plan
> Use superpowers:executing-plans, verification before commit.
**Goal:** coherent industrial visual pass across three campaign maps.
**Architecture:** world-space panel material with role instances; low-poly lamp module from Sculta + Blender, placed on existing fixtures; no collision changes.
**Tech Stack:** UE 5.7 Python editor, Sculta 0.5, Blender 5.3.
**Spec:** docs/superpowers/specs/2026-12-25-environment-art-design.md
- [x] Snapshot actor positions, original meshes and collision profiles; prove art test fails on graybox.
- [x] Create and verify lamp model <=250 tris, 2 materials, no collision.
- [x] Create industrial materials and safely apply to existing meshes; replace lamps visually; tune existing lights.
- [x] Verify layout, collision, map checks, screenshots (all three), campaign and native suite; commit.