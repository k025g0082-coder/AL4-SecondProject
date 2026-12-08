#include "FieldItem.h"

#include  <misc/cpp/imgui_stdlib.h>
#include <imgui_internal.h>

#include "Field.h"
#include "EventPanel.h"

// ギミックの種類名
const char* FieldItem::ItemTypeName[(int)ItemType::count] = {
	"Coin",
	"Bomb"
};


// 基底
void FieldItem::Initialize()
{
	//
}

void FieldItem::Update()
{
	FieldObject::Update();
}
void FieldItem::Draw(Camera& camera)
{
	FieldObject::Draw(camera);
}

void ItemCoin::Initialize()
{
	// 黄色
	model_->ModelColor({ 1.0f,1.0f,0,1.0f });


	// 当たり判定無効
	isCollisionBlock_ = false;
}

//
void ItemCoin::Update()
{
	FieldObject::Update();
}
void ItemCoin::Draw(Camera& camera)
{
	FieldObject::Draw(camera);
}

void ItemCoin::onCollisionToPlayer(Player* player, CollisionResult result)
{
	//　もし当たったら、消滅
	isDelete = true;
}



void ItemBomb::Initialize()
{
	// 当たり判定無効
	isCollisionBlock_ = false;
}

//
void ItemBomb::Update()
{
	FieldObject::Update();
}
void ItemBomb::Draw(Camera& camera)
{
	FieldObject::Draw(camera);
}

void ItemBomb::onCollisionToPlayer(Player* player, CollisionResult result)
{
	if (!result.isCollision) return;

	// もし初回であれば説明イベント
	if (!Player::isBombGet_) {
		EventPanel::GetInstance()->PlayEvent("ボム初回ゲット");
	}

	Player::isBombGet_ = true;

	//
	player->AddBombCount();

	//　もし当たったら、消滅
	isDelete = true;
}