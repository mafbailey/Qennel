# Qennel 2.4.0 · Developer Preview

Manage plugins on the original Teenage Engineering OP-1 running compatible Hundekraft firmware. Qennel runs on Apple Silicon Macs with macOS 13 or later. Local plugin management works offline. The interface is in English.

[Download Qennel 2.4.0 for Apple Silicon](https://github.com/nicolasfpauly/Qennel/releases/download/v2.4.0/Qennel-2.4.0-macOS-arm64.zip) · [Screenshots and quick start](https://nicolasfpauly.github.io/Qennel/)

Choose **Qennel → settings → appearance** to follow macOS or select light or dark. Use **demo** to browse plugins and audition presets without connecting an OP-1.

[Plugin field guide](https://nicolasfpauly.github.io/Qennel/knl/) · [Capture](#capture) · [Local MCP server](#local-mcp-server)

**Source build 63** includes the Oplug catalogue and Opus mod support. The v2.4.0 download above predates these features. Follow [Build and run](#build-and-run) to try them.

## Oplug catalogue

Open **plugins → oplug** to browse the live [Oplug catalogue](https://oplug1.dev/). Switch between thumbnail cards and a list. Qennel remembers your view. Search with **⌘F**, filter by category or target firmware, and sort by latest update, name or downloads. The firmware filter follows the author's listing. It does not guarantee compatibility with your installed firmware.

Click a name or thumbnail for details. **+ queue** fetches the selected file into memory, checks the published size and SHA-256, then validates the plugin before adding it to the queue. For releases with several files, choose the format in the inspector. Qennel supports `.knl` and `.opmod` installation. OP-1r `.op1p` entries are browse-only.

Browsing requires internet access. Oplug counts file requests as downloads. Only install plugins from authors you trust. Queuing a file does not send it to your OP-1.

## Field guide and plugin inspector

Open **guide** to switch between **nfp’s knls** and the [Hundekraft Field Guide](https://hk-original-guide-nfp-34.nicolasfpauly.chatgpt.site/) inside Qennel. Press **⌘F** to search. Each guide keeps its own reading position while the app is open. The KNL guide is bundled with the app. The Field Guide needs an internet connection on the first visit. Qennel caches the last successful download for offline reading. The reader has no access to Qennel’s MIDI or firmware controls.

In **plugins**, click a plugin name to see its description and any available screenshot.

## Build and run

Install Apple's Command Line Tools and Python 3, then run these commands from the repository root.

```sh
./build.sh
open build/Qennel.zip
```

Unzip Qennel.zip and move Qennel.app to Applications. The build uses Swift, AppKit, WebKit and CoreMIDI. It signs the app locally and runs a SysEx parsing check. The app is not notarised.

## Try it

Choose **demo** to explore a simulated inventory without sending MIDI. For a live connection, plug in one original OP-1 over USB in normal mode and choose **connect op-1**.

- Double-click a trusted `.knl` file in Finder or drop it onto Qennel to add it to the queue. Review the queue before installing. Opening a file does not send it to the OP-1.
- Look for the two circles and blue **knl** label in Finder. If the icon still shows a question mark after updating Qennel, relaunch Finder.
- Choose **disable** to keep a plugin on disk. The setting is saved immediately and takes effect on restart, even if you cancel the restart.
- Tick individual files or select all visible files. Selections persist across searches. Review every path in **uninstall** before confirming the batch. Built-ins are protected.
- To uninstall and install in one operation, tick the files to remove and drop the new `.knl` into the window. The combined action shows the full plan and replaces a matching destination once. Remove the queued file to uninstall only. All changes are staged in one session.
- Press **T1** on the device to apply file changes and restart, or **T2** to cancel. Keep copies of files you may want to reinstall.

## Opus mods on Hundekraft

Double-click an `.opmod` in Finder, drag it into Qennel or use **+ install plugin**. Review it alongside `.knl` files. Connect in normal USB MIDI mode, review destinations and confirm on the OP-1 with T1. T2 cancels. Qennel checks the Workshop foreign plugin capability and uses opus/ for user files, updating a bundled copy in content/ in place. HK 3.4 beta 27 accepts up to Opus core 2.58. Check the load status after restart for unsupported features or missing libraries.

## Original Opus 2 firmware only

With no HK session active, queue only mods and choose **opus 2 disk…** for up to 16 trusted `.opmod` files (8 MiB total). Use an original OP-1 running Opus 2 in USB **DISK** mode. This is separate from Hundekraft MIDI installation. Exit demo and clear any KNL queue first.

Qennel checks the OPMD v1 header, length, CRC, manifest ID and requested core against the last Opus load report. A stale report cannot prove which firmware is currently running. Check the firmware before confirming the list of writes to `mods`. A matching ID keeps its existing filename. Replacements are backed up in `~/Library/Application Support/Qennel/Opus Backups/`. No firmware is flashed. Eject in Finder and restart after verification. If interrupted, check the files before retrying. Earlier writes may have completed. Experimental, pending hardware testing.

**Open guide** in the plugin inspector jumps to the matching entry in nfp’s knls when available.

## Synth presets

Use the installed and not installed filters to narrow the engine list. Demo mode lets you try both filters offline.

Browse 500 bundled Workshop presets, save favourites or select an engine and choose **generate** to create a local preset. Use the play icon or space to audition a sound. The up and down arrows play the previous or next preview in the filtered list. Previews run locally without FX or LFO and may differ from hardware.

1. Connect the OP-1 in normal USB mode with compatible Hundekraft firmware. Open **presets** and choose **refresh** to read the inventory.
2. **on op-1** matches the synth folder and preset name. Settings may differ. **missing** means the synth is installed and the name was not found. **no synth** and **conflict** are excluded from automatic selection.
3. **select missing** replaces the entire selection with missing presets in the filtered list. **select installed** adds visible presets for installed synths, including existing names. Manual selections persist across filters.
4. Choose **send to op-1** and review additions and replacements. Qennel checks the inventory again before writing. Large transfers use batches of up to 64 presets. A failed batch can leave earlier presets installed. Refresh before retrying an unconfirmed transfer.

Demo mode uses a simulated inventory. Live transfer and inventory matching have been tested in simulation and still need hardware verification.

## MIDI connection troubleshooting

Qennel reads CoreMIDI endpoint, entity and device names/model, accepts common OP-1 port names, rejects OP-1 field and ambiguous port pairs, and reconnects the source after a restart. If discovery fails, the interface lists online MIDI input and output labels. If USB MIDI is detected but HELLO times out, check that the OP-1 is in normal mode with compatible Kennel firmware (not USB host or disk mode).

## Capture

Connect the original OP-1 in normal USB MIDI mode. Open **capture** and choose **queue capture.knl 0.2.0** if the plugin is missing or outdated. Review the queue in **plugins**, apply it and press **T1** on the OP-1. Once it restarts, check that Capture is loaded.

- Choose **capture screen** and **save png** for a still.
- Choose **live** for a rolling preview. Frame rate depends on the display content and available MIDI bandwidth.
- Choose **record gif**, stop recording and select **save gif**. Live view and GIF recording are experimental and require Capture 0.2.0.

## Local MCP server

In **developer**, choose **connect mcp** to register Qennel with the local Codex CLI. For another trusted MCP client, configure a stdio server using the executable inside the installed bundle.

```sh
/Applications/Qennel.app/Contents/MacOS/Qennel --mcp
```

Try asking Codex to list the loaded plugins or capture the current screen. The server runs locally and exposes no public endpoint.

| Task | Tools |
| --- | --- |
| Inspect the OP-1 | `get_device_status`, `get_firmware_version`, `list_plugins`, `get_device_logs` |
| Get a PNG | `capture_screen` |
| Manage local builds | `list_firmware_builds`, `register_firmware_build`, `verify_firmware` |
| Review changes | `preview_migration`, `prepare_flash`, `get_flash_status`, `install_plugin` |

A firmware version match uses the core CRC. Use `verify_firmware` to check the full local image. `prepare_flash` queues a review. Only the user can arm a flash in Qennel. `install_plugin` currently queues a Transfer 1.0.3 review for a compatible build. Use the Plugins tab for other KNL files.

## Firmware

- **Firmware Library** monitors a selected folder and archives verified NFP 4.9.0 builds. The included profile is metadata only. The optional rebuild pipeline needs a separate trusted NFP source workspace, Python 3.14, the Blackfin toolchain and verified R246 and HK 3.4 beta 25 inputs.
- **Flash Latest** opens a migration preview. A separate native confirmation arms a single attempt. USB bootloader identification, copying, ejection and reconnection are experimental and have not been validated on hardware. Use the read-only USB diagnostic first. Do not rename a drive to force detection. Back up your device independently.

## Verification

Run `node presets.cjs` and `node preset-send.cjs` for generation, inventory and transfer checks. Run `node test.cjs` with Node.js 24 to simulate batch removal, filtering, combined replacement/removal, cancellation and an aborted transfer. Run `node capture.cjs`, `node migration.cjs` and `node interface.cjs` for additional simulated checks. `test_mcp.py` is an optional integration test requiring a separate local build fixture. Hardware verification is still pending. Back up your OP-1 before testing.

## Credits

Qennel uses the Kennel USB MIDI SysEx protocol documented in [Hundekraft’s OP-1 Workshop](https://github.com/Hundekraft/op1-workshop/blob/main/op1push.js). This is an independent project. The app bundles [capture.knl](https://github.com/nicolasfpauly/hundekraft-mods/blob/main/dist/capture.knl). Supply your own firmware.

The preview engines include adapted Hundekraft sources. See [NOTICE](dsp/NOTICE) and [LICENSE](dsp/LICENSE). Reference images are listed in [WORKSHOP-SOURCES.txt](WORKSHOP-SOURCES.txt). Font licences are included in the fonts directory.
