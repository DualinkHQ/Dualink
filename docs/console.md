# Physical console view / 本体ビュー

Choose **3DS Mirroring → 3D device** in the layout menu. **3D setup** changes the model, exterior, interior and hinge. You can also reach it from Home or Controller. Rotate by dragging the housing. Scroll to zoom, double-click an empty area to return to the starting view. Use **Device only** for a transparent window. Esc or a right click restores the desktop interface. Right-drag to move the window. Scroll to resize the entire window without cropping the case. F11 also restores the viewer.

Choose a key or gamepad input under viewer settings. With an existing Luma InputRedirection service and input enabled, click the buttons or drag on the lower display. F8 toggles control in the standalone view. The demo does not send input to a console. **Controller** handles the opposite direction. Select a physical control on the lower shell and choose its PC assignment. The selector exposes the same controls for keyboard operation.

「ゲームを映す」の表示方式で「3D 本体」を選び、「3D 設定」で機種・外装・内装・角度を変えます。「ホーム」「コントローラー」の「機種とカラー」からも開けます。外装と内装は機種別に保存され、色見本、カラーコード、カラーピッカーが使えます。

- 本体をドラッグすると回転し、ホイールで拡大します。余白のダブルクリックで視点をリセットします。「本体のみ」は背景透過の別ウィンドウです。右ドラッグで移動、左ドラッグで回転、ホイールで窓ごとサイズ変更、Esc・F11 または右クリックで通常表示へ戻ります。
- PC から実機を操作するときは Luma の InputRedirection を別に有効にし、3DSミラーリングで入力をオンにします。キー・パッド割り当てはビューアの設定で変更します。「本体のみ」では F8 で切り替えます。下画面は遠近を補正してタッチ位置に戻します。デモから本体へ操作は送信されません。
- 3DS から PC への操作設定は「コントローラー」を使います。本体図でボタンをクリックし、PC に送るキーと動作を割り当てます。

## Identification and hinge

The paired homebrew client sends its model from CFG. The desktop associates that report with the authenticated peer address. A remembered address is a hint, not proof of the identity of a subsequent NTR source. Select the exact model manually when the address changes or when two devices share an address over time. The default New 3DS XL preview alone never enables New-only inputs.

本体の機種名は Dualink 同士の認証後に受け取り、アドレスと関連付けて記憶します。NTR だけでは機種・色・開き角度は取得できません。IP の変更や再利用時は手動で選び直してください。PTMU で読める開閉は二値です。同期オンなら開状態に手動の角度、閉状態に 0° を使います。スリープと開閉は別の状態です。無線の切断で最後の通知が失われる場合があります。オンラインの実測値がなければ手動の角度を表示します。初代 2DS は一体型です。

## Published dimensions / 公称寸法

Each model name links to Nintendo's specifications and control diagrams. Dimensions are millimetres. The first three numbers are width, depth and overall thickness when folded. The original 2DS uses a single wedge-shaped housing. The screen columns give active width and height, excluding bezels. Within each model the upper and lower displays have exactly the same physical height. At an oblique viewing angle their projected heights can differ.

各機種名は任天堂の仕様表と各部の説明へのリンクです。単位は mm、外形は幅 × 奥行き × 厚さです。折りたたみ機は閉じた状態、初代 2DS は一体型の外形です。画面寸法は額縁を除いた表示領域です。全機種で上下の画面は同じ高さで設計しています。開き角や視点によって投影後の見かけの高さは変化します。

| Model / 機種 | Case / 外形 | Upper display / 上画面 | Lower display / 下画面 |
| --- | --- | --- | --- |
| [3DS](https://www.nintendo.co.jp/hardware/3dsseries/3ds/index.html) | 134 × 74 × 21 | 76.8 × 46.08 | 61.44 × 46.08 |
| [3DS XL / LL](https://www.nintendo.co.jp/hardware/3dsseries/3dsll/index.html) | 156 × 93 × 22 | 106.2 × 63.72 | 84.96 × 63.72 |
| [2DS](https://www.nintendo.co.jp/hardware/3dsseries/2ds/index.html) | 144 × 127 × 20.3 | 76.8 × 46.08 | 61.44 × 46.08 |
| [New 3DS](https://www.nintendo.co.jp/hardware/3dsseries/new3ds/index.html) | 142 × 80.6 × 21.6 | 84.6 × 50.76 | 67.68 × 50.76 |
| [New 3DS XL / LL](https://www.nintendo.co.jp/hardware/3dsseries/new3dsll/index.html) | 160 × 93.5 × 21.5 | 106.2 × 63.72 | 84.96 × 63.72 |
| [New 2DS XL / LL](https://www.nintendo.co.jp/hardware/new2dsll/spec.html) | 159.36 × 86.36 × 20.8 | 106.2 × 63.72 | 84.96 × 63.72 |

## Estimated profiles / 写真から推定した外形

The separate lid and base thicknesses, pivot dimensions, rim gap, slider travel, camera recesses, corner radii and button locations are model parameters estimated from product views. Nintendo publishes the total thickness in the linked specifications. No separate factory measurements or physical caliper readings were available. The decimals below document the chosen geometry, without implying measurement precision.

任天堂の仕様にあるのは折りたたみ時の総厚です。下表は公式の正面図や写真を参考に決めた描画用の値です。上蓋と下部の個別の厚み、ヒンジの半径、縁の隙間、スライダー、カメラ、角の丸み、ボタン位置は推定です。小数点以下の数値は実装値で、メーカー公称値や実測精度を示すものではありません。

| Model | Lid including rim / 上蓋 | Base including rim / 下部 | Pivot radius / 軸半径 | Pivot to front edge / 軸から前縁 |
| --- | ---: | ---: | ---: | ---: |
| 3DS | 6.65 | 13.75 | 4.70 | 69.30 |
| 3DS XL / LL | 6.60 | 14.80 | 5.50 | 87.50 |
| New 3DS | 6.90 | 14.10 | 5.25 | 75.35 |
| New 3DS XL / LL | 6.75 | 14.15 | 5.55 | 87.95 |
| New 2DS XL / LL | 5.05 | 15.15 | 5.30 | 81.06 |

The sides were checked against Nintendo's [New 3DS XL folded view](https://www.nintendo.co.jp/hardware/3dsseries/new3dsll/img/gallery/gallery-04.jpg), [hinge detail](https://www.nintendo.co.jp/hardware/3dsseries/new3dsll/img/gallery/gallery-05.jpg), [New 2DS XL side](https://www.nintendo.co.jp/hardware/3dsseries/new2dsll/img/gallery/gallery-03.jpg), [New 2DS XL rear](https://www.nintendo.co.jp/hardware/3dsseries/new2dsll/img/gallery/gallery-07.jpg) and [2DS profile](https://www.nintendo.co.jp/hardware/3dsseries/2ds/img/gallery/gallery-03.jpg). Front and rear views informed the placement of each display relative to the hinge. The upper and lower shells share a pivot-to-front length, so their front edges meet in projection when folded. The pivot sits 1.45 mm above the two inner surfaces. Each perimeter rises 1.15 mm, leaving 0.60 mm between rims while the recessed centre allows space for controls. The lid, gap and base together match each model's nominal thickness. The original 2DS has no rotating lid. No manufacturer artwork, logos or system software are embedded.

上蓋と下部の軸から前縁までの距離を共通にし、閉じたときに縁が一致するようにしました。回転の中心とヒンジ円筒は同軸です。軸は操作面から 1.45 mm、縁は両側とも 1.15 mm 高くし、閉時の縁同士に 0.60 mm の隙間を残しています。上蓋と下部にこの隙間を加えた値が公称の総厚です。初代 2DS は上側が厚く、手前に向かって薄い一体型です。任天堂の写真・ロゴ・システムソフトウェアは同梱していません。

Rendering uses depth-tested 3D geometry generated in C++. A worker rasterizes the housing when appearance, size or pose changes. Independent Qt scene graph textures update live images. A depth-aware ID surface supports picking, and an inverse projected plane maps touch coordinates. See [libctru PTMU](https://github.com/devkitPro/libctru/blob/v2.7.0/libctru/include/3ds/services/ptmu.h) for the console's lid-state interface.
