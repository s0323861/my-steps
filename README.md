# Step Counter - 毎日の歩数記録ツール

Mac のターミナルから毎日の歩数を記録するシンプルな C++ CLI ツールです。

## 機能

- 今日の歩数を記録（同じ日に再実行すると上書き）
- 今日の記録を表示
- 全記録の一覧表示
- 簡単な統計（合計・平均・最高記録）

データは `steps.txt` に保存されます（テキスト形式なので GitHub やさくらインターネットに置きやすいです）。

## ビルド方法

```bash
cd step_counter
make
```

または直接:

```bash
g++ -std=c++17 -Wall -O2 -o step_counter step_counter.cpp
```

## 使い方

```bash
# 今日の歩数を記録（例: 8234歩）
./step_counter 8234

# 今日の記録を確認
./step_counter today

# 全記録を表示
./step_counter list

# 統計を表示
./step_counter stats

# ヘルプ
./step_counter help
```

## データ形式 (steps.txt)

```
# date steps
2026-12-20 7542
2026-12-21 10234
2026-12-22 8910
```

## パスを通してどこからでも使えるようにする（おすすめ）

```bash
# 例: ~/bin に配置して PATH に追加
mkdir -p ~/bin
cp step_counter ~/bin/
# ~/.zshrc や ~/.bash_profile に以下を追加
export PATH="$HOME/bin:$PATH"
```

これでどのディレクトリからでも `step_counter 8000` と入力できるようになります。

## GitHub に自動でバックアップする（おすすめ）

1. GitHub にリポジトリを作成（例: `my-steps`）
2. このディレクトリを clone して、プログラムと Makefile を置く
3. 記録後に push するシェルスクリプトを作る

例: `record_and_push.sh`

```bash
#!/bin/zsh
# 使い方: ./record_and_push.sh 8500

cd ~/path/to/your/steps-repo   # リポジトリのパスに変更
./step_counter "$1"
git add steps.txt
git commit -m "steps: $(date +%Y-%m-%d) $1 steps"
git push
```

`chmod +x record_and_push.sh` して使います。

## さくらインターネットに置く場合

さくらレンタルサーバのホームディレクトリに `steps.txt` を置き、scp でアップロードする方法もあります。

```bash
# 記録後にアップロードする例
scp steps.txt yourname@yourserver.sakura.ne.jp:~/steps/
```

## さらに面白くするアイデア

1. **週間・月間グラフ**  
   Python や gnuplot で `steps.txt` から折れ線グラフを生成する。

2. **目標達成通知**  
   1日 8000 歩などの目標を設定し、達成したらターミナルに色付きメッセージや `afplay` で音を鳴らす。

3. **Health アプリ連携（macOS）**  
   Shortcuts アプリや `shortcuts` コマンド、または AppleScript で Health から歩数を取得して自動入力する。

4. **ストリーク（連続記録日数）**  
   「何日連続で記録したか」を表示する機能を追加。

5. **GitHub Actions で可視化**  
   リポジトリに README を置き、Actions で自動的にグラフ画像を生成して README に埋め込む（Shields.io や QuickChart も便利）。

6. **iPhone のショートカットと連携**  
   Shortcuts で歩数を取得 → クリップボードにコピー → Mac 側で `pbpaste` して記録、という流れも作れます。

楽しんで記録してください！
