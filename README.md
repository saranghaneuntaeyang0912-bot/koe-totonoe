# 声ととのえ / Koe Totonoe

Windows x64用の声の整音VST3プラグイン。モノラルまたはステレオの声トラックで、静かな区間の雑音を弱め、声の強弱と出力音量を調整できます。左右別マイクの対談は中央にまとめられます。

## インストールと使い方

[Releases](../../releases) からWindows版ZIPを展開し、Koe Totonoe.vst3 フォルダーを丸ごと Windows の共通VST3フォルダー（C:\Program Files\Common Files\VST3）へコピーします。Premiere Pro のオーディオプラグインマネージャーでスキャンし、オーディオトラックミキサーで声トラックのエフェクトスロットから Koe Totonoe を選択します。

まず「自然」「標準」で再生し、語尾が消える場合は「雑音を抑える」を下げます。「原音を聴く」で比較できます。「対談を中央に」は声だけのステレオ素材向けです。削除するには、ホストを終了してコピーした Koe Totonoe.vst3 フォルダーを取り除きます。

初回の v0.1.0 は未署名です。Windows x64 Release ビルドは成功しています。Smart App Control が有効な開発機では読み込みがブロックされ、Premiere Pro での挿入と試聴は未検証です。

## Build from source

Use Visual Studio 2022 with the C++ desktop workload, Windows SDK, CMake and Git. From the repository root run:

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release --target KoeTotonoe_VST3 --parallel 2

CMake fetches JUCE 8.0.8. The plug-in bundle is under build/KoeTotonoe_artefacts/Release/VST3/. The project source is licensed under GNU AGPL version 3 (AGPL-3.0-only). See [LICENSE](LICENSE). Third-party components retain their respective notices in the JUCE source tree.

## Code signing policy

The initial Windows release is unsigned. The project is preparing to apply for free code signing provided by SignPath.io, certificate by SignPath Foundation. Approval is pending application and review. The repository owner, [saranghaneuntaeyang0912-bot](https://github.com/saranghaneuntaeyang0912-bot), is the maintainer, reviewer and release approver. Each proposed signing request requires maintainer approval and must correspond to a build of the project source in GitHub Actions.

## Privacy

The plug-in processes audio locally and has no audio upload, account or analytics feature.
