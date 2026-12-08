#include "FieldObjectFactory.h"

#include "Scene.h"

#include "Player.h"
#include "Model.h"

Model* EnemyFactory::enemyModelA_ = nullptr;
Model* EnemyFactory::gunModel_ = nullptr;

void EnemyFactory::Initialize()
{
	/* 事前に必要な処理を登録 */
	
	gunModel_ = Model::CreateOBJ("resources/Models/gun/gun.obj");// test

	enemyModelA_ = Model::CreateOBJ("resources/Models/enemy/enemy.fbx");// test

	Register(Enemy::EnemyType::kRedEnemy, [](const GameObjectData& data, nlohmann::json* json) {
		return std::make_unique<  RedEnemy  >(enemyModelA_->Clone(), gunModel_, data, json);// モデルはクローン
		});

}


void FieldObjectFactory::Initialize()
{
	/* 事前に必要な処理を登録 */

	Register(FieldObject::BlockType::kNormal, [](const GameObjectData& data,nlohmann::json* json) {
		return std::make_unique<  FieldBlock  >( data.model, data, json );
	});

}
void FieldGimmickFactory::Initialize()
{
	// 
	Register(FieldGimmick::GimmickType::kSwitch, [](const GameObjectData& data, nlohmann::json* json) {
		return std::make_unique<  GimmickSwitch  >( data.model, data, json );
		});
	
	//
	Register(FieldGimmick::GimmickType::kDoor, [](const GameObjectData& data, nlohmann::json* json) {
		return std::make_unique<  GimmickDoor  >(data.model, data, json);
		});
	
	//
	Register(FieldGimmick::GimmickType::kGoal, [](const GameObjectData& data, nlohmann::json* json) {
		return std::make_unique<  GimmickGoal  >( data.model, data, json );
	});
}

void FieldItemFactory::Initialize()
{
	/* 事前に必要な処理を登録 */

	Register(FieldItem::ItemType::kCoin, [](const GameObjectData& data, nlohmann::json* json) {
		return std::make_unique<  ItemCoin  >(data.model, data, json);
		});
	Register(FieldItem::ItemType::kBomb, [](const GameObjectData& data, nlohmann::json* json) {
		return std::make_unique<  ItemBomb  >(data.model, data, json);
		});

}
