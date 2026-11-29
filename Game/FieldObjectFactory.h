#pragma once
#include "BaseFactory.h"

#include "Enemy.h"
#include "Model.h"

#include "FieldObject.h"
#include "FieldGimmick.h"
#include "FieldItem.h"

/*
	フィールド上の登録関数
*/

// 敵
class EnemyFactory : public BaseFactory < Enemy::EnemyType, Enemy, const GameObjectData&, nlohmann::json* >
{
public:
	// 初期登録
	static void Initialize();

private:

	static Model* enemyModelA_;
	static Model* gunModel_;

};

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
class FieldItemFactory : public BaseFactory<FieldItem::ItemType, FieldItem, const GameObjectData&, nlohmann::json* >
{
public:
	// 初期登録
	static void Initialize();

};
