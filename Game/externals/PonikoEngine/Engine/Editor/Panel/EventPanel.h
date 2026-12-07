#pragma once
#include "CommandEventManager.h"

#include <unordered_map>

/*
	イベントを設定出来たりするパネル（の予定）
*/

struct EventManagers {

	CommandEventManager commandEventManager;

};

class EventPanel {
public:

	// ｼﾝｸﾞﾙﾄﾝ
	static EventPanel* GetInstance();

	// コピー禁止
	EventPanel() = default;
	~EventPanel() = default;
	EventPanel(EventPanel&) = delete;
	EventPanel& operator=(EventPanel&) = delete;

	void Initialize();
	void PanelView();

	void Update();


	/// <summary>
	/// シーン切り替え時に実行
	/// </summary>
	/// <param name="sceneName">シーン名</param>
	void SwitchScene(std::string sceneName);


	/// <summary>
	/// あたらしくイベント実行
	/// </summary>
	/// <param name="eventName">イベント名</param>
	void PlayEvent(std::string eventName) {
		if (eventName.empty())return;

		sceneEvents_[currentSceneName_].commandEventManager.PlayEvent(eventName);

	}

	/// <summary>
	/// イベント用のトリガーを発行する
	/// </summary>
	/// <param name="triggerTag">トリガー名</param>
	void NotifyTrigger(std::string triggerTag);
	
	/// <summary>
	/// コマンドイベント側で扱うカスタムイベントを登録する
	/// </summary>
	/// <param name="tagName">タグ名</param>
	/// <param name="func">発火するイベント（ラムダ式関数）</param>
	void SetSceneEventCommand(std::string tagName, std::function<void()> func);


	/// <summary>
	/// 指定されたトリガー名がイベント側から発行されているか
	/// </summary>
	/// <param name="triggerTag">トリガー名</param>
	/// <returns></returns>
	bool IsTriggeredByEvent(std::string triggerTag);


	// 新しく追加されたりしたUIElement、イベントのアドレス参照用のにセットする
	void RegionUIElementAddress(UIElement* element);

	// 消された際に
	void DeleteUIElementAddress(UIElement* element);

private:

	/*
		コマンドイベント
	*/
	void ShowCommandEventView();

	void ShowCommandEventLeftView();
	void ShowCommandEventRightView();
	EventCommandAsset* selectedCommandEvent_ = nullptr;

	// コマンドタイプー＞必要な入力欄のラムダ式          ↓　【重要】引数！！
	std::unordered_map< EventCommandType, std::function<void (EventCommand&)> > commandEventDrawers_;


	void Save();
	void Load();


	std::string currentSceneName_;

	/*
		シーン名ー＞イベントデータ
	*/
	std::unordered_map< std::string, EventManagers > sceneEvents_;

	//
	bool isShowNameWindow_ = false;
	void EventNamePopupWindow();


	// 共通ヘルパー：テーブルの1行（左ラベル・右InputText）を描く
	void DrawInputRow(const char* label, std::string& targetStr);

	// 共通ヘルパー：テーブルの1行（左ラベル・右Toggle）を描く
	void DrawToggleRow(const char* label, bool& toggle);


	// 共通ヘルパー：テーブルの1行（左ラベル・右スライダー）を描く
	void DrawSliderRow(const char* label, int& value , const int& min, const int& max);
	void DrawSliderRow(const char* label, float& value, const float& min, const float& max);

	// 共通ヘルパー：EasingType専用
	void DrawEasingTypeRow(const char* label, EasingType& type);


	// 共通ヘルパー：UIElementのアドレスの、ドロップ欄
	void DrawUIElementDropRow(EventCommand& cmd);

	// 共通ヘルパー：テキスチャあどれすの、ドロップ欄
	void DrawTextureDropRow(EventCommand& cmd);

	// 共通ヘルパー：カメラの、ドロップ欄
	void DrawCameraDropRow(EventCommand& cmd);

	// 共通ヘルパー：音声の、ドロップ欄
	void DrawSoundDropRow(EventCommand& cmd);



	// 共通ヘルパー：行いくらでも足せるキー→セット用
	void DrawKeyValueMapRow(const char* label, std::map<std::string, std::string>& targetMap);
	
};

