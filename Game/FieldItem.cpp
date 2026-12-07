#include "FieldItem.h"

#include  <misc/cpp/imgui_stdlib.h>
#include <imgui_internal.h>

#include "Field.h"

// ギミックの種類名
const char* FieldItem::ItemTypeName[(int)ItemType::count] = {
	"Coin"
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