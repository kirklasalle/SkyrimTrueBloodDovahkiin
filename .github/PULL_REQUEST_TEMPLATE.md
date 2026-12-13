## Summary

<!-- Briefly describe what this PR changes and why. -->

## Related Issue(s)

<!-- Fixes # -->

## Architecture & Safety Checklist

- [ ] **Zero-Papyrus Guarantee:** No `.psc`/`.pex` scripts were added or required.
- [ ] **Thread / Save Safety:** Any game-state mutations run on SKSE deferred task boundaries (`TaskInterface`), and Co-Save (`TBDH`) serialization remains backward-compatible.
- [ ] **Deterministic ESL:** If `TrueBloodDovahkiin.esl` changed, [`scripts/Build-TrueBloodEsl.py`](scripts/Build-TrueBloodEsl.py) was updated and verified with `--verify-only`.
- [ ] **Documentation Updated:** Updated relevant docs in `docs/`, `docs/wiki/`, and/or `README.md`.

## Verification Performed

- [ ] `ctest --preset release --output-on-failure` passed
- [ ] `python scripts/Build-TrueBloodEsl.py --verify-only` passed
- [ ] Live Skyrim SE/AE/VR runtime test (state game version & save type):
