# Open questions for Simon

The guide was brought up to date with the beta on 30 November 2026. These are the questions still open. Each is also marked in its chapter with `<!-- CHECK: … -->`, which doesn't show when the Markdown is rendered.

1. **Where beta testers send reports** (index.md and chapter 13). An email address, a form, GitHub issues or a forum? And on the Mac, is there anything else worth asking for, such as a crash report from Console?
2. **Getting samples onto the handheld** (chapter 10). Please confirm what the Knulli network share looks like in the Finder: is `samples` at the top of the share? And does the share need turning on in Knulli's settings first?
3. **The Mac's Library** (chapter 10). Its folder is fixed at `~/Music/SAMPLES_TO_GO` and its tags come from Sample Play, which testers won't have. Should the folder be choosable before the guide goes public, or is the description enough for the beta?
4. **Non-WAV files on the handheld** (chapter 13). The handheld's message says to convert them with `tools/bundle-project.py`, which beta testers won't have. Change the message, or ship the script with the beta?
5. **Saving your own presets on the Mac** (chapter 11). ⇧⌘P still opens Save preset…, but it only saves Braids, Plaits and Rings sounds (a BSS or 03 goes into the Braids list), and the new preset list shows only built-in presets, so a saved one can't be brought back. The guide says saving your own presets isn't in the beta. Keep that and hide ⇧⌘P, or finish it?

## Decisions from the first draft

- **Format.** Plain Markdown, one file per chapter, with relative links between them. It works on GitHub and in most website tools.
- **Both devices in one guide**, with Handheld and Mac side by side.
- **Notation.** ◀▶▲▼ for the D-pad, **A+◀▶** for "hold A, press ◀ or ▶", and the Mac's ⌘ ⌥ ⇧ symbols.
