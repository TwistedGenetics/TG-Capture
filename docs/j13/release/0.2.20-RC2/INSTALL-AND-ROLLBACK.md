# TG Capture J13 0.2.20 RC2: install and go back

Apple Silicon only. A test build for a copy of a Live Set, not a production release. It replaces J12d and RC1, because all use the same plug-in identity.

## Back up

1. Save your Live Sets and quit Live and any other host.
2. In Finder choose Go > Go to Folder and enter `~/Library/Audio/Plug-Ins/Components`.
3. Copy the installed **TG Capture.component** to a folder outside Library, for example `Documents/TG Capture backup`. Keep its name.
4. For going back to J12d, download it before **27 December 2026**, when GitHub deletes it: https://github.com/TwistedGenetics/TG-Capture/actions/runs/50690527235/artifacts/17392257010

## Install

Download: https://github.com/TwistedGenetics/TG-Capture/actions/runs/51410325168/artifacts/17695691597 (sign in to GitHub first; available until 22 January 2027)

1. Open the downloaded zip, and the zip inside it. You get **TG Capture.component**, a Live folder and these documents.
2. Drag **TG Capture.component** into `~/Library/Audio/Plug-Ins/Components` and choose Replace.
3. Check that the file is the tested one. Paste this into Terminal and check that it prints `4f6cabcd10c97970c1534e1bdfb000e1d682b9b8a8388f78b22c34f78f7bde9b`:

        shasum -a 256 ~/Library/Audio/Plug-Ins/Components/"TG Capture.component"/Contents/MacOS/"TG Capture"

4. Start Live and rescan plug-ins if needed. The header must say **J13 RC2**.

The build is signed for testing only and is not notarised by Apple. If macOS blocks it, and the checksum matched, paste this into Terminal and restart Live:

    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"TG Capture.component"

## Live script

**No update needed.** The script is identical to the one from J12. If TG Capture already works as a control surface in Live, do nothing. For a new setup follow `Live/Start Here.txt`. Its title says J12b, but the steps are the same.

## Go back

1. Quit Live.
2. Replace the component with your backup.
3. Start Live and rescan. The header shows the older version.

Projects saved with RC2 open in RC1 and J12d. J12d plays finished chord banks as normal mapped instruments and ignores the settings it does not know. No version deletes recorded WAV files.
