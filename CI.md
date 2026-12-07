# Automation V1

The Host checks V1 workflow runs on pull requests targeting main, pushes to main, and manual dispatch. It uses one Ubuntu hosted job, a five-minute timeout, read-only repository permission, no persisted checkout credentials and no custom secrets, caches, artifact uploads, self-hosted runners or paid AI APIs. The official checkout v7 commit remains pinned from the original SHA-256 environment for continuity (see https://github.com/actions/checkout/issues/1843 and https://github.com/actions/checkout).

Checks:
- Python standard-library unit tests of the screening helpers.
- Tracked Git tree screening for excluded path categories, unexpected file modes, binary markers, oversized or non-UTF-8 files and a limited set of credential signatures. On PR/push events with a base, scan each newly reachable commit tree as well as the candidate. On manual runs scan the selected tip only.
- Basic relative Markdown link validation outside fenced code blocks and structural checks of the JSON-compatible V1 issue forms.
- Standalone Linux host C++ Threads Release build and three bounded 4/4 runs. No changes to the diagnostic oracle.

Local equivalent (run from repository root with Python 3, Git, CMake and a C++17 compiler):

    python3 -m unittest discover -s scripts -p 'test_repo_checks.py' -v
    python3 scripts/repo_checks.py
    cmake -S diagnostics/cpp-threads -B build/ci-cpp-threads -DCMAKE_BUILD_TYPE=Release
    cmake --build build/ci-cpp-threads --parallel 2
    build/ci-cpp-threads/reo_cpp_threads

For branch review, add --base <verified-base-commit> to the screening command. The script checks committed trees, not the uncommitted index or working directory. Run an explicit staged-path and provenance review before pushing. Its heuristics cannot establish copyright clearance, detect every secret, identify all generated proprietary C++, or validate every Markdown construct/anchor. The size limit and path rules are conservative; review false positives rather than blindly bypassing them. Do not print secret matches or upload raw evidence.

GS Worker needs authorized local reference trees and pinned dependency material. Native VitaSDK, the omitted diagnostic harnesses, physical Vita tests, integrated runtime and gameplay are not covered. A host pass is not a Vita pass. Do not upload the local dependencies or retail material to make CI green.

Hosted workflow availability and consumption depend on repository settings and the owner's GitHub allowance. Do not enable paid usage or self-hosted runners without approval. This CI is advisory unless enforceable branch protection is separately established. Report missing or skipped checks as not run.
