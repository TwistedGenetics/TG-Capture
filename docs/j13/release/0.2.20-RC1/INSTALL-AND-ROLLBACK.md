# TG Capture J13 0.2.20 RC1: install, back up, go back

Apple Silicon only. This is a test build for a copy of a Live Set, not a production release. It replaces J12d, because both use the same plug-in identity.

## 1. Download

- J13: https://github.com/TwistedGenetics/TG-Capture/actions/runs/51172897253/artifacts/17595958663 (sign in to GitHub first; available until 21 January 2027)
- J12d, for going back: https://github.com/TwistedGenetics/TG-Capture/actions/runs/50690527235/artifacts/17392257010 (**expires 27 December 2026, so download it now**)

GitHub's file is a zip. If there is another zip inside, open that too. You get a folder called "package" with **TG Capture.component**, a Readme and a Live folder.

## 2. Back up J12d

1. Save your Live Sets and quit Live and any other host.
2. In Finder choose Go > Go to Folder and enter `~/Library/Audio/Plug-Ins/Components`.
3. Copy **TG Capture.component** to a folder outside Library, for example `Documents/TG Capture J12d backup`. Keep its name.
4. Copy your preset folder and any Live Sets you will test with.

Also look in `/Library/Audio/Plug-Ins/Components` (without the ~). There should be only one TG Capture in total.

## 3. Install J13

1. Drag the new **TG Capture.component** into `~/Library/Audio/Plug-Ins/Components` and choose Replace.
2. To check that the file is the tested one, paste this into Terminal:

        shasum -a 256 ~/Library/Audio/Plug-Ins/Components/"TG Capture.component"/Contents/MacOS/"TG Capture"

   It should print `d6cd3c42aacc950b95121c94f44bc2cf4d6fdbf1114955ece60bc4aac633daf1`.
3. Start Live. In Settings > Plug-Ins, rescan if needed. The header should say **J13**.

The build is signed for testing only and is not notarised by Apple. If macOS blocks it, and the check in step 2 matched, paste this into Terminal and restart Live:

    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"TG Capture.component"

## 4. Live script

It has not changed since J12d. If TG Capture already works as a control surface in Live, do nothing. For a new setup, follow `Live/Start Here.txt`. Its title still says J12b, but the steps are the same.

## 5. Go back to J12d

1. Quit Live.
2. Delete the J13 component from `~/Library/Audio/Plug-Ins/Components` and copy your J12d backup into its place.
3. Start Live and rescan. The header should say **J12d**.

Projects saved with J13 opened in J12d in the comparison tests. Finished chord banks play as normal mapped instruments, and J12d ignores the chord settings. Recorded WAV files are never deleted by either version.
