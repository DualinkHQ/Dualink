# Physical console view / 本体ビュー

Choose **Game viewer → 3D device** in the layout menu. **3D setup** changes the model, exterior, interior and hinge. You can also reach it from Connections or Controller. Rotate by dragging the housing. Scroll to zoom, double-click an empty area to return to the starting view. Use **Device only** for a transparent window. Esc or a right click restores the desktop interface. In this mode Alt + left drag or middle drag moves the window. Ctrl + wheel changes its size.

Choose a key or gamepad input under viewer settings. With an existing Luma InputRedirection service and input enabled, click the buttons or drag on the lower display. F8 toggles control in the standalone view. The demo does not send input to a console. **Controller** handles the opposite direction. Select a physical control on the lower shell and choose its PC assignment. The selector exposes the same controls for keyboard operation.

「ゲームビューア」の表示方式で「3D 本体」を選び、「3D 設定」で機種・外装・内装・角度を変えます。「接続」「コントローラー」の「機種とカラー」からも開けます。外装と内装は機種別に保存され、色見本、カラーコード、カラーピッカーが使えます。

- 本体をドラッグすると回転し、ホイールで拡大します。余白のダブルクリックで視点をリセットします。「本体のみ」は背景透過の別ウィンドウです。Alt＋左ドラッグまたは中央ドラッグで移動、Ctrl＋ホイールでサイズ変更、Esc または右クリックで通常表示へ戻ります。
- PC から実機を操作するときは Luma の InputRedirection を別に有効にし、ゲームビューアで入力をオンにします。キー・パッド割り当てはビューアの設定で変更します。「本体のみ」では F8 で切り替えます。下画面は遠近を補正してタッチ位置に戻します。デモから本体へ操作は送信されません。
- 3DS から PC への操作設定は「コントローラー」を使います。本体図でボタンをクリックし、PC に送るキーと動作を割り当てます。

## Identification and hinge

The paired homebrew client sends its model from CFG. The desktop associates that report with the authenticated peer address. A remembered address is a hint, not proof of the identity of a subsequent NTR source. Select the exact model manually when the address changes or when two devices share an address over time. The default New 3DS XL preview alone never enables New-only inputs.

本体の機種名は Dualink 同士の認証後に受け取り、アドレスと関連付けて記憶します。NTR だけでは機種・色・開き角度は取得できません。IP の変更や再利用時は手動で選び直してください。PTMU で読める開閉は二値です。同期オンなら開状態に手動の角度、閉状態に 0° を使います。スリープと開閉は別の状態です。無線の切断で最後の通知が失われる場合があります。オンラインの実測値がなければ手動の角度を表示します。初代 2DS は一体型です。

## Model basis

The six procedural models use nominal device widths, display sizes and aspect ratios. Buttons, camera wells, shell bevels, grain, speaker grilles, reflections and case thickness profiles are visual approximations. The application does not include manufacturer photography, logos or system software.

| Model | Upper display (mm) | Lower display (mm) |
| --- | --- | --- |
| [3DS](https://www.nintendo.co.jp/hardware/3dsseries/3ds/index.html) | 76.8 × 46.08 | 61.44 × 46.08 |
| [3DS XL / LL](https://www.nintendo.co.jp/hardware/3dsseries/3dsll/index.html) | 106.2 × 63.72 | 84.96 × 63.72 |
| [2DS](https://www.nintendo.co.jp/hardware/3dsseries/2ds/index.html) | 76.8 × 46.08 | 61.44 × 46.08 |
| [New 3DS](https://www.nintendo.co.jp/hardware/3dsseries/new3ds/index.html) | 84.6 × 50.76 | 67.68 × 50.76 |
| [New 3DS XL / LL](https://www.nintendo.co.jp/hardware/3dsseries/new3dsll/index.html) | 106.2 × 63.72 | 84.96 × 63.72 |
| [New 2DS XL / LL](https://www.nintendo.co.jp/hardware/new2dsll/spec.html) | 106.2 × 63.72 | 84.96 × 63.72 |

Rendering uses depth-tested 3D geometry generated in C++. One worker per active view rasterizes the case when its appearance, size or pose changes. Independent Qt scene graph textures update the live panels without rebuilding the housing each frame. A depth-aware ID surface supports picking, and the inverse projected plane maps touch positions. Hinge source: [libctru PTMU](https://github.com/devkitPro/libctru/blob/v2.7.0/libctru/include/3ds/services/ptmu.h).
