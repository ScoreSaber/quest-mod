# ScoreSaber Quest

ScoreSaber implementation for Quest.

Currently should be almost 1:1 to the PC version of ScoreSaber, though some features are missing / different which can be seen [here](https://github.com/ScoreSaber/ScoreSaber-Quest/issues?q=is%3Aissue+is%3Aopen+label%3Afeature-parity)

If you are a user looking to install ScoreSaber on Quest, download the latest official `.qmod` from GitHub Releases.

## Building

Requires [QPM](https://github.com/QuestPackageManager/QPM.CLI), CMake, Ninja, and an Android NDK (write its path into `ndkpath.txt` in the repo root).

```sh
qpm restore   # fetch dependencies into extern/
qpm s build   # configure + build into build/
```

To package a `.qmod`: `qpm qmod build`, then `pwsh ./scripts/createqmod.ps1 ScoreSaber`. Note that locally built qmods will not authenticate with ScoreSaber unless official or development upload-trust metadata is provided.

## Credits

-  [RedBrumbler](https://github.com/RedBrumbler), [Optimus](OptimusChen) - UI Implementation
-  [Qwasyx](https://github.com/Qwasyx) - Maintainer
-  [zoller27osu](https://github.com/zoller27osu), [Sc2ad](https://github.com/Sc2ad) and [jakibaki](https://github.com/jakibaki) - [beatsaber-hook](https://github.com/sc2ad/beatsaber-hook)
-  [raftario](https://github.com/raftario)
-  [Lauriethefish](https://github.com/Lauriethefish) and [danrouse](https://github.com/danrouse) for [this template](https://github.com/Lauriethefish/quest-mod-template)
