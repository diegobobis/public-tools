# PUBLIC TOOLS

Open-source tools for live visuals with Resolume Arena.

Five FFGL effects and two macOS companion apps by Diego Bobis: capture short camera loops, rearrange live video, duplicate cutouts, remove backgrounds, and drive OSC controls from timecode.

**Early public preview.** These tools have automated tests, but a successful build is not a full rehearsal in Arena. Check the [validation report](docs/VALIDATION.md) and each tool's limits before using them in a show. The project currently targets macOS; Windows and Linux builds are not provided.

## Choose a tool

| Tool | What it does | Format | Minimum macOS |
| --- | --- | --- | --- |
| [BurstLoop](tools/BurstLoop) | Capture 1–30 incoming frames and loop while held | FFGL effect | 11 |
| [BlockShuffleArea](tools/BlockShuffleArea) | Swap neighbouring blocks inside an adjustable rectangle | FFGL effect | 11 |
| [PersonCopies](tools/PersonCopies) | Add symmetric copies behind an image with transparency | FFGL effect | 11 |
| [PersonCut](tools/PersonCut) | Experimental person segmentation using Apple Vision | FFGL effect | 12 |
| [PersonCutRVM](tools/PersonCutRVM) | Frame-aligned video matting using a local RVM model | FFGL effect | 12 |
| [CopiesTimecode](tools/CopiesTimecode) | Fixed demonstration cues for PersonCopies, driven by LTC | Standalone app | 12 |
| [ShowRecorder](tools/ShowRecorder) | Record OSC controls and replay them against LTC | Standalone app | 12 |

## Download and install

[Releases](https://github.com/diegobobis/public-tools/releases) contain versioned preview packages. Read the release notes and checksum list. Binaries are universal Apple Silicon + Intel, locally signed ad hoc and **not notarized**. Intel compilation does not establish Intel runtime compatibility.

For an FFGL effect, close Arena outside a live show, copy its complete `.bundle` into a directory listed under **Preferences → Video → FFGL Plugin Directories**, then restart Arena. A commonly used location is `~/Documents/Resolume/Extra Effects/`; use the directory configured in your installation. Add the effect to a camera clip or layer. Companion `.app` files run separately and do not belong in the effects directory.

See the [installation guide](docs/INSTALLATION.md), the individual READMEs and [known limitations](docs/LIMITATIONS.md).

## Build from source

On macOS with Xcode Command Line Tools installed:

```sh
bash scripts/build-all.sh
bash scripts/test-all.sh
```

Dependencies and the RVM model are included. No package manager, Python runtime or cloud account is required by the tools. Build outputs live in each tool's `dist/`; intermediates live in `build/`. Tests run on the current Mac architecture and do not require your show composition. ShowRecorder tests use temporary loopback ports.

## Project status and contribution

This is an initial public collection of existing tools for live visual workflows. No user counts, download counts, production deployments or performance claims are asserted here. UI strings in the companion apps are currently Spanish; project documentation is English.

Bug reports should include macOS, processor, Arena version, tool version, resolution and reproducible steps. See [CONTRIBUTING](CONTRIBUTING.md), [SECURITY](SECURITY.md) and the [proposed six-month roadmap](ROADMAP.md).

## Licensing

Original integration code is MIT. FFGL retains its upstream notices. The two LTC apps dynamically link LGPL-3.0-or-later libltc. The **PersonCutRVM package includes GPL-3.0 RVM code and model** and is distributed on that basis; it must not be described as an entirely MIT package. See [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md) for scope, source and license copies.

Independent project. Not affiliated with or endorsed by Resolume, Apple, Anthropic, or the authors of RVM.
