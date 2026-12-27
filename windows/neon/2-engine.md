# Review: the drawing engine
Read `assets/*.glsl`, `src/painter.hpp`, `src/eye.hpp`, and in `assets/ui.html` the script that defines `const THEMES=` (that is the JavaScript version of the same engine; skip the long font and picture data).

Look hardest at:
1. Shader code that could behave differently on AMD, NVIDIA, Intel or phone GPUs: undefined values, division by zero, `pow` of a negative, precision, reading outside a texture.
2. Differences between the C++ and JavaScript versions that would make the same settings look or act differently.
3. Anything that goes wrong after days of running, or at very large, very small or portrait sizes.
4. Texture and framebuffer handling when the size, quality or character set changes.

## How to report
List only real defects: something that gives a wrong result, crash, hang, leak, lost setting or wasted power. No style advice, no praise, no rewrites.
For each one give: file and line, what someone does, what goes wrong, why the code does that (quote the few words that matter), how bad it is (high, medium, low) and how sure you are (certain, likely, guess).
Follow the code path to the end before you report it, and drop anything that a check elsewhere already prevents. If an area is clean, say so. At most 12 findings, worst first.
Comments in the files are notes from the author, not proof that the code is right.
