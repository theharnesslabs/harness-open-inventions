# Website requirements

Add an open-projects section to harnesslabs.io. Inspect the existing site's code, framework and design first, and match them. If that code is unavailable, build a static site with Astro and TypeScript that can be hosted under `/projects`.

## Pages

### Project library, `/projects`

- WEB-1: Show all ten projects as cards with name, one-line summary, level, estimated parts cost and status.
- WEB-2: Filter by status, level, battery and wave. Filters must work by keyboard and appear in the URL.
- WEB-3: Explain the four statuses above the cards.

### Project page, `/projects/[slug]`

- WEB-4: Open with what it is, its current status and its three main actions: Customize, Download, Build.
- WEB-5: Show safety warnings before any download or build step.
- WEB-6: Show an interactive 3D preview, with a still image as the fallback. Label renders as renders.
- WEB-7: Show the parts table with quantity, estimate, source link and date checked.
- WEB-8: Show build steps one at a time, with progress saved on the user's device when storage is available.
- WEB-9: Show pass tests beside actual results. Untested rows must say "Not tested yet".
- WEB-10: List unknowns and known problems.
- WEB-11: Provide license, credit text, version, change history and a link to source.

- WEB-31: Show a "How Tinker AI made this" section with the original brief, key decisions, failed attempts, human changes and the share made by each contributor.
- WEB-32: Offer "Remix with Tinker" to people who have Studio access. Everyone else gets Customize and Download, with nothing hidden behind sign-in.

### Customizer, `/projects/[slug]/customize`

- WEB-12: Build the form from the `parameters` in `project.json`. Do not hand-code a form per project.
- WEB-13: Show units, allowed range and a plain explanation for each setting.
- WEB-14: Update the preview within 2 seconds for ReFit on a mid-range laptop.
- WEB-15: Block export when a critical value is missing or out of range, and say which one.
- WEB-16: Export STEP, STL, 3MF and a settings file that can be loaded again.
- WEB-17: Put the settings in a shareable link, except free text entered by the user.
- WEB-18: Tell users that a changed design is untested, even when the original is Verified.

Start by comparing two approaches in a short written spike: CAD running in the browser, or pre-generated options plus a command-line tool. Recommend one and wait for approval. Do not add a hosted CAD server without approval.

### Recreate, `/projects/[slug]/recreate`

- WEB-19: Explain how to build from scratch, which dimensions matter, which parts can be swapped and what must not change for safety.
- WEB-20: Provide a downloadable starter kit containing source, requirements and a blank proof record.

### Community, `/community`

- WEB-21: List approved remixes with creator, parent project, what changed and license.
- WEB-22: Link to guided GitHub forms for a remix, a proof record, a bug and a new project idea.
- WEB-23: Never publish a submission automatically. A maintainer must approve it.

## Quality

- WEB-24: Meet WCAG 2.2 AA, including keyboard use, visible focus, reduced motion and text alternatives for 3D views.
- WEB-25: Work from 360 px wide phones to desktop.
- WEB-26: Reach a Lighthouse score of 90 or more for performance and accessibility on project pages.
- WEB-27: Load the 3D viewer only when needed. Steps and parts must be readable without JavaScript.
- WEB-28: Add no tracking by default.
- WEB-29: Publish checksums for release downloads.
- WEB-30: Treat uploaded or submitted files as untrusted. Do not execute them.
