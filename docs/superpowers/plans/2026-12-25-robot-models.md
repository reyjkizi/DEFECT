# Robot Models Implementation Plan
> Use superpowers:executing-plans; TDD and verification before commit.
**Goal:** two low-poly models, gameplay unchanged.
**Architecture:** Sculta source solid parts -> Blender editable source and joined FBX (4 materials) -> Unreal static assets; target root preserves collision; optional child changes its indicator.
**Tech Stack:** Sculta 0.5.0, Blender 5.3.1, UE 5.7.4.
**Spec:** docs/superpowers/specs/2026-12-25-robot-models-design.md
## Constraints
- Guard <=3000 tris, scout <=2000, max 4 material slots, no texture dependency.
- Center model on original collision, preserve existing actor mesh movement/camera and trace; only visuals turn.
## Review Focus
- Missing assets fall back to visible cube, never invisible NPC.
- Signal material is dynamic per actor and only indicator changes, no shared state.
- Import dimensions and orientation, no extra collision/nav modifier.
- Scout view remains clear; all existing maps preserve gameplay.
## Tasks
- [x] RED verify assets absent; check real imports and game properties.
- [x] Generate Sculta parts, assemble/export Blender, model stats and multi-angle preview.
- [x] Import asset/materials, connect visuals to C++ actors. Run full native tests and gameplay verification.
- [x] Commit source, reproducible scripts and Unreal assets.