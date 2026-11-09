/*
   - Scene_Menu.h -
*/
#pragma once
#include "../Configs/Config_Main.h"

//メニューシーン.
class MenuScene final : public IScene
{
//▼ ===== 型 ===== ▼.
private:
	//メニューカーソル.
	struct MenuCursor
	{
	//▼ ===== 変数 ===== ▼.
		int    cursorIdx = 0;		//カーソル選択位置.
		double cursorWave = 0;		//カーソル裏表値(-1～1).
		double cursorRotSpeed = 1;	//カーソル回転速度.
		double cursorRotAngle = 0;	//カーソル回転角度.

		double linePulse = 0;		//装飾線の明滅(-1～1).

		//タイトル両脇の「< >」演出.
		struct Arrow {
			double move = 0;	//外へ広がる量(0～1).
			double alpha = 0;	//透明度(0～1).
		};
		Arrow arrow[2];

	//▼ ===== 関数 ===== ▼.
		//set.
		void SetCursorRotSpeed(double speed);

		void Move(int dir, int count);	//カーソル移動(上下端でループ)

		void Reset();					//リセット.
		void Update(double counter);	//更新.
	};

	//カーソル位置で決まるレイアウト値.
	struct MenuRect
	{
		DBL_XY imgSize{};   //サムネ枠のサイズ(動画なしなら0).
		INT_XY descPos{};   //説明文パネルの左上.
		INT_XY descSize{};  //説明文パネルのサイズ.
		INT_XY infoPos{};   //操作パネルの左上.
		INT_XY infoSize{};  //操作パネルのサイズ.
	};

	//選択肢1つ分のデータ.
	struct MenuOption
	{
		MY_STRING		  label;	//表示名.
		vector<MY_STRING> lore;		//モード説明(1行ずつ).
		MY_STRING		  movieKey;	//サムネ動画の登録名.
		function<void()>  onSelect;	//決定時の処理.
		Graph*			  movie{};	//サムネ動画(Initで取得).
	};

//▼ ===== 変数 ===== ▼.
private:
	float	   counter = 0; //経過時間.

	MenuCursor mCursor;
	MenuRect   mRect;

	//選択肢(項目を増やす時は、InitOptionsに1つ足すだけ)
	vector<MenuOption> options;

	//点滅アニメーション.
	Timer      tmBlink = Timer(TimerMode::CountDown, 0.1f); //点滅間隔.
	bool       isBlink = false;                             //点滅させる用.

	//フォント.
	int fontLarge{};  //タイトル・選択肢用.
	int fontSmall{};  //説明パネル用.

//▼ ===== 関数 ===== ▼.
private:
	void InitOptions();                                       //選択肢データの作成.
	int  OptionCount() const { return _int(options.size()); } //選択肢の数.

	Graph* GetPlayMovie(); //再生する動画を取得.

	void DrawBG();
	void DrawTopText();
	void DrawOptions();
	void DrawCursor();
	void DrawThumbnail();
	void DrawGuideLines();
	void DrawPanelDescOperate();
	void DrawPanelDescMode();
	void DrawPanel(MY_STRING title, INT_XY pos, INT_XY size, const vector<MY_STRING>& lines); //見出し付きパネル.
		
	void CalcMenuRect(); //共有するレイアウト値を計算.

	void OnCursorMove(); //カーソル移動時の共通処理.
	void StopAllMovie(); //全ての動画を停止.

public:
	void Init()   override;
	void Reset()  override;
	void Enter()  override;
	void Exit()   override;
	void Update() override;
	void Draw()   override;
};