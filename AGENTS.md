# Publishing Qennel

Before publishing any change, including guide and website edits, run every root-level `.cjs` suite with Node.js 24 on the exact tree to publish. Fix failures before pushing. Keep the SVG checks and inspector links in sync with guide changes.

For a new clone, install the pre-push check with `install -m 755 .githooks/pre-push "$(git rev-parse --git-path hooks/pre-push)"` if there is no existing hook or custom hooks directory. Preserve existing hooks. If publishing without Git hooks, run the same suites in a clean checkout of the outgoing revision.
