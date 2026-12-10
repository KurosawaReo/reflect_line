/*
   - KR_Input.cpp - (DxLib)
*/
#include "KR_Input.h"

//[include] ".cpp"ファイルでのみ使うもの.
#include "KR_App.h"

//KrLib名前空間.
namespace KR
{
	//キー入力の判定.
	bool InputMng::IsPushKey(KeyID id) {
		return IsPushKeyTime(id) > 0;
	}
	int  InputMng::IsPushKeyTime(KeyID id) {
		return inputKey[_int(id)].time;
	}

	//マウス入力の判定.
	bool InputMng::IsPushMouse(MouseID id, InputState* state) {
		return IsPushMouseTime(id, state) > 0;
	}
	int  InputMng::IsPushMouseTime(MouseID id, InputState* state) {
		//入力状態を返す.
		if (state) {
			*state = inputMouse[_int(id)].state;
		}
		return inputMouse[_int(id)].time;
	}

	//コントローラー入力の判定.
	bool InputMng::IsPushPadBtn(PadXboxID id) {
		return IsPushPadBtnTime(id) > 0;
	}
	bool InputMng::IsPushPadBtn(PadSwitchID id) {
		return IsPushPadBtnTime(id) > 0;
	}
	bool InputMng::IsPushPadBtn(PadArcadeID id) {
		return IsPushPadBtnTime(id) > 0;
	}
	int  InputMng::IsPushPadBtnTime(PadXboxID id) {
		return inputPad[_int(id)].time;
	}
	int  InputMng::IsPushPadBtnTime(PadSwitchID id) {
		return inputPad[_int(id)].time;
	}
	int  InputMng::IsPushPadBtnTime(PadArcadeID id) {
		return inputPad[_int(id)].time;
	}

	//アクション判定.
	bool InputMng::IsPushAction(MY_STRING name, InputBinding* input) {
		return IsPushActionTime(name, input) > 0; //押してる時間があればtrue.
	}
	int  InputMng::IsPushActionTime(MY_STRING name, InputBinding* input) {
		//何を操作したか返す.
		if (input) {
			*input = actionDatas[name].lastInput;
		}
		return actionDatas[name].time; //時間を返す.
	}

	//アクション追加.
	void InputMng::AddAction(MY_STRING name, KeyID id) {
		actionDatas[name].inputs.push_back({ InputDevice::Key,       _int(id) }); //Key操作で登録.
	}
	void InputMng::AddAction(MY_STRING name, MouseID id) {
		actionDatas[name].inputs.push_back({ InputDevice::Mouse,     _int(id) }); //Mouse操作で登録.
	}
	void InputMng::AddAction(MY_STRING name, PadXboxID id) {
		actionDatas[name].inputs.push_back({ InputDevice::PadXbox,   _int(id) }); //Pad操作(xbox)で登録.
	}
	void InputMng::AddAction(MY_STRING name, PadSwitchID id) {
		actionDatas[name].inputs.push_back({ InputDevice::PadSwitch, _int(id) }); //Pad操作(switch)で登録.
	}
	void InputMng::AddAction(MY_STRING name, PadArcadeID id) {
		actionDatas[name].inputs.push_back({ InputDevice::PadArcade, _int(id) }); //Pad操作(arcade)で登録.
	}

	//キーボード操作取得(上下左右キー)
	DBL_XY InputMng::GetKey4Dir(Flags<MoveKey> keys, Flags<InputAxis> axes) {

		//フラグをboolに展開して, 以降の処理は元のまま使う.
		const bool isWASD  = keys.Has(MoveKey::WASD);
		const bool isArrow = keys.Has(MoveKey::Arrow);
		const bool isHori  = axes.Has(InputAxis::Horizontal);
		const bool isVert  = axes.Has(InputAxis::Vertical);

		//キー入力に応じて移動力を与える.
		INT_XY vec{};

		//左右入力が有効なら.
		if (isHori) {
			if (
				(IsPushKey(KeyID::Left) && isArrow) ||
				(IsPushKey(KeyID::A) && isWASD)
			){
				vec.x += -1;
			}
			if (
				(IsPushKey(KeyID::Right) && isArrow) ||
				(IsPushKey(KeyID::D) && isWASD)
			){
				vec.x += +1;
			}
		}
		//上下入力が有効なら.
		if (isVert) {
			if (
				(IsPushKey(KeyID::Up) && isArrow) ||
				(IsPushKey(KeyID::W)  && isWASD)
			){
				vec.y += -1;
			}
			if (
				(IsPushKey(KeyID::Down) && isArrow) ||
				(IsPushKey(KeyID::S)    && isWASD)
			){
				vec.y += +1;
			}
		}

		//入力ベクトル(-1.0～1.0)を返す.
		return GetVector4Dir(vec);
	}

	//コントローラー操作取得(十字キー)
	DBL_XY InputMng::GetPad4Dir() {

		INT_XY vec{}; //入力.

		//キー入力に応じて移動力を与える.
		if (IsPushPadBtn(PadXboxID::Up)) {
			vec.y += -1;
		}
		if (IsPushPadBtn(PadXboxID::Down)) {
			vec.y += +1;
		}
		if (IsPushPadBtn(PadXboxID::Left)) {
			vec.x += -1;
		}
		if (IsPushPadBtn(PadXboxID::Right)) {
			vec.x += +1;
		}
		//入力ベクトル(-1.0～1.0)を返す.
		return GetVector4Dir(vec);
	}

	//コントローラー操作取得(スティック)
	DBL_XY InputMng::GetPadStick() {
		//範囲-1000～1000を-1.0～1.0に変換.
		return stickVec.ToDbl() / 1000;
	}
	
	//マウス座標取得.
	DBL_XY InputMng::GetMousePos() {
		return App::ToCameraPos(mousePos.ToDbl()); //カメラ座標にして返す.
	}
	
	//移動4方向処理(斜め計算)
	DBL_XY InputMng::GetVector4Dir(INT_XY input) {

		DBL_XY vec{}; //ベクトル.

		//移動力があれば.
		if (input.x != 0 || input.y != 0) {
			//角度にする.
			double theta = atan2(input.y, input.x);
			//移動量を求める.
			vec = { cos(theta), sin(theta) };
			//ほぼ0の値なら0と見なす(計算上誤差があるため)
			if (fabs(vec.x) < 0.0001) { vec.x = 0; }
			if (fabs(vec.y) < 0.0001) { vec.y = 0; }
		}
		return vec;
	}

	//更新.
	void InputMng::Update() {

		UpdateKey();
		UpdateMouse();
		UpdatePad();
		UpdateAction();
	}

	//[更新] キーボード.
	void InputMng::UpdateKey() {
	
		char key[KEY_MAX];
		GetHitKeyStateAll(key); //押しているキー情報を取得.
	
		for (int i = 0; i < KEY_MAX; i++) {
			//押されているなら.
			if (key[i] != 0) {
				inputKey[i].time++;   //カウント.
			}
			else {
				inputKey[i].time = 0; //0tickにリセット.
			}
		}
	}

	//[更新] マウス.
	void InputMng::UpdateMouse() {

		//マウス座標を取得.
		GetMousePoint(&mousePos.x, &mousePos.y);

		//押し続けている時間を計測.
		for (int i = 0; i < MOUSE_MAX; i++) {
			//押されているなら.
			if ((GetMouseInput() & (1 << i)) != 0) { //And演算で抽出.
				inputMouse[i].state = InputState::Keep; //一旦Keepにする(後に判定するため)
				inputMouse[i].time++;   //カウント.
			}
			else {
				inputMouse[i].state = InputState::None;
				inputMouse[i].time = 0; //0tickにリセット.
			}
		}

		//マウスボタンの押下・押上を判定.
		//(履歴が蓄積されているためwhileで取り出す)
		int button, clickX, clickY, logType;
		while (GetMouseInputLog2(&button, &clickX, &clickY, &logType) == 0) {
			
			//どのボタンの情報か.
			const int index = _int(log2(button));

			//ログ別.
			switch (logType)
			{
				case MOUSE_INPUT_LOG_DOWN:
					inputMouse[index].state = InputState::Down; //上書き.
					break;
				case MOUSE_INPUT_LOG_UP:
					inputMouse[index].state = InputState::Up;   //上書き.
					break;
			}
		}
	}

	//[更新] コントローラー.
	void InputMng::UpdatePad() {

		//スティック入力取得.
		GetJoypadAnalogInput(&stickVec.x, &stickVec.y, DX_INPUT_PAD1);

		for (int i = 0; i < PAD_BTN_MAX; i++) {
			//押されているなら.
			if (GetJoypadInputState(DX_INPUT_PAD1) & (1 << i)) { //And演算で抽出.
				inputPad[i].time++;   //カウント.
			}
			else {
				inputPad[i].time = 0; //0tickにリセット.
			}
		}
	}

	//[更新] アクション.
	void InputMng::UpdateAction() {

		//ActionDataを全ループ.
		for (auto& i : actionDatas) {

			//操作記録をリセット.
			i.second.lastInput.device = InputDevice::None;
			i.second.lastInput.id     = 0;

			bool isPush = false; //何かを押しているかどうか.

			//登録された入力操作を全ループ.
			for (auto& j : i.second.inputs) {

				switch (j.device)
				{
					case InputDevice::None:      /* 何もしない */                                       break;
					case InputDevice::Key:       isPush = IsPushKey   (static_cast<KeyID>      (j.id)); break;
					case InputDevice::Mouse:     isPush = IsPushMouse (static_cast<MouseID>    (j.id)); break;
					case InputDevice::PadXbox:   isPush = IsPushPadBtn(static_cast<PadXboxID>  (j.id)); break;
					case InputDevice::PadSwitch: isPush = IsPushPadBtn(static_cast<PadSwitchID>(j.id)); break;
					case InputDevice::PadArcade: isPush = IsPushPadBtn(static_cast<PadArcadeID>(j.id)); break;

					default: assert(false); break;
				}

				//押しているなら.
				if (isPush) {
					//押された操作を記録する.
					i.second.lastInput = j;
					//ループ終了.
					break;
				}
			}

			//何か1つでも押していたなら.
			if (isPush) {
				i.second.time++;   //足す.
			}
			else {
				i.second.time = 0; //リセット.
			}
		}
	}
}