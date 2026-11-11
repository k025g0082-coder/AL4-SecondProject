#pragma once
#include "BaseFactory.h"

#include "FieldObject.h"
#include "FieldGimmick.h"
#include "FieldItem.h"

/*
	フィールド上の登録関数
*/

// ブロック等
class FieldObjectFactory : public BaseFactory < FieldObject::BlockType, FieldObject, const GameObjectData&, nlohmann::json* >
{
public:
	// 初期登録
	static void Initialize();



};

// ギミック
class FieldGimmickFactory : public BaseFactory<FieldGimmick::GimmickType,FieldGimmick, const GameObjectData&, nlohmann::json* >
{
public:
	// 初期登録
	static void Initialize();

};


// アイテム
class DemoItemFactory : public BaseFactory<FieldItem::ItemType, FieldItem, const GameObjectData&, nlohmann::json* >
{
public:
	// 初期登録
	static void Initialize();

};
