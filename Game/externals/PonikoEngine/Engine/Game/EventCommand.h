#pragma once
#include <string>
#include <vector>

#include "Easing.h"

#include <nlohmann/json.hpp>

#include "UIElement.h"

/*
	一行単位ですすんでいくコマンドタイプのイベント
*/

// イベント一行分のEventタイプ
enum class EventCommandType {

	kWaitTrigger,		    // トリガー待ち

	kPlayElementAnimation,  // 指定エレメント名のアニメを再生
	kSetElementTexture,		// 指定エレメントのテクスシャを変更する
	kSetElementText,		// 指定エレメントのテキストを変更する
	kPlaySound,				// 音声再生
	kPlayOtherEvent,		// 別イベント呼び出し
	kPauseElementAnimation,	// 指定エレメント名のアニメが終わるまで待機

	kDumpTrigger,		    // トリガー発行

	kSceneCustomEvent,	    // シーンカスタムイベント

	kTransitionCamera,		// シーン内に配置された別カメラに転移
	kWaitTransitionCamera,	// Sceneカメラ転移の終了待機

	Count
};

extern const char* kEventCommandTypeNames[static_cast<size_t>(EventCommandType::Count)];
extern const char* kCommandEventTypeIcons[static_cast<size_t>(EventCommandType::Count)];


// 他カメラへの転移の詳細
struct CameraTransitionProperty {

	std::string cameraName_;	// カメラ名
	float duration = 0.0f;		// かかる時間
	EasingType type;			// 補間タイプ

	bool isReturnSceneCameraMode_ = false; // 元のシーンカメラのモードに戻すか

};
void to_json(nlohmann::json& j, const CameraTransitionProperty& v);
void from_json(const nlohmann::json& j, CameraTransitionProperty& v);


// イベント一行分のデータ
struct EventCommand {

	EventCommandType type_ = EventCommandType::kPlayElementAnimation;

	UIElement* element_ = nullptr;// UIエレメントのアドレス
	UIElement* parentElement_ = nullptr;// もし上のに親がいた場合の、UIエレメントのアドレス

	std::string elementRootName_;		       // 指定されたエレメントの名前
	std::string elementChildName_;             // 指定された子エレメントの名前

	std::string elementAnimationName_;		  // 再生されるアニメ名
	bool isAllChildrenAnimation_ = false;     // 親エレメントの全ての子供を対象にするか

	std::string elementChangeTexts_;		  // 指定されたテキストの変更後のテキストｓ
	std::string elementChangeTexturePathId_;  // 指定されたテキスチャの変更後のPathID

	std::string sceneCustomEventTagName_;     // 指定されたシーンカスタムイベントのタグ名

	std::string playSoundName_;				 // 再生される音声名

	std::string TriggerName_;			     // トリガーの際のタグ名

	std::string otherEventName_;		     // 再生されるイベント名

	CameraTransitionProperty cameraTransitionProp_;// 別カメラに転移時の設定集

	std::map<std::string, std::string> otherEventArgs_;	// 他イベントに渡すキー→値の引数のリスト
};

	// 保存 / 読み込み
	void to_json(nlohmann::json& j, const EventCommand& v);
	void from_json(const nlohmann::json& j, EventCommand& v);


// イベント一個分
struct EventCommandAsset {

	std::string eventName_;
	std::vector<EventCommand> commands_;

};

	// 保存 / 読み込み
	void to_json(nlohmann::json& j, const EventCommandAsset& v);
	void from_json(const nlohmann::json& j, EventCommandAsset& v);
