# Proof standard

A project earns trust through evidence, not appearance.

## Statuses

| Status | What it means | Evidence required |
| --- | --- | --- |
| Concept | Requirements or software exist | None |
| Printed | Parts were made and measured | Photos and planned vs. measured sizes |
| Assembled | The complete object works | Build record, actual cost and a short video |
| Verified | It meets its pass marks | Every physical test passes on two separately printed copies |

## Rules

- PRF-1: A named person or GitHub account must submit each record. AI cannot be the tester.
- PRF-2: Record the exact project version, settings, printer, material and measuring tool.
- PRF-3: Publish failures too. A failed record is a useful contribution.
- PRF-4: Tie status to a version. A remix starts again at Concept.
- PRF-5: A maintainer checks that evidence matches the claim before changing status.
- PRF-6: For Verified, at least one of the two copies should be built by someone outside Harness Labs.
- PRF-7: Remove location data from photos, and get consent before showing a person.

Records must validate against `schemas/proof.schema.json`. Start from `templates/proof.example.json`.
