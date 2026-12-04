/*
   - Scene_Menu.cpp -
*/
#include "Scene_Menu.h"

//依存関係.
#include "../GameData.h"
#include "../GameManager.h"
#include "../Configs/Config_Menu.h"
#include "../BGManager.h"
//参照.
static GameData*    gameData;
static GameManager* gameMng;
static BGManager*   bgMng;
//参照(KRライブラリ)
static SoundMng*    soundMng;
static InputMng*    inputMng;
static SceneMng*    sceneMng;

// ▼*---=[ function ]=---*▼ //

//ゲームモードを開始する(エンドレス・チュートリアル共通).
static void StartGame(StageType stage, BGType bg, const MY_STRING& bgmName, int bgmVolume) {

	sceneMng->SetScene(_T("Game"));	//ゲームシーンへ.
	gameData->stage = stage;		//ステージ種別.
	bgMng->SetBgType(bg);			//背景変更.

	//プレイログに記録(チュートリアルのみ)
	if (stage == StageType::Tutorial) {
		gameMng->WritePlayLog(stage);
	}

#if !defined BGM_NONE
	//BGMを切り替え.
	soundMng->StopAll();
	if (auto i = soundMng->Get(bgmName)) {
		i->Play(true, bgmVolume);
	}
#endif
}

//操作説明の文言(操作端末ごとに変える).
static vector<MY_STRING> GetOperateLines() {

#if defined INPUT_CHANGE_ARCADE
	return { _T("選択: レバー"), _T("決定: 左上ボタン") };
#else
	//最後の操作端末を取得.
	switch (gameMng->GetLastInputDevice())
	{
		case InputDevice::PadXbox:
			return { _T("選択: 左スティック"), _T("決定: Aボタン") };

			//キーボード、または想定外の端末.
		default:
			return { _T("選択: ↑/↓/W/S"), _T("決定: SPACE") };
	}
#endif
}

// ▼*---=[ MenuCursor ]=---*▼ //

//set.
void MenuScene::MenuCursor::SetCursorRotSpeed(double speed) {
	cursorRotSpeed = speed;
}

//カーソル移動(上下端でループ).
void MenuScene::MenuCursor::Move(int dir, int count) {
	cursorIdx = (cursorIdx + dir + count) % count;
}

//リセット.
void MenuScene::MenuCursor::Reset() {
	cursorIdx = 0;
	Update(0);
}

//更新.
void MenuScene::MenuCursor::Update(double counter) {

	//回転角度を速度に応じて進める.
	cursorRotAngle += cursorRotSpeed * Config::MenuCursor::CURSOR_ROT_BASE * M_PI;
	//回転速度を標準速度(1.0)へ滑らかに戻す.
	cursorRotSpeed += (1.0 - cursorRotSpeed) * Config::MenuCursor::CURSOR_ROT_RETURN;
	//カーソル裏表値.
	cursorWave = sin(cursorRotAngle);
	//装飾線の明滅.
	linePulse = sin(counter / 100.0 * M_PI);

	//タイトル両脇の矢印演出.
	const double delay[2] = { 0, 20 };

	for (int i = 0; i < 2; i++) {
		//進行率.
		const double rate = Calc::AnimLoopRate(counter - delay[i], 120);

		//移動量と透明度.
		arrow[i].move = Calc::AnimEase(EaseType::OutInQuad, rate);
		arrow[i].alpha = sin(rate * M_PI);
	}
}

// ▼*---=[ MenuScene ]=---*▼ //

//選択肢データの作成.
//項目を増やす時は、ここに1つ足すだけでよい.
void MenuScene::InitOptions() {

	/*
	   label    : 選択肢の文字
	   lore     : 右下の説明文
	   movieKey : 右上で再生する動画の保存名
	   onSelect : 選択肢を押した時の処理
	*/
	options = {
		//[0] エンドレスモード.
		{
			.label = _T("ゲーム開始"),
			.lore = {
				_T("ゲームオーバーになるまで続くエンドレスモードです。"),
				_T("ハイスコアを目指しましょう！"),
				_T(""),
				_T("[スコア]"),
				_T("隕石を破壊　　: +500"),
				_T("アイテムを取る: +100"),
				_T("タイムボーナス: 1秒ごとに+10")
			},
			.movieKey = _T("menu_movie1"),
			.onSelect = []() {
				//エンドレスモードでゲーム開始.
				StartGame(StageType::Endless, BGType::Space3D, gameMng->GetGameSceneBgm(), Config::BGM_VOLUME_ENDLESS);
			}
		},
		//[1] チュートリアル.
		{
			.label = _T("チュートリアル"),
			.lore = {
				_T("基本操作やルールを確認できます。"),
				_T("初めて遊ぶ方におすすめです。"),
				_T(""),
				_T("STEP1: 基本操作"),
				_T("STEP2: アイテム"),
				_T("STEP3: 反射"),
				_T("STEP4: スコア")
			},
			.movieKey = _T("menu_movie2"),
			.onSelect = []() {
				//チュートリアルモードでゲーム開始.
				StartGame(StageType::Tutorial, BGType::Tile, _T("BGM_Tutorial"), Config::BGM_VOLUME_TUTORIAL);
			}
		},
		//[2] 設定.
		//【TODO】これから作る.
		/*
		{
			.label = _T("設定"),
			.lore = {
				_T("設定画面に移動します。")
			},
			.movieKey = _T("menu_movie3"),
			.onSelect = []() {
				Debug::Log(_T("設定画面に移動する"));
			}
		},
		*/
		//[3] タイトルへ戻る.
		{
			.label = _T("タイトルに戻る"),
			.lore = {
				_T("タイトル画面に戻ります。")
			},
			.movieKey = _T("menu_movie3"),
			.onSelect = []() {
				//タイトルシーンへ移動.
				sceneMng->SetScene(_T("Title"));
				App::Reset();
			}
		},
	};

	//サムネ動画を取得.
	for (auto& i : options) {
		Graph* graph;
		//取得成功できるかチェック.
		if (GraphMng::TryGet(i.movieKey, &graph)) {
			i.movie = graph;
		}
	}
}

//再生する動画を取得.
Graph* MenuScene::GetPlayMovie() {
	return options[mCursor.cursorIdx].movie;
}

//初期化.
void MenuScene::Init() {

	//参照取得.
	gameData = ManagerInsts::Get<GameData>();
	gameMng  = ManagerInsts::Get<GameManager>();
	bgMng    = ManagerInsts::Get<BGManager>();
	soundMng = ManagerInsts::Get<SoundMng>();
	inputMng = ManagerInsts::Get<InputMng>();
	sceneMng = ManagerInsts::Get<SceneMng>();
	
	//フォント取得.
	fontLarge = gameData->fonts.at("jp-size4").GetFont();
	fontSmall = gameData->fonts.at("jp-size2").GetFont();

	//選択肢データの作成.
	InitOptions();
	//リセット.
	Reset();
}

//リセット.
void MenuScene::Reset() {

	counter = 0;		//経過時間を戻す.
	isBlink = false;	//点滅も戻す.

	tmBlink.Start();
	mCursor.Reset();

	//レイアウトの計算.
	CalcMenuRect();
}

//入った瞬間.
void MenuScene::Enter() {

	//レイアウトの計算.
	CalcMenuRect();

	//動画再生.
	if (auto i = GetPlayMovie()) {
		i->PlayMovie(PlayTypeID::Loop, true);
	}
}

//抜けた瞬間.
void MenuScene::Exit() {
	StopAllMovie();
}

//更新.
void MenuScene::Update() {

	//カーソル移動操作(長押しにも対応)
	{
		int dir = 0; //移動方向(-1:上 / +1:下)

		if (inputMng->IsPushActionTime(_T("MenuUp"))   % 20 == 1) { dir -= 1; }
		if (inputMng->IsPushActionTime(_T("MenuDown")) % 20 == 1) { dir += 1; }

		//移動したら.
		if (dir != 0) {
			mCursor.Move(dir, OptionCount()); //カーソル移動.
			OnCursorMove();					  //カーソル移動時の共通処理.
		}
	}

	//点滅終了.
	if (tmBlink.GetPassTime() <= 0) {
		isBlink = false;
	}

	//決定操作.
	if (inputMng->IsPushActionTime(_T("MenuNext")) == 1) {

		//選んだ選択肢の処理(ラムダ式)を実行.
		const auto& onSelect = options[mCursor.cursorIdx].onSelect;
		if (onSelect) { onSelect(); }

		//サウンド.
		if (auto i = soundMng->Get(_T("MenuOK"))) {
			i->Play(false, 70);
		}
	}

	//カウンター.
	counter += 1;
	//カーソル更新.
	mCursor.Update(counter);
}

//描画.
void MenuScene::Draw() {
	//部位ごとの描画.
	DrawBG();
	DrawTopText();
	DrawOptions();
	DrawCursor();
	DrawThumbnail();
	DrawGuideLines();
	DrawPanelDescOperate();
	DrawPanelDescMode();
}

//[描画] メニュー全体の背景.
void MenuScene::DrawBG() {
	//裏を暗くする.
	DrawMode::Exe(
		DrawModeID::None, DrawBlendModeID::Alpha, Config::MenuLayout::BG_ALPHA,
		[&]() {
			Box box = { {0, 0}, App::GetWindowSize().ToDbl(), Config::MenuColor::BG_SHADE, 1.0f};
			box.Draw(Anchor::LU, true);
		}
	);
}

//[描画] トップテキスト.
void MenuScene::DrawTopText() {
	using namespace Config::MenuLayout;

	//三角形演出.
	for (const auto& a : mCursor.arrow) {
		//広がり分を足した距離.
		const double inner = TITLE_ARROW_INNER + TITLE_ARROW_MOVE * a.move;
		const double tip   = TITLE_ARROW_TIP   + TITLE_ARROW_MOVE * a.move;
		const double h     = TITLE_ARROW_HALF_H;
		const UINT   col   = Config::MenuColor::ACCENT;

		DrawMode::Exe(
			DrawModeID::None, DrawBlendModeID::Alpha, _int(255 * a.alpha),
			[&]() {
				Line lines[4] = {
					//「<」.
					{ TITLE_POS + DBL_XY(-inner, h), TITLE_POS + DBL_XY(-tip,    0), col, TITLE_ARROW_THICK },
					{ TITLE_POS + DBL_XY(-tip,   0), TITLE_POS + DBL_XY(-inner, -h), col, TITLE_ARROW_THICK },
					//「>」.
					{ TITLE_POS + DBL_XY(+inner, h), TITLE_POS + DBL_XY(+tip,    0), col, TITLE_ARROW_THICK },
					{ TITLE_POS + DBL_XY(+tip,   0), TITLE_POS + DBL_XY(+inner, -h), col, TITLE_ARROW_THICK }
				};
				//線描画.
				for (auto& i : lines) {
					i.Draw(true);
				}
			}
		);
	}

	//テキスト描画.
	DrawStr str(_T("モード選択"), TITLE_POS.ToInt() + TEXT_OFFSET, Config::MenuColor::ACCENT);
	str.Draw(Anchor::Mid, fontLarge);
}

//[描画] 選択肢.
void MenuScene::DrawOptions() {
	using namespace Config::MenuLayout;

	//全選択肢ループ.
	for (int i = 0; i < OptionCount(); i++) {

		const bool isSelect = (i == mCursor.cursorIdx); //選択中か.
		const int  offsetY  = MENU_SPACE * i;           //上からの配置位置.

		//枠.
		Box box = { MENU_POS + DBL_XY(0, offsetY), MENU_SIZE, Config::MenuColor::HIGHLIGHT, 1.0f };
		box.Draw(Anchor::Mid, false);

		//テキストの位置.
		INT_XY pos   = MENU_POS.ToInt() + TEXT_OFFSET + INT_XY(0, offsetY);
		int    alpha = 255; //透明度.

		//ブレる処理.
		if (isBlink && isSelect) {
			//位置をずらす.
			const int add = Calc::RandNum(-BLINK_SHAKE, BLINK_SHAKE);
			pos += add;
			//少し薄くする.
			alpha = BLINK_ALPHA;
		}

		//テキスト(選択中だけ色を変える)
		DrawStr str(options[i].label, pos, isSelect ? Config::MenuColor::HIGHLIGHT : Config::MenuColor::TEXT_DIM);
		DrawMode::Exe(
			DrawModeID::None, DrawBlendModeID::Alpha, alpha,
			[&]() {
				str.Draw(Anchor::Mid, fontLarge);
			}
		);
	}
}

//[描画] カーソル.
void MenuScene::DrawCursor() {
	using namespace Config::MenuLayout;

	//基準座標(選択中の枠の左).
	const DBL_XY base = MENU_POS + DBL_XY(-MENU_SIZE.x / 2 - CURSOR_GAP, MENU_SPACE * mCursor.cursorIdx);
	//縦の開き(負になると裏返る).
	const double wave = CURSOR_HALF_H * mCursor.cursorWave;

	//カーソル.
	Triangle tri = {
		base,
		base + DBL_XY(-CURSOR_LEN, +wave),
		base + DBL_XY(-CURSOR_LEN, -wave),
		{}, {}
	};
	//表か裏かで色を変える.
	tri.color = (mCursor.cursorWave >= 0) ? Config::MenuColor::HIGHLIGHT : Config::MenuColor::CURSOR_BACK;
	tri.Draw();
}

//[描画] サムネイル.
void MenuScene::DrawThumbnail() {
	using namespace Config::MenuLayout;

	if (auto i = GetPlayMovie()) {
		//画像描画.
		DrawMode::Exe(
			DrawModeID::Bilinear, DrawBlendModeID::None, 255,
			[&]() {
				i->DrawExtend(IMG_POS, { THUMB_SCALE, THUMB_SCALE });
			}
		);
		//枠線描画(画像にぴったり合うように).
		Box box = { IMG_POS, mRect.imgSize, Config::MenuColor::ACCENT, 1.0f };
		box.Draw(Anchor::Mid, false);
	}
}

//[描画] 装飾線.
void MenuScene::DrawGuideLines() {
	using namespace Config::MenuLayout;

	//画像の下端座標.
	const int imgBottomY = (int)(IMG_POS.y + mRect.imgSize.y / 2);
	//線の透明度.
	const int alpha = _int_r(LINE_ALPHA_MIN + LINE_ALPHA_RANGE * (mCursor.linePulse + 1.0) / 2.0);

	DrawMode::Exe(
		DrawModeID::None, DrawBlendModeID::Alpha, alpha,
		[&]() {
			//1.メニュー項目から画像への線.
			{
				Line line = {
					MENU_POS + DBL_XY(MENU_SIZE.x / 2, 0),                   //始点.
					DBL_XY(IMG_POS.x - mRect.imgSize.x / 2, MENU_POS.y),     //終点.
					Config::MenuColor::ACCENT, LINE_THICK
				};
				//選択してる所にずらす.
				line.stPos.y += MENU_SPACE * mCursor.cursorIdx;
				line.edPos.y += MENU_SPACE * mCursor.cursorIdx;
				line.Draw(false);
			}
			//2.画像から説明文エリアへの2本線.
			{
				Line line = {
					DBL_XY(IMG_POS.x - LINE_SIDE, imgBottomY),               //始点.
					DBL_XY(IMG_POS.x - LINE_SIDE, mRect.descPos.y),          //終点.
					Config::MenuColor::ACCENT, LINE_THICK
				};
				line.Draw(false);         //左の線.
				line.stPos.x += LINE_SIDE * 2;
				line.edPos.x += LINE_SIDE * 2;
				line.Draw(false);         //右の線.
			}
		}
	);
}

//[描画] 操作説明パネル.
void MenuScene::DrawPanelDescOperate() {
	DrawPanel(_T("操作"), mRect.infoPos, mRect.infoSize, GetOperateLines());
}

//[描画] モード説明パネル.
void MenuScene::DrawPanelDescMode() {
	DrawPanel(_T("モード説明"), mRect.descPos, mRect.descSize, options[mCursor.cursorIdx].lore);
}

//[描画] 見出し付きパネル(枠 + 見出し + 本文)
void MenuScene::DrawPanel(MY_STRING title, INT_XY pos, INT_XY size, const vector<MY_STRING>& lines) {
	using namespace Config::MenuLayout;

	//枠線.
	Box box = { pos.ToDbl(), size.ToDbl(), Config::MenuColor::ACCENT, 1.0f };
	box.Draw(Anchor::LU, false);

	//見出し.
	DrawStr head(title, pos + HEADING_OFFSET, Config::MenuColor::ACCENT);
	head.Draw(Anchor::LD, fontSmall);

	//本文(1行ずつ表示)
	DrawStr str(_T(""), pos + LORE_INNER, Config::MenuColor::TEXT_DIM);
	for (const auto& line : lines) {
		str.text = line;
		str.Draw(Anchor::LU, fontSmall);
		str.pos.y += LORE_LINE_SPACE; //次の行へ.
	}
}

//共有するレイアウト値を計算.
void MenuScene::CalcMenuRect() {
	using namespace Config::MenuLayout;

	//サムネ枠のサイズ(動画がなければ0).
	mRect.imgSize = DBL_XY(0, 0);
	if (auto i = GetPlayMovie()) {
		mRect.imgSize = i->GetSize().ToDbl() * THUMB_SCALE + THUMB_MARGIN;
	}

	//[説明文パネル] サムネの幅に合わせる.
	const int descWid = _int_r(mRect.imgSize.x);
	mRect.descSize = INT_XY(descWid, PANEL_HEIGHT);
	mRect.descPos  = INT_XY(_int_r(IMG_POS.x - descWid / 2), Config::WINDOW_HEI - PANEL_MARGIN_BOTTOM - PANEL_HEIGHT);

	//[操作パネル] 説明文パネルと同じ高さ・同じ縦位置.
	mRect.infoSize = INT_XY(INFO_WIDTH, PANEL_HEIGHT);
	mRect.infoPos  = INT_XY(_int_r(MENU_POS.x - _dbl(INFO_WIDTH) / 2), mRect.descPos.y);
}

//カーソル移動時の共通処理.
void MenuScene::OnCursorMove() {

	isBlink = true;  //点滅させる.
	tmBlink.Start(); //点滅時間計測.

	mCursor.SetCursorRotSpeed(Config::MenuCursor::CURSOR_ROT_MOVE);

	//レイアウトの計算.
	CalcMenuRect();
	//全動画停止.
	StopAllMovie();

	//動画再生.
	if (auto i = GetPlayMovie()) {
		i->PlayMovie(PlayTypeID::Loop, true);
	}

	//サウンド.
	if (auto i = soundMng->Get(_T("MenuCursor"))) {
		i->Play(false, 70);
	}
}

//全ての動画を停止.
void MenuScene::StopAllMovie() {
	//選択肢に登録された動画をループ.
	for (auto& i : options) {
		if (i.movie) {
			i.movie->StopMovie();
		}
	}
}
