#pragma once
#include "EventCommand.h"

#include <string>
#include <vector>
#include <unordered_set>
#include <unordered_map>


struct EventCallFrame {
	EventCommandAsset* event = nullptr;          // 現在実行中のイベント
	uint32_t currentIndex = 0;                   // 今イベントの何行目か。
	std::map<std::string, std::string> args;     // このイベントに渡された引数マップ
};


/*
	シーン別で持たせる、コマンド系のイベントのマネージャー
*/
class CommandEventManager
{
public:

	void Update();


	void PlayEvent(std::string eventName);

	void RegisterEvent(EventCommandAsset e);

	void NotifyTrigger(const std::string& triggerName);


	// イベントリストの参照
	std::vector<EventCommandAsset>& GetEventList() { return eventList_; }

	// シーン側が「このタグ飛んできた？」と確認する用
	bool IsTriggeredSceneEvent(const std::string& tag) {

		if (triggerSceneEvent_.contains(tag)) {
			triggerSceneEvent_.clear();// 【重要】ここでクリアする
			return true;
		}

		return false;
	}

	const std::vector<EventCallFrame>& GetCurrentEventCallStack() const { return currentEventCallStack_; }

	void Reset();
private:

	// イベント終了
	void EndEvent();

	// イベントの終了条件を見る
	bool ExecuteCommand(EventCommand& cmd);


	/*
		現在のイベント数のスタックのリスト（他イベント呼び出しにより、各スタックがかさばっていくため）
	*/
	std::vector<EventCallFrame> currentEventCallStack_;


	// 飛んできた通知の一時補完用
	std::unordered_set<std::string> triggeredEvents_;

	// イベント側から飛ばす通知の一時補完用。　【重要】シーン側でIsTriggered() して受け取った瞬間にClearする
	std::unordered_set<std::string> triggerSceneEvent_;


	// イベントリスト
	std::vector<EventCommandAsset> eventList_;


	bool isPlaying_;

	// 別イベントから実行された際、文字列内の "{キー}" を currentArgs_ の値に置き換える関数
	std::string ResolveArgs(const std::string& rawText, const std::map<std::string, std::string>& args);

};

