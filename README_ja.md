# picoruby-cyw43-ap

Raspberry Pi Pico WとPico 2 WへDHCP付きWi-Fiアクセスポイントを追加する、
PicoRuby本体とは別に開発しているmrbgemです。`picoruby-cyw43`に依存し、
Pico SDKの公開インターフェースを使用します。PicoRuby coreへのpatchは不要です。
このgemが提供するのはAPとDHCPの機能であり、HTTPサーバーは含みません。

[English README](README.md)

## R2P2への導入

このリポジトリをPicoRubyリポジトリと同じ階層に置きます。現在のR2P2のCMake
ソース検出から参照できるよう、PicoRuby側にGit管理外のsymlinkを作成します。

```sh
cd /path/to/picoruby
ln -s ../../picoruby-cyw43-ap mrbgems/picoruby-cyw43-ap
```

使用するR2P2 build configにgemを追加します。

```ruby
conf.gem gemdir: "#{MRUBY_ROOT}/mrbgems/picoruby-cyw43-ap"
```

mrbgemの依存関係により、ビルド時には`picoruby-cyw43`が先に読み込まれます。
実行時は次の順序でrequireしてください。

```ruby
require "cyw43"
require "cyw43/ap"
```

ビルドコマンドの例です。

```sh
R2P2_NO_SHARED_ALLOC=1 rake r2p2:femtoruby:pico_w:prod
rake r2p2:femtoruby:pico2_w:prod
rake r2p2:picoruby:pico2_w:prod
```

Pico Wのフル構成は、デフォルトのshared allocatorではRP2040のRAM容量を
超える場合があります。最初のコマンドはリンクを検証済みの省メモリ構成です。

## 基本的な使い方

```ruby
require "cyw43"
require "cyw43/ap"

CYW43.init("JP")
raise "AP start failed" unless CYW43::AP.enable("PicoRuby-AP", "12345678")

puts CYW43::AP.active?
puts CYW43::AP.ssid
puts CYW43::AP.ipv4_address
puts CYW43::AP.ipv4_netmask
puts CYW43::AP.client_count
CYW43::AP.stations.each { |mac| puts mac }
CYW43::AP.leases.each { |lease| p lease }

CYW43::AP.disable
```

APネットワークとDHCPサーバーを一体で変更するには、設定Hashを第3引数
（`auth`を明示する場合は第4引数）へ渡します。

```ruby
CYW43::AP.enable(
  "PicoRuby-AP",
  "12345678",
  {
    ipv4_address: "10.0.0.1",
    netmask: "255.255.255.0",
    dhcp_start: "10.0.0.10",
    lease_count: 8,
    lease_time: 3600,
    router: "10.0.0.1",
    dns: "1.1.1.1"
  }
)
```

SSIDとパスワードは実際の用途に合わせて変更してください。SSIDは1〜32バイト、
パスワードは8〜63バイトです。認証方式のデフォルトはWPA2/AES PSKで、Pico SDKの
認証値を第3引数へ指定することもできます。DHCPは4つのクライアントアドレス
（ホスト番号2〜5）を配布します。SDKのデフォルト設定ではAPが
`192.168.4.1`、割り当て範囲が`192.168.4.2`〜`192.168.4.5`です。

## サンプル

- [最小HTTPサーバー](example/pico_w_ap_http_server.rb)：APに接続したブラウザへ
  plain textを返します。
- [AP版Pico Timer](example/pico_w_ap_timer.rb)：Set、Start、Stop、Reset、満了、
  手動の状態更新を備えたフィジビリティ例です。実装は
  [`example/pico_w_ap_timer/`](example/pico_w_ap_timer/)でTimer状態、LED、HTTP、
  アプリケーション制御に分かれ、入口ファイルは起動だけを担当します。
  GP15 → 330 Ω抵抗 → LEDのアノード（長い脚）、LEDのカソード（短い脚）→ GND
  の順に接続すると、満了時に点灯し、LED Off、Reset、または次の開始まで
  点灯を保持します。開始操作は計測中にRestart、一時停止中にResume、それ以外は
  Startと表示します。Resumeは残り時間から再開し、Restart、Set、Reset後のStart、
  満了後のStartは保存した設定秒数から開始します。GP16とGNDの間にnormally openの
  タクトスイッチを接続すると、1回の押下で計測中はStop、一時停止中はResume、
  満了LED点灯中はLED Off、それ以外の停止中はStartとして操作できます。
  ブラウザ表示はPico側の状態を定期取得し、物理スイッチによる操作、残り時間、
  満了LEDを自動反映します。通信が切れた場合は再試行し、再接続後にPico側の
  状態へ同期します。
- [同時HTTPリクエスト診断](example/pico_w_ap_http_concurrent_test.rb)：
  ブラウザから実行する診断用で、製品向けサーバーではありません。

HTTPのサンプルでは、build configに`picoruby-socket`も追加し、実行時に
`require "socket"`してください。SSIDとパスワードは公開用のサンプル値です。
実際の認証情報をGitへcommitしないでください。各サンプルは終了時にsocketを
閉じてAPを停止します。Timerは事前コンパイルした`.mrb`を使い、Pico 2 W +
mruby/cの実機で操作と後始末を確認済みです。Pico Wとmrubyの実機動作は未検証です。
GP15の外付けLEDは、ブラウザを閉じた状態での満了、LED Off、Reset、再開始、
Ctrl+C終了時の消灯をPico 2 W + mruby/cの実機で確認済みです。
[ホスト用スモークテスト](example/pico_w_ap_timer_host_smoke.rb)はCRubyと
PicoRuby hostで実行できます。

TimerをPicoへ転送する際は、コンポーネントを依存順に並べ、入口ファイルを最後に
指定して1つの`.mrb`へコンパイルします。

```sh
PICORUBY_ROOT=/path/to/picoruby
"$PICORUBY_ROOT/build/host/bin/mrbc" -o pico_w_ap_timer.mrb \
  example/pico_w_ap_timer/state.rb \
  example/pico_w_ap_timer/status_led.rb \
  example/pico_w_ap_timer/expiry_led.rb \
  example/pico_w_ap_timer/control.rb \
  example/pico_w_ap_timer/button.rb \
  example/pico_w_ap_timer/http.rb \
  example/pico_w_ap_timer/app.rb \
  example/pico_w_ap_timer.rb
```

### Timerの自動起動

生成した`pico_w_ap_timer.mrb`をPicoの`/home/app.mrb`として転送すると、次回以降は
通常起動時にR2P2が自動でTimerを開始します。既存の`/home/app.rb`より
`/home/app.mrb`が優先されるため、既存ファイルがある場合は上書きせず事前に退避して
ください。USBを抜いてから再接続すると、追加操作なしで`PicoRuby-Timer`が現れます。

実行中にCtrl+Cを送ると、HTTP socket、AP、内蔵状態LED、GP15満了LEDを停止して
shellへ戻ります。自動起動を無効にする場合は、shellで`/home/app.mrb`を別名へ移動して
から再起動してください。起動時に問題がある場合は、起動直後の案内中に`s`を押して
`/etc/init.d/r2p2`をskipするとshellへ入れます。APが予期せず停止した場合も同じ後始末を
行ってshellへ戻り、次の通常再起動でTimerを再度自動起動します。

Issue #42のブザーは保留中のため、現在の構成にPWM出力はありません。追加時には
Ctrl+Cと異常終了の両方でPWMを停止する必要があります。

## API

- `CYW43::AP.enable(ssid, password, auth = WPA2_AES_PSK, config = nil) -> bool`
- `CYW43::AP.disable -> bool`
- `CYW43::AP.active? -> bool`
- `CYW43::AP.ssid -> String | nil`
- `CYW43::AP.ipv4_address -> String | nil`
- `CYW43::AP.ipv4_netmask -> String | nil`
- `CYW43::AP.client_count -> Integer`
- `CYW43::AP.stations -> Array<String>`
- `CYW43::AP.leases -> Array<Hash>`

`client_count`と`stations`は、APへWi-Fiで関連付け中の端末をPico SDKから
取得します。`stations`の各要素は小文字のMACアドレスです
（例：`"aa:bb:cc:dd:ee:ff"`）。AP停止中または端末未接続時は0と空配列を返します。

`leases`は、このgemのDHCPサーバーがACKした有効なleaseだけを返します。
各Hashは`:mac_address`、`:ipv4_address`、`:remaining_seconds`を持ちます。
DHCP OFFER中の端末は含めません。そのため、関連付け済みでもDHCP ACK前の端末は
`stations`には現れ、`leases`には現れません。DHCP RELEASE、期限切れ、AP停止・再起動で
該当情報は消えます。返される配列・文字列・Hashは内部テーブルのコピーです。

mruby/cとの互換性のため、設定Hashは`{}`で囲んで渡します。
設定Hashでは`:ipv4_address`、`:netmask`、`:dhcp_start`、`:lease_count`、
`:lease_time`、`:router`、`:dns`を指定できます。省略した項目は以下の
デフォルト値を使用します。`:ipv4_address`を変更して`:router`を省略した場合、
routerには変更後のAPアドレスを使用します。

- APアドレス: `192.168.4.1`
- ネットマスク: `255.255.255.0`
- DHCP範囲: `192.168.4.2`から4件
- lease時間: 86400秒（24時間）
- router option: APアドレス
- DNS option: 配布しない

`lease_count`は1〜16です。ネットマスクは連続している必要があり、APアドレスと
全leaseアドレスは同一subnet内の利用可能なアドレスでなければなりません。
network address、broadcast address、AP自身、subnet外、重複、末尾を超える範囲は
拒否します。不正な設定ではAPを開始せず`false`を返します。DNS optionはクライアントへ
利用先を通知するだけで、このgemはDNSサーバーや転送機能を実装しません。

PicoRuby PR #489からの移行用に、`CYW43::AP`の下で
`enable_ap_mode`、`disable_ap_mode`、`ap_active?`、`ap_ssid`、
`ap_ipv4_address`、`ap_ipv4_netmask`も使用できます。このgemは
トップレベルの`CYW43`クラスにはメソッドを追加しません。

## 検証状況と制限

Pico 2 W + mruby/c・mruby、Pico W + mruby/cでコンパイルとリンクを
検証済みです。AP、DHCP、停止、再有効化、force init時のcleanup、STAのみの
回帰はPico 2 W + mruby/cの実機で確認しました。他のボード・VM構成は実機未検証です。
検証経緯とsocket/Core側の後続課題は[TODO_ja.md](TODO_ja.md)およびリンク先の
Issueに記録しています。HTTPサンプルは、このgemのAP/DHCP実装には含まれません。

APインターフェースは1つ、DHCP leaseは最大16件です。DNSサービス、NAT、
キャプティブポータル、内蔵HTTPサーバーはありません。
STAは引き続き`picoruby-cyw43`が担当します。

`CYW43::AP.disable`はAP停止前にDHCP UDP PCBとleaseを解放します。mrubyの
finalizerと`CYW43.init(force: true)`のcleanup経路でもAP/DHCPを停止します。
Pico SDKを直接deinitするnative applicationは、事前に
`picoruby_cyw43_ap_prepare_deinit()`を呼んでください。

## ライセンスと帰属表示

MIT Licenseです。詳細は[LICENSE](LICENSE)を参照してください。
`ports/rp2040/ap_dhcp_server.c`はTinyUSBのnetworking helperを基にしており、
PicoRuby PR #489に由来するSergey Fetisovの著作権表示とMIT noticeを保持します。
