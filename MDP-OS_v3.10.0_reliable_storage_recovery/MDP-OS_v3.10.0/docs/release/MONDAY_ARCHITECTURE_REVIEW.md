# Monday architecture review

Weekly control loop for MDP-OS 4.0. Cadence artifact: append-only `docs/release/reviews/YYYY-MM-DD.md`.

## Agenda

1. **Register deltas** since last review (new/changed requirement IDs)
2. **Maturity promotions** requested (with evidence paths)
3. **Gate blockers** for the current milestone band
4. **Approve next-week tasks** only if each has `requirement_id` + owner + evidence plan
5. **Explicit rejection list** for unscoped feature work
6. Record attendees, decisions, actions

## Rules

- No release-note capability claim without requirement ID + evidence artifact
- Never promote APPFW clinical capability to `verified` from platform code alone
- Lab claims require Class L or P evidence (`ACCEPTANCE_TEST_TEMPLATES.md`)
- Update `GAP_TO_4_0_0.md` distance metrics each meeting

## Roles

| Role | Responsibility |
|---|---|
| Platform lead | Chair; G1/G2/register integrity |
| BSP owner | G3 board evidence |
| Security owner | G4 |
| Safety owner | G5 / ADR-0007 |
| Qual/QARA | G8/G9 procedure status |
| Product reps (as needed) | Class E packs |

## Template

Copy `docs/release/reviews/_TEMPLATE.md` to `docs/release/reviews/YYYY-MM-DD.md` before each meeting.
