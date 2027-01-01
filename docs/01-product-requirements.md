# Product requirements

## Goal

Give anyone a trustworthy starting point for making a real object: open files, clear instructions, easy customization and honest evidence of what works.

Launching with ten projects, clearly labeled by status, is better than waiting for ten finished ones.

## Users

| User | Needs |
| --- | --- |
| First-time maker | A project at their level, a parts list and steps that assume no experience |
| Customizer | To change size, style or text without learning CAD |
| Developer | Clean source, tests and a documented way to extend it |
| Re-creator | To build it from scratch with different parts or tools |
| Contributor | To share a remix, a fix or a test result, and get credit |

## Scope for the first release

- PR-1: Publish all ten projects with complete pages, each showing its true status.
- PR-2: Let users download editable CAD source, STEP, STL, 3MF, firmware source and parts data for every project that has reached that stage.
- PR-3: Let users customize at least ReFit, Tinker and Orbit on the website.
- PR-4: Let anyone fork, recreate and sell derivatives under the stated licenses.
- PR-5: Let contributors submit remixes and proof records through GitHub.
- PR-7: Design all ten through Tinker AI, and show how much of each design came from Tinker, Claude Code and people.
- PR-6: Show what is unknown, untested or unsafe as clearly as what works.

## Out of scope for the first release

- Payments, a parts store or automatic ordering
- User accounts and private projects
- Public access to open-ended Tinker AI generation. Tinker designs the ten projects first, and stays in private preview for visitors
- Sending jobs directly to a printer
- Selling finished products

## Launch criteria

- LC-1: All ten `project.json` files validate.
- LC-2: No page claims a test that lacks a proof record.
- LC-3: The owner has approved licenses, names and safety text.
- LC-4: ReFit and the Tinker faceplate each have at least one real proof record.
- LC-5: A person who has never seen the site can find, customize and download a ReFit part in under 10 minutes.

## Success measures

Count these before counting page views:

1. Physical builds reported by people outside Harness Labs
2. Remixes published
3. First-time builders who finish without help
4. Prints needed before a part fits
