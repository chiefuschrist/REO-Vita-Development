# Reproduce the 00.07 integration

Use a private writable build directory outside the repository. Python 3.10+, an Intel macOS host with a working C++ compiler, the prepared X-B02 kit, and its sibling toolchain/vitasdk directory are the tested layout. Run from the directory containing this document, replacing the two example paths. Supply a destination that does not exist.

```sh
KIT=/path/to/private/X-B02
DEST=/path/to/new/private/reproduction
python3 -B check_kit.py "$KIT"
python3 -B materialize.py "$KIT" "$DEST"
python3 "$DEST/X-B02/00.06/check.py"
python3 "$DEST/X-B02/00.07/check_quad.py"
python3 "$DEST/X-B02/00.07/build.py"
python3 "$DEST/X-B02/00.07/verify.py"
```

The output is $DEST/X-B02/00.07/REO-X-B02-00.07.vpk. verify.py checks the package, embedded executable, SFO and linked symbols. Compare the ELF, eboot and VPK separately when checking reproducibility; packaging can carry metadata. The hardware-tested package SHA256 is f807aaaa81b671750f20025b6af48bcede96cc4202e96e57cfb31b7c7a758130.

The materializer checks the retained SDK tools and base link objects, verifies pinned local files, copies the historical dependencies, and recreates changed translation units from edits.json. It links the private build, upstream, imports, integration and generated directories into the private destination. Only run the versioned incremental commands above against this layout. Root-level historical scripts and the base CMake template document preparation and can write through those links. Keep the trusted kit read-only.

A fresh clone needs the user's prepared P0.8B working source, preflight headers, CMakeFiles flags and link command, ARM objects and libretail_game.a, extracted dependency release, generated EE/overlay/extra and VU sources, retained GXM adapter and SDK. The retained CMake graph contains absolute paths that must resolve on the build machine. Reconfiguration on another host requires a private copy of the prepared tree and regenerating its flags/link command with local paths. The sanitized CMake template records the base target graph using @XB02_ROOT@. Cross-host reconfiguration has not been qualified.

00.03/CD.cpp.obj supplies the Vita CD override. 00.05 supplies RPC.cpp.obj and cdvd.cpp.obj. 00.06 supplies texture_hotpaths.cpp.obj. 00.07 compiles its changed sources, restores the specialized VU registration options and relinks. No game regeneration is needed. The earlier versioned build scripts are historical checkpoints dependent on the same kit. Install and flag instructions are in 00.07/HARDWARE.md.

The verified result is specific to the incremental private-kit procedure above. A standalone bootstrap from this Git tree, fresh cross-host configuration and regeneration of the retained private intermediates are outside that verification.
